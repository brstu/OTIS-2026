use serde::{Deserialize, Serialize};

/// Категории синтаксических токенов (каждой соответствует символ в буфере стилей FLTK).
/// Модуль не зависит от GUI-библиотеки FLTK (чистая Domain-логика).
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash, Serialize, Deserialize, Default)]
pub enum TokenCategory {
    /// 'A' — Базовый текст, идентификаторы и операторы
    #[default]
    Plain = 0,
    /// 'B' — Ключевые слова языка (управляющие конструкции, декларации)
    Keyword = 1,
    /// 'C' — Типы данных, макросы, времена жизни и атрибуты #[...]
    TypeOrMacro = 2,
    /// 'D' — Строковые и символьные константы
    StringLiteral = 3,
    /// 'E' — Числовые константы (целые, дробные, hex/bin)
    NumberLiteral = 4,
    /// 'F' — Однострочные (//) и многострочные (/* ... */) комментарии
    Comment = 5,
}

impl TokenCategory {
    /// Все категории в порядке следования в таблице стилей FLTK ('A'..'F').
    pub const ALL: [TokenCategory; 6] = [
        TokenCategory::Plain,
        TokenCategory::Keyword,
        TokenCategory::TypeOrMacro,
        TokenCategory::StringLiteral,
        TokenCategory::NumberLiteral,
        TokenCategory::Comment,
    ];

    /// Символ стиля для буфера `HighlightBuf` ('A' + индекс в таблице).
    #[inline]
    pub fn style_byte(self) -> u8 {
        b'A' + (self as u8)
    }

    /// Название категории на русском языке для окна настройки стилей.
    pub fn display_name(self) -> &'static str {
        match self {
            TokenCategory::Plain => "Базовый текст и операторы",
            TokenCategory::Keyword => "Ключевые слова (fn, let, if...)",
            TokenCategory::TypeOrMacro => "Типы, макросы и атрибуты",
            TokenCategory::StringLiteral => "Строковые и символьные литералы",
            TokenCategory::NumberLiteral => "Числовые константы",
            TokenCategory::Comment => "Комментарии (// и /* ... */)",
        }
    }
}

const RUST_KEYWORDS: &[&str] = &[
    "as", "async", "await", "break", "const", "continue", "crate", "dyn", "else", "enum", "extern",
    "false", "fn", "for", "if", "impl", "in", "let", "loop", "match", "mod", "move", "mut", "pub",
    "ref", "return", "self", "static", "struct", "super", "trait", "true", "type", "unsafe", "use",
    "where", "while",
];

const RUST_BUILTIN_TYPES: &[&str] = &[
    "Self", "String", "Vec", "Option", "Result", "Some", "None", "Ok", "Err", "Box", "Rc", "Arc",
    "RefCell", "HashMap", "HashSet", "Path", "PathBuf", "bool", "char", "f32", "f64", "i8", "i16",
    "i32", "i64", "i128", "isize", "str", "u8", "u16", "u32", "u64", "u128", "usize",
];

/// Выполняет лексический анализ исходного текста Rust и формирует строку стилей `HighlightBuf`.
/// Длина возвращаемой строки в байтах строго равна `text.len()` (включая многобайтовую кириллицу UTF-8).
pub fn highlight_rust_to_style_string(text: &str) -> String {
    let bytes = text.as_bytes();
    let len = bytes.len();
    let mut out = vec![TokenCategory::Plain.style_byte(); len];

    let mut i = 0;
    while i < len {
        if let Some((end, category)) = scan_next_rust_token(text, i) {
            out[i..end].fill(category.style_byte());
            i = end;
        } else {
            i += 1;
        }
    }

    // Все байты `out` гарантированно лежат в ASCII-диапазоне b'A'..=b'F'
    String::from_utf8(out).unwrap_or_default()
}

/// Highlights text using a language profile. Style output is ASCII and byte-for-byte
/// aligned with the UTF-8 source. The canonical built-in Rust profile retains its
/// specialized lexer, including Rust raw strings, lifetimes, attributes and nested comments.
pub fn highlight_with_profile(
    text: &str,
    profile: &crate::model::lexer_config::LexerProfile,
) -> String {
    if profile.builtin && profile.id.eq_ignore_ascii_case("rust") {
        let base = highlight_rust_to_style_string(text);
        return apply_rust_word_overrides(text, base, profile);
    }
    highlight_profile_generic(text, profile)
}

struct CompiledProfileRules {
    identifier_regex: Option<regex::Regex>,
    number_patterns: Vec<(regex::Regex, TokenCategory)>,
    custom_patterns: Vec<(regex::Regex, TokenCategory)>,
    string_rules: Vec<crate::model::lexer_config::LexicalRule>,
}

impl CompiledProfileRules {
    fn from_profile(profile: &crate::model::lexer_config::LexerProfile) -> Self {
        use regex::Regex;

        let identifier_regex = profile
            .regex
            .identifier
            .as_deref()
            .and_then(|pattern| Regex::new(&format!(r"\A(?:{pattern})")).ok());
        let mut number_patterns = profile
            .numbers
            .iter()
            .chain(
                profile
                    .regex
                    .custom
                    .iter()
                    .filter(|rule| rule.category == TokenCategory::NumberLiteral),
            )
            .filter_map(|rule| {
                Regex::new(&format!(r"\A(?:{})", rule.pattern))
                    .ok()
                    .map(|regex| (regex, rule.category))
            })
            .collect::<Vec<_>>();
        if let Some(pattern) = profile
            .regex
            .number
            .as_deref()
            .filter(|pattern| !pattern.is_empty())
            && let Ok(regex) = Regex::new(&format!(r"\A(?:{pattern})"))
        {
            number_patterns.push((regex, TokenCategory::NumberLiteral));
        }
        let mut custom_patterns = profile
            .regex
            .custom
            .iter()
            .filter(|rule| rule.category != TokenCategory::NumberLiteral)
            .filter_map(|rule| {
                Regex::new(&format!(r"\A(?:{})", rule.pattern))
                    .ok()
                    .map(|regex| (regex, rule.category))
            })
            .collect::<Vec<_>>();
        if let Some(pattern) = profile
            .regex
            .string
            .as_deref()
            .filter(|pattern| !pattern.is_empty())
            && let Ok(regex) = Regex::new(&format!(r"\A(?:{pattern})"))
        {
            custom_patterns.push((regex, TokenCategory::StringLiteral));
        }
        let string_rules = profile.strings.clone();
        Self {
            identifier_regex,
            number_patterns,
            custom_patterns,
            string_rules,
        }
    }
}

thread_local! {
    static PROFILE_CACHE: std::cell::RefCell<std::collections::VecDeque<(crate::model::lexer_config::LexerProfile, std::sync::Arc<CompiledProfileRules>)>> = const { std::cell::RefCell::new(std::collections::VecDeque::new()) };
}

fn compiled_profile(
    profile: &crate::model::lexer_config::LexerProfile,
) -> std::sync::Arc<CompiledProfileRules> {
    PROFILE_CACHE.with(|cache| {
        let mut cache = cache.borrow_mut();
        if let Some(index) = cache.iter().position(|(key, _)| key == profile) {
            let entry = cache.remove(index).expect("cached profile");
            let result = std::sync::Arc::clone(&entry.1);
            cache.push_back(entry);
            return result;
        }
        let compiled = std::sync::Arc::new(CompiledProfileRules::from_profile(profile));
        if cache.len() >= 4 {
            cache.pop_front();
        }
        cache.push_back((profile.clone(), std::sync::Arc::clone(&compiled)));
        compiled
    })
}

/// Keep Rust's structural lexer, but classify code words using the editable lists.
fn apply_rust_word_overrides(
    text: &str,
    base: String,
    profile: &crate::model::lexer_config::LexerProfile,
) -> String {
    let mut styles = base.into_bytes();
    let mut index = 0;
    while index < text.len() {
        let ch = text[index..].chars().next().expect("UTF-8 boundary");
        if matches!(styles[index], b'A' | b'B' | b'C')
            && (ch == '_' || ch.is_alphabetic())
            && let Some((end, category)) = match_profile_word(text, index, profile, None)
            && styles[index..end]
                .iter()
                .all(|b| matches!(b, b'A' | b'B' | b'C'))
        {
            styles[index..end].fill(category.style_byte());
            index = end;
            continue;
        }
        index += ch.len_utf8();
    }
    String::from_utf8(styles).expect("ASCII styles")
}

/// C++ raw strings are indivisible data, including arbitrary multiline payload.
fn match_cpp_raw_string(text: &str, index: usize) -> Option<usize> {
    let rest = &text[index..];
    let prefix = ["u8R\"", "uR\"", "UR\"", "LR\"", "R\""]
        .into_iter()
        .find(|p| rest.starts_with(p))?;
    let tail = &rest[prefix.len()..];
    let open = tail.find('(')?;
    let delimiter = &tail[..open];
    if delimiter.len() > 16
        || delimiter
            .chars()
            .any(|c| c.is_whitespace() || matches!(c, '(' | ')' | '\\'))
    {
        return None;
    }
    let closing = format!("){delimiter}\"");
    let payload = index + prefix.len() + open + 1;
    Some(
        text[payload..]
            .find(&closing)
            .map_or(text.len(), |end| payload + end + closing.len()),
    )
}

fn highlight_profile_generic(
    text: &str,
    profile: &crate::model::lexer_config::LexerProfile,
) -> String {
    highlight_generic_cancellable(text, profile, &|| false).expect("not cancelled")
}

/// Cooperative cancellation between tokens; Rust uses its linear structural lexer.
pub fn highlight_with_profile_cancellable(
    text: &str,
    profile: &crate::model::lexer_config::LexerProfile,
    cancelled: &impl Fn() -> bool,
) -> Option<String> {
    if cancelled() {
        return None;
    }
    if profile.builtin && profile.id.eq_ignore_ascii_case("rust") {
        let result = highlight_with_profile(text, profile);
        return (!cancelled()).then_some(result);
    }
    highlight_generic_cancellable(text, profile, cancelled)
}

fn highlight_generic_cancellable(
    text: &str,
    profile: &crate::model::lexer_config::LexerProfile,
    cancelled: &impl Fn() -> bool,
) -> Option<String> {
    let len = text.len();
    let mut out = vec![TokenCategory::Plain.style_byte(); len];
    let compiled = compiled_profile(profile);
    let mut index = 0;
    let mut next_check = 0;
    while index < len {
        if index >= next_check {
            if cancelled() {
                return None;
            }
            next_check = index.saturating_add(4096);
        }
        let matched = match_next_profile_token(text, index, profile, &compiled);
        if let Some((end, category)) =
            matched.filter(|(end, _)| *end > index && *end <= len && text.is_char_boundary(*end))
        {
            out[index..end].fill(category.style_byte());
            index = end;
        } else {
            index += text[index..].chars().next().map_or(1, char::len_utf8);
        }
    }
    (!cancelled()).then(|| String::from_utf8(out).expect("ASCII styles"))
}

fn match_next_profile_token(
    text: &str,
    index: usize,
    profile: &crate::model::lexer_config::LexerProfile,
    compiled: &CompiledProfileRules,
) -> Option<(usize, TokenCategory)> {
    let rest = &text[index..];
    let raw = (profile.id.eq_ignore_ascii_case("cpp"))
        .then(|| match_cpp_raw_string(text, index))
        .flatten()
        .map(|end| (end, TokenCategory::StringLiteral));
    raw.or_else(|| match_profile_comment(text, index, rest, profile))
        .or_else(|| {
            if !profile.id.eq_ignore_ascii_case("python") {
                return None;
            }
            let prefix = ["rf", "fr", "rb", "br", "r", "u", "b", "f"]
                .into_iter()
                .find(|p| {
                    rest.get(..p.len())
                        .is_some_and(|s| s.eq_ignore_ascii_case(p))
                        && rest
                            .get(p.len()..)
                            .is_some_and(|s| s.starts_with(['\"', '\'']))
                })?;
            let start = index + prefix.len();
            match_profile_string(text, start, &text[start..], &compiled.string_rules)
        })
        .or_else(|| match_profile_string(text, index, rest, &compiled.string_rules))
        .or_else(|| match_regex_patterns(rest, index, &compiled.number_patterns))
        .or_else(|| match_regex_patterns(rest, index, &compiled.custom_patterns))
        .or_else(|| match_profile_word(text, index, profile, compiled.identifier_regex.as_ref()))
        .or_else(|| match_profile_lexical_rule(text, index, profile))
}

fn match_profile_comment(
    text: &str,
    index: usize,
    rest: &str,
    profile: &crate::model::lexer_config::LexerProfile,
) -> Option<(usize, TokenCategory)> {
    let configured_line = profile
        .line_comment_rules
        .iter()
        .filter(|rule| !rule.token.is_empty() && rest.starts_with(&rule.token))
        .max_by_key(|rule| rule.token.len());
    if let Some(rule) = configured_line {
        return Some((
            scan_profile_line_comment(
                text,
                index,
                &rule.token,
                rule.escape.as_deref(),
                rule.multiline,
            ),
            rule.category,
        ));
    }
    if let Some(token) = longest_prefix(rest, profile.line_comments.iter().map(String::as_str)) {
        return Some((
            scan_profile_line_comment(text, index, token, None, false),
            TokenCategory::Comment,
        ));
    }
    profile
        .block_comments
        .iter()
        .find(|comment| rest.starts_with(&comment.open))
        .map(|comment| {
            (
                scan_profile_block_comment(text, index, comment),
                comment.category,
            )
        })
}

fn match_profile_string(
    text: &str,
    index: usize,
    rest: &str,
    string_rules: &[crate::model::lexer_config::LexicalRule],
) -> Option<(usize, TokenCategory)> {
    string_rules
        .iter()
        .filter(|rule| !rule.token.is_empty() && rest.starts_with(&rule.token))
        .max_by_key(|rule| rule.token.len())
        .map(|rule| (scan_profile_quoted(text, index, rule), rule.category))
}

fn match_regex_patterns(
    rest: &str,
    index: usize,
    patterns: &[(regex::Regex, TokenCategory)],
) -> Option<(usize, TokenCategory)> {
    patterns
        .iter()
        .find_map(|(regex, category)| regex_end(regex, rest).map(|end| (index + end, *category)))
}

fn regex_end(regex: &regex::Regex, text: &str) -> Option<usize> {
    regex
        .find(text)
        .filter(|found| found.start() == 0 && found.end() > 0)
        .map(|found| found.end())
}

fn longest_prefix<'a>(text: &str, values: impl Iterator<Item = &'a str>) -> Option<&'a str> {
    values
        .filter(|value| !value.is_empty() && text.starts_with(value))
        .max_by_key(|value| value.len())
}

fn scan_profile_line_comment(
    text: &str,
    start: usize,
    token: &str,
    escape: Option<&str>,
    multiline: bool,
) -> usize {
    let mut cursor = start + token.len();
    while cursor < text.len() {
        let rest = &text[cursor..];
        if let Some(escape) = escape.filter(|escape| !escape.is_empty())
            && rest.starts_with(escape)
        {
            cursor += escape.len();
            if cursor < text.len() {
                cursor += text[cursor..].chars().next().map_or(1, char::len_utf8);
            }
            continue;
        }
        let ch = text[cursor..]
            .chars()
            .next()
            .expect("cursor is a character boundary");
        if !multiline && ch == '\n' {
            break;
        }
        cursor += ch.len_utf8();
    }
    cursor
}

fn scan_profile_block_comment(
    text: &str,
    start: usize,
    rule: &crate::model::lexer_config::BlockComment,
) -> usize {
    let mut cursor = start + rule.open.len();
    let mut depth = 1usize;
    while cursor < text.len() {
        let rest = &text[cursor..];
        if let Some(escape) = rule.escape.as_deref().filter(|escape| !escape.is_empty())
            && rest.starts_with(escape)
        {
            cursor += escape.len();
            if cursor < text.len() {
                cursor += text[cursor..].chars().next().map_or(1, char::len_utf8);
            }
            continue;
        }
        if rule.nested && rest.starts_with(&rule.open) {
            depth += 1;
            cursor += rule.open.len();
        } else if rest.starts_with(&rule.close) {
            depth -= 1;
            cursor += rule.close.len();
            if depth == 0 {
                break;
            }
        } else {
            let ch = text[cursor..]
                .chars()
                .next()
                .expect("cursor is a character boundary");
            if !rule.multiline && ch == '\n' {
                break;
            }
            cursor += ch.len_utf8();
        }
    }
    cursor
}

fn scan_profile_quoted(
    text: &str,
    start: usize,
    rule: &crate::model::lexer_config::LexicalRule,
) -> usize {
    let mut cursor = start + rule.token.len();
    while cursor < text.len() {
        let rest = &text[cursor..];
        if let Some(escape) = rule.escape.as_deref().filter(|escape| !escape.is_empty())
            && rest.starts_with(escape)
        {
            cursor += escape.len();
            if cursor < text.len() {
                cursor += text[cursor..].chars().next().map_or(1, char::len_utf8);
            }
            continue;
        }
        if rest.starts_with(&rule.token) {
            return cursor + rule.token.len();
        }
        let ch = text[cursor..]
            .chars()
            .next()
            .expect("cursor is a character boundary");
        if !rule.multiline && ch == '\n' {
            return cursor;
        }
        cursor += ch.len_utf8();
    }
    text.len()
}

fn match_profile_word(
    text: &str,
    start: usize,
    profile: &crate::model::lexer_config::LexerProfile,
    identifier_regex: Option<&regex::Regex>,
) -> Option<(usize, TokenCategory)> {
    let rest = &text[start..];
    let end = if let Some(regex) = identifier_regex {
        regex_end(regex, rest)?
    } else {
        let mut chars = rest.char_indices();
        let (_, first) = chars.next()?;
        if !(first == '_' || first.is_alphabetic()) {
            return None;
        }
        chars
            .take_while(|(_, ch)| *ch == '_' || ch.is_alphanumeric())
            .last()
            .map_or(first.len_utf8(), |(offset, ch)| offset + ch.len_utf8())
    };
    let word = &rest[..end];
    let key = if profile.case_sensitive {
        word.to_string()
    } else {
        word.to_lowercase()
    };
    let contains = |list: &[String]| {
        list.iter().any(|item| {
            if profile.case_sensitive {
                item == &key
            } else {
                item.to_lowercase() == key
            }
        })
    };
    let mut token_end = start + end;
    let block_category = profile.block_rules.iter().find_map(|rule| {
        [&rule.open, &rule.close]
            .into_iter()
            .chain(rule.symbol.iter())
            .find(|marker| {
                if profile.case_sensitive {
                    marker.as_str() == word
                } else {
                    marker.eq_ignore_ascii_case(word)
                }
            })
            .map(|_| rule.category)
    });
    let category = if let Some(category) = block_category {
        category
    } else if contains(&profile.keywords)
        || profile.keyword_prefixes.iter().any(|prefix| {
            if profile.case_sensitive {
                key.starts_with(prefix)
            } else {
                key.starts_with(&prefix.to_lowercase())
            }
        })
    {
        TokenCategory::Keyword
    } else if contains(&profile.types)
        || contains(&profile.types_and_builtins)
        || profile.upper_camel_types && word.chars().next().is_some_and(char::is_uppercase)
    {
        TokenCategory::TypeOrMacro
    } else if profile
        .macro_suffixes
        .iter()
        .any(|suffix| !suffix.is_empty() && text[token_end..].starts_with(suffix))
    {
        let suffix = profile
            .macro_suffixes
            .iter()
            .filter(|suffix| !suffix.is_empty() && text[token_end..].starts_with(suffix.as_str()))
            .max_by_key(|suffix| suffix.len())
            .unwrap();
        token_end += suffix.len();
        TokenCategory::TypeOrMacro
    } else {
        TokenCategory::Plain
    };
    Some((token_end, category))
}

fn match_profile_lexical_rule(
    text: &str,
    start: usize,
    profile: &crate::model::lexer_config::LexerProfile,
) -> Option<(usize, TokenCategory)> {
    let rest = &text[start..];
    let candidates = profile
        .operators
        .iter()
        .map(|rule| (rule.token.as_str(), rule.category))
        .chain(profile.delimiters.iter().flat_map(|pair| {
            [
                (pair.open.as_str(), pair.category),
                (pair.close.as_str(), pair.category),
            ]
        }))
        .chain(profile.block_rules.iter().flat_map(|rule| {
            [
                (rule.open.as_str(), rule.category),
                (rule.close.as_str(), rule.category),
                (rule.symbol.as_deref().unwrap_or(""), rule.category),
            ]
        }))
        .filter(|(token, _)| !token.is_empty() && rest.starts_with(token));
    let (token, category) = candidates.max_by_key(|(token, _)| token.len())?;
    Some((start + token.len(), category))
}

fn scan_next_rust_token(text: &str, i: usize) -> Option<(usize, TokenCategory)> {
    let bytes = text.as_bytes();
    let b = bytes[i];

    if b == b'/' {
        return scan_comment_token(bytes, i).map(|end| (end, TokenCategory::Comment));
    }
    if b == b'#' {
        return scan_attribute_token(bytes, i).map(|end| (end, TokenCategory::TypeOrMacro));
    }
    if b == b'r'
        && let Some(end) = scan_raw_string_token(bytes, i)
    {
        return Some((end, TokenCategory::StringLiteral));
    }
    if b == b'"' {
        return Some((
            scan_quoted_string_token(bytes, i),
            TokenCategory::StringLiteral,
        ));
    }
    if b == b'\'' {
        return scan_char_or_lifetime_token(text, i);
    }
    if b.is_ascii_digit() {
        return Some((scan_number_token(bytes, i), TokenCategory::NumberLiteral));
    }
    if is_ident_start(b) {
        return Some(scan_ident_or_macro_token(text, i));
    }
    None
}

fn scan_comment_token(bytes: &[u8], start: usize) -> Option<usize> {
    let next = *bytes.get(start + 1)?;
    if next == b'/' {
        let mut i = start + 2;
        while i < bytes.len() && bytes[i] != b'\n' {
            i += 1;
        }
        return Some(i);
    }
    if next == b'*' {
        return Some(scan_nested_block_comment(bytes, start + 2));
    }
    None
}

fn scan_nested_block_comment(bytes: &[u8], mut i: usize) -> usize {
    let len = bytes.len();
    let mut depth = 1usize;
    while i < len && depth > 0 {
        if bytes[i] == b'/' && bytes.get(i + 1) == Some(&b'*') {
            depth += 1;
            i += 2;
        } else if bytes[i] == b'*' && bytes.get(i + 1) == Some(&b'/') {
            depth -= 1;
            i += 2;
        } else {
            i += 1;
        }
    }
    i
}

fn scan_attribute_token(bytes: &[u8], start: usize) -> Option<usize> {
    let is_attr = bytes.get(start + 1) == Some(&b'[')
        || (bytes.get(start + 1) == Some(&b'!') && bytes.get(start + 2) == Some(&b'['));
    if !is_attr {
        return None;
    }

    let mut i = start;
    let mut bracket_depth = 0usize;
    while i < bytes.len() {
        if bytes[i] == b'[' {
            bracket_depth += 1;
        } else if bytes[i] == b']' {
            bracket_depth = bracket_depth.saturating_sub(1);
            if bracket_depth == 0 {
                return Some(i + 1);
            }
        }
        i += 1;
    }
    Some(i)
}

fn scan_raw_string_token(bytes: &[u8], start: usize) -> Option<usize> {
    let len = bytes.len();
    let next = *bytes.get(start + 1)?;
    if next != b'"' && next != b'#' {
        return None;
    }

    let mut hashes = 0usize;
    let mut cursor = start + 1;
    while cursor < len && bytes[cursor] == b'#' {
        hashes += 1;
        cursor += 1;
    }
    if bytes.get(cursor) != Some(&b'"') {
        return None;
    }

    let mut i = cursor + 1;
    while i < len {
        if bytes[i] == b'"'
            && let Some(end) = match_closing_hashes(bytes, i + 1, hashes)
        {
            return Some(end);
        }
        i += 1;
    }
    Some(len)
}

fn match_closing_hashes(bytes: &[u8], mut k: usize, hashes: usize) -> Option<usize> {
    let mut close_hashes = 0usize;
    while k < bytes.len() && bytes[k] == b'#' && close_hashes < hashes {
        close_hashes += 1;
        k += 1;
    }
    (close_hashes == hashes).then_some(k)
}

fn scan_quoted_string_token(bytes: &[u8], start: usize) -> usize {
    let len = bytes.len();
    let mut i = start + 1;
    while i < len {
        if bytes[i] == b'\\' {
            i = (i + 2).min(len);
        } else if bytes[i] == b'"' {
            return i + 1;
        } else {
            i += 1;
        }
    }
    len
}

fn scan_char_or_lifetime_token(text: &str, start: usize) -> Option<(usize, TokenCategory)> {
    if let Some(end_char_lit) = try_scan_char_literal(text, start) {
        return Some((end_char_lit, TokenCategory::StringLiteral));
    }
    let bytes = text.as_bytes();
    if bytes.get(start + 1).copied().is_some_and(is_ident_start) {
        let mut i = start + 2;
        while i < bytes.len() && is_ident_continue(bytes[i]) {
            i += 1;
        }
        return Some((i, TokenCategory::TypeOrMacro));
    }
    None
}

fn scan_number_token(bytes: &[u8], start: usize) -> usize {
    let len = bytes.len();
    let mut i = start + 1;
    if bytes[start] == b'0' && matches!(bytes.get(i), Some(b'x' | b'X' | b'b' | b'B' | b'o' | b'O'))
    {
        i += 1;
        while i < len && (bytes[i].is_ascii_hexdigit() || bytes[i] == b'_') {
            i += 1;
        }
    } else {
        i = scan_decimal_and_exponent(bytes, i);
    }

    while i < len && is_ident_continue(bytes[i]) {
        i += 1;
    }
    i
}

fn scan_decimal_and_exponent(bytes: &[u8], mut i: usize) -> usize {
    let len = bytes.len();
    while i < len && (bytes[i].is_ascii_digit() || bytes[i] == b'_') {
        i += 1;
    }
    if bytes.get(i) == Some(&b'.') && bytes.get(i + 1).is_some_and(u8::is_ascii_digit) {
        i += 1;
        while i < len && (bytes[i].is_ascii_digit() || bytes[i] == b'_') {
            i += 1;
        }
    }
    if matches!(bytes.get(i), Some(b'e' | b'E')) {
        i = scan_float_exponent(bytes, i);
    }
    i
}

fn scan_float_exponent(bytes: &[u8], exp_pos: usize) -> usize {
    let mut cursor = exp_pos + 1;
    if matches!(bytes.get(cursor), Some(b'+' | b'-')) {
        cursor += 1;
    }
    while bytes.get(cursor) == Some(&b'_') {
        cursor += 1;
    }
    if !bytes.get(cursor).is_some_and(u8::is_ascii_digit) {
        return exp_pos;
    }
    cursor += 1;
    while bytes
        .get(cursor)
        .is_some_and(|byte| byte.is_ascii_digit() || *byte == b'_')
    {
        cursor += 1;
    }
    cursor
}

fn scan_ident_or_macro_token(text: &str, start: usize) -> (usize, TokenCategory) {
    let bytes = text.as_bytes();
    let len = bytes.len();
    let mut i = start + 1;
    while i < len && is_ident_continue(bytes[i]) {
        i += 1;
    }
    let word = &text[start..i];

    if bytes.get(i) == Some(&b'!') && bytes.get(i + 1) != Some(&b'=') {
        return (i + 1, TokenCategory::TypeOrMacro);
    }

    let category = if RUST_KEYWORDS.binary_search(&word).is_ok() {
        TokenCategory::Keyword
    } else if RUST_BUILTIN_TYPES.contains(&word)
        || word.as_bytes().first().is_some_and(u8::is_ascii_uppercase)
    {
        TokenCategory::TypeOrMacro
    } else {
        TokenCategory::Plain
    };
    (i, category)
}

#[inline]
fn is_ident_start(b: u8) -> bool {
    b.is_ascii_alphabetic() || b == b'_'
}

#[inline]
fn is_ident_continue(b: u8) -> bool {
    b.is_ascii_alphanumeric() || b == b'_'
}

/// Проверяет, начинается ли в позиции `byte_idx` корректный символьный литерал Rust (`'x'`, `'\n'`, `'я'`).
/// Если да — возвращает индекс байта сразу после закрывающей кавычки `'`.
pub(super) fn try_scan_char_literal(text: &str, byte_idx: usize) -> Option<usize> {
    let rest = text.get(byte_idx..)?.strip_prefix('\'')?;
    let value_len = match rest.chars().next()? {
        '\n' | '\r' | '\t' | '\'' => return None,
        '\\' => scan_char_escape_len(rest.as_bytes().get(1..)?)?,
        value => value.len_utf8(),
    };
    (rest.as_bytes().get(value_len) == Some(&b'\'')).then_some(byte_idx + value_len + 2)
}

fn scan_char_escape_len(escaped: &[u8]) -> Option<usize> {
    match escaped {
        [b'\'' | b'"' | b'\\' | b'n' | b'r' | b't' | b'0', ..] => Some(2),
        [b'x', hi, lo, ..] if hi.is_ascii_hexdigit() && lo.is_ascii_hexdigit() => Some(4),
        [b'u', b'{', digits @ ..] => scan_unicode_escape_digits(digits).map(|end| 4 + end),
        _ => None,
    }
}

fn scan_unicode_escape_digits(digits: &[u8]) -> Option<usize> {
    let mut count = 0usize;
    let mut end = 0usize;
    for &digit in digits {
        match digit {
            b'}' if count > 0 => break,
            b'_' if count > 0 => {}
            d if d.is_ascii_hexdigit() && count < 6 => count += 1,
            _ => return None,
        }
        end += 1;
    }
    (digits.get(end) == Some(&b'}')).then_some(end)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn style_string_matches_utf8_byte_length_with_cyrillic() {
        let code = "// Привет, Rust!\nfn main() {\n    let s: &'static str = \"Текст\";\n    let n = 42;\n}\n";
        let styles = highlight_rust_to_style_string(code);
        assert_eq!(styles.len(), code.len());
    }

    #[test]
    fn distinguishes_keywords_strings_numbers_and_comments() {
        let code = "fn add() { let x = 123; \"hi\" /* блок */ }";
        let styles = highlight_rust_to_style_string(code);
        assert_eq!(styles.len(), code.len());

        // "fn" -> Keyword ('B')
        assert_eq!(&styles[0..2], "BB");
        // "123" -> NumberLiteral ('E')
        let num_pos = code.find("123").expect("number position");
        assert_eq!(&styles[num_pos..num_pos + 3], "EEE");
        // "\"hi\"" -> StringLiteral ('D')
        let str_pos = code.find("\"hi\"").expect("string position");
        assert_eq!(&styles[str_pos..str_pos + 4], "DDDD");
        // "/* блок */" -> Comment ('F')
        let cmt_pos = code.find("/*").expect("comment position");
        assert!(
            styles[cmt_pos..cmt_pos + "/* блок */".len()]
                .chars()
                .all(|c| c == 'F')
        );
    }

    #[test]
    fn highlights_signed_decimal_exponents_without_swallowing_operators() {
        let code = "3.14e-2 1E+5f64 2-1 3..4";
        assert_eq!(
            highlight_rust_to_style_string(code),
            "EEEEEEEAEEEEEEEAEAEAEAAE"
        );
    }

    #[test]
    fn highlights_escaped_apostrophe_and_adjacent_char_literals() {
        let code = r"'\'','{','\u{1F600}', 'я'";
        assert_eq!(
            highlight_rust_to_style_string(code),
            "DDDDADDDADDDDDDDDDDDAADDDD"
        );
    }

    #[test]
    fn lifetime_does_not_swallow_rest_of_file_as_string() {
        let code = "pub struct Doc { pub enc: &'static str }\nlet ok = 10;";
        let styles = highlight_rust_to_style_string(code);
        let let_pos = code.find("let").expect("let position");
        assert_eq!(&styles[let_pos..let_pos + 3], "BBB");
    }

    #[test]
    fn standard_rust_profile_uses_the_existing_specialized_lexer() {
        let profile = crate::model::lexer_config::LexerConfig::default()
            .get("Rust")
            .unwrap()
            .clone();
        let code = "let s = r##\"Привет\"##; let ch = 'я'; /* nested /* ok */ */";
        assert_eq!(
            highlight_with_profile(code, &profile),
            highlight_rust_to_style_string(code)
        );
        assert_eq!(highlight_with_profile(code, &profile).len(), code.len());
    }

    #[test]
    fn generic_profile_applies_rules_and_preserves_utf8_byte_alignment() {
        use crate::model::lexer_config::{
            BlockComment, BlockRule, DelimiterPair, LexerProfile, LexicalRule,
        };

        let profile = LexerProfile {
            name: "Sample".into(),
            case_sensitive: false,
            keywords: vec!["if".into()],
            keyword_prefixes: vec!["async_".into()],
            types_and_builtins: vec!["integer".into()],
            line_comments: vec!["#".into()],
            block_comments: vec![BlockComment {
                open: "/*".into(),
                close: "*/".into(),
                nested: true,
                category: TokenCategory::Comment,
                ..BlockComment::default()
            }],
            strings: vec![LexicalRule {
                token: "\"".into(),
                escape: Some("\\".into()),
                multiline: false,
                category: TokenCategory::StringLiteral,
            }],
            numbers: vec![crate::model::lexer_config::LexerRegexRule {
                pattern: r"[0-9]+".into(),
                category: TokenCategory::NumberLiteral,
                ..Default::default()
            }],
            operators: vec![LexicalRule {
                token: "=".into(),
                category: TokenCategory::TypeOrMacro,
                ..LexicalRule::default()
            }],
            delimiters: vec![DelimiterPair {
                open: "(".into(),
                close: ")".into(),
                category: TokenCategory::Keyword,
                ..DelimiterPair::default()
            }],
            block_rules: vec![BlockRule {
                open: "BEGIN".into(),
                close: "END".into(),
                symbol: Some("REGION".into()),
                category: TokenCategory::TypeOrMacro,
            }],
            ..LexerProfile::default()
        };
        let code =
            "IF async_task Integer = 12 (\"я\\\"x\") /* a /* b */ c */ # Привет\nBEGIN REGION END";
        let styles = highlight_with_profile(code, &profile);
        assert_eq!(styles.len(), code.len());
        assert!(styles.is_ascii());
        for token in ["IF", "async_task"] {
            let start = code.find(token).unwrap();
            assert!(
                styles[start..start + token.len()]
                    .bytes()
                    .all(|b| b == b'B')
            );
        }
        let int_start = code.find("Integer").unwrap();
        assert!(styles[int_start..int_start + 7].bytes().all(|b| b == b'C'));
        let number_start = code.find("12").unwrap();
        assert_eq!(&styles[number_start..number_start + 2], "EE");
        let comment_start = code.find("/*").unwrap();
        assert!(
            styles[comment_start..comment_start + "/* a /* b */ c */".len()]
                .bytes()
                .all(|b| b == b'F')
        );
        let begin_start = code.find("BEGIN").unwrap();
        assert_eq!(&styles[begin_start..begin_start + 5], "CCCCC");
    }
}
