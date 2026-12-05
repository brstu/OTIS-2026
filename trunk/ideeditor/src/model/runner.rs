use crate::model::debugger::{
    DebugCommand, DebugConnection, DebugServer, generate_c_cpp_instrumented_source,
    generate_python_wrapper, generate_rust_instrumented_source,
};
use regex::Regex;
#[cfg(test)]
use std::time::{SystemTime, UNIX_EPOCH};
use std::{
    collections::BTreeMap,
    ffi::OsStr,
    fs,
    io::{self, Read},
    path::{Path, PathBuf},
    process::{Child, Command, ExitStatus, Stdio},
    sync::{
        Arc,
        atomic::{AtomicBool, Ordering},
        mpsc::{self, Receiver, Sender},
    },
    thread,
    time::{Duration, Instant},
};

const COMPILE_TIMEOUT: Duration = Duration::from_secs(60);
const RUN_TIMEOUT: Duration = Duration::from_secs(10);
const POLL_INTERVAL: Duration = Duration::from_millis(10);
const CLEANUP_TIMEOUT: Duration = Duration::from_millis(200);
const CAPTURE_LIMIT: usize = 1024 * 1024;
const TRUNCATED: &str = "\n[Вывод усечён]\n";

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DiagnosticSeverity {
    Error,
    Warning,
    Note,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct CompilerDiagnostic {
    pub file: Option<PathBuf>,
    pub line: usize,
    pub column: usize,
    pub severity: DiagnosticSeverity,
    pub message: String,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct RunRequest {
    pub doc_id: usize,
    pub file_path: PathBuf,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct RunOutput {
    pub command: String,
    pub stdout: String,
    pub stderr: String,
    pub status_code: Option<i32>,
    pub success: bool,
    pub timed_out: bool,
    pub duration_ms: u128,
    pub diagnostics: Vec<CompilerDiagnostic>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct RunResponse {
    pub doc_id: usize,
    pub result: Result<RunOutput, String>,
}

/// Фоновый исполнитель компилятора/интерпретатора. GUI лишь отправляет путь
/// через канал и получает готовый результат, поэтому окно не блокируется.
pub struct BackgroundRunner {
    request_tx: Option<Sender<RunRequest>>,
    response_rx: Receiver<RunResponse>,
    stopped: Receiver<()>,
    cancelled: Arc<AtomicBool>,
}

impl BackgroundRunner {
    pub fn new<F>(on_ready: F) -> Self
    where
        F: Fn() + Send + 'static,
    {
        let (request_tx, request_rx) = mpsc::channel::<RunRequest>();
        let (response_tx, response_rx) = mpsc::channel::<RunResponse>();
        let (stopped_tx, stopped) = mpsc::channel();
        let cancelled = Arc::new(AtomicBool::new(false));
        let worker_cancelled = Arc::clone(&cancelled);
        thread::Builder::new()
            .name("ideeditor-compiler-worker".to_string())
            .spawn(move || {
                while let Ok(request) = request_rx.recv() {
                    if worker_cancelled.load(Ordering::Relaxed) {
                        break;
                    }
                    let response = RunResponse {
                        doc_id: request.doc_id,
                        result: run_source_file_with_cancel(&request.file_path, &worker_cancelled),
                    };
                    if worker_cancelled.load(Ordering::Relaxed)
                        || response_tx.send(response).is_err()
                    {
                        break;
                    }
                    on_ready();
                }
                let _ = stopped_tx.send(());
            })
            .expect("Не удалось запустить фоновый поток компилятора");

        Self {
            request_tx: Some(request_tx),
            response_rx,
            stopped,
            cancelled,
        }
    }

    pub fn submit(&self, request: RunRequest) -> Result<(), String> {
        self.request_tx
            .as_ref()
            .ok_or_else(|| "Фоновый исполнитель уже остановлен".to_string())?
            .send(request)
            .map_err(|_| "Не удалось передать задание компилятору".to_string())
    }

    pub fn try_recv(&self) -> Option<RunResponse> {
        self.response_rx.try_recv().ok()
    }
}

impl Drop for BackgroundRunner {
    fn drop(&mut self) {
        self.cancelled.store(true, Ordering::Relaxed);
        self.request_tx.take();
        // Give the worker a chance to kill descendants before the IDE exits,
        // without blocking shutdown on a stuck OS call or UI callback.
        let _ = self
            .stopped
            .recv_timeout(CLEANUP_TIMEOUT + 2 * POLL_INTERVAL);
    }
}

/// One debugging request for a standalone Python source file.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DebugRequest {
    pub doc_id: usize,
    pub file_path: PathBuf,
    /// One-based source line numbers.
    pub breakpoints: Vec<usize>,
}

/// Streaming output, pause, and completion notifications for a debug request.
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum DebuggerEvent {
    OutputChunk {
        doc_id: usize,
        is_stderr: bool,
        text: String,
    },
    Paused {
        doc_id: usize,
        line: usize,
        locals: String,
    },
    Finished {
        doc_id: usize,
        result: Result<RunOutput, String>,
    },
}

/// Background Python debugger, independent of the UI toolkit.
pub struct BackgroundDebugRunner {
    request_tx: Option<Sender<DebugRequest>>,
    command_tx: Sender<DebugCommand>,
    event_rx: Receiver<DebuggerEvent>,
    stopped: Receiver<()>,
    cancelled: Arc<AtomicBool>,
}

impl BackgroundDebugRunner {
    pub fn new<F>(on_event: F) -> Self
    where
        F: Fn() + Send + 'static,
    {
        let (request_tx, request_rx) = mpsc::channel::<DebugRequest>();
        let (command_tx, command_rx) = mpsc::channel::<DebugCommand>();
        let (event_tx, event_rx) = mpsc::channel::<DebuggerEvent>();
        let (stopped_tx, stopped) = mpsc::channel();
        let cancelled = Arc::new(AtomicBool::new(false));
        let worker_cancelled = Arc::clone(&cancelled);
        thread::Builder::new()
            .name("ideeditor-debug-worker".to_string())
            .spawn(move || {
                while let Ok(request) = request_rx.recv() {
                    if worker_cancelled.load(Ordering::Relaxed) {
                        break;
                    }
                    while command_rx.try_recv().is_ok() {}
                    let doc_id = request.doc_id;
                    let result = run_debug_request(
                        request,
                        &command_rx,
                        &event_tx,
                        &worker_cancelled,
                        &on_event,
                    );
                    let _ = event_tx.send(DebuggerEvent::Finished { doc_id, result });
                    on_event();
                    if worker_cancelled.load(Ordering::Relaxed) {
                        break;
                    }
                }
                let _ = stopped_tx.send(());
            })
            .expect("Не удалось запустить фоновый поток отладчика");

        Self {
            request_tx: Some(request_tx),
            command_tx,
            event_rx,
            stopped,
            cancelled,
        }
    }

    pub fn submit(&self, request: DebugRequest) -> Result<(), String> {
        self.request_tx
            .as_ref()
            .ok_or_else(|| "Фоновый отладчик уже остановлен".to_string())?
            .send(request)
            .map_err(|_| "Не удалось передать задание отладчику".to_string())
    }

    /// Send a control command. Commands take effect when the program is paused.
    pub fn command(&self, command: DebugCommand) -> Result<(), String> {
        self.command_tx
            .send(command)
            .map_err(|_| "Фоновый отладчик уже остановлен".to_string())
    }

    pub fn try_recv(&self) -> Option<DebuggerEvent> {
        self.event_rx.try_recv().ok()
    }
}

impl Drop for BackgroundDebugRunner {
    fn drop(&mut self) {
        self.cancelled.store(true, Ordering::Relaxed);
        self.request_tx.take();
        let _ = self
            .stopped
            .recv_timeout(CLEANUP_TIMEOUT + 2 * POLL_INTERVAL);
    }
}

pub fn is_supported_source(path: &Path) -> bool {
    matches!(
        path.extension()
            .and_then(OsStr::to_str)
            .map(str::to_ascii_lowercase)
            .as_deref(),
        Some("rs" | "py" | "pyw" | "c" | "cc" | "cpp" | "cxx")
    ) || path
        .file_name()
        .and_then(OsStr::to_str)
        .is_some_and(|name| name.eq_ignore_ascii_case("Cargo.toml"))
}

/// Синхронное ядро запуска. Вызывается фоновым worker-потоком и отдельно
/// тестируется без какой-либо зависимости от FLTK.
pub fn run_source_file(path: &Path) -> Result<RunOutput, String> {
    run_source_file_with_cancel(path, &AtomicBool::new(false))
}

fn run_source_file_with_cancel(path: &Path, cancelled: &AtomicBool) -> Result<RunOutput, String> {
    let absolute = std::path::absolute(path)
        .map_err(|err| format!("Не удалось определить путь к «{}»: {}", path.display(), err))?;
    let path = absolute.as_path();
    if !path.exists() {
        return Err(format!("Файл «{}» не существует", path.display()));
    }
    if !path.is_file() {
        return Err(format!("«{}» не является файлом", path.display()));
    }

    if path
        .file_name()
        .and_then(OsStr::to_str)
        .is_some_and(|name| name.eq_ignore_ascii_case("Cargo.toml"))
    {
        return run_cargo_project(path, cancelled);
    }

    let extension = path
        .extension()
        .and_then(OsStr::to_str)
        .map(str::to_ascii_lowercase)
        .ok_or_else(|| "Невозможно определить тип файла без расширения".to_string())?;

    match extension.as_str() {
        "rs" => {
            if let Some(manifest) = find_cargo_manifest(path) {
                run_cargo_project(&manifest, cancelled)
            } else {
                run_compiled_source(path, "rustc", &["--edition=2024"], &[], cancelled)
            }
        }
        "cpp" | "cc" | "cxx" => run_compiled_source(
            path,
            "g++",
            &["-std=c++17"],
            &["-Wall", "-Wextra"],
            cancelled,
        ),
        "c" => run_compiled_source(path, "gcc", &["-std=c17"], &["-Wall", "-Wextra"], cancelled),
        "py" | "pyw" => run_python(path, cancelled),
        _ => Err(format!(
            "Формат .{} не поддерживается встроенным запуском",
            extension
        )),
    }
}

pub fn find_cargo_manifest(path: &Path) -> Option<PathBuf> {
    let mut current = if path.is_dir() { path } else { path.parent()? };
    loop {
        let candidate = current.join("Cargo.toml");
        if candidate.is_file() {
            return Some(candidate);
        }
        current = current.parent()?;
    }
}

fn run_cargo_project(manifest: &Path, cancelled: &AtomicBool) -> Result<RunOutput, String> {
    let project_dir = manifest
        .parent()
        .ok_or_else(|| "У Cargo.toml отсутствует родительский каталог".to_string())?;
    // Cargo invokes rustc from the workspace root, even for a member manifest.
    let mut locate = Command::new("cargo");
    locate
        .args(["locate-project", "--workspace", "--message-format", "plain"])
        .current_dir(project_dir);
    let located = capture_command(locate, RUN_TIMEOUT, cancelled)?;
    let workspace_manifest = Path::new(located.stdout.trim());
    let diagnostic_dir = if located.succeeded() && workspace_manifest.is_absolute() {
        workspace_manifest.parent().unwrap_or(project_dir)
    } else {
        project_dir
    };

    let mut check = Command::new("cargo");
    check
        .args(["check", "--color", "never"])
        .current_dir(project_dir);
    let mut check_result = capture_command(check, COMPILE_TIMEOUT, cancelled)?;
    check_result.diagnostic_dir = diagnostic_dir.to_path_buf();
    if !check_result.succeeded() || cargo_package_name(manifest).as_deref() == Some("ideeditor") {
        return Ok(combine_stages(vec![("Проверка Cargo", check_result)]));
    }

    // Keep Cargo in control of target selection, configured runners, and the
    // library search environment. Its build-finished message starts the run budget.
    let mut cargo = Command::new("cargo");
    cargo.current_dir(project_dir).args([
        "run",
        "--quiet",
        "--color",
        "never",
        "--message-format=json-render-diagnostics",
    ]);
    let mut result = capture_command_with_mode(
        cargo,
        COMPILE_TIMEOUT,
        cancelled,
        Some(CargoBuildOutput::default()),
    )?;
    result.diagnostic_dir = diagnostic_dir.to_path_buf();
    Ok(combine_stages(vec![
        ("Проверка Cargo", check_result),
        ("Сборка и запуск Cargo", result),
    ]))
}

fn cargo_package_name(manifest: &Path) -> Option<String> {
    let mut raw = String::new();
    fs::File::open(manifest)
        .ok()?
        .take(CAPTURE_LIMIT as u64)
        .read_to_string(&mut raw)
        .ok()?;
    let mut in_package = false;
    for line in raw.lines().map(str::trim) {
        if line.starts_with('[') {
            in_package = line == "[package]";
        } else if in_package
            && let Some((key, value)) = line.split_once('=')
            && key.trim() == "name"
        {
            return Some(value.trim().trim_matches('"').to_string());
        }
    }
    None
}

#[derive(Default)]
struct CargoBuildOutput {
    line: Vec<u8>,
    skip_line: bool,
    runtime_started: Option<Instant>,
}

impl CargoBuildOutput {
    fn push(&mut self, bytes: &[u8], output: &mut CaptureBuffer) {
        let mut remaining = bytes;
        while !remaining.is_empty() {
            if self.runtime_started.is_some() {
                output.push(remaining);
                return;
            }
            let end = remaining.iter().position(|byte| *byte == b'\n');
            let count = end.map_or(remaining.len(), |index| index + 1);
            let (part, rest) = remaining.split_at(count);
            remaining = rest;
            if self.line.len() + part.len() > CAPTURE_LIMIT {
                self.skip_line = true;
            }
            if !self.skip_line {
                self.line.extend_from_slice(part);
            }
            if end.is_some() {
                if !self.line.starts_with(b"{") {
                    self.flush_plain_output(output);
                } else if !self.skip_line
                    && let Ok(event) = serde_json::from_slice::<serde_json::Value>(&self.line)
                    && event["reason"].as_str() == Some("build-finished")
                    && event["success"].as_bool() == Some(true)
                {
                    self.runtime_started = Some(Instant::now());
                }
                self.line.clear();
                self.skip_line = false;
            }
        }
    }

    fn flush_plain_output(&self, output: &mut CaptureBuffer) {
        if !self.line.starts_with(b"{") {
            output.push(&self.line);
            output.truncated |= self.skip_line;
        }
    }
}

fn run_compiled_source(
    source: &Path,
    compiler: &str,
    leading_args: &[&str],
    warning_args: &[&str],
    cancelled: &AtomicBool,
) -> Result<RunOutput, String> {
    let directory = private_run_directory()?;
    let executable = directory.path().join(if cfg!(windows) {
        "program.exe"
    } else {
        "program"
    });
    let mut compile = Command::new(compiler);
    compile.args(leading_args).arg(source).args(warning_args);
    if compiler == "rustc" {
        compile.arg("--color").arg("never");
    }
    compile.arg("-o").arg(&executable);

    let compile_result = capture_command(compile, COMPILE_TIMEOUT, cancelled);
    if !compile_result.as_ref().is_ok_and(ProcessCapture::succeeded) {
        let _ = fs::remove_file(&executable);
        return compile_result.map(|result| combine_stages(vec![("Компиляция", result)]));
    }
    let compile_result = compile_result?;

    let mut run = Command::new(&executable);
    if let Some(source_dir) = source.parent() {
        run.current_dir(source_dir);
    }
    let run_result = capture_command(run, RUN_TIMEOUT, cancelled);
    let _ = fs::remove_file(&executable);
    let run_result = run_result?;
    Ok(combine_stages(vec![
        ("Компиляция", compile_result),
        ("Запуск", run_result),
    ]))
}

fn run_python(path: &Path, cancelled: &AtomicBool) -> Result<RunOutput, String> {
    #[cfg(target_os = "windows")]
    let candidates: &[(&str, &[&str])] = &[("py", &["-3"]), ("python", &[])];
    #[cfg(not(target_os = "windows"))]
    let candidates: &[(&str, &[&str])] = &[("python3", &[]), ("python", &[])];

    let mut last_error = None;
    for (program, prefix) in candidates {
        let mut command = Command::new(program);
        command
            .args(*prefix)
            .arg("-X")
            .arg("utf8")
            .arg(path)
            .env("PYTHONUTF8", "1")
            .env("PYTHONIOENCODING", "utf-8");
        if let Some(source_dir) = path.parent() {
            command.current_dir(source_dir);
        }
        match capture_command(command, RUN_TIMEOUT, cancelled) {
            Ok(result) => return Ok(combine_stages(vec![("Запуск Python", result)])),
            Err(err) => last_error = Some(err),
        }
    }
    Err(last_error.unwrap_or_else(|| "Интерпретатор Python не найден".to_string()))
}

const DEBUG_OUTPUT_SETTLE: Duration = Duration::from_millis(25);

#[derive(Debug)]
enum DebugPipeMessage {
    Data { is_stderr: bool, bytes: Vec<u8> },
    Closed,
}

struct DebugDriverContext<'a, F: Fn()> {
    doc_id: usize,
    commands: &'a Receiver<DebugCommand>,
    events: &'a Sender<DebuggerEvent>,
    cancelled: &'a AtomicBool,
    on_event: &'a F,
}

struct DebugRunCapture {
    command: String,
    stdout: String,
    stderr: String,
    status: Option<ExitStatus>,
    timed_out: bool,
    stopped: bool,
    duration_ms: u128,
}

struct DebugSessionState {
    started: Instant,
    paused_since: Option<Instant>,
    paused_total: Duration,
    connection: Option<DebugConnection>,
    hook_disconnected: bool,
    stdout_capture: CaptureBuffer,
    stderr_capture: CaptureBuffer,
    stdout_live: Utf8Stream,
    stderr_live: Utf8Stream,
    pipe_count: usize,
    status: Option<ExitStatus>,
    timed_out: bool,
    stopped: bool,
    failure: Option<String>,
}

impl Default for DebugSessionState {
    fn default() -> Self {
        Self {
            started: Instant::now(),
            paused_since: None,
            paused_total: Duration::ZERO,
            connection: None,
            hook_disconnected: false,
            stdout_capture: CaptureBuffer::default(),
            stderr_capture: CaptureBuffer::default(),
            stdout_live: Utf8Stream::default(),
            stderr_live: Utf8Stream::default(),
            pipe_count: 0,
            status: None,
            timed_out: false,
            stopped: false,
            failure: None,
        }
    }
}

fn run_debug_request(
    request: DebugRequest,
    commands: &Receiver<DebugCommand>,
    events: &Sender<DebuggerEvent>,
    cancelled: &AtomicBool,
    on_event: &impl Fn(),
) -> Result<RunOutput, String> {
    let (absolute, extension) = validate_debug_target(&request, cancelled)?;
    let ctx = DebugDriverContext {
        doc_id: request.doc_id,
        commands,
        events,
        cancelled,
        on_event,
    };
    if matches!(
        extension.as_deref(),
        Some("c" | "cc" | "cpp" | "cxx" | "rs")
    ) {
        return run_instrumented_debug_request(
            &request,
            &absolute,
            extension.as_deref().unwrap_or_default(),
            &ctx,
        );
    }
    if !matches!(extension.as_deref(), Some("py" | "pyw")) {
        return Err(unsupported_debug_target_message(&request));
    }
    run_python_debug_request(&request, &absolute, &ctx)
}

fn validate_debug_target(
    request: &DebugRequest,
    cancelled: &AtomicBool,
) -> Result<(PathBuf, Option<String>), String> {
    let absolute = std::path::absolute(&request.file_path).map_err(|error| {
        format!(
            "Не удалось определить путь к «{}»: {}",
            request.file_path.display(),
            error
        )
    })?;
    if !absolute.is_file() {
        return Err(format!("Файл «{}» не существует", absolute.display()));
    }
    let extension = absolute
        .extension()
        .and_then(OsStr::to_str)
        .map(str::to_ascii_lowercase);
    let is_cargo_target = absolute
        .file_name()
        .and_then(OsStr::to_str)
        .is_some_and(|name| name.eq_ignore_ascii_case("Cargo.toml"))
        || (extension.as_deref() == Some("rs") && find_cargo_manifest(&absolute).is_some());
    if is_cargo_target {
        return Err(
            "Отладка Cargo-проектов пока не поддерживается; выберите standalone .rs-файл"
                .to_string(),
        );
    }
    if cancelled.load(Ordering::Relaxed) {
        return Err("Запуск отменён".to_string());
    }
    Ok((absolute, extension))
}

fn unsupported_debug_target_message(request: &DebugRequest) -> String {
    if request.breakpoints.is_empty() {
        "Отладка поддерживается для файлов .py/.pyw, .c/.cc/.cpp/.cxx и standalone .rs".to_string()
    } else {
        "Точки останова поддерживаются для Python, C/C++ и standalone Rust".to_string()
    }
}

fn run_python_debug_request(
    request: &DebugRequest,
    absolute: &Path,
    ctx: &DebugDriverContext<'_, impl Fn()>,
) -> Result<RunOutput, String> {
    let server = DebugServer::bind_authenticated()
        .map_err(|error| format!("Не удалось запустить локальный отладчик: {}", error))?;
    let addr = server
        .local_addr()
        .map_err(|error| format!("Не удалось определить адрес отладчика: {}", error))?;
    let directory = private_run_directory()?;
    let wrapper_path = directory.path().join("debug_wrapper.py");
    let wrapper = generate_python_wrapper(absolute, addr, &request.breakpoints);
    fs::write(&wrapper_path, wrapper)
        .map_err(|error| format!("Не удалось создать временный Python-wrapper: {}", error))?;

    let spawned = spawn_python_debug_child(
        absolute,
        &wrapper_path,
        server.session_token().unwrap_or_default(),
    );
    let (child, tree, command_text) = match spawned {
        Ok(tuple) => tuple,
        Err(error) => {
            let _ = fs::remove_file(&wrapper_path);
            return Err(error);
        }
    };
    let result = execute_debug_child(child, tree, command_text, &server, ctx);
    let _ = fs::remove_file(&wrapper_path);
    let capture = result?;
    let success =
        !capture.timed_out && !capture.stopped && capture.status.is_some_and(|exit| exit.success());
    Ok(RunOutput {
        command: capture.command,
        diagnostics: parse_compiler_diagnostics(&capture.stderr),
        stdout: capture.stdout,
        stderr: capture.stderr,
        status_code: capture.status.and_then(|exit| exit.code()),
        success,
        timed_out: capture.timed_out,
        duration_ms: capture.duration_ms,
    })
}

fn spawn_python_debug_child(
    absolute: &Path,
    wrapper_path: &Path,
    token: &str,
) -> Result<(Child, ProcessTree, String), String> {
    #[cfg(target_os = "windows")]
    let candidates: &[(&str, &[&str])] = &[("py", &["-3"]), ("python", &[])];
    #[cfg(not(target_os = "windows"))]
    let candidates: &[(&str, &[&str])] = &[("python3", &[]), ("python", &[])];
    let source_dir = absolute.parent().unwrap_or(Path::new("."));
    let mut last_spawn_error = None;
    for (program, prefix) in candidates {
        let mut command = Command::new(program);
        command
            .args(*prefix)
            .arg("-u")
            .arg(wrapper_path)
            .current_dir(source_dir)
            .env("PYTHONUTF8", "1")
            .env("PYTHONIOENCODING", "utf-8")
            .stdin(Stdio::null())
            .stdout(Stdio::piped())
            .stderr(Stdio::piped());
        let command_text = format!("{:?}", command);
        command.env("IDEEDITOR_DEBUG_TOKEN", token);
        let mut tree = ProcessTree::prepare(&mut command);
        match command.spawn() {
            Ok(child) => {
                tree.attach(&child);
                return Ok((child, tree, command_text));
            }
            Err(error) => {
                last_spawn_error =
                    Some(format!("Не удалось запустить {}: {}", command_text, error));
            }
        }
    }
    Err(last_spawn_error.unwrap_or_else(|| "Интерпретатор Python не найден".to_string()))
}

struct DebugArtifacts {
    _directory: tempfile::TempDir,
    source: PathBuf,
    executable: PathBuf,
}

impl Drop for DebugArtifacts {
    fn drop(&mut self) {
        let _ = fs::remove_file(&self.source);
        let _ = fs::remove_file(&self.executable);
    }
}

fn run_instrumented_debug_request(
    request: &DebugRequest,
    source_path: &Path,
    extension: &str,
    ctx: &DebugDriverContext<'_, impl Fn()>,
) -> Result<RunOutput, String> {
    let source = fs::read_to_string(source_path).map_err(|error| {
        format!(
            "Не удалось прочитать «{}»: {}",
            source_path.display(),
            error
        )
    })?;
    let server = DebugServer::bind_authenticated()
        .map_err(|error| format!("Не удалось запустить локальный отладчик: {}", error))?;
    let address = server
        .local_addr()
        .map_err(|error| format!("Не удалось определить адрес отладчика: {}", error))?;
    let artifacts =
        prepare_instrumented_artifacts(source_path, extension, &source, address, request)?;
    let compile_result = compile_instrumented_target(source_path, extension, &artifacts, ctx)?;
    if !compile_result.succeeded() {
        return Ok(combine_stages(vec![("Компиляция", compile_result)]));
    }

    let (child, tree, command_text) = spawn_instrumented_binary(
        source_path,
        &artifacts.executable,
        server.session_token().unwrap_or_default(),
    )?;
    let capture = execute_debug_child(child, tree, command_text, &server, ctx)?;
    let run_result = ProcessCapture {
        command: capture.command,
        diagnostic_dir: source_path.parent().unwrap_or(Path::new(".")).to_path_buf(),
        stdout: capture.stdout,
        stderr: capture.stderr,
        status: capture.status,
        timed_out: capture.timed_out,
        duration_ms: capture.duration_ms,
    };
    let mut output = combine_stages(vec![("Компиляция", compile_result), ("Запуск", run_result)]);
    output.success &= !capture.stopped;
    for diagnostic in &mut output.diagnostics {
        if diagnostic.file.as_deref() == Some(artifacts.source.as_path()) {
            diagnostic.file = Some(source_path.to_path_buf());
        }
    }
    drop(artifacts);
    Ok(output)
}

fn prepare_instrumented_artifacts(
    source_path: &Path,
    extension: &str,
    source: &str,
    address: std::net::SocketAddr,
    request: &DebugRequest,
) -> Result<DebugArtifacts, String> {
    let directory = private_run_directory()?;
    let transformed_path = directory.path().join(format!("source.{extension}"));
    let bin_suffix = if cfg!(target_os = "windows") {
        "exe"
    } else {
        "bin"
    };
    let executable_path = directory.path().join(format!("program.{bin_suffix}"));
    let artifacts = DebugArtifacts {
        _directory: directory,
        source: transformed_path,
        executable: executable_path,
    };
    let transformed = match extension {
        "c" | "cc" | "cpp" | "cxx" => generate_c_cpp_instrumented_source(
            source,
            &source_path.to_string_lossy(),
            address,
            &request.breakpoints,
        ),
        "rs" => generate_rust_instrumented_source(source, address, &request.breakpoints),
        _ => unreachable!("supported extension checked by caller"),
    }
    .map_err(|error| format!("Не удалось инструментировать исходный файл: {}", error))?;
    fs::write(&artifacts.source, transformed)
        .map_err(|error| format!("Не удалось создать временный исходный файл: {}", error))?;
    Ok(artifacts)
}

fn compile_instrumented_target(
    source_path: &Path,
    extension: &str,
    artifacts: &DebugArtifacts,
    ctx: &DebugDriverContext<'_, impl Fn()>,
) -> Result<ProcessCapture, String> {
    let (compiler, language_args): (&str, &[&str]) = match extension {
        "c" => ("gcc", &["-std=c17", "-Wall", "-Wextra"]),
        "cc" | "cpp" | "cxx" => ("g++", &["-std=c++17", "-Wall", "-Wextra"]),
        "rs" => ("rustc", &["--edition=2024", "--color", "never"]),
        _ => unreachable!(),
    };
    let source_dir = source_path.parent().unwrap_or(Path::new("."));
    let mut compile = Command::new(compiler);
    compile.args(language_args).current_dir(source_dir);
    if extension != "rs" {
        compile.arg("-I").arg(source_dir);
    }
    compile
        .arg(&artifacts.source)
        .arg("-o")
        .arg(&artifacts.executable);
    #[cfg(target_os = "windows")]
    if extension != "rs" {
        compile.arg("-lws2_32");
    }
    let mut compile_result = capture_command(compile, COMPILE_TIMEOUT, ctx.cancelled)?;
    let transformed_display = artifacts.source.to_string_lossy().into_owned();
    let original_display = source_path.to_string_lossy().into_owned();
    compile_result.stderr = compile_result
        .stderr
        .replace(&transformed_display, &original_display);
    forward_compile_chunks(&compile_result.stdout, false, ctx)?;
    forward_compile_chunks(&compile_result.stderr, true, ctx)?;
    Ok(compile_result)
}

fn forward_compile_chunks(
    text: &str,
    is_stderr: bool,
    ctx: &DebugDriverContext<'_, impl Fn()>,
) -> Result<(), String> {
    let mut offset = 0;
    while offset < text.len() {
        let end = text.floor_char_boundary((offset + 8192).min(text.len()));
        let chunk = &text[offset..end];
        offset = end;
        ctx.events
            .send(DebuggerEvent::OutputChunk {
                doc_id: ctx.doc_id,
                is_stderr,
                text: chunk.to_owned(),
            })
            .map_err(|_| "Не удалось передать вывод компилятора".to_string())?;
        (ctx.on_event)();
    }
    Ok(())
}

fn spawn_instrumented_binary(
    source_path: &Path,
    executable_path: &Path,
    token: &str,
) -> Result<(Child, ProcessTree, String), String> {
    let mut run = Command::new(executable_path);
    run.current_dir(source_path.parent().unwrap_or(Path::new(".")))
        .stdin(Stdio::null())
        .stdout(Stdio::piped())
        .stderr(Stdio::piped());
    let command_text = format!("{:?}", run);
    run.env("IDEEDITOR_DEBUG_TOKEN", token);
    let mut tree = ProcessTree::prepare(&mut run);
    let child = run
        .spawn()
        .map_err(|error| format!("Не удалось запустить {}: {}", command_text, error))?;
    tree.attach(&child);
    Ok((child, tree, command_text))
}

fn execute_debug_child(
    mut child: Child,
    mut tree: ProcessTree,
    command_text: String,
    server: &DebugServer,
    ctx: &DebugDriverContext<'_, impl Fn()>,
) -> Result<DebugRunCapture, String> {
    let pipe_rx = attach_debug_pipes(&mut child);
    let mut state = DebugSessionState::default();

    while step_debug_session(&mut state, &mut child, &pipe_rx, server, ctx) {
        thread::sleep(POLL_INTERVAL);
    }

    finalize_debug_child(&mut state, &mut child, &mut tree, &pipe_rx, ctx);
    for (is_stderr, stream) in [
        (false, &mut state.stdout_live),
        (true, &mut state.stderr_live),
    ] {
        let text = stream.finish();
        if !text.is_empty() {
            let _ = ctx.events.send(DebuggerEvent::OutputChunk {
                doc_id: ctx.doc_id,
                is_stderr,
                text,
            });
            (ctx.on_event)();
        }
    }
    if let Some(error) = state.failure {
        return Err(error);
    }
    Ok(DebugRunCapture {
        command: command_text,
        stdout: state.stdout_capture.into_string(),
        stderr: state.stderr_capture.into_string(),
        status: state.status,
        timed_out: state.timed_out,
        stopped: state.stopped,
        duration_ms: state
            .started
            .elapsed()
            .saturating_sub(state.paused_total)
            .as_millis(),
    })
}

fn attach_debug_pipes(child: &mut Child) -> Receiver<DebugPipeMessage> {
    let (pipe_tx, pipe_rx) = mpsc::sync_channel(32);
    if let Some(stdout) = child.stdout.take() {
        spawn_debug_pipe_reader(stdout, false, pipe_tx.clone());
    }
    if let Some(stderr) = child.stderr.take() {
        spawn_debug_pipe_reader(stderr, true, pipe_tx.clone());
    }
    drop(pipe_tx);
    pipe_rx
}

fn step_debug_session(
    state: &mut DebugSessionState,
    child: &mut Child,
    pipe_rx: &Receiver<DebugPipeMessage>,
    server: &DebugServer,
    ctx: &DebugDriverContext<'_, impl Fn()>,
) -> bool {
    if ctx.cancelled.load(Ordering::Relaxed) {
        state.failure = Some("Запуск отменён".to_string());
        let _ = child.kill();
        return false;
    }
    let was_paused = state.paused_since.is_some();
    if !was_paused && drain_unpaused_stop_command(ctx.commands, child, &mut state.stopped) {
        return false;
    }
    if !drain_debug_pipes_nonblocking(state, pipe_rx, child, ctx) {
        return false;
    }
    if !poll_debug_hook(state, server, pipe_rx, child, ctx) {
        return false;
    }
    if was_paused && state.paused_since.is_some() && !poll_paused_command(state, child, ctx) {
        return false;
    }
    check_child_and_timeout(state, child)
}

fn drain_unpaused_stop_command(
    commands: &Receiver<DebugCommand>,
    child: &mut Child,
    stopped: &mut bool,
) -> bool {
    while let Ok(cmd) = commands.try_recv() {
        if cmd == DebugCommand::Stop {
            *stopped = true;
            let _ = child.kill();
            return true;
        }
    }
    false
}

fn drain_debug_pipes_nonblocking(
    state: &mut DebugSessionState,
    pipe_rx: &Receiver<DebugPipeMessage>,
    child: &mut Child,
    ctx: &DebugDriverContext<'_, impl Fn()>,
) -> bool {
    // Limit each polling turn so flood output cannot starve Stop or timeout.
    for _ in 0..64 {
        let Ok(msg) = pipe_rx.try_recv() else {
            break;
        };
        match msg {
            DebugPipeMessage::Data { is_stderr, bytes } => {
                if let Err(error) = record_and_emit_chunk(state, is_stderr, &bytes, ctx) {
                    state.failure = Some(error);
                    let _ = child.kill();
                    return false;
                }
            }
            DebugPipeMessage::Closed => state.pipe_count += 1,
        }
    }
    true
}

fn record_and_emit_chunk(
    state: &mut DebugSessionState,
    is_stderr: bool,
    bytes: &[u8],
    ctx: &DebugDriverContext<'_, impl Fn()>,
) -> Result<(), String> {
    let capture = if is_stderr {
        &mut state.stderr_capture
    } else {
        &mut state.stdout_capture
    };
    capture.push(bytes);
    let stream = if is_stderr {
        &mut state.stderr_live
    } else {
        &mut state.stdout_live
    };
    let text = stream.push(bytes);
    if text.is_empty() {
        return Ok(());
    }
    ctx.events
        .send(DebuggerEvent::OutputChunk {
            doc_id: ctx.doc_id,
            is_stderr,
            text,
        })
        .map_err(|error| format!("Не удалось передать вывод отладчика: {}", error))?;
    (ctx.on_event)();
    Ok(())
}

fn poll_debug_hook(
    state: &mut DebugSessionState,
    server: &DebugServer,
    pipe_rx: &Receiver<DebugPipeMessage>,
    child: &mut Child,
    ctx: &DebugDriverContext<'_, impl Fn()>,
) -> bool {
    if state.connection.is_none() && !state.hook_disconnected {
        match server.try_accept() {
            Ok(Some(accepted)) => state.connection = Some(accepted),
            Ok(None) => {}
            Err(error) => {
                state.failure = Some(format!("Ошибка подключения отладчика: {}", error));
                let _ = child.kill();
                return false;
            }
        }
    }
    let Some(mut hook) = state.connection.take() else {
        return true;
    };
    let ok = poll_active_hook(state, &mut hook, pipe_rx, child, ctx);
    if !state.hook_disconnected && !hook.is_rejected() {
        state.connection = Some(hook);
    }
    ok
}

fn poll_active_hook(
    state: &mut DebugSessionState,
    hook: &mut DebugConnection,
    pipe_rx: &Receiver<DebugPipeMessage>,
    child: &mut Child,
    ctx: &DebugDriverContext<'_, impl Fn()>,
) -> bool {
    if let Err(error) = hook.flush_commands() {
        state.failure = Some(format!("Не удалось передать команду отладчику: {}", error));
        let _ = child.kill();
        return false;
    }
    match hook.try_recv_pause() {
        Ok(Some(pause)) => {
            settle_debug_pipes_before_pause(state, pipe_rx, ctx, DEBUG_OUTPUT_SETTLE);
            if let Err(error) = ctx.events.send(DebuggerEvent::Paused {
                doc_id: ctx.doc_id,
                line: pause.line,
                locals: pause.locals,
            }) {
                state.failure = Some(format!(
                    "Не удалось передать состояние отладчика: {}",
                    error
                ));
                let _ = child.kill();
                return false;
            }
            (ctx.on_event)();
            state.paused_since = Some(Instant::now());
            true
        }
        Ok(None) => true,
        Err(error) if error.kind() == io::ErrorKind::PermissionDenied => true,
        Err(error) if is_hook_eof_error(&error) => {
            state.hook_disconnected = true;
            true
        }
        Err(error) => {
            state.failure = Some(format!("Ошибка протокола отладчика: {}", error));
            let _ = child.kill();
            false
        }
    }
}

fn is_hook_eof_error(error: &io::Error) -> bool {
    matches!(
        error.kind(),
        io::ErrorKind::UnexpectedEof | io::ErrorKind::ConnectionReset | io::ErrorKind::BrokenPipe
    )
}

fn settle_debug_pipes_before_pause(
    state: &mut DebugSessionState,
    pipe_rx: &Receiver<DebugPipeMessage>,
    ctx: &DebugDriverContext<'_, impl Fn()>,
    window: Duration,
) {
    let settle_until = Instant::now() + window;
    while Instant::now() < settle_until {
        match pipe_rx.recv_timeout(POLL_INTERVAL) {
            Ok(DebugPipeMessage::Data { is_stderr, bytes }) => {
                let _ = record_and_emit_chunk(state, is_stderr, &bytes, ctx);
            }
            Ok(DebugPipeMessage::Closed) => state.pipe_count += 1,
            Err(mpsc::RecvTimeoutError::Timeout) => {}
            Err(mpsc::RecvTimeoutError::Disconnected) => break,
        }
    }
}

fn poll_paused_command(
    state: &mut DebugSessionState,
    child: &mut Child,
    ctx: &DebugDriverContext<'_, impl Fn()>,
) -> bool {
    match ctx.commands.try_recv() {
        Ok(command) => {
            let hook = state.connection.as_mut().expect("paused hook connection");
            if let Err(error) = hook.send_command(command) {
                state.failure = Some(format!("Не удалось передать команду отладчику: {}", error));
                let _ = child.kill();
                return false;
            }
            if command == DebugCommand::Stop {
                state.stopped = true;
                let _ = child.kill();
                return false;
            }
            state.paused_total += state
                .paused_since
                .take()
                .map_or(Duration::ZERO, |at| at.elapsed());
            true
        }
        Err(mpsc::TryRecvError::Empty) => true,
        Err(mpsc::TryRecvError::Disconnected) => {
            state.failure = Some("Канал команд отладчика закрыт".to_string());
            let _ = child.kill();
            false
        }
    }
}

fn check_child_and_timeout(state: &mut DebugSessionState, child: &mut Child) -> bool {
    match child.try_wait() {
        Ok(Some(exit_status)) => {
            state.status = Some(exit_status);
            return false;
        }
        Ok(None) => {}
        Err(error) => {
            state.failure = Some(format!("Ошибка ожидания процесса отладчика: {}", error));
            let _ = child.kill();
            return false;
        }
    }
    let paused_duration = state
        .paused_since
        .map_or(Duration::ZERO, |pause| pause.elapsed());
    if state
        .started
        .elapsed()
        .saturating_sub(state.paused_total + paused_duration)
        >= RUN_TIMEOUT
    {
        state.timed_out = true;
        return false;
    }
    true
}

fn finalize_debug_child(
    state: &mut DebugSessionState,
    child: &mut Child,
    tree: &mut ProcessTree,
    pipe_rx: &Receiver<DebugPipeMessage>,
    ctx: &DebugDriverContext<'_, impl Fn()>,
) {
    tree.terminate();
    let cleanup_started = Instant::now();
    if state.status.is_none() {
        let _ = child.kill();
        while cleanup_started.elapsed() < CLEANUP_TIMEOUT {
            match child.try_wait() {
                Ok(Some(exit_status)) => {
                    state.status = Some(exit_status);
                    break;
                }
                Ok(None) => thread::sleep(POLL_INTERVAL),
                Err(_) => break,
            }
        }
    }
    let drain_until = cleanup_started + CLEANUP_TIMEOUT;
    while state.pipe_count < 2 && Instant::now() < drain_until {
        match pipe_rx.recv_timeout(POLL_INTERVAL) {
            Ok(DebugPipeMessage::Data { is_stderr, bytes }) => {
                let _ = record_and_emit_chunk(state, is_stderr, &bytes, ctx);
            }
            Ok(DebugPipeMessage::Closed) => state.pipe_count += 1,
            Err(mpsc::RecvTimeoutError::Timeout) => {}
            Err(mpsc::RecvTimeoutError::Disconnected) => break,
        }
    }
}

fn spawn_debug_pipe_reader<R: Read + Send + 'static>(
    mut reader: R,
    is_stderr: bool,
    sender: mpsc::SyncSender<DebugPipeMessage>,
) {
    let _ = thread::Builder::new()
        .name(
            if is_stderr {
                "ideeditor-debug-stderr"
            } else {
                "ideeditor-debug-stdout"
            }
            .to_string(),
        )
        .spawn(move || {
            let mut buffer = [0; 8192];
            loop {
                match reader.read(&mut buffer) {
                    Ok(0) => break,
                    Ok(count) => {
                        if sender
                            .send(DebugPipeMessage::Data {
                                is_stderr,
                                bytes: buffer[..count].to_vec(),
                            })
                            .is_err()
                        {
                            return;
                        }
                    }
                    Err(error) if error.kind() == io::ErrorKind::Interrupted => continue,
                    Err(_) => break,
                }
            }
            let _ = sender.send(DebugPipeMessage::Closed);
        });
}

fn private_run_directory() -> Result<tempfile::TempDir, String> {
    let mut builder = tempfile::Builder::new();
    builder.prefix("ideeditor-run-");
    #[cfg(unix)]
    {
        use std::os::unix::fs::PermissionsExt;
        builder.permissions(fs::Permissions::from_mode(0o700));
    }
    builder
        .tempdir()
        .map_err(|e| format!("Не удалось создать приватный каталог запуска: {e}"))
}

struct ProcessCapture {
    command: String,
    diagnostic_dir: PathBuf,
    stdout: String,
    stderr: String,
    status: Option<ExitStatus>,
    timed_out: bool,
    duration_ms: u128,
}

impl ProcessCapture {
    fn succeeded(&self) -> bool {
        !self.timed_out && self.status.is_some_and(|status| status.success())
    }
}

/// Stateful UTF-8 decoding and a byte budget for each live output stream.
/// The stream and its incomplete tail are bounded even if the UI stops draining.
#[derive(Default)]
struct Utf8Stream {
    pending: Vec<u8>,
    consumed: usize,
    truncated: bool,
}

impl Utf8Stream {
    fn push(&mut self, bytes: &[u8]) -> String {
        if self.truncated {
            return String::new();
        }
        let keep = bytes.len().min(CAPTURE_LIMIT.saturating_sub(self.consumed));
        self.consumed += keep;
        self.pending.extend_from_slice(&bytes[..keep]);
        let mut text = self.decode(false);
        if keep < bytes.len() {
            self.truncated = true;
            text.push_str(&self.finish());
            text.push_str(TRUNCATED);
        }
        text
    }

    fn decode(&mut self, eof: bool) -> String {
        let mut text = String::new();
        let mut offset = 0;
        while offset < self.pending.len() {
            match std::str::from_utf8(&self.pending[offset..]) {
                Ok(valid) => {
                    text.push_str(valid);
                    offset = self.pending.len();
                }
                Err(error) => {
                    let valid_end = offset + error.valid_up_to();
                    text.push_str(
                        std::str::from_utf8(&self.pending[offset..valid_end])
                            .expect("validated prefix"),
                    );
                    offset = valid_end;
                    if let Some(invalid) = error.error_len() {
                        text.push('\u{fffd}');
                        offset += invalid;
                    } else if eof {
                        text.push('\u{fffd}');
                        offset = self.pending.len();
                    } else {
                        break;
                    }
                }
            }
        }
        self.pending.drain(..offset);
        text
    }

    fn finish(&mut self) -> String {
        self.decode(true)
    }
}

#[derive(Default)]
struct CaptureBuffer {
    bytes: Vec<u8>,
    truncated: bool,
}

impl CaptureBuffer {
    fn push(&mut self, bytes: &[u8]) {
        let keep = bytes.len().min(CAPTURE_LIMIT - self.bytes.len());
        self.bytes.extend_from_slice(&bytes[..keep]);
        self.truncated |= keep != bytes.len();
    }

    fn into_string(self) -> String {
        let mut text = String::from_utf8_lossy(&self.bytes).into_owned();
        if self.truncated {
            text.push_str(TRUNCATED);
        }
        text
    }
}

fn capture_command(
    command: Command,
    timeout: Duration,
    cancelled: &AtomicBool,
) -> Result<ProcessCapture, String> {
    capture_command_with_mode(command, timeout, cancelled, None)
}

fn capture_command_with_mode(
    mut command: Command,
    timeout: Duration,
    cancelled: &AtomicBool,
    mut cargo_output: Option<CargoBuildOutput>,
) -> Result<ProcessCapture, String> {
    if cancelled.load(Ordering::Relaxed) {
        return Err("Запуск отменён".to_string());
    }
    let diagnostic_dir =
        std::path::absolute(command.get_current_dir().unwrap_or(Path::new(".")))
            .map_err(|err| format!("Не удалось определить рабочий каталог команды: {}", err))?;
    command.current_dir(&diagnostic_dir);
    let command_text = format!("{:?}", command);
    command
        .stdin(Stdio::null())
        .stdout(Stdio::piped())
        .stderr(Stdio::piped());

    let started = Instant::now();
    let mut tree = ProcessTree::prepare(&mut command);
    let mut child = command
        .spawn()
        .map_err(|err| format!("Не удалось запустить {}: {}", command_text, err))?;
    tree.attach(&child);

    let mut stdout = child.stdout.take();
    let mut stderr = child.stderr.take();
    let mut stdout_capture = CaptureBuffer::default();
    let mut stderr_capture = CaptureBuffer::default();
    let mut drain = |cargo_output: &mut Option<CargoBuildOutput>| {
        let out_ready = pump_pipe(&mut stdout, |bytes| match cargo_output {
            Some(cargo) => cargo.push(bytes, &mut stdout_capture),
            None => stdout_capture.push(bytes),
        });
        let err_ready = pump_pipe(&mut stderr, |bytes| stderr_capture.push(bytes));
        out_ready || err_ready
    };

    let outcome = loop {
        if cancelled.load(Ordering::Relaxed) {
            break Err("Запуск отменён".to_string());
        }
        match child.try_wait() {
            Ok(Some(status)) => break Ok((Some(status), false)),
            Ok(None) => {
                let ready = drain(&mut cargo_output);
                let deadline = match cargo_output
                    .as_ref()
                    .and_then(|output| output.runtime_started)
                {
                    Some(runtime_started) => {
                        (runtime_started + RUN_TIMEOUT).min(started + timeout + RUN_TIMEOUT)
                    }
                    None => started + timeout,
                };
                let remaining = deadline.saturating_duration_since(Instant::now());
                if remaining.is_zero() {
                    break Ok((None, true));
                }
                if !ready {
                    thread::sleep(POLL_INTERVAL.min(remaining));
                }
            }
            Err(err) => break Err(format!("Ошибка ожидания процесса: {}", err)),
        }
    };

    // Kill managed descendants even after the leader exits. Never wait for
    // pipe EOF: a descendant outside the process group/job may hold a writer.
    tree.terminate();
    let cleanup_started = Instant::now();
    let mut status = outcome.as_ref().ok().and_then(|(status, _)| *status);
    if status.is_none() {
        let _ = child.kill();
        while cleanup_started.elapsed() < CLEANUP_TIMEOUT {
            match child.try_wait() {
                Ok(Some(exit_status)) => {
                    status = Some(exit_status);
                    break;
                }
                Ok(None) => thread::sleep(POLL_INTERVAL),
                Err(_) => break,
            }
        }
    }
    let (_, timed_out) = outcome?;
    while cleanup_started.elapsed() < CLEANUP_TIMEOUT && drain(&mut cargo_output) {}
    if let Some(cargo) = cargo_output {
        cargo.flush_plain_output(&mut stdout_capture);
    }

    Ok(ProcessCapture {
        command: command_text,
        diagnostic_dir,
        stdout: stdout_capture.into_string(),
        stderr: stderr_capture.into_string(),
        status,
        timed_out,
        duration_ms: started.elapsed().as_millis(),
    })
}

#[cfg(unix)]
use std::os::fd::AsRawFd as PipeHandle;
#[cfg(windows)]
use std::os::windows::io::{AsRawHandle as PipeHandle, FromRawHandle, OwnedHandle};

// With one reader per pipe, bytes reported as available cannot disappear
// between the readiness check and read. No reader threads or blocking joins.
fn pump_pipe<P: Read + PipeHandle>(pipe: &mut Option<P>, mut on_bytes: impl FnMut(&[u8])) -> bool {
    let Some(reader) = pipe.as_mut() else {
        return false;
    };
    let mut buffer = [0; 16 * 1024];
    match read_ready(reader, &mut buffer) {
        Ok(Some(count)) if count > 0 => {
            on_bytes(&buffer[..count]);
            true
        }
        Ok(None) => false,
        Err(err) if err.kind() == io::ErrorKind::Interrupted => false,
        _ => {
            *pipe = None;
            false
        }
    }
}

#[cfg(unix)]
fn read_ready(
    reader: &mut (impl Read + PipeHandle),
    buffer: &mut [u8],
) -> io::Result<Option<usize>> {
    let mut fd = libc::pollfd {
        fd: reader.as_raw_fd(),
        events: libc::POLLIN,
        revents: 0,
    };
    // SAFETY: `fd` is a valid single-element array; timeout zero never waits.
    match unsafe { libc::poll(&mut fd, 1, 0) } {
        0 => Ok(None),
        -1 => Err(io::Error::last_os_error()),
        _ if fd.revents & libc::POLLIN != 0 => reader.read(buffer).map(Some),
        _ => Ok(Some(0)),
    }
}

#[cfg(windows)]
fn read_ready(
    reader: &mut (impl Read + PipeHandle),
    buffer: &mut [u8],
) -> io::Result<Option<usize>> {
    use std::ptr::null_mut;
    use windows_sys::Win32::System::Pipes::PeekNamedPipe;

    let mut available = 0;
    // SAFETY: reader owns a valid pipe handle; only `available` is an output.
    if unsafe {
        PeekNamedPipe(
            reader.as_raw_handle(),
            null_mut(),
            0,
            null_mut(),
            &mut available,
            null_mut(),
        )
    } == 0
    {
        return Err(io::Error::last_os_error());
    }
    if available == 0 {
        return Ok(None);
    }
    let count = (available as usize).min(buffer.len());
    reader.read(&mut buffer[..count]).map(Some)
}

#[derive(Default)]
struct ProcessTree {
    #[cfg(unix)]
    group: Option<libc::pid_t>,
    #[cfg(windows)]
    job: Option<OwnedHandle>,
}

impl ProcessTree {
    #[cfg(unix)]
    fn prepare(command: &mut Command) -> Self {
        use std::os::unix::process::CommandExt;
        command.process_group(0);
        Self::default()
    }

    #[cfg(windows)]
    fn prepare(_command: &mut Command) -> Self {
        use std::{mem::size_of_val, ptr::null};
        use windows_sys::Win32::System::JobObjects::{
            CreateJobObjectW, JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE,
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION, JobObjectExtendedLimitInformation,
            SetInformationJobObject,
        };

        // SAFETY: null arguments create an unnamed, non-inheritable job.
        let handle = unsafe { CreateJobObjectW(null(), null()) };
        if handle.is_null() {
            return Self::default();
        }
        // SAFETY: the successful call above transfers ownership of the handle.
        let job = unsafe { OwnedHandle::from_raw_handle(handle) };
        let mut limits = JOBOBJECT_EXTENDED_LIMIT_INFORMATION::default();
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        // SAFETY: the buffer has the layout and size required by this job information class.
        if unsafe {
            SetInformationJobObject(
                job.as_raw_handle(),
                JobObjectExtendedLimitInformation,
                (&raw const limits).cast(),
                size_of_val(&limits) as u32,
            )
        } == 0
        {
            return Self::default();
        }
        Self { job: Some(job) }
    }

    #[cfg(unix)]
    fn attach(&mut self, child: &Child) {
        self.group = libc::pid_t::try_from(child.id())
            .ok()
            .filter(|pid| *pid > 0);
    }

    #[cfg(windows)]
    fn attach(&mut self, child: &Child) {
        use windows_sys::Win32::System::JobObjects::AssignProcessToJobObject;
        // Best effort: std spawns the child running, and an enclosing job may
        // forbid nesting. Pipe polling and the direct-child kill still apply.
        if let Some(job) = &self.job {
            // SAFETY: both handles remain valid for this call.
            if unsafe { AssignProcessToJobObject(job.as_raw_handle(), child.as_raw_handle()) } == 0
            {
                self.job = None;
            }
        }
    }

    fn terminate(&mut self) {
        #[cfg(unix)]
        if let Some(group) = self.group.take() {
            // SAFETY: a negative nonzero PID addresses the child's process group.
            unsafe { libc::kill(-group, libc::SIGKILL) };
        }
        #[cfg(windows)]
        drop(self.job.take()); // KILL_ON_JOB_CLOSE terminates all assigned processes.
    }
}

impl Drop for ProcessTree {
    fn drop(&mut self) {
        self.terminate();
    }
}

fn combine_stages(stages: Vec<(&str, ProcessCapture)>) -> RunOutput {
    let mut commands = Vec::new();
    let mut stdout_sections = Vec::new();
    let mut stderr_sections = Vec::new();
    let mut success = true;
    let mut timed_out = false;
    let mut duration_ms = 0u128;
    let mut status_code = None;
    let mut diagnostics = Vec::new();

    for (label, stage) in stages {
        commands.push(format!("{}: {}", label, stage.command));
        if !stage.stdout.is_empty() {
            stdout_sections.push(format!("[{}]\n{}", label, stage.stdout));
        }
        if !stage.stderr.is_empty() {
            for mut diagnostic in parse_compiler_diagnostics(&stage.stderr) {
                diagnostic.file = diagnostic.file.and_then(|file| {
                    if file
                        .to_str()
                        .is_some_and(|name| name.starts_with('<') && name.ends_with('>'))
                    {
                        return None;
                    }
                    let absolute = stage.diagnostic_dir.join(file);
                    absolute.is_absolute().then_some(absolute)
                });
                diagnostics.push(diagnostic);
            }
            stderr_sections.push(format!("[{}]\n{}", label, stage.stderr));
        }
        success &= stage.succeeded();
        timed_out |= stage.timed_out;
        duration_ms += stage.duration_ms;
        status_code = stage.status.and_then(|status| status.code());
    }

    let stderr = stderr_sections.join("\n");
    RunOutput {
        command: commands.join("\n"),
        stdout: stdout_sections.join("\n"),
        stderr,
        status_code,
        success,
        timed_out,
        duration_ms,
        diagnostics,
    }
}

/// Собирает ошибки компилятора по строкам документа для визуального оверлея.
pub fn aggregate_error_diagnostics(diagnostics: &[CompilerDiagnostic]) -> BTreeMap<usize, String> {
    const MAX_CHARS: usize = 140;
    let mut grouped = BTreeMap::<usize, Vec<String>>::new();
    for diagnostic in diagnostics.iter().filter(|diagnostic| {
        diagnostic.severity == DiagnosticSeverity::Error && diagnostic.line > 0
    }) {
        let message = diagnostic
            .message
            .split_whitespace()
            .collect::<Vec<_>>()
            .join(" ");
        if !message.is_empty() {
            grouped.entry(diagnostic.line).or_default().push(message);
        }
    }
    grouped
        .into_iter()
        .map(|(line, messages)| {
            let combined = messages.join(" | ");
            let message = if combined.chars().count() > MAX_CHARS {
                let mut shortened = combined.chars().take(MAX_CHARS - 3).collect::<String>();
                shortened.push_str("...");
                shortened
            } else {
                combined
            };
            (line, message)
        })
        .collect()
}

/// Разбирает диагностические сообщения rustc/cargo, gcc/g++ и Python.
pub fn parse_compiler_diagnostics(stderr: &str) -> Vec<CompilerDiagnostic> {
    let matchers = DiagnosticMatchers::new();
    let mut result = Vec::new();
    let mut pending_rust: Option<(DiagnosticSeverity, String)> = None;
    let lines: Vec<&str> = stderr.lines().collect();
    let traceback_message = find_python_traceback_summary(&lines);

    for (index, line) in lines.iter().enumerate() {
        if result.len() >= 1024 {
            break;
        }
        if let Some(header) = matchers.parse_rust_header(line) {
            pending_rust = Some(header);
        } else if let Some(diag) =
            matchers.parse_diagnostic_line(line, index, &mut pending_rust, &traceback_message)
        {
            result.push(diag);
        }
    }
    result
}

struct DiagnosticMatchers {
    rust_header: Regex,
    rust_location: Regex,
    gcc: Regex,
    python: Regex,
}

impl DiagnosticMatchers {
    fn new() -> Self {
        Self {
            rust_header: Regex::new(r"^(error(?:\[[^]]+\])?|warning|note):\s*(.*)$").unwrap(),
            rust_location: Regex::new(r"^\s*-->\s+(.+):(\d+):(\d+)\s*$").unwrap(),
            gcc: Regex::new(r"^(.+):(\d+):(\d+):\s*(fatal error|error|warning|note):\s*(.*)$")
                .unwrap(),
            python: Regex::new(r#"^\s*File "([^"]+)", line (\d+)"#).unwrap(),
        }
    }

    fn parse_rust_header(&self, line: &str) -> Option<(DiagnosticSeverity, String)> {
        let caps = self.rust_header.captures(line.trim())?;
        let severity = severity_from_label(caps.get(1).map(|m| m.as_str()).unwrap_or("note"));
        let message = caps
            .get(2)
            .map(|m| m.as_str())
            .unwrap_or_default()
            .to_string();
        Some((severity, message))
    }

    fn parse_diagnostic_line(
        &self,
        line: &str,
        index: usize,
        pending_rust: &mut Option<(DiagnosticSeverity, String)>,
        traceback_message: &Option<(usize, String)>,
    ) -> Option<CompilerDiagnostic> {
        if let Some(caps) = self.rust_location.captures(line) {
            let (severity, message) = pending_rust.take().unwrap_or((
                DiagnosticSeverity::Error,
                "Ошибка компиляции Rust".to_string(),
            ));
            return Some(CompilerDiagnostic {
                file: caps.get(1).map(|m| PathBuf::from(m.as_str())),
                line: parse_usize(caps.get(2).map(|m| m.as_str())),
                column: parse_usize(caps.get(3).map(|m| m.as_str())),
                severity,
                message,
            });
        }
        if let Some(caps) = self.gcc.captures(line) {
            return Some(CompilerDiagnostic {
                file: caps.get(1).map(|m| PathBuf::from(m.as_str())),
                line: parse_usize(caps.get(2).map(|m| m.as_str())),
                column: parse_usize(caps.get(3).map(|m| m.as_str())),
                severity: severity_from_label(caps.get(4).map(|m| m.as_str()).unwrap_or("error")),
                message: caps
                    .get(5)
                    .map(|m| m.as_str())
                    .unwrap_or_default()
                    .to_string(),
            });
        }
        let caps = self.python.captures(line)?;
        let message = traceback_message
            .as_ref()
            .filter(|(line_index, _)| *line_index > index)
            .map(|(_, message)| message.clone())
            .unwrap_or_else(|| "Ошибка выполнения Python".to_string());
        Some(CompilerDiagnostic {
            file: caps.get(1).map(|m| PathBuf::from(m.as_str())),
            line: parse_usize(caps.get(2).map(|m| m.as_str())),
            column: 1,
            severity: DiagnosticSeverity::Error,
            message,
        })
    }
}

fn find_python_traceback_summary(lines: &[&str]) -> Option<(usize, String)> {
    lines.iter().enumerate().rev().find_map(|(index, line)| {
        let trimmed = line.trim();
        (!trimmed.is_empty() && !trimmed.starts_with("File ") && !trimmed.starts_with('^'))
            .then(|| (index, trimmed.chars().take(1024).collect::<String>()))
    })
}

fn severity_from_label(label: &str) -> DiagnosticSeverity {
    if label.starts_with("warning") {
        DiagnosticSeverity::Warning
    } else if label.starts_with("note") {
        DiagnosticSeverity::Note
    } else {
        DiagnosticSeverity::Error
    }
}

fn parse_usize(value: Option<&str>) -> usize {
    value.and_then(|raw| raw.parse().ok()).unwrap_or(1).max(1)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn caps_capture_and_marks_overflow() {
        let mut capture = CaptureBuffer::default();
        capture.push(&vec![b'x'; CAPTURE_LIMIT]);
        capture.push(b"discarded");
        let output = capture.into_string();
        assert_eq!(output.len(), CAPTURE_LIMIT + TRUNCATED.len());
        assert!(output.ends_with(TRUNCATED));
    }

    #[test]
    fn cargo_build_marker_switches_to_runtime_output_across_chunks() {
        let mut cargo = CargoBuildOutput::default();
        let mut output = CaptureBuffer::default();
        cargo.push(
            b"{\"reason\":\"compiler-artifact\"}\n{\"reason\":\"build-",
            &mut output,
        );
        assert!(cargo.runtime_started.is_none());
        cargo.push(
            b"finished\",\"success\":true}\nprogram output\n",
            &mut output,
        );
        assert!(cargo.runtime_started.is_some());
        assert_eq!(output.into_string(), "program output\n");
    }

    #[test]
    fn resolves_each_diagnostic_against_its_stage_directory() {
        let base = std::env::current_dir().unwrap();
        let make_capture = |directory: &str, stderr: &str| ProcessCapture {
            command: String::new(),
            diagnostic_dir: base.join(directory),
            stdout: String::new(),
            stderr: stderr.to_string(),
            status: None,
            timed_out: false,
            duration_ms: 0,
        };
        let output = combine_stages(vec![
            (
                "one",
                make_capture("first", "error: broken\n --> src/demo.rs:1:2"),
            ),
            (
                "two",
                make_capture("second", "src/demo.rs:3:4: error: broken"),
            ),
        ]);
        assert_eq!(
            output.diagnostics[0].file,
            Some(base.join("first/src/demo.rs"))
        );
        assert_eq!(
            output.diagnostics[1].file,
            Some(base.join("second/src/demo.rs"))
        );
    }

    #[cfg(unix)]
    #[test]
    fn returns_after_leader_exit_despite_inherited_pipes() {
        let mut command = Command::new("sh");
        command.args(["-c", "sleep 30 & printf done"]);
        let started = Instant::now();
        let output =
            capture_command(command, Duration::from_secs(2), &AtomicBool::new(false)).unwrap();
        assert!(output.succeeded());
        assert_eq!(output.stdout, "done");
        assert!(started.elapsed() < Duration::from_secs(5));
    }

    #[test]
    fn aggregates_error_messages_by_line_and_truncates_on_utf8_boundaries() {
        let diagnostics = vec![
            CompilerDiagnostic {
                file: None,
                line: 4,
                column: 1,
                severity: DiagnosticSeverity::Error,
                message: "  ошибка\n   первая  ".to_string(),
            },
            CompilerDiagnostic {
                file: None,
                line: 4,
                column: 2,
                severity: DiagnosticSeverity::Error,
                message: "вторая ошибка".to_string(),
            },
            CompilerDiagnostic {
                file: None,
                line: 5,
                column: 1,
                severity: DiagnosticSeverity::Warning,
                message: "warning".to_string(),
            },
        ];
        let grouped = aggregate_error_diagnostics(&diagnostics);
        assert_eq!(
            grouped.get(&4).map(String::as_str),
            Some("ошибка первая | вторая ошибка")
        );
        assert!(!grouped.contains_key(&5));

        let long = CompilerDiagnostic {
            file: None,
            line: 1,
            column: 1,
            severity: DiagnosticSeverity::Error,
            message: "я".repeat(200),
        };
        let short = aggregate_error_diagnostics(&[long]);
        let message = short.get(&1).unwrap();
        assert_eq!(message.chars().count(), 140);
        assert!(message.ends_with("..."));
    }

    #[test]
    fn parses_rustc_diagnostics() {
        let stderr = "error[E0425]: cannot find value `x` in this scope\n --> src/main.rs:7:9\n  |\n7 | println!(\"{}\", x);\n";
        let diagnostics = parse_compiler_diagnostics(stderr);
        assert_eq!(diagnostics.len(), 1);
        assert_eq!(diagnostics[0].line, 7);
        assert_eq!(diagnostics[0].column, 9);
        assert_eq!(diagnostics[0].severity, DiagnosticSeverity::Error);
        assert!(diagnostics[0].message.contains("cannot find value"));
    }

    #[test]
    fn parses_gcc_and_cpp_diagnostics() {
        let stderr = "main.cpp:12:5: error: expected ';' before '}' token\nmain.cpp:3:1: warning: unused variable\n";
        let diagnostics = parse_compiler_diagnostics(stderr);
        assert_eq!(diagnostics.len(), 2);
        assert_eq!(diagnostics[0].line, 12);
        assert_eq!(diagnostics[1].severity, DiagnosticSeverity::Warning);
    }

    #[test]
    fn parses_python_traceback_location() {
        let stderr = "Traceback (most recent call last):\n  File \"demo.py\", line 4, in <module>\n    value = 1 / 0\nZeroDivisionError: division by zero\n";
        let diagnostics = parse_compiler_diagnostics(stderr);
        assert_eq!(diagnostics.len(), 1);
        assert_eq!(diagnostics[0].line, 4);
        assert!(diagnostics[0].message.contains("ZeroDivisionError"));
    }

    #[test]
    fn finds_nearest_cargo_manifest() {
        let root = std::env::temp_dir().join(format!(
            "ideeditor_runner_manifest_{}_{}",
            std::process::id(),
            SystemTime::now()
                .duration_since(UNIX_EPOCH)
                .unwrap_or_default()
                .as_nanos()
        ));
        let nested = root.join("src").join("nested");
        fs::create_dir_all(&nested).unwrap();
        fs::write(root.join("Cargo.toml"), "[package]\nname = \"demo\"\n").unwrap();
        let source = nested.join("main.rs");
        fs::write(&source, "fn main() {}\n").unwrap();

        assert_eq!(find_cargo_manifest(&source), Some(root.join("Cargo.toml")));
        let _ = fs::remove_dir_all(root);
    }

    #[test]
    fn supported_extensions_are_detected_case_insensitively() {
        assert!(is_supported_source(Path::new("main.RS")));
        assert!(is_supported_source(Path::new("script.py")));
        assert!(is_supported_source(Path::new("script.PYW")));
        assert!(is_supported_source(Path::new("Cargo.toml")));
        assert!(!is_supported_source(Path::new("notes.md")));
    }

    #[test]
    fn debug_streams_output_before_pause_and_resumes_after_continue() {
        #[cfg(target_os = "windows")]
        let python_available = Command::new("py")
            .args(["-3", "--version"])
            .output()
            .is_ok()
            || Command::new("python").arg("--version").output().is_ok();
        #[cfg(not(target_os = "windows"))]
        let python_available = Command::new("python3").arg("--version").output().is_ok()
            || Command::new("python").arg("--version").output().is_ok();
        if !python_available {
            return;
        }

        let temp = tempfile::tempdir().unwrap();
        let script = temp.path().join("debug_stream.py");
        fs::write(
            &script,
            "print('before', flush=True)\nvalue = 3\nprint('after', flush=True)\n",
        )
        .unwrap();
        let runner = BackgroundDebugRunner::new(|| {});
        runner
            .submit(DebugRequest {
                doc_id: 19,
                file_path: script,
                breakpoints: vec![3],
            })
            .unwrap();

        let deadline = Instant::now() + Duration::from_secs(10);
        let mut before_pause = false;
        let mut after_continue = false;
        let mut paused = false;
        let mut finished = false;
        while Instant::now() < deadline && !finished {
            if let Some(event) = runner.try_recv() {
                match event {
                    DebuggerEvent::OutputChunk { text, .. } if text.contains("before") => {
                        assert!(!paused, "pre-pause output arrived after Paused");
                        before_pause = true;
                    }
                    DebuggerEvent::Paused { line, .. } => {
                        assert_eq!(line, 3);
                        assert!(before_pause, "output must be emitted before Paused");
                        paused = true;
                        runner.command(DebugCommand::Continue).unwrap();
                    }
                    DebuggerEvent::OutputChunk { text, .. } if text.contains("after") => {
                        assert!(paused);
                        after_continue = true;
                    }
                    DebuggerEvent::Finished { result, .. } => {
                        let output = result.unwrap();
                        assert!(output.success);
                        finished = true;
                    }
                    _ => {}
                }
            } else {
                thread::sleep(POLL_INTERVAL);
            }
        }
        assert!(finished, "debug process did not finish");
        assert!(before_pause);
        assert!(after_continue);
    }

    #[test]
    fn debug_stop_terminates_an_actively_running_program() {
        #[cfg(target_os = "windows")]
        let python_available = Command::new("py")
            .args(["-3", "--version"])
            .output()
            .is_ok()
            || Command::new("python").arg("--version").output().is_ok();
        #[cfg(not(target_os = "windows"))]
        let python_available = Command::new("python3").arg("--version").output().is_ok()
            || Command::new("python").arg("--version").output().is_ok();
        if !python_available {
            return;
        }

        let temp = tempfile::tempdir().unwrap();
        let script = temp.path().join("debug_stop.py");
        fs::write(&script, "print('started', flush=True)\nwhile True: pass\n").unwrap();
        let runner = BackgroundDebugRunner::new(|| {});
        runner
            .submit(DebugRequest {
                doc_id: 20,
                file_path: script,
                breakpoints: Vec::new(),
            })
            .unwrap();

        let deadline = Instant::now() + Duration::from_secs(5);
        let mut stop_sent = false;
        let mut finished = false;
        while Instant::now() < deadline && !finished {
            if let Some(event) = runner.try_recv() {
                match event {
                    DebuggerEvent::OutputChunk { text, .. }
                        if !stop_sent && text.contains("started") =>
                    {
                        runner.command(DebugCommand::Stop).unwrap();
                        stop_sent = true;
                    }
                    DebuggerEvent::Finished { result, .. } => {
                        assert!(!result.unwrap().success);
                        finished = true;
                    }
                    _ => {}
                }
            } else {
                thread::sleep(POLL_INTERVAL);
            }
        }
        assert!(stop_sent, "program did not produce its startup output");
        assert!(finished, "Stop did not terminate the running program");
    }

    #[test]
    fn debug_rejects_cargo_projects_with_a_clear_message() {
        let temp = tempfile::tempdir().unwrap();
        let source = temp.path().join("main.rs");
        fs::write(
            temp.path().join("Cargo.toml"),
            "[package]\nname = \"demo\"\n",
        )
        .unwrap();
        fs::write(&source, "fn main() {}\n").unwrap();
        let error = run_debug_request(
            DebugRequest {
                doc_id: 1,
                file_path: source,
                breakpoints: vec![1],
            },
            &mpsc::channel().1,
            &mpsc::channel().0,
            &AtomicBool::new(false),
            &|| {},
        )
        .unwrap_err();
        assert!(error.contains("Cargo-проектов"));
    }

    fn debug_compiler_available(compiler: &str) -> bool {
        Command::new(compiler).arg("--version").output().is_ok()
    }

    fn assert_compiled_debug_streams_before_pause(
        compiler: &str,
        source_name: &str,
        source_text: &str,
        breakpoint: usize,
    ) {
        if !debug_compiler_available(compiler) {
            return;
        }
        let temp = tempfile::tempdir().unwrap();
        let source_path = temp.path().join(source_name);
        fs::write(&source_path, source_text).unwrap();
        let original = fs::read(&source_path).unwrap();
        let runner = BackgroundDebugRunner::new(|| {});
        runner
            .submit(DebugRequest {
                doc_id: 42,
                file_path: source_path.clone(),
                breakpoints: vec![breakpoint],
            })
            .unwrap();

        let deadline = Instant::now() + Duration::from_secs(75);
        let mut first_seen = false;
        let mut paused = false;
        let mut continued = false;
        let mut second_seen = false;
        let mut output = None;
        while Instant::now() < deadline && output.is_none() {
            if let Some(event) = runner.try_recv() {
                match event {
                    DebuggerEvent::OutputChunk { text, .. } if text.contains("before") => {
                        assert!(!paused, "first output must arrive before Paused");
                        first_seen = true;
                    }
                    DebuggerEvent::Paused { line, .. } => {
                        assert_eq!(line, breakpoint);
                        assert!(first_seen, "first output must arrive before Paused");
                        assert!(
                            !second_seen,
                            "post-breakpoint output arrived before Continue"
                        );
                        paused = true;
                        runner.command(DebugCommand::Continue).unwrap();
                        continued = true;
                    }
                    DebuggerEvent::OutputChunk { text, .. } if text.contains("after") => {
                        assert!(continued, "second output arrived before Continue");
                        second_seen = true;
                    }
                    DebuggerEvent::Finished { result, .. } => output = Some(result),
                    _ => {}
                }
            } else {
                thread::sleep(POLL_INTERVAL);
            }
        }
        let output = output
            .expect("compiled debug process exceeded test deadline")
            .unwrap();
        assert!(output.success, "debug program failed: {}", output.stderr);
        assert!(first_seen && paused && continued && second_seen);
        assert_eq!(fs::read(&source_path).unwrap(), original);
    }

    #[test]
    fn cpp_debug_streams_output_across_pause_without_changing_source() {
        assert_compiled_debug_streams_before_pause(
            "g++",
            "debug_stream.cpp",
            "#include <cstdio>\nint separator;\nint main() {\n    printf(\"before\\n\");\n    fflush(stdout);\n    printf(\"after\\n\");\n    return 0;\n}\n",
            6,
        );
    }

    #[test]
    fn cpp_debug_stop_works_while_active_and_paused() {
        if !debug_compiler_available("g++") {
            return;
        }
        let temp = tempfile::tempdir().unwrap();
        let source_path = temp.path().join("debug_stop.cpp");
        fs::write(
            &source_path,
            "#include <cstdio>\nint separator;\nint main() {\n    printf(\"ready\\n\");\n    fflush(stdout);\n    while (1) {}\n    return 0;\n}\n",
        )
        .unwrap();

        for (breakpoints, expect_pause) in [(Vec::new(), false), (vec![5], true)] {
            let runner = BackgroundDebugRunner::new(|| {});
            runner
                .submit(DebugRequest {
                    doc_id: 43,
                    file_path: source_path.clone(),
                    breakpoints,
                })
                .unwrap();
            let deadline = Instant::now() + Duration::from_secs(75);
            let mut stop_sent = false;
            let mut finished = false;
            while Instant::now() < deadline && !finished {
                if let Some(event) = runner.try_recv() {
                    match event {
                        DebuggerEvent::OutputChunk { text, .. }
                            if !expect_pause && !stop_sent && text.contains("ready") =>
                        {
                            runner.command(DebugCommand::Stop).unwrap();
                            stop_sent = true;
                        }
                        DebuggerEvent::Paused { line: 5, .. } if expect_pause => {
                            assert!(!stop_sent);
                            runner.command(DebugCommand::Stop).unwrap();
                            stop_sent = true;
                        }
                        DebuggerEvent::Finished { result, .. } => {
                            assert!(!result.unwrap().success);
                            finished = true;
                        }
                        _ => {}
                    }
                } else {
                    thread::sleep(POLL_INTERVAL);
                }
            }
            assert!(stop_sent, "Stop command was not sent");
            assert!(finished, "Stop did not end the native debug process");
        }
    }

    #[test]
    fn rust_debug_streams_output_across_pause_without_changing_source() {
        assert_compiled_debug_streams_before_pause(
            "rustc",
            "debug_stream.rs",
            "use std::io::Write;\nfn main() {\n    print!(\"before\\n\");\n    std::io::stdout().flush().unwrap();\n    println!(\"after\");\n}\n",
            5,
        );
    }

    #[test]
    fn python_runner_forces_utf8_output_when_interpreter_is_available() {
        #[cfg(target_os = "windows")]
        let python_available = Command::new("py")
            .args(["-3", "--version"])
            .output()
            .is_ok()
            || Command::new("python").arg("--version").output().is_ok();
        #[cfg(not(target_os = "windows"))]
        let python_available = Command::new("python3").arg("--version").output().is_ok()
            || Command::new("python").arg("--version").output().is_ok();

        if !python_available {
            return;
        }

        let temp = tempfile::tempdir().unwrap();
        let script = temp.path().join("unicode_output.pyw");
        fs::write(temp.path().join("message.txt"), "Python успешно запущен").unwrap();
        fs::write(
            &script,
            "from pathlib import Path\nprint(Path('message.txt').read_text(encoding='utf-8'))\n",
        )
        .unwrap();
        let output = run_source_file(&script).unwrap();

        assert!(output.success);
        assert!(output.stdout.contains("Python успешно запущен"));
        assert!(!output.stdout.contains('\u{fffd}'));
    }
}

#[cfg(test)]
mod audit_stream_regressions {
    use super::*;
    #[test]
    fn decoder_handles_every_split_and_invalid_eof() {
        let text = "Я🙂é\r\n";
        for split in 0..=text.len() {
            let mut decoder = Utf8Stream::default();
            let mut actual = decoder.push(&text.as_bytes()[..split]);
            actual.push_str(&decoder.push(&text.as_bytes()[split..]));
            actual.push_str(&decoder.finish());
            assert_eq!(actual, text);
        }
        let mut decoder = Utf8Stream::default();
        assert!(decoder.push(&[0xd0]).is_empty());
        assert_eq!(decoder.finish(), "\u{fffd}");
        assert!(decoder.finish().is_empty());
    }
    #[test]
    fn decoder_live_budget_is_finite_and_marked_once() {
        let mut decoder = Utf8Stream::default();
        let text = decoder.push(&vec![b'x'; CAPTURE_LIMIT + 1]);
        assert_eq!(text.len(), CAPTURE_LIMIT + TRUNCATED.len());
        assert!(text.ends_with(TRUNCATED));
        assert!(decoder.push(b"discarded").is_empty());
    }
    #[test]
    fn private_run_directory_cleans_up_and_is_private() {
        let path;
        {
            let directory = private_run_directory().unwrap();
            path = directory.path().to_owned();
            #[cfg(unix)]
            {
                use std::os::unix::fs::PermissionsExt;
                assert_eq!(
                    fs::metadata(&path).unwrap().permissions().mode() & 0o777,
                    0o700
                );
            }
            fs::write(path.join("artifact"), "temporary").unwrap();
        }
        assert!(!path.exists());
    }
}
