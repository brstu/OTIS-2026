//! Regression contracts from the independent audit. Assertions describe correct behavior.
use ideeditor::model::{
    document::Document,
    formatter::format_with_profile,
    history::TextEditCommand,
    lexer::{TokenCategory, highlight_with_profile, highlight_with_profile_cancellable},
    lexer_config::{LexerConfig, LexerProfile, LexerRegex, LexerRegexRule},
    style_config::EditorStyleConfig,
    text_ops::{normalize_to_lf, normalized_position},
};
use std::{
    fs,
    path::Path,
    time::{Duration, Instant},
};

fn custom(name: &str) -> LexerProfile {
    LexerProfile {
        name: name.into(),
        id: name.to_lowercase(),
        ..Default::default()
    }
}

#[test]
fn exported_profile_imports_without_becoming_default_registry() {
    let profile = custom("Мой профиль");
    let json = profile.to_json().unwrap();
    assert!(LexerConfig::from_json(&json).is_err());
    let mut config = LexerConfig::default();
    let index = config.import_text(&json).unwrap();
    assert_eq!(config.profiles[index].name, profile.name);
    assert_eq!(config.profiles[index].id, profile.id);
    assert!(!config.get(&profile.name).unwrap().builtin);
}

#[test]
fn failed_registry_import_is_transactional() {
    let mut target = LexerConfig::default();
    let before = target.clone();
    let mut changed_builtin = target.get("Rust").unwrap().clone();
    changed_builtin.keywords.push("incompatible".into());
    let raw = serde_json::json!({"profiles": [custom("MustNotLeak"), changed_builtin]}).to_string();
    assert!(target.import_text(&raw).is_err());
    assert_eq!(target, before);
}

#[test]
fn foreign_empty_and_malformed_json_are_not_successful_imports() {
    let mut config = LexerConfig::default();
    for raw in [
        "{}",
        "[]",
        "{\"profiles\":[]}",
        "{\"unrelated\":42}",
        "not json",
    ] {
        let before = config.clone();
        assert!(config.import_text(raw).is_err(), "accepted {raw}");
        assert_eq!(config, before);
    }
}

#[test]
fn cpp_raw_literal_payload_and_escaped_quotes_are_preserved() {
    let config = LexerConfig::default();
    let cpp = config.get("C++").unwrap();
    for prefix in ["R", "u8R", "uR", "UR", "LR"] {
        let source = format!(
            "int main() {{\n    const auto s = {prefix}\"tag(first\n  important spaces  \nlast)tag\";\n}}\n"
        );
        let result = format_with_profile(&source, cpp);
        assert!(
            result.contains("first\n  important spaces  \nlast"),
            "{result:?}"
        );
        let styles = highlight_with_profile(&source, cpp);
        let payload = source.find("important").unwrap();
        assert_eq!(styles.as_bytes()[payload], b'D');
        assert_eq!(styles.len(), source.len());
    }
    let source = r#"const char *s = "quote: \" // data";"#;
    let styles = highlight_with_profile(source, cpp);
    assert_eq!(styles.as_bytes()[source.find("//").unwrap()], b'D');
}

#[test]
fn cpp_block_indentation_is_used_and_formatting_is_idempotent() {
    let config = LexerConfig::default();
    let cpp = config.get("C++").unwrap();
    let source = "int main() {\nreturn 0;\n}\n";
    let result = format_with_profile(source, cpp);
    assert_eq!(result, "int main() {\n    return 0;\n}\n");
    assert_eq!(format_with_profile(&result, cpp), result);
}

#[test]
fn python_is_case_sensitive_and_quote_forms_mask_comments() {
    let config = LexerConfig::default();
    let python = config.get("Python").unwrap();
    assert!(python.case_sensitive);
    let source = "IF = 1\nif True:\n    s = 'hello # not comment'\n    s = r\"# raw\"\n    s = '''first\n# text\nlast'''\n";
    let styles = highlight_with_profile(source, python);
    assert_eq!(&styles[..2], "AA");
    assert_eq!(&styles[source.find("if True").unwrap()..][..2], "BB");
    for (index, _) in source.match_indices('#') {
        assert_eq!(styles.as_bytes()[index], b'D', "unmasked # at {index}");
    }
}

#[test]
fn plain_text_has_no_implicit_string_grammar() {
    let config = LexerConfig::default();
    let profile = config.get("Plain Text").unwrap();
    let source = "\"hello\" 'мир' # 123";
    assert_eq!(
        highlight_with_profile(source, profile),
        "A".repeat(source.len())
    );
}

#[test]
fn rust_word_overrides_work_without_losing_raw_strings_and_nested_comments() {
    let mut profile = LexerConfig::default().get("Rust").unwrap().clone();
    profile.keywords.push("audit_keyword".into());
    profile.keywords.retain(|word| word != "fn");
    let source = "audit_keyword fn r###\"audit_keyword\"### /* one /* audit_keyword */ end */";
    let styles = highlight_with_profile(source, &profile);
    assert!(styles[..13].bytes().all(|b| b == b'B'));
    assert_eq!(&styles[14..16], "AA");
    assert_eq!(
        styles.as_bytes()[source.rfind("audit_keyword").unwrap()],
        b'F'
    );
    assert_eq!(
        styles.as_bytes()[source.find("\"audit_keyword").unwrap() + 1],
        b'D'
    );
}

#[test]
fn rust_unsupported_structural_edits_are_reported_not_silently_accepted() {
    let mut profile = LexerConfig::default().get("Rust").unwrap().clone();
    profile.line_comments.push("REM".into());
    assert!(
        profile
            .validate()
            .unwrap_err()
            .contains("специализированную")
    );
}

#[test]
fn regex_rules_match_only_at_current_cursor_and_can_be_cancelled() {
    let mut profile = custom("Regex");
    profile.regex = LexerRegex {
        custom: vec![LexerRegexRule {
            pattern: "Z".into(),
            category: TokenCategory::Keyword,
            ..Default::default()
        }],
        ..Default::default()
    };
    let source = format!("{}Z", ".".repeat(80_000));
    let styles = highlight_with_profile(&source, &profile);
    assert!(styles[..80_000].bytes().all(|b| b == b'A'));
    assert_eq!(styles.as_bytes()[80_000], b'B');
    assert!(highlight_with_profile_cancellable(&source, &profile, &|| true).is_none());
}

#[test]
fn c_source_uses_c_family_profile_not_plain_text() {
    let config = LexerConfig::default();
    let profile = config
        .profile_for_path(Path::new("program.c"), None)
        .unwrap();
    assert_eq!(profile.id, "cpp");
    assert_eq!(&highlight_with_profile("int value;", &profile)[..3], "BBB");
}

#[test]
fn canonical_offsets_and_minimal_commands_are_utf8_safe() {
    let raw = "я\r\n🙂\r\nX";
    let normalized = normalize_to_lf(raw);
    for (position, _) in raw.char_indices().chain(std::iter::once((raw.len(), '\0'))) {
        let mapped = normalized_position(raw, position);
        assert!(normalized.is_char_boundary(mapped));
        assert_eq!(mapped, normalize_to_lf(&raw[..position]).len());
    }
    for (before, after) in [("я🙂А", "я😀Б"), ("", "🙂"), ("🙂", ""), ("я\nX", "я\n🙂X")]
    {
        let command = TextEditCommand::between(before, after, 0, after.len() as i32);
        let mut text = before.to_string();
        command.apply(&mut text).unwrap();
        assert_eq!(text, after);
        command.undo(&mut text).unwrap();
        assert_eq!(text, before);
    }
}

#[test]
fn external_change_blocks_save_and_explicit_confirmation_rebases_only_that_version() {
    let directory = tempfile::tempdir().unwrap();
    let path = directory.path().join("document.txt");
    fs::write(&path, "original").unwrap();
    let mut doc = Document::open_from_path(1, &path).unwrap();
    doc.update_text("editor".into());
    fs::write(&path, "external").unwrap();
    assert!(doc.has_external_change(&path).unwrap());
    assert!(doc.save().is_err());
    assert_eq!(fs::read_to_string(&path).unwrap(), "external");
    assert!(doc.is_dirty);
    doc.acknowledge_external_version().unwrap();
    fs::write(&path, "changed again").unwrap();
    assert!(doc.save().is_err());
    doc.acknowledge_external_version().unwrap();
    doc.save().unwrap();
    assert_eq!(fs::read_to_string(&path).unwrap(), "editor");
    assert!(!doc.is_dirty);
}

#[test]
fn external_delete_is_not_silently_recreated() {
    let directory = tempfile::tempdir().unwrap();
    let path = directory.path().join("document.txt");
    fs::write(&path, "original").unwrap();
    let mut doc = Document::open_from_path(1, &path).unwrap();
    doc.update_text("editor".into());
    fs::remove_file(&path).unwrap();
    assert!(doc.save().is_err());
    assert!(!path.exists());
}

#[test]
fn original_mixed_line_endings_do_not_trigger_false_external_conflict() {
    let directory = tempfile::tempdir().unwrap();
    let path = directory.path().join("mixed.txt");
    fs::write(&path, "a\r\nb\nc\r\n").unwrap();
    let mut doc = Document::open_from_path(1, &path).unwrap();
    assert!(!doc.has_external_change(&path).unwrap());
    doc.save().unwrap();
    assert!(!doc.has_external_change(&path).unwrap());
}

#[test]
fn malformed_config_is_backed_up_and_reported() {
    let directory = tempfile::tempdir().unwrap();
    let path = directory.path().join("styles.json");
    fs::write(&path, "invalid JSON").unwrap();
    let (_, warning) = EditorStyleConfig::load_with_warning(&path);
    assert!(warning.unwrap().contains("Исходник сохранён"));
    let backup = fs::read_dir(directory.path())
        .unwrap()
        .filter_map(Result::ok)
        .find(|entry| entry.file_name().to_string_lossy().contains(".invalid-"))
        .unwrap();
    assert_eq!(fs::read_to_string(backup.path()).unwrap(), "invalid JSON");
    assert_eq!(fs::read_to_string(&path).unwrap(), "invalid JSON");
}

#[test]
fn normal_config_saves_atomically_and_round_trips() {
    let directory = tempfile::tempdir().unwrap();
    let path = directory.path().join("styles.json");
    let config = EditorStyleConfig::default();
    config.save_to_file(&path).unwrap();
    let (loaded, warning) = EditorStyleConfig::load_with_warning(&path);
    assert!(warning.is_none());
    assert_eq!(loaded.font_size, config.font_size);
    assert_eq!(fs::read_dir(directory.path()).unwrap().count(), 1);
}

#[test]
fn excessive_search_matches_fail_with_explicit_limit() {
    use ideeditor::model::analyzer::{SearchQuery, find_all_matches};
    let error = find_all_matches(&"x ".repeat(50_001), &SearchQuery::plain("x")).unwrap_err();
    assert!(error.contains("50 000"));
}

#[test]
fn authenticated_debug_transport_rejects_wrong_token_and_accepts_large_pause() {
    use ideeditor::model::debugger::DebugServer;
    use std::{io::Write, net::TcpStream};
    let server = DebugServer::bind_authenticated().unwrap();
    let mut attacker = TcpStream::connect(server.local_addr().unwrap()).unwrap();
    attacker.write_all(b"AUTH:wrong\nPAUSED:1\t{}\n").unwrap();
    let mut connection = loop {
        if let Some(connection) = server.try_accept().unwrap() {
            break connection;
        }
    };
    let deadline = Instant::now() + Duration::from_secs(2);
    loop {
        if let Err(error) = connection.try_recv_pause() {
            assert_eq!(error.kind(), std::io::ErrorKind::PermissionDenied);
            break;
        }
        assert!(Instant::now() < deadline);
        std::thread::sleep(Duration::from_millis(1));
    }
    assert!(connection.is_rejected());
    let mut hook = TcpStream::connect(server.local_addr().unwrap()).unwrap();
    let locals = format!("{{\"large\":\"{}\"}}", "x".repeat(4000));
    hook.write_all(
        format!(
            "AUTH:{}\nPAUSED:7\t{}\n",
            server.session_token().unwrap(),
            locals
        )
        .as_bytes(),
    )
    .unwrap();
    let mut connection = server.try_accept().unwrap().unwrap();
    loop {
        if let Some(pause) = connection.try_recv_pause().unwrap() {
            assert_eq!(pause.line, 7);
            assert_eq!(pause.locals, locals);
            break;
        }
        assert!(Instant::now() < deadline);
        std::thread::sleep(Duration::from_millis(1));
    }
}

#[test]
fn debug_live_utf8_matches_capture_and_flood_is_truncated() {
    use ideeditor::model::runner::{BackgroundDebugRunner, DebugRequest, DebuggerEvent};
    #[cfg(windows)]
    let python = "python";
    #[cfg(not(windows))]
    let python = "python3";
    if std::process::Command::new(python)
        .arg("--version")
        .output()
        .is_err()
    {
        return;
    }
    for (code, expected) in [
        (
            "import os,time\nos.write(1,b'\\xd0')\ntime.sleep(.05)\nos.write(1,b'\\x96\\n')\n"
                .to_string(),
            Some("Ж\n"),
        ),
        (
            "import os\nos.write(1,b'x'*(2*1024*1024))\n".to_string(),
            None,
        ),
    ] {
        let directory = tempfile::tempdir().unwrap();
        let path = directory.path().join("output.py");
        fs::write(&path, code).unwrap();
        let runner = BackgroundDebugRunner::new(|| {});
        runner
            .submit(DebugRequest {
                doc_id: 1,
                file_path: path,
                breakpoints: vec![],
            })
            .unwrap();
        let deadline = Instant::now() + Duration::from_secs(8);
        let mut live = String::new();
        loop {
            match runner.try_recv() {
                Some(DebuggerEvent::OutputChunk {
                    text,
                    is_stderr: false,
                    ..
                }) => live.push_str(&text),
                Some(DebuggerEvent::Finished { result, .. }) => {
                    let output = result.unwrap();
                    assert!(output.success, "{}", output.stderr);
                    assert_eq!(live, output.stdout);
                    if let Some(expected) = expected {
                        assert_eq!(live, expected);
                    } else {
                        assert!(live.len() < 1024 * 1024 + 100);
                        assert!(live.contains("Вывод усечён"));
                    }
                    break;
                }
                _ => std::thread::sleep(Duration::from_millis(2)),
            }
            assert!(Instant::now() < deadline, "debug output never completed");
        }
    }
}

#[test]
fn legacy_builtin_grammar_is_upgraded_without_losing_custom_profiles_or_words() {
    use ideeditor::model::lexer_config::LexicalRule;
    let mut old = LexerConfig::default();
    old.profiles.push(custom("KeepMe"));
    for profile in old
        .profiles
        .iter_mut()
        .filter(|p| matches!(p.id.as_str(), "rust" | "cpp" | "python"))
    {
        profile.keywords.push("keep_keyword".into());
        profile.strings = vec![LexicalRule {
            token: "\"".into(),
            escape: Some("\\\\".into()),
            multiline: profile.id == "python",
            category: TokenCategory::StringLiteral,
        }];
        if profile.id == "python" {
            profile.case_sensitive = false;
        }
        if profile.id == "cpp" {
            profile.extensions.retain(|e| e != "c");
        }
    }
    let raw = serde_json::to_string(&old).unwrap();
    let upgraded = LexerConfig::from_json(&raw).unwrap();
    assert!(upgraded.get("KeepMe").is_some());
    for name in ["Rust", "C++", "Python"] {
        let p = upgraded.get(name).unwrap();
        assert!(p.keywords.iter().any(|k| k == "keep_keyword"));
        assert_eq!(
            p.strings
                .iter()
                .find(|r| r.token == "\"")
                .unwrap()
                .escape
                .as_deref(),
            Some("\\")
        );
    }
    assert!(upgraded.get("Python").unwrap().case_sensitive);
}

#[test]
fn acknowledged_deletion_does_not_authorize_overwriting_a_later_recreation() {
    let directory = tempfile::tempdir().unwrap();
    let path = directory.path().join("x.txt");
    fs::write(&path, "original").unwrap();
    let mut doc = Document::open_from_path(1, &path).unwrap();
    doc.update_text("editor".into());
    fs::remove_file(&path).unwrap();
    doc.acknowledge_external_version().unwrap();
    fs::write(&path, "new external file").unwrap();
    assert!(doc.save().is_err());
    assert_eq!(fs::read_to_string(&path).unwrap(), "new external file");
}

#[test]
fn invalid_utf8_settings_are_reported_and_backed_up_verbatim() {
    use ideeditor::model::config_io::load_checked;
    let directory = tempfile::tempdir().unwrap();
    let path = directory.path().join("settings.json");
    let bytes = b"{\xffbroken}";
    fs::write(&path, bytes).unwrap();
    let (value, warning) = load_checked::<Vec<String>>(&path, |raw| {
        serde_json::from_str(raw).map_err(|e| e.to_string())
    });
    assert!(value.is_empty());
    assert!(warning.is_some());
    let backup = fs::read_dir(directory.path())
        .unwrap()
        .map(|e| e.unwrap().path())
        .find(|p| p.extension().is_some_and(|e| e == "bak"))
        .unwrap();
    assert_eq!(fs::read(backup).unwrap(), bytes);
    assert_eq!(fs::read(path).unwrap(), bytes);
}
