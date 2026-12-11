/// Снимок закладок для команды, одновременно изменяющей текст и метаданные.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct BookmarkEdit {
    pub before: std::collections::BTreeSet<usize>,
    pub after: std::collections::BTreeSet<usize>,
}

/// Состояния, между которыми восстанавливается история; `expected` защищает
/// закладки, изменённые вручную после массовой операции.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct BookmarkReplay {
    pub expected: std::collections::BTreeSet<usize>,
    pub target: std::collections::BTreeSet<usize>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct HistoryReplay {
    pub cursor: i32,
    pub bookmarks: Option<BookmarkReplay>,
}

/// Одна атомарная команда редактирования текста.
///
/// Позиция хранится как байтовый индекс UTF-8, используемый текстовым виджетом
/// при уведомлении об изменениях.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct TextEditCommand {
    pub pos: usize,
    pub deleted_text: String,
    pub inserted_text: String,
    pub cursor_before: i32,
    pub cursor_after: i32,
    pub bookmarks: Option<BookmarkEdit>,
}

impl TextEditCommand {
    pub fn new(
        pos: usize,
        deleted_text: impl Into<String>,
        inserted_text: impl Into<String>,
        cursor_before: i32,
        cursor_after: i32,
    ) -> Self {
        Self {
            pos,
            deleted_text: deleted_text.into(),
            inserted_text: inserted_text.into(),
            cursor_before,
            cursor_after,
            bookmarks: None,
        }
    }

    /// Builds a minimal UTF-8-safe delta between two canonical snapshots.
    pub fn between(before: &str, after: &str, cursor_before: i32, cursor_after: i32) -> Self {
        let mut prefix = before
            .bytes()
            .zip(after.bytes())
            .take_while(|(a, b)| a == b)
            .count();
        prefix = before.floor_char_boundary(prefix);
        let mut suffix = before[prefix..]
            .bytes()
            .rev()
            .zip(after[prefix..].bytes().rev())
            .take_while(|(a, b)| a == b)
            .count();
        while !before.is_char_boundary(before.len() - suffix)
            || !after.is_char_boundary(after.len() - suffix)
        {
            suffix -= 1;
        }
        Self::new(
            prefix,
            &before[prefix..before.len() - suffix],
            &after[prefix..after.len() - suffix],
            cursor_before,
            cursor_after,
        )
    }

    pub fn with_bookmarks(
        mut self,
        before: std::collections::BTreeSet<usize>,
        after: std::collections::BTreeSet<usize>,
    ) -> Self {
        self.bookmarks = Some(BookmarkEdit { before, after });
        self
    }

    /// Применяет команду: удаляет `deleted_text` и вставляет `inserted_text`.
    pub fn apply(&self, text: &mut String) -> Result<(), String> {
        replace_checked(text, self.pos, &self.deleted_text, &self.inserted_text)
    }

    /// Отменяет команду: удаляет `inserted_text` и возвращает `deleted_text`.
    pub fn undo(&self, text: &mut String) -> Result<(), String> {
        replace_checked(text, self.pos, &self.inserted_text, &self.deleted_text)
    }

    pub fn is_noop(&self) -> bool {
        self.deleted_text == self.inserted_text
            && self
                .bookmarks
                .as_ref()
                .is_none_or(|edit| edit.before == edit.after)
    }
}

fn replace_checked(
    text: &mut String,
    pos: usize,
    expected: &str,
    replacement: &str,
) -> Result<(), String> {
    let end = pos
        .checked_add(expected.len())
        .ok_or_else(|| "Переполнение позиции команды редактирования".to_string())?;

    if pos > text.len() || end > text.len() {
        return Err(format!(
            "Команда редактирования выходит за границы текста: {}..{} при длине {}",
            pos,
            end,
            text.len()
        ));
    }
    if !text.is_char_boundary(pos) || !text.is_char_boundary(end) {
        return Err(format!(
            "Позиция команды {}..{} не совпадает с границей UTF-8",
            pos, end
        ));
    }
    if text.get(pos..end) != Some(expected) {
        return Err("История изменений не соответствует текущему тексту".to_string());
    }

    text.replace_range(pos..end, replacement);
    Ok(())
}

/// Многоуровневая история по паттерну «Команда» с двумя независимыми стеками.
#[derive(Debug, Clone)]
pub struct CommandHistory {
    undo_stack: Vec<TextEditCommand>,
    redo_stack: Vec<TextEditCommand>,
    max_depth: usize,
}

impl Default for CommandHistory {
    fn default() -> Self {
        Self::with_max_depth(500)
    }
}

impl CommandHistory {
    pub fn with_max_depth(max_depth: usize) -> Self {
        Self {
            undo_stack: Vec::new(),
            redo_stack: Vec::new(),
            max_depth: max_depth.max(1),
        }
    }

    /// Записывает уже применённую команду. Любое новое изменение очищает Redo.
    pub fn record(&mut self, command: TextEditCommand) {
        if command.is_noop() {
            return;
        }

        self.redo_stack.clear();
        self.undo_stack.push(command);
        if self.undo_stack.len() > self.max_depth {
            let excess = self.undo_stack.len() - self.max_depth;
            self.undo_stack.drain(0..excess);
        }
    }

    /// Отменяет последнее действие и возвращает позицию курсора до него.
    pub fn undo(&mut self, text: &mut String) -> Result<Option<i32>, String> {
        Ok(self.undo_with_metadata(text)?.map(|replay| replay.cursor))
    }

    pub fn undo_with_metadata(
        &mut self,
        text: &mut String,
    ) -> Result<Option<HistoryReplay>, String> {
        let Some(command) = self.undo_stack.last().cloned() else {
            return Ok(None);
        };
        command.undo(text)?;
        self.undo_stack.pop();
        let bookmarks = command.bookmarks.as_ref().map(|edit| BookmarkReplay {
            expected: edit.after.clone(),
            target: edit.before.clone(),
        });
        let replay = HistoryReplay {
            cursor: command.cursor_before,
            bookmarks,
        };
        self.redo_stack.push(command);
        Ok(Some(replay))
    }

    /// Повторяет отменённое действие и возвращает позицию курсора после него.
    pub fn redo(&mut self, text: &mut String) -> Result<Option<i32>, String> {
        Ok(self.redo_with_metadata(text)?.map(|replay| replay.cursor))
    }

    pub fn redo_with_metadata(
        &mut self,
        text: &mut String,
    ) -> Result<Option<HistoryReplay>, String> {
        let Some(command) = self.redo_stack.last().cloned() else {
            return Ok(None);
        };
        command.apply(text)?;
        self.redo_stack.pop();
        let bookmarks = command.bookmarks.as_ref().map(|edit| BookmarkReplay {
            expected: edit.before.clone(),
            target: edit.after.clone(),
        });
        let replay = HistoryReplay {
            cursor: command.cursor_after,
            bookmarks,
        };
        self.undo_stack.push(command);
        Ok(Some(replay))
    }

    pub fn can_undo(&self) -> bool {
        !self.undo_stack.is_empty()
    }

    pub fn can_redo(&self) -> bool {
        !self.redo_stack.is_empty()
    }

    pub fn undo_len(&self) -> usize {
        self.undo_stack.len()
    }

    pub fn redo_len(&self) -> usize {
        self.redo_stack.len()
    }

    pub fn clear(&mut self) {
        self.undo_stack.clear();
        self.redo_stack.clear();
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn command_apply_and_undo_are_utf8_safe() {
        let mut text = "Привет, Rust!".to_string();
        let pos = "Привет, ".len();
        let command = TextEditCommand::new(pos, "Rust", "мир", pos as i32, (pos + 6) as i32);

        command.apply(&mut text).unwrap();
        assert_eq!(text, "Привет, мир!");
        command.undo(&mut text).unwrap();
        assert_eq!(text, "Привет, Rust!");
    }

    #[test]
    fn two_stacks_support_multi_level_undo_and_redo() {
        let mut text = String::new();
        let mut history = CommandHistory::default();

        let first = TextEditCommand::new(0, "", "a", 0, 1);
        first.apply(&mut text).unwrap();
        history.record(first);
        let second = TextEditCommand::new(1, "", "б", 1, 3);
        second.apply(&mut text).unwrap();
        history.record(second);
        assert_eq!(text, "aб");

        assert_eq!(history.undo(&mut text).unwrap(), Some(1));
        assert_eq!(text, "a");
        assert_eq!(history.undo(&mut text).unwrap(), Some(0));
        assert_eq!(text, "");
        assert_eq!(history.redo(&mut text).unwrap(), Some(1));
        assert_eq!(history.redo(&mut text).unwrap(), Some(3));
        assert_eq!(text, "aб");
    }

    #[test]
    fn new_edit_after_undo_clears_redo_stack() {
        let mut text = "a".to_string();
        let mut history = CommandHistory::default();
        history.record(TextEditCommand::new(0, "", "a", 0, 1));
        history.undo(&mut text).unwrap();
        assert!(history.can_redo());

        text.push('z');
        history.record(TextEditCommand::new(0, "", "z", 0, 1));
        assert!(!history.can_redo());
    }

    #[test]
    fn history_limit_discards_oldest_commands() {
        let mut history = CommandHistory::with_max_depth(2);
        history.record(TextEditCommand::new(0, "", "a", 0, 1));
        history.record(TextEditCommand::new(1, "", "b", 1, 2));
        history.record(TextEditCommand::new(2, "", "c", 2, 3));
        assert_eq!(history.undo_len(), 2);
    }

    #[test]
    fn composite_command_replays_text_and_bookmark_snapshots_on_one_history() {
        use std::collections::BTreeSet;

        let before = BTreeSet::from([2, 4]);
        let after = BTreeSet::from([1, 2]);
        let mut text = "α\nβ\nγ\nδ".to_string();
        let mut history = CommandHistory::default();
        history.record(
            TextEditCommand::new(0, text.clone(), "β\nδ", 0, 0)
                .with_bookmarks(before.clone(), after.clone()),
        );
        text = "β\nδ".to_string();

        let undo = history.undo_with_metadata(&mut text).unwrap().unwrap();
        assert_eq!(text, "α\nβ\nγ\nδ");
        assert_eq!(
            undo.bookmarks.unwrap(),
            BookmarkReplay {
                expected: after.clone(),
                target: before.clone(),
            }
        );
        let redo = history.redo_with_metadata(&mut text).unwrap().unwrap();
        assert_eq!(text, "β\nδ");
        assert_eq!(
            redo.bookmarks.unwrap(),
            BookmarkReplay {
                expected: before,
                target: after,
            }
        );
        assert_eq!(history.undo_len(), 1);
        assert_eq!(history.redo_len(), 0);
    }

    #[test]
    fn bookmark_filter_operations_replay_text_and_bookmarks_atomically() {
        use crate::model::text_ops::{BookmarkFilter, filter_bookmarked_lines};
        use std::collections::BTreeSet;

        let sources = [
            "same\nβ\nsame\n終\nsame\nlast",
            "same\nβ\nsame\n終\nsame\nlast\n",
            "same\r\nβ\r\nsame\r\n終\r\nsame\r\nlast",
            "same\r\nβ\r\nsame\r\n終\r\nsame\r\nlast\r\n",
        ];
        for source in sources {
            for filter in [BookmarkFilter::RemoveMarked, BookmarkFilter::KeepOnlyMarked] {
                let before_bookmarks = BTreeSet::from([2, 4]);
                let result = filter_bookmarked_lines(source, &before_bookmarks, filter);
                let expected_after = match filter {
                    BookmarkFilter::RemoveMarked => BTreeSet::new(),
                    BookmarkFilter::KeepOnlyMarked => BTreeSet::from([1, 2]),
                };
                assert_eq!(result.bookmarks, expected_after);
                if filter == BookmarkFilter::KeepOnlyMarked {
                    assert_eq!(
                        result.text,
                        if source.contains("\r\n") {
                            "β\r\n終"
                        } else {
                            "β\n終"
                        }
                    );
                }

                let before_text = source.to_owned();
                let mut text = result.text.clone();
                let mut bookmarks = result.bookmarks.clone();
                let mut history = CommandHistory::default();
                history.record(
                    TextEditCommand::new(0, before_text.clone(), text.clone(), 0, 0)
                        .with_bookmarks(before_bookmarks.clone(), result.bookmarks.clone()),
                );

                let undo = history.undo_with_metadata(&mut text).unwrap().unwrap();
                assert_eq!(text, before_text);
                if let Some(state) = undo.bookmarks
                    && bookmarks == state.expected
                {
                    bookmarks = state.target;
                }
                assert_eq!(bookmarks, before_bookmarks);

                let redo = history.redo_with_metadata(&mut text).unwrap().unwrap();
                assert_eq!(text, result.text);
                if let Some(state) = redo.bookmarks
                    && bookmarks == state.expected
                {
                    bookmarks = state.target;
                }
                assert_eq!(bookmarks, result.bookmarks);

                bookmarks.insert(6);
                let manual_bookmarks = bookmarks.clone();
                let undo = history.undo_with_metadata(&mut text).unwrap().unwrap();
                assert_eq!(text, before_text);
                if let Some(state) = undo.bookmarks
                    && bookmarks == state.expected
                {
                    bookmarks = state.target;
                }
                assert_eq!(bookmarks, manual_bookmarks);
            }
        }
    }

    #[test]
    fn metadata_only_command_is_undoable_without_a_second_stack() {
        use std::collections::BTreeSet;

        let before = BTreeSet::from([2]);
        let after = BTreeSet::from([1]);
        let mut text = "same".to_string();
        let mut history = CommandHistory::default();
        history.record(
            TextEditCommand::new(0, "same", "same", 0, 0)
                .with_bookmarks(before.clone(), after.clone()),
        );
        assert_eq!(history.undo_len(), 1);
        let replay = history.undo_with_metadata(&mut text).unwrap().unwrap();
        assert_eq!(text, "same");
        assert_eq!(replay.bookmarks.unwrap().target, before);
        assert_eq!(
            history
                .redo_with_metadata(&mut text)
                .unwrap()
                .unwrap()
                .bookmarks
                .unwrap()
                .target,
            after
        );
    }

    #[test]
    fn inconsistent_command_returns_error_without_mutating_text() {
        let mut text = "abc".to_string();
        let command = TextEditCommand::new(1, "x", "z", 1, 2);
        assert!(command.apply(&mut text).is_err());
        assert_eq!(text, "abc");
    }
}
