//! Configuration recovery is observable and preserves the damaged input.
use std::{
    fs::{self, OpenOptions},
    io::Write,
    path::Path,
    sync::atomic::{AtomicU64, Ordering},
};

pub fn load_checked<T: Default>(
    path: &Path,
    parse: impl FnOnce(&str) -> Result<T, String>,
) -> (T, Option<String>) {
    let raw = match fs::read(path) {
        Ok(raw) => raw,
        Err(error) if error.kind() == std::io::ErrorKind::NotFound => return (T::default(), None),
        Err(error) => {
            return (
                T::default(),
                Some(format!(
                    "Не удалось прочитать настройки {}: {error}. Использованы значения по умолчанию.",
                    path.display()
                )),
            );
        }
    };
    let parsed = std::str::from_utf8(&raw)
        .map_err(|e| e.to_string())
        .and_then(parse);
    match parsed {
        Ok(value) => (value, None),
        Err(error) => {
            let backup = preserve_invalid(path, &raw).map_or_else(
                |e| format!("Резервная копия не создана: {e}"),
                |p| format!("Исходник сохранён: {p}"),
            );
            (
                T::default(),
                Some(format!(
                    "Повреждены настройки {}: {error}. {backup}. Использованы значения по умолчанию.",
                    path.display()
                )),
            )
        }
    }
}

fn preserve_invalid(path: &Path, bytes: &[u8]) -> Result<String, String> {
    static SERIAL: AtomicU64 = AtomicU64::new(0);
    for _ in 0..128 {
        let mut name = path.as_os_str().to_os_string();
        name.push(format!(
            ".invalid-{}-{}.bak",
            std::process::id(),
            SERIAL.fetch_add(1, Ordering::Relaxed)
        ));
        let mut options = OpenOptions::new();
        options.write(true).create_new(true);
        #[cfg(unix)]
        {
            use std::os::unix::fs::OpenOptionsExt;
            options.mode(0o600);
        }
        match options.open(&name) {
            Ok(mut file) => {
                file.write_all(bytes)
                    .and_then(|()| file.sync_all())
                    .map_err(|e| e.to_string())?;
                return Ok(Path::new(&name).display().to_string());
            }
            Err(e) if e.kind() == std::io::ErrorKind::AlreadyExists => continue,
            Err(e) => return Err(e.to_string()),
        }
    }
    Err("исчерпан лимит имён backup".into())
}
