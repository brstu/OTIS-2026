#[cfg(test)]
use crate::model::lexer::highlight_with_profile;
use crate::model::{
    lexer::{highlight_rust_to_style_string, highlight_with_profile_cancellable},
    lexer_config::LexerProfile,
};
use std::{
    collections::BTreeMap,
    ops::Bound::{Excluded, Unbounded},
    sync::{Arc, Condvar, Mutex, mpsc},
    thread::{self, JoinHandle},
    time::Duration,
};

/// Задание на фоновый лексический разбор текста одной вкладки.
#[derive(Debug, Clone)]
pub struct HighlightRequest {
    /// Внутренний идентификатор вкладки документа (`Document.id`)
    pub doc_id: usize,
    /// Монотонный номер ревизии документа на момент отправки текста
    pub revision: u64,
    /// Profile/config generation, independent from the text revision.
    pub lexer_generation: u64,
    /// Сырой UTF-8 текст документа для расчёта буфера стилей
    pub text: String,
    /// Профиль выбранного языка; `None` использует Rust-лексер совместимости.
    pub profile: Option<Arc<LexerProfile>>,
}

/// Результат работы фонового лексера, возвращаемый в главный GUI-поток.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct HighlightResponse {
    /// Внутренний идентификатор вкладки документа
    pub doc_id: usize,
    /// Номер ревизии, для которой была рассчитана эта строка стилей
    pub revision: u64,
    /// Profile/config generation used for this result.
    pub lexer_generation: u64,
    /// Готовая ASCII-строка индексов стилей (`'A'..='F'`), байт-в-байт равная длине текста
    pub style_string: String,
}

const MAILBOX_BYTES: usize = 32 * 1024 * 1024;
const MAILBOX_DOCS: usize = 32;

#[derive(Default)]
struct Mailbox {
    pending: BTreeMap<usize, HighlightRequest>,
    ready: BTreeMap<usize, HighlightResponse>,
    stopped: bool,
}

/// Latest-per-document mailbox. Bursts never enqueue a snapshot per keystroke.
/// At most 32 documents / 32 MiB are retained per side, except one oversized
/// document is allowed alone. Active parsing is cooperatively cancellable.
pub struct BackgroundHighlighter {
    mailbox: Arc<(Mutex<Mailbox>, Condvar)>,
    worker: Option<JoinHandle<()>>,
    stopped: mpsc::Receiver<()>,
}

impl BackgroundHighlighter {
    pub fn new<F>(on_ready: F) -> Self
    where
        F: Fn() + Send + 'static,
    {
        let mailbox = Arc::new((Mutex::new(Mailbox::default()), Condvar::new()));
        let shared = Arc::clone(&mailbox);
        let (done_tx, stopped) = mpsc::channel();
        let worker = thread::Builder::new()
            .name("ideeditor-lexer-worker".into())
            .spawn(move || {
                Self::worker_loop(&shared, on_ready);
                let _ = done_tx.send(());
            })
            .expect("Не удалось запустить фоновый поток лексера");
        Self {
            mailbox,
            worker: Some(worker),
            stopped,
        }
    }

    fn worker_loop(shared: &Arc<(Mutex<Mailbox>, Condvar)>, on_ready: impl Fn()) {
        let mut last_document = 0;
        loop {
            let request = {
                let (lock, wake) = &**shared;
                let mut state = lock.lock().unwrap();
                while !state.stopped && state.pending.is_empty() {
                    state = wake.wait(state).unwrap();
                }
                if state.stopped {
                    return;
                }
                // Round robin: a rapidly edited low id must not starve other tabs.
                let id = state
                    .pending
                    .range((Excluded(last_document), Unbounded))
                    .next()
                    .or_else(|| state.pending.iter().next())
                    .map(|(&id, _)| id)
                    .unwrap();
                last_document = id;
                state.pending.remove(&id).expect("pending request")
            };
            let cancelled = || {
                let state = shared.0.lock().unwrap();
                state.stopped
                    || state.pending.get(&request.doc_id).is_some_and(|next| {
                        (next.lexer_generation, next.revision)
                            > (request.lexer_generation, request.revision)
                    })
            };
            let styles = match request.profile.as_deref() {
                Some(profile) => {
                    highlight_with_profile_cancellable(&request.text, profile, &cancelled)
                }
                None => {
                    let styles = highlight_rust_to_style_string(&request.text);
                    (!cancelled()).then_some(styles)
                }
            };
            let Some(style_string) = styles else {
                continue;
            };
            {
                let mut state = shared.0.lock().unwrap();
                if state.stopped {
                    return;
                }
                state.ready.insert(
                    request.doc_id,
                    HighlightResponse {
                        doc_id: request.doc_id,
                        revision: request.revision,
                        lexer_generation: request.lexer_generation,
                        style_string,
                    },
                );
                while state.ready.len() > 1
                    && (state.ready.len() > MAILBOX_DOCS
                        || state
                            .ready
                            .values()
                            .map(|r| r.style_string.len())
                            .sum::<usize>()
                            > MAILBOX_BYTES)
                {
                    let victim = state
                        .ready
                        .keys()
                        .copied()
                        .find(|id| *id != request.doc_id)
                        .unwrap();
                    state.ready.remove(&victim);
                }
            }
            on_ready();
        }
    }

    pub fn submit(&self, request: HighlightRequest) {
        let (lock, wake) = &*self.mailbox;
        let mut state = lock.lock().unwrap();
        if state.stopped {
            return;
        }
        let id = request.doc_id;
        if state.pending.get(&id).is_some_and(|old| {
            (old.lexer_generation, old.revision) > (request.lexer_generation, request.revision)
        }) {
            return;
        }
        state.pending.insert(id, request);
        while state.pending.len() > 1
            && (state.pending.len() > MAILBOX_DOCS
                || state.pending.values().map(|r| r.text.len()).sum::<usize>() > MAILBOX_BYTES)
        {
            let victim = state
                .pending
                .keys()
                .copied()
                .find(|key| *key != id)
                .unwrap();
            state.pending.remove(&victim);
        }
        wake.notify_one();
    }

    pub fn try_recv(&self) -> Option<HighlightResponse> {
        self.mailbox
            .0
            .lock()
            .unwrap()
            .ready
            .pop_first()
            .map(|(_, response)| response)
    }
}

impl Drop for BackgroundHighlighter {
    fn drop(&mut self) {
        {
            let mut state = self.mailbox.0.lock().unwrap();
            state.stopped = true;
            state.pending.clear();
            state.ready.clear();
            self.mailbox.1.notify_one();
        }
        // Never freeze the UI on a large indivisible token or an OS callback.
        if self
            .stopped
            .recv_timeout(Duration::from_millis(100))
            .is_ok()
            && let Some(worker) = self.worker.take()
        {
            let _ = worker.join();
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::sync::{Arc, Condvar, Mutex};
    use std::time::Duration;

    #[test]
    fn worker_computes_accurate_rust_styles_off_thread() {
        let pair = Arc::new((Mutex::new(false), Condvar::new()));
        let pair_bg = Arc::clone(&pair);

        let highlighter = BackgroundHighlighter::new(move || {
            let (lock, cvar) = &*pair_bg;
            *lock.lock().unwrap() = true;
            cvar.notify_all();
        });

        let sample = "fn main() {\n    let x: i32 = 42; // тест UTF-8\n}\n";
        let expected = highlight_rust_to_style_string(sample);

        highlighter.submit(HighlightRequest {
            doc_id: 7,
            revision: 1,
            lexer_generation: 0,
            text: sample.to_string(),
            profile: None,
        });

        let (lock, cvar) = &*pair;
        let guard = lock.lock().unwrap();
        let _ = cvar
            .wait_timeout_while(guard, Duration::from_secs(2), |ready| !*ready)
            .unwrap();

        let resp = highlighter
            .try_recv()
            .expect("Ответ от фонового лексера должен прийти в канал");
        assert_eq!(resp.doc_id, 7);
        assert_eq!(resp.revision, 1);
        assert_eq!(resp.style_string, expected);
        assert_eq!(resp.style_string.len(), sample.len());
    }

    #[test]
    fn worker_uses_the_requested_profile() {
        let ready = Arc::new((Mutex::new(false), Condvar::new()));
        let worker_ready = Arc::clone(&ready);
        let highlighter = BackgroundHighlighter::new(move || {
            let (lock, cvar) = &*worker_ready;
            *lock.lock().unwrap() = true;
            cvar.notify_all();
        });
        let profile = Arc::new(
            crate::model::lexer_config::LexerConfig::default()
                .get("Python")
                .unwrap()
                .clone(),
        );
        let text = "def greet(name): return name";
        let expected = highlight_with_profile(text, &profile);
        highlighter.submit(HighlightRequest {
            doc_id: 9,
            revision: 3,
            lexer_generation: 4,
            text: text.to_string(),
            profile: Some(profile),
        });
        let (lock, cvar) = &*ready;
        let guard = lock.lock().unwrap();
        let _ = cvar
            .wait_timeout_while(guard, Duration::from_secs(2), |is_ready| !*is_ready)
            .unwrap();
        let response = highlighter.try_recv().expect("profile response expected");
        assert_eq!(response.doc_id, 9);
        assert_eq!(response.revision, 3);
        assert_eq!(response.lexer_generation, 4);
        assert_eq!(response.style_string, expected);
    }

    #[test]
    fn burst_of_revisions_delivers_latest_revision_cleanly() {
        let pair = Arc::new((Mutex::new(0usize), Condvar::new()));
        let pair_bg = Arc::clone(&pair);

        let highlighter = BackgroundHighlighter::new(move || {
            let (lock, cvar) = &*pair_bg;
            *lock.lock().unwrap() += 1;
            cvar.notify_all();
        });

        let final_code = "pub struct Point { pub x: f64, pub y: f64 }";
        for rev in 1..=10 {
            let txt = if rev < 10 {
                format!("let step = {};", rev)
            } else {
                final_code.to_string()
            };
            highlighter.submit(HighlightRequest {
                doc_id: 1,
                revision: rev,
                lexer_generation: 0,
                text: txt,
                profile: None,
            });
        }

        // Дожидаемся обработки пачки и забираем самый последний ответ
        let deadline = std::time::Instant::now() + Duration::from_secs(2);
        let mut last_resp: Option<HighlightResponse> = None;
        while std::time::Instant::now() < deadline {
            while let Some(r) = highlighter.try_recv() {
                last_resp = Some(r);
            }
            if matches!(&last_resp, Some(r) if r.revision == 10) {
                break;
            }
            let (lock, cvar) = &*pair;
            let guard = lock.lock().unwrap();
            let _ = cvar.wait_timeout(guard, Duration::from_millis(25));
        }

        let resp = last_resp.expect("Должна прийти финальная ревизия 10");
        assert_eq!(resp.revision, 10);
        assert_eq!(
            resp.style_string,
            highlight_rust_to_style_string(final_code)
        );
    }

    #[test]
    fn dropping_highlighter_stops_worker_without_panic() {
        let highlighter = BackgroundHighlighter::new(|| {});
        highlighter.submit(HighlightRequest {
            doc_id: 1,
            revision: 1,
            lexer_generation: 0,
            text: "let ok = true;".to_string(),
            profile: None,
        });
        drop(highlighter);
    }
}
