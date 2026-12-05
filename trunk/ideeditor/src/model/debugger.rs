//! FLTK-independent contracts and localhost transport for debugger hooks.
//!
//! A hook sends one UTF-8 line per pause: `PAUSED:<line>\t<locals-json>\n`.
//! Locals are JSON encoded by the Python wrapper; values are represented as
//! strings so arbitrary Python objects do not need a shared serializer.

use std::io::{self, Read, Write};
use std::net::{IpAddr, Ipv4Addr, SocketAddr, TcpListener, TcpStream};
use std::path::Path;

/// A command sent to a paused debug hook.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DebugCommand {
    Continue,
    Step,
    Stop,
}

impl DebugCommand {
    /// Return the wire command, without its trailing newline.
    pub const fn as_str(self) -> &'static str {
        match self {
            Self::Continue => "CONTINUE",
            Self::Step => "STEP",
            Self::Stop => "STOP",
        }
    }

    fn wire_bytes(self) -> &'static [u8] {
        match self {
            Self::Continue => b"CONTINUE\n",
            Self::Step => b"STEP\n",
            Self::Stop => b"STOP\n",
        }
    }
}

/// A pause reported by a debug hook.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DebugPause {
    /// One-based source line number.
    pub line: usize,
    /// Raw JSON object containing local names and stringified values.
    pub locals: String,
}

/// Parse one protocol message, with or without its terminating newline.
pub fn parse_pause_message(message: &str) -> io::Result<DebugPause> {
    let message = message.trim_end_matches(['\r', '\n']);
    let payload = message
        .strip_prefix("PAUSED:")
        .ok_or_else(|| io::Error::new(io::ErrorKind::InvalidData, "expected PAUSED message"))?;
    let (line, locals) = payload.split_once('\t').ok_or_else(|| {
        io::Error::new(
            io::ErrorKind::InvalidData,
            "PAUSED message is missing the locals separator",
        )
    })?;
    let line = line.parse::<usize>().map_err(|error| {
        io::Error::new(
            io::ErrorKind::InvalidData,
            format!("invalid pause line: {error}"),
        )
    })?;
    if line == 0 {
        return Err(io::Error::new(
            io::ErrorKind::InvalidData,
            "pause line numbers are one-based",
        ));
    }

    Ok(DebugPause {
        line,
        locals: locals.to_owned(),
    })
}

/// Nonblocking localhost listener for debugger hook connections.
pub struct DebugServer {
    listener: TcpListener,
    token: Option<String>,
}

impl DebugServer {
    /// Bind an ephemeral IPv4 localhost port.
    pub fn bind() -> io::Result<Self> {
        Self::bind_addr(SocketAddr::new(IpAddr::V4(Ipv4Addr::LOCALHOST), 0))
    }

    /// Bind a nonblocking listener. Non-loopback addresses are rejected.
    pub fn bind_addr(address: SocketAddr) -> io::Result<Self> {
        if !address.ip().is_loopback() {
            return Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                "debugger server must bind to a loopback address",
            ));
        }

        let listener = TcpListener::bind(address)?;
        listener.set_nonblocking(true)?;
        Ok(Self {
            listener,
            token: None,
        })
    }

    /// Production sessions authenticate the first line with 256 random bits.
    pub fn bind_authenticated() -> io::Result<Self> {
        let mut server = Self::bind()?;
        let mut bytes = [0u8; 32];
        getrandom::fill(&mut bytes).map_err(io::Error::other)?;
        server.token = Some(bytes.iter().map(|b| format!("{b:02x}")).collect());
        Ok(server)
    }

    pub fn session_token(&self) -> Option<&str> {
        self.token.as_deref()
    }

    /// Address the hook should connect to.
    pub fn local_addr(&self) -> io::Result<SocketAddr> {
        self.listener.local_addr()
    }

    /// Accept a hook if one is waiting; never waits for a connection.
    pub fn try_accept(&self) -> io::Result<Option<DebugConnection>> {
        match self.listener.accept() {
            Ok((stream, _)) => {
                stream.set_nonblocking(true)?;
                stream.set_nodelay(true)?;
                Ok(Some(DebugConnection {
                    stream,
                    input: Vec::new(),
                    output: Vec::new(),
                    output_offset: 0,
                    expected_token: self.token.clone(),
                    accepted_at: std::time::Instant::now(),
                    rejected: false,
                }))
            }
            Err(error) if error.kind() == io::ErrorKind::WouldBlock => Ok(None),
            Err(error) => Err(error),
        }
    }
}

/// A nonblocking connection to one debugger hook.
pub struct DebugConnection {
    stream: TcpStream,
    input: Vec<u8>,
    output: Vec<u8>,
    output_offset: usize,
    expected_token: Option<String>,
    accepted_at: std::time::Instant,
    rejected: bool,
}

impl DebugConnection {
    /// Read and parse the next complete pause line without waiting for data.
    /// Returns `None` when no complete message is available yet.
    pub fn try_recv_pause(&mut self) -> io::Result<Option<DebugPause>> {
        loop {
            if self.expected_token.is_some()
                && (self.accepted_at.elapsed() > std::time::Duration::from_secs(1))
            {
                return self.reject_authentication();
            }
            if let Some(newline) = self.input.iter().position(|byte| *byte == b'\n') {
                let line: Vec<u8> = self.input.drain(..=newline).collect();
                if let Some(token) = self.expected_token.as_deref() {
                    if line != format!("AUTH:{token}\n").as_bytes() {
                        return self.reject_authentication();
                    }
                    self.expected_token = None;
                    continue;
                }
                let message = std::str::from_utf8(&line).map_err(|error| {
                    io::Error::new(
                        io::ErrorKind::InvalidData,
                        format!("pause is not UTF-8: {error}"),
                    )
                })?;
                return parse_pause_message(message).map(Some);
            }

            if self.expected_token.is_some() && self.input.len() > 256 {
                return self.reject_authentication();
            }
            if self.input.len() > 1024 * 1024 {
                return Err(io::Error::new(
                    io::ErrorKind::InvalidData,
                    "debugger pause message exceeds 1 MiB",
                ));
            }

            let mut chunk = [0_u8; 4096];
            match self.stream.read(&mut chunk) {
                Ok(0) => {
                    if self.expected_token.is_some() {
                        return self.reject_authentication();
                    }
                    return Err(io::Error::new(
                        io::ErrorKind::UnexpectedEof,
                        "debugger hook disconnected",
                    ));
                }
                Ok(count) => self.input.extend_from_slice(&chunk[..count]),
                Err(error) if error.kind() == io::ErrorKind::WouldBlock => return Ok(None),
                Err(error) if error.kind() == io::ErrorKind::Interrupted => continue,
                Err(error) => return Err(error),
            }
        }
    }

    fn reject_authentication<T>(&mut self) -> io::Result<T> {
        self.rejected = true;
        Err(io::Error::new(
            io::ErrorKind::PermissionDenied,
            "debugger authentication failed",
        ))
    }

    pub fn is_rejected(&self) -> bool {
        self.rejected
    }

    /// Queue a command for the hook and attempt to write it immediately.
    /// A successful return means queued; call [`Self::flush_commands`] again
    /// if it returns `false` to finish a partial nonblocking write.
    pub fn send_command(&mut self, command: DebugCommand) -> io::Result<()> {
        self.output.extend_from_slice(command.wire_bytes());
        self.flush_commands().map(|_| ())
    }

    /// Flush queued command bytes. Returns `true` when the queue is empty.
    pub fn flush_commands(&mut self) -> io::Result<bool> {
        while self.output_offset < self.output.len() {
            match self.stream.write(&self.output[self.output_offset..]) {
                Ok(0) => {
                    return Err(io::Error::new(
                        io::ErrorKind::WriteZero,
                        "failed to send debugger command",
                    ));
                }
                Ok(count) => self.output_offset += count,
                Err(error) if error.kind() == io::ErrorKind::WouldBlock => return Ok(false),
                Err(error) if error.kind() == io::ErrorKind::Interrupted => continue,
                Err(error) => return Err(error),
            }
        }

        self.output.clear();
        self.output_offset = 0;
        Ok(true)
    }
}

/// Generate a Python `sys.settrace` wrapper for a source file.
///
/// The wrapper connects to `address`, pauses at the supplied one-based source
/// breakpoints and on each subsequent line after `STEP`, then waits for
/// `CONTINUE`, `STEP`, or `STOP`. It executes the source as `__main__`.
pub fn generate_python_wrapper(
    source_path: &Path,
    address: SocketAddr,
    breakpoints: &[usize],
) -> String {
    let source_path = source_path.to_string_lossy();
    let source_literal =
        serde_json::to_string(source_path.as_ref()).expect("serializing a source path cannot fail");
    let host_literal = serde_json::to_string(&address.ip().to_string())
        .expect("serializing an IP address cannot fail");
    let breakpoints_literal = serde_json::to_string(breakpoints)
        .expect("serializing breakpoint line numbers cannot fail");

    format!(
        r#"import json
import os
import socket
import sys

_SOURCE_PATH = {source_literal}
_BREAKPOINTS = set({breakpoints_literal})
_STEPPING = False
_CONNECTION = socket.create_connection(({host_literal}, {port}))
_TOKEN = os.environ.pop("IDEEDITOR_DEBUG_TOKEN", "")
if _TOKEN:
    _CONNECTION.sendall(("AUTH:" + _TOKEN + "\n").encode("ascii"))
_READER = _CONNECTION.makefile("rb")


def _safe_repr(value):
    try:
        return repr(value)
    except BaseException:
        return "<unprintable>"


def _trace(frame, event, arg):
    global _STEPPING
    if event != "line" or frame.f_code.co_filename != _SOURCE_PATH:
        return _trace
    if frame.f_lineno not in _BREAKPOINTS and not _STEPPING:
        return _trace

    sys.stdout.flush()
    sys.stderr.flush()
    locals_json = json.dumps(
        {{str(name): _safe_repr(value) for name, value in frame.f_locals.items()}},
        ensure_ascii=False,
    )
    message = "PAUSED:" + str(frame.f_lineno) + "\t" + locals_json + "\n"
    _CONNECTION.sendall(message.encode("utf-8"))

    while True:
        command = _READER.readline()
        if not command:
            raise SystemExit(0)
        command = command.decode("utf-8").strip()
        if command == "CONTINUE":
            _STEPPING = False
            break
        if command == "STEP":
            _STEPPING = True
            break
        if command == "STOP":
            raise SystemExit(0)
    return _trace


try:
    sys.path.insert(0, os.path.dirname(_SOURCE_PATH))
    sys.settrace(_trace)
    with open(_SOURCE_PATH, "r", encoding="utf-8") as _source_file:
        _source = _source_file.read()
    exec(compile(_source, _SOURCE_PATH, "exec"), {{"__name__": "__main__", "__file__": _SOURCE_PATH}})
finally:
    sys.settrace(None)
    _READER.close()
    _CONNECTION.close()
"#,
        source_literal = source_literal,
        breakpoints_literal = breakpoints_literal,
        host_literal = host_literal,
        port = address.port(),
    )
}

/// Error returned when a source breakpoint cannot be instrumented safely.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct InstrumentationError {
    message: String,
}

impl InstrumentationError {
    fn new(message: impl Into<String>) -> Self {
        Self {
            message: message.into(),
        }
    }
}

impl std::fmt::Display for InstrumentationError {
    fn fmt(&self, formatter: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        formatter.write_str(&self.message)
    }
}

impl std::error::Error for InstrumentationError {}

/// Instrument safe C or C++ statement lines with cooperative debugger calls.
///
/// The original source is not modified. Calls are inserted on the breakpoint
/// line itself, so its physical line count is unchanged. The generated prefix
/// connects to the IPv4 localhost protocol and restores the original filename
/// and line numbering with `#line`. Windows builds require linking `ws2_32`.
pub fn generate_c_cpp_instrumented_source(
    source: &str,
    source_name: &str,
    address: SocketAddr,
    breakpoints: &[usize],
) -> Result<String, InstrumentationError> {
    validate_address(address)?;
    let line_starts = source_line_starts(source);
    let masked = mask_source(source, false);
    let in_function = c_function_lines(&masked);
    let placements = validate_breakpoints(
        source,
        &masked,
        &line_starts,
        breakpoints,
        &in_function,
        false,
    )?;
    let instrumented = insert_calls(source, &line_starts, &placements);
    let file_literal = source_name
        .replace('\\', "\\\\")
        .replace('"', "\\\"")
        .replace('\n', "\\n")
        .replace('\r', "\\r");
    let prefix = format!(
        r#"/* Generated cooperative debugger hook. Windows: link ws2_32. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#ifndef _WINSOCK_DEPRECATED_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
static SOCKET __ide_socket = INVALID_SOCKET;
static int __ide_connect(void) {{
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return 0;
    __ide_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (__ide_socket == INVALID_SOCKET) return 0;
    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons({port});
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return connect(__ide_socket, (struct sockaddr *)&address, sizeof(address)) == 0;
}}
static int __ide_send(const char *data, int length) {{ return send(__ide_socket, data, length, 0); }}
static int __ide_recv(char *data, int length) {{ return recv(__ide_socket, data, length, 0); }}
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
static int __ide_socket = -1;
static int __ide_connect(void) {{
    __ide_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (__ide_socket < 0) return 0;
    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons({port});
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return connect(__ide_socket, (struct sockaddr *)&address, sizeof(address)) == 0;
}}
static int __ide_send(const char *data, int length) {{ return (int)send(__ide_socket, data, (size_t)length, 0); }}
static int __ide_recv(char *data, int length) {{ return (int)recv(__ide_socket, data, (size_t)length, 0); }}
#endif
static void __ide_bp(int line) {{
    static int connected = 0;
    static int __ide_step_next = 0;
    /* Each injected call is a user breakpoint; consume a requested one-shot step. */
    if (__ide_step_next) __ide_step_next = 0;
    if (!connected) {{
        if (!__ide_connect()) {{ fprintf(stderr, "debugger connection failed\n"); exit(2); }}
        const char *token = getenv("IDEEDITOR_DEBUG_TOKEN");
        if (token) {{
            char auth[96];
            int auth_len = snprintf(auth, sizeof(auth), "AUTH:%s\n", token);
            if (auth_len < 0 || auth_len >= (int)sizeof(auth)) exit(2);
            int auth_sent = 0;
            while (auth_sent < auth_len) {{
                int count = __ide_send(auth + auth_sent, auth_len - auth_sent);
                if (count <= 0) exit(2);
                auth_sent += count;
            }}
        }}
        connected = 1;
    }}
    fflush(stdout);
    fflush(stderr);
    char message[80];
    int length = snprintf(message, sizeof(message), "PAUSED:%d\t{{}}\n", line);
    int sent = 0;
    while (sent < length) {{ int n = __ide_send(message + sent, length - sent); if (n <= 0) exit(2); sent += n; }}
    char command[32];
    int used = 0;
    while (used < (int)sizeof(command) - 1) {{
        char ch;
        if (__ide_recv(&ch, 1) <= 0) exit(0);
        if (ch == '\n') break;
        if (ch != '\r') command[used++] = ch;
    }}
    command[used] = 0;
    if (strcmp(command, "STOP") == 0) exit(0);
    __ide_step_next = strcmp(command, "STEP") == 0;
}}
#line 1 "{file_literal}"
"#,
        port = address.port(),
        file_literal = file_literal,
    );
    Ok(format!("{prefix}{instrumented}"))
}

/// Instrument safe standalone statement lines in a standalone Rust source.
///
/// The transformed source keeps each instrumented line on its original
/// physical line and appends a `std`-only hook. The helper connects lazily to
/// the supplied localhost port; `CONTINUE` and `STEP` resume at the next
/// injected breakpoint, while `STOP` exits the process.
pub fn generate_rust_instrumented_source(
    source: &str,
    address: SocketAddr,
    breakpoints: &[usize],
) -> Result<String, InstrumentationError> {
    validate_address(address)?;
    let line_starts = source_line_starts(source);
    let masked = mask_source(source, true);
    let in_function = rust_function_lines(&masked);
    let placements = validate_breakpoints(
        source,
        &masked,
        &line_starts,
        breakpoints,
        &in_function,
        true,
    )?;
    let instrumented = insert_calls(source, &line_starts, &placements);
    let helper = format!(
        r#"

#[allow(dead_code)]
fn __ide_bp(line: usize) {{
    use std::io::{{Read, Write}};
    use std::net::TcpStream;
    use std::sync::{{atomic::{{AtomicBool, Ordering}}, Mutex, OnceLock}};
    static CONNECTION: OnceLock<Mutex<TcpStream>> = OnceLock::new();
    static STEP_NEXT: AtomicBool = AtomicBool::new(false);
    // Every injected call is a user breakpoint; consume one-shot STEP here.
    let _is_step = STEP_NEXT.swap(false, Ordering::SeqCst);
    let connection = CONNECTION.get_or_init(|| {{
        let mut stream = TcpStream::connect(("127.0.0.1", {port})).expect("debugger connection failed");
        if let Ok(token) = std::env::var("IDEEDITOR_DEBUG_TOKEN") {{
            writeln!(stream, "AUTH:{{}}", token).expect("debugger authentication send failed");
            stream.flush().expect("debugger authentication flush failed");
        }}
        Mutex::new(stream)
    }});
    let mut stream = connection.lock().expect("debugger connection lock poisoned");
    let _ = std::io::stdout().flush();
    let _ = std::io::stderr().flush();
    writeln!(stream, "PAUSED:{{}}\t{{{{}}}}", line).expect("debugger send failed");
    stream.flush().expect("debugger flush failed");
    let mut command = Vec::new();
    loop {{
        let mut byte = [0u8; 1];
        if stream.read_exact(&mut byte).is_err() {{ std::process::exit(0); }}
        if byte[0] == b'\n' {{ break; }}
        if byte[0] != b'\r' {{ command.push(byte[0]); }}
    }}
    match command.as_slice() {{
        b"CONTINUE" => STEP_NEXT.store(false, Ordering::SeqCst),
        b"STEP" => STEP_NEXT.store(true, Ordering::SeqCst),
        b"STOP" => std::process::exit(0),
        _ => (),
    }}
}}
"#,
        port = address.port(),
    );
    Ok(format!("{instrumented}{helper}"))
}

fn validate_address(address: SocketAddr) -> Result<(), InstrumentationError> {
    if !address.ip().is_loopback() || !address.is_ipv4() {
        return Err(InstrumentationError::new(
            "instrumentation requires an IPv4 localhost debugger address",
        ));
    }
    Ok(())
}

fn source_line_starts(source: &str) -> Vec<usize> {
    let mut starts = vec![0];
    for (index, byte) in source.bytes().enumerate() {
        if byte == b'\n' && index + 1 < source.len() {
            starts.push(index + 1);
        }
    }
    if source.is_empty() {
        starts.clear();
    }
    starts
}

/// Replace comments and literals with spaces while retaining byte positions
/// and newlines. This keeps brace/placement analysis independent of text that
/// merely looks like syntax.
fn mask_source(source: &str, rust: bool) -> String {
    let mut masker = SourceMasker::new(source.as_bytes().to_vec(), rust);
    masker.run();
    // Replacing ASCII bytes never invalidates UTF-8.
    String::from_utf8(masker.bytes).expect("masked source remains UTF-8")
}

struct SourceMasker {
    bytes: Vec<u8>,
    index: usize,
    rust: bool,
    block_depth: usize,
    quote: u8,
    escaped: bool,
    raw_end: Option<Vec<u8>>,
}

impl SourceMasker {
    fn new(bytes: Vec<u8>, rust: bool) -> Self {
        Self {
            bytes,
            index: 0,
            rust,
            block_depth: 0,
            quote: 0,
            escaped: false,
            raw_end: None,
        }
    }

    fn run(&mut self) {
        while self.index < self.bytes.len() {
            if self.step_active_state() {
                continue;
            }
            if !self.step_open_construct() {
                self.index += 1;
            }
        }
    }

    fn step_active_state(&mut self) -> bool {
        if self.raw_end.is_some() {
            self.step_raw_string();
            return true;
        }
        if self.quote != 0 {
            self.step_quoted_literal();
            return true;
        }
        if self.block_depth > 0 {
            self.step_block_comment();
            return true;
        }
        false
    }

    fn step_raw_string(&mut self) {
        let Some(end) = self.raw_end.as_deref() else {
            return;
        };
        if self.bytes[self.index..].starts_with(end) {
            let len = end.len();
            self.blank_range(self.index, self.index + len);
            self.index += len;
            self.raw_end = None;
        } else {
            self.blank_at(self.index);
            self.index += 1;
        }
    }

    fn step_quoted_literal(&mut self) {
        let current = self.bytes[self.index];
        self.blank_at(self.index);
        self.index += 1;
        if self.escaped {
            self.escaped = false;
        } else if current == b'\\' {
            self.escaped = true;
        } else if current == self.quote {
            self.quote = 0;
        }
    }

    fn step_block_comment(&mut self) {
        if self.bytes[self.index..].starts_with(b"/*") {
            if self.rust {
                self.block_depth += 1;
            }
            self.blank_range(self.index, self.index + 2);
            self.index += 2;
        } else if self.bytes[self.index..].starts_with(b"*/") {
            self.block_depth -= 1;
            self.blank_range(self.index, self.index + 2);
            self.index += 2;
        } else {
            self.blank_at(self.index);
            self.index += 1;
        }
    }

    fn step_open_construct(&mut self) -> bool {
        if self.bytes[self.index..].starts_with(b"//") {
            while self.index < self.bytes.len() && self.bytes[self.index] != b'\n' {
                self.bytes[self.index] = b' ';
                self.index += 1;
            }
            return true;
        }
        if self.bytes[self.index..].starts_with(b"/*") {
            self.block_depth = 1;
            self.blank_range(self.index, self.index + 2);
            self.index += 2;
            return true;
        }
        if self.try_open_raw_string() {
            return true;
        }
        self.try_open_quote()
    }

    fn try_open_raw_string(&mut self) -> bool {
        if self.rust {
            return self.try_open_rust_raw_string();
        }
        self.try_open_cpp_raw_string()
    }

    fn try_open_rust_raw_string(&mut self) -> bool {
        let start = if self.bytes[self.index..].starts_with(b"br") {
            self.index + 1
        } else if self.bytes[self.index..].starts_with(b"r") {
            self.index
        } else {
            return false;
        };
        let mut cursor = start + 1;
        while cursor < self.bytes.len() && self.bytes[cursor] == b'#' {
            cursor += 1;
        }
        if cursor >= self.bytes.len() || self.bytes[cursor] != b'"' {
            return false;
        }
        let hashes = cursor - start - 1;
        let mut end = vec![b'"'];
        end.extend(std::iter::repeat_n(b'#', hashes));
        self.blank_range(self.index, cursor + 1);
        self.index = cursor + 1;
        self.raw_end = Some(end);
        true
    }

    fn try_open_cpp_raw_string(&mut self) -> bool {
        if !self.bytes[self.index..].starts_with(b"R\"") {
            return false;
        }
        let Some(open) = self.bytes[self.index + 2..]
            .iter()
            .position(|byte| *byte == b'(')
        else {
            return false;
        };
        let delimiter = &self.bytes[self.index + 2..self.index + 2 + open];
        let mut end = vec![b')'];
        end.extend_from_slice(delimiter);
        end.push(b'"');
        let raw_start_end = self.index + 3 + open;
        self.blank_range(self.index, raw_start_end);
        self.index = raw_start_end;
        self.raw_end = Some(end);
        true
    }

    fn try_open_quote(&mut self) -> bool {
        let byte = self.bytes[self.index];
        if byte == b'"' || (byte == b'\'' && self.is_char_literal_start()) {
            self.quote = byte;
            self.bytes[self.index] = b' ';
            self.index += 1;
            return true;
        }
        false
    }

    fn is_char_literal_start(&self) -> bool {
        if !self.rust {
            return true;
        }
        // Rust lifetimes (for example 'a) are not character literals.
        let end = if self.bytes.get(self.index + 1) == Some(&b'\\') {
            self.index + 3
        } else {
            self.index + 2
        };
        self.bytes.get(end) == Some(&b'\'')
    }

    fn blank_at(&mut self, pos: usize) {
        if self.bytes[pos] != b'\n' && self.bytes[pos] != b'\r' {
            self.bytes[pos] = b' ';
        }
    }

    fn blank_range(&mut self, start: usize, end: usize) {
        for byte in &mut self.bytes[start..end] {
            if *byte != b'\n' && *byte != b'\r' {
                *byte = b' ';
            }
        }
    }
}

fn c_function_lines(masked: &str) -> Vec<bool> {
    brace_function_lines(masked, false)
}

fn rust_function_lines(masked: &str) -> Vec<bool> {
    brace_function_lines(masked, true)
}

fn brace_function_lines(masked: &str, rust: bool) -> Vec<bool> {
    let lines: Vec<&str> = masked.split_terminator('\n').collect();
    let mut result = vec![false; lines.len() + usize::from(masked.ends_with('\n'))];
    let mut stack: Vec<bool> = Vec::new();
    let mut prior = String::new();
    for (line_index, line) in lines.iter().enumerate() {
        result[line_index] = stack.iter().any(|inside| *inside);
        for ch in line.chars() {
            match ch {
                '{' => {
                    let segment = prior.rsplit(['{', '}', ';']).next().unwrap_or("");
                    let header = if rust {
                        segment.split_whitespace().any(|word| word == "fn")
                    } else {
                        looks_like_c_function(segment)
                    };
                    stack.push(stack.iter().any(|inside| *inside) || header);
                    prior.push(ch);
                }
                '}' => {
                    stack.pop();
                    prior.push(ch);
                }
                _ => prior.push(ch),
            }
        }
        prior.push('\n');
    }
    result
}

fn looks_like_c_function(header: &str) -> bool {
    let header = header.trim();
    if header.contains('=') || header.contains(';') || header.starts_with('#') {
        return false;
    }
    let Some(close) = header.rfind(')') else {
        return false;
    };
    let Some(open) = header[..close].rfind('(') else {
        return false;
    };
    let before = header[..open].trim_end();
    let name = before.split_whitespace().last().unwrap_or("");
    !name.is_empty()
        && name
            .chars()
            .any(|ch| ch.is_ascii_alphanumeric() || ch == '_')
        && !["if", "for", "while", "switch", "catch", "sizeof"]
            .contains(&name.trim_start_matches('*'))
}

fn validate_breakpoints(
    source: &str,
    masked: &str,
    line_starts: &[usize],
    breakpoints: &[usize],
    in_function: &[bool],
    rust: bool,
) -> Result<Vec<(usize, usize)>, InstrumentationError> {
    let source_lines: Vec<&str> = source.lines().collect();
    let masked_lines: Vec<&str> = masked.lines().collect();
    let mut placements = Vec::new();
    let mut unique = std::collections::BTreeSet::new();
    for &line_number in breakpoints {
        if !unique.insert(line_number) {
            continue;
        }
        if line_number == 0 || line_number > source_lines.len() {
            return Err(InstrumentationError::new(format!(
                "breakpoint line {line_number} is outside the source (valid lines: 1..={})",
                source_lines.len()
            )));
        }
        let index = line_number - 1;
        let code = masked_lines.get(index).copied().unwrap_or("");
        let trimmed = code.trim();
        let line_start = line_starts[index];
        if !in_function.get(index).copied().unwrap_or(false) {
            return Err(unsupported_line(line_number, "not inside a function body"));
        }
        let lower = trimmed.to_ascii_lowercase();
        let is_preprocessor = trimmed.starts_with('#');
        let is_control = [
            "if ", "if(", "else", "for ", "for(", "while ", "while(", "switch ", "switch(",
            "match ", "loop", "do", "return", "break", "continue", "goto", "case ", "default:",
        ]
        .iter()
        .any(|keyword| lower.starts_with(keyword));
        let is_label = !rust
            && trimmed.split_once(':').is_some_and(|(before, after)| {
                !before.is_empty()
                    && before
                        .chars()
                        .all(|ch| ch.is_ascii_alphanumeric() || ch == '_')
                    && !after.starts_with(':')
            });
        let safe_end = trimmed.ends_with(';');
        let has_structure = trimmed.contains('{') || trimmed.contains('}') || trimmed.contains(':');
        let previous_continuation = index > 0 && {
            let previous = masked_lines[..index]
                .iter()
                .rev()
                .find(|line| !line.trim().is_empty())
                .copied()
                .unwrap_or("")
                .trim_end();
            !previous.ends_with([';', '{', '}'])
        };
        let statement_starts = trimmed.chars().next().is_some_and(|ch| {
            ch.is_ascii_alphabetic()
                || ch == '_'
                || ch == '*'
                || ch == '&'
                || ch == '('
                || ch == '['
        });
        let delimiter_depth = delimiter_depth_at_line(masked, line_start);
        if trimmed.is_empty()
            || is_preprocessor
            || is_control
            || is_label
            || !safe_end
            || has_structure
            || !statement_starts
            || previous_continuation
            || delimiter_depth != (0, 0)
        {
            return Err(unsupported_line(
                line_number,
                "only safe standalone statement lines inside function bodies are supported",
            ));
        }
        placements.push((line_start, line_number));
    }
    placements.sort_unstable_by_key(|(start, _)| *start);
    Ok(placements)
}

fn unsupported_line(line: usize, reason: &str) -> InstrumentationError {
    InstrumentationError::new(format!(
        "cannot instrument breakpoint line {line}: {reason}"
    ))
}

fn delimiter_depth_at_line(masked: &str, line_start: usize) -> (i32, i32) {
    let mut parens = 0;
    let mut brackets = 0;
    for byte in masked.as_bytes().iter().take(line_start) {
        match byte {
            b'(' => parens += 1,
            b')' => parens -= 1,
            b'[' => brackets += 1,
            b']' => brackets -= 1,
            _ => (),
        }
    }
    (parens, brackets)
}

fn insert_calls(source: &str, line_starts: &[usize], placements: &[(usize, usize)]) -> String {
    let mut output = String::with_capacity(source.len() + placements.len() * 24);
    let mut cursor = 0;
    let mut placement_index = 0;
    for (line_index, &line_start) in line_starts.iter().enumerate() {
        let next_start = line_starts
            .get(line_index + 1)
            .copied()
            .unwrap_or(source.len());
        output.push_str(&source[cursor..line_start]);
        let line = &source[line_start..next_start];
        if placements
            .get(placement_index)
            .is_some_and(|(start, _)| *start == line_start)
        {
            let (indent_len, _) = line
                .char_indices()
                .find(|(_, ch)| !ch.is_whitespace())
                .unwrap_or((line.len(), ' '));
            let (_, number) = placements[placement_index];
            output.push_str(&line[..indent_len]);
            output.push_str(&format!("__ide_bp({number}); "));
            output.push_str(&line[indent_len..]);
            placement_index += 1;
        } else {
            output.push_str(line);
        }
        cursor = next_start;
    }
    output
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::net::TcpStream;

    #[test]
    fn parses_pause_with_json_locals() {
        let pause = parse_pause_message("PAUSED:27\t{\"count\":\"3\"}\r\n").unwrap();
        assert_eq!(pause.line, 27);
        assert_eq!(pause.locals, "{\"count\":\"3\"}");
    }

    #[test]
    fn rejects_malformed_pause_messages() {
        for message in [
            "RUNNING:2\t{}",
            "PAUSED:2",
            "PAUSED:zero\t{}",
            "PAUSED:0\t{}",
        ] {
            assert_eq!(
                parse_pause_message(message).unwrap_err().kind(),
                io::ErrorKind::InvalidData
            );
        }
    }

    #[test]
    fn listener_is_nonblocking_and_hook_protocol_round_trips() {
        let server = DebugServer::bind().unwrap();
        assert!(server.try_accept().unwrap().is_none());

        let mut hook = TcpStream::connect(server.local_addr().unwrap()).unwrap();
        let mut connection = server.try_accept().unwrap().unwrap();
        hook.write_all(b"PAUSED:4\t{}\n").unwrap();
        assert_eq!(
            connection.try_recv_pause().unwrap(),
            Some(DebugPause {
                line: 4,
                locals: "{}".to_owned(),
            })
        );

        connection.send_command(DebugCommand::Step).unwrap();
        let mut command = [0; 5];
        hook.read_exact(&mut command).unwrap();
        assert_eq!(&command, b"STEP\n");
    }

    #[test]
    fn native_generators_preserve_source_lines_and_input() {
        let address = SocketAddr::new(IpAddr::V4(Ipv4Addr::LOCALHOST), 4321);
        let c_source = "int main() {\n    int value = 1;\n    value++;\n}\n";
        let c_original = c_source.to_owned();
        let c_output =
            generate_c_cpp_instrumented_source(c_source, "example.cpp", address, &[2, 3]).unwrap();
        let c_user_source = c_output.split_once("#line 1 \"example.cpp\"\n").unwrap().1;
        assert_eq!(
            c_user_source.matches('\n').count(),
            c_source.matches('\n').count()
        );
        assert!(c_user_source.contains("__ide_bp(2); int value = 1;"));
        assert!(c_user_source.contains("__ide_bp(3); value++;"));
        assert!(c_output.contains("#include <winsock2.h>"));
        assert!(c_output.contains("ws2_32"));
        assert_eq!(c_source, c_original);

        let rust_source = "fn main() {\n    let value = 1;\n    println!(\"{value}\");\n}\n";
        let rust_original = rust_source.to_owned();
        let rust_output = generate_rust_instrumented_source(rust_source, address, &[2, 3]).unwrap();
        let rust_user_source = rust_output.split_once("\n\n#[allow(dead_code)]").unwrap().0;
        assert_eq!(
            rust_user_source.matches('\n').count(),
            rust_source.matches('\n').count()
        );
        assert!(rust_user_source.contains("__ide_bp(2); let value = 1;"));
        assert!(rust_user_source.contains("__ide_bp(3); println!"));
        assert!(rust_output.contains("std::net::TcpStream"));
        assert!(rust_output.contains("STEP_NEXT.store(true"));
        assert_eq!(rust_source, rust_original);
    }

    #[test]
    fn native_generators_reject_unsafe_breakpoint_placements() {
        let address = SocketAddr::new(IpAddr::V4(Ipv4Addr::LOCALHOST), 4321);
        let c_source = "int main() {\n    if (true) {\n        work();\n    }\n}\n";
        let error =
            generate_c_cpp_instrumented_source(c_source, "bad.c", address, &[2]).unwrap_err();
        assert!(error.to_string().contains("line 2"));
        assert!(error.to_string().contains("standalone statement"));
        assert!(generate_c_cpp_instrumented_source(c_source, "bad.c", address, &[8]).is_err());
        let continued = "int main() {\n    auto result =\n        work();\n}\n";
        assert!(
            generate_c_cpp_instrumented_source(continued, "continued.cpp", address, &[3]).is_err()
        );

        let rust_source = "fn main() {\n    if true {\n        work();\n    }\n}\n";
        let error = generate_rust_instrumented_source(rust_source, address, &[2]).unwrap_err();
        assert!(error.to_string().contains("line 2"));
    }

    #[test]
    fn wrapper_contains_tracing_and_control_protocol() {
        let address = SocketAddr::new(IpAddr::V4(Ipv4Addr::LOCALHOST), 4321);
        let wrapper = generate_python_wrapper(Path::new("program.py"), address, &[2, 8]);
        assert!(wrapper.contains("sys.settrace(_trace)"));
        assert!(wrapper.contains("_BREAKPOINTS = set([2,8])"));
        assert!(wrapper.contains("PAUSED:"));
        assert!(wrapper.contains("CONTINUE"));
        assert!(wrapper.contains("STEP"));
        assert!(wrapper.contains("STOP"));
        assert!(wrapper.contains("sys.stdout.flush()"));
        assert!(wrapper.contains("sys.stderr.flush()"));
    }
}
