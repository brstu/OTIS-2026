use crate::model::lexer::TokenCategory;
use serde::{Deserialize, Serialize};
use std::collections::BTreeSet;
use std::fs::{self, File, OpenOptions};
use std::io::Write;
use std::path::Path;
use std::sync::Arc;
use std::sync::atomic::{AtomicU64, Ordering};

/// One multi-line comment syntax supported by a language.
#[derive(Debug, Clone, PartialEq, Eq, Serialize, Deserialize)]
#[serde(default)]
pub struct BlockComment {
    pub open: String,
    pub close: String,
    pub nested: bool,
    pub escape: Option<String>,
    pub multiline: bool,
    pub category: TokenCategory,
}

/// A lexical token with optional escape/multiline behavior and its style category.
#[derive(Debug, Clone, PartialEq, Eq, Serialize, Deserialize)]
#[serde(default)]
pub struct LexicalRule {
    pub token: String,
    pub escape: Option<String>,
    pub multiline: bool,
    pub category: TokenCategory,
}

/// A matching pair of lexical delimiters (braces, brackets, or language folders).
#[derive(Debug, Clone, PartialEq, Eq, Serialize, Deserialize)]
#[serde(default)]
pub struct DelimiterPair {
    pub open: String,
    pub close: String,
    pub escape: Option<String>,
    pub multiline: bool,
    pub category: TokenCategory,
}

/// A keyword-like block marker, e.g. BEGIN/END or region directives.
#[derive(Debug, Clone, PartialEq, Eq, Serialize, Deserialize)]
#[serde(default)]
pub struct BlockRule {
    pub open: String,
    pub close: String,
    pub symbol: Option<String>,
    pub category: TokenCategory,
}

/// A custom regex rule and the category assigned to its matches.
#[derive(Debug, Clone, PartialEq, Eq, Serialize, Deserialize)]
#[serde(default)]
pub struct LexerRegexRule {
    pub pattern: String,
    pub escape: Option<String>,
    pub multiline: bool,
    pub category: TokenCategory,
}

/// Optional regular expressions used by consumers for token recognition.
#[derive(Debug, Clone, Default, PartialEq, Eq, Serialize, Deserialize)]
#[serde(default)]
pub struct LexerRegex {
    pub identifier: Option<String>,
    pub number: Option<String>,
    pub string: Option<String>,
    pub custom: Vec<LexerRegexRule>,
}

/// Serializable, GUI-independent lexical rules for one language.
#[derive(Debug, Clone, PartialEq, Eq, Serialize, Deserialize)]
#[serde(default)]
pub struct LexerProfile {
    pub id: String,
    pub name: String,
    pub badge: String,
    /// Filename suffixes, without leading dots.
    pub extensions: Vec<String>,
    pub case_sensitive: bool,
    pub builtin: bool,
    /// Legacy-compatible keyword and type lists.
    pub keywords: Vec<String>,
    pub types: Vec<String>,
    pub keyword_prefixes: Vec<String>,
    pub types_and_builtins: Vec<String>,
    pub upper_camel_types: bool,
    pub macro_suffixes: Vec<String>,
    pub line_comments: Vec<String>,
    pub line_comment_rules: Vec<LexicalRule>,
    pub block_comments: Vec<BlockComment>,
    pub strings: Vec<LexicalRule>,
    pub numbers: Vec<LexerRegexRule>,
    pub operators: Vec<LexicalRule>,
    /// Matching token pairs such as braces and brackets.
    pub delimiters: Vec<DelimiterPair>,
    /// Individual separator characters imported from Notepad++ delimiter lists.
    pub delimiter_chars: Vec<String>,
    /// Opening/closing syntax for language-specific folding regions.
    pub folders: Vec<DelimiterPair>,
    pub block_rules: Vec<BlockRule>,
    pub symbol_keywords: Vec<String>,
    pub regex: LexerRegex,
}

impl Default for BlockComment {
    fn default() -> Self {
        Self {
            open: String::new(),
            close: String::new(),
            nested: false,
            escape: None,
            multiline: true,
            category: TokenCategory::Comment,
        }
    }
}

impl Default for LexicalRule {
    fn default() -> Self {
        Self {
            token: String::new(),
            escape: None,
            multiline: false,
            category: TokenCategory::Plain,
        }
    }
}

impl Default for DelimiterPair {
    fn default() -> Self {
        Self {
            open: String::new(),
            close: String::new(),
            escape: None,
            multiline: false,
            category: TokenCategory::Plain,
        }
    }
}

impl Default for BlockRule {
    fn default() -> Self {
        Self {
            open: String::new(),
            close: String::new(),
            symbol: None,
            category: TokenCategory::Keyword,
        }
    }
}

impl Default for LexerRegexRule {
    fn default() -> Self {
        Self {
            pattern: String::new(),
            escape: None,
            multiline: false,
            category: TokenCategory::Plain,
        }
    }
}

impl Default for LexerProfile {
    fn default() -> Self {
        Self {
            id: String::new(),
            name: String::new(),
            badge: String::new(),
            extensions: Vec::new(),
            case_sensitive: true,
            builtin: false,
            keywords: Vec::new(),
            types: Vec::new(),
            keyword_prefixes: Vec::new(),
            types_and_builtins: Vec::new(),
            upper_camel_types: false,
            macro_suffixes: Vec::new(),
            line_comments: Vec::new(),
            line_comment_rules: Vec::new(),
            block_comments: Vec::new(),
            strings: Vec::new(),
            numbers: Vec::new(),
            operators: Vec::new(),
            delimiters: Vec::new(),
            delimiter_chars: Vec::new(),
            folders: Vec::new(),
            block_rules: Vec::new(),
            symbol_keywords: Vec::new(),
            regex: LexerRegex::default(),
        }
    }
}

impl LexerProfile {
    /// Validate each configured regex without requiring regex values to be serializable types.
    pub fn validate(&self) -> Result<(), String> {
        if self.builtin && self.id.eq_ignore_ascii_case("rust") {
            let base = builtin_profiles()
                .into_iter()
                .find(|p| p.id == "rust")
                .expect("Rust builtin");
            if self.strings != base.strings
                || self.block_comments != base.block_comments
                || self.line_comments != base.line_comments
                || self.line_comment_rules != base.line_comment_rules
                || self.regex != base.regex
                || self.numbers != base.numbers
                || self.operators != base.operators
                || self.delimiters != base.delimiters
                || self.folders != base.folders
                || self.delimiter_chars != base.delimiter_chars
                || self.block_rules != base.block_rules
            {
                return Err("Rust использует специализированную грамматику. Разрешены списки слов/типов, префиксы и параметры слов; структурные правила встроенного Rust неизменяемы. Для другой грамматики создайте пользовательский профиль.".into());
            }
        }
        for (label, pattern) in [
            ("identifier", self.regex.identifier.as_deref()),
            ("number", self.regex.number.as_deref()),
            ("string", self.regex.string.as_deref()),
        ] {
            if let Some(pattern) = pattern {
                regex::Regex::new(pattern)
                    .map_err(|error| format!("invalid {label} regex in {}: {error}", self.name))?;
            }
        }
        for rule in self.regex.custom.iter().chain(&self.numbers) {
            regex::Regex::new(&rule.pattern)
                .map_err(|error| format!("invalid custom regex in {}: {error}", self.name))?;
        }
        if self.name.chars().any(char::is_control) {
            return Err("lexer profile name must not contain control characters".into());
        }
        if self.name.trim().is_empty() {
            return Err("lexer profile name must not be empty".to_string());
        }
        if self
            .block_comments
            .iter()
            .any(|comment| comment.open.is_empty() || comment.close.is_empty())
        {
            return Err(format!(
                "{} has a block comment with an empty delimiter",
                self.name
            ));
        }
        if self
            .delimiters
            .iter()
            .chain(&self.folders)
            .any(|pair| pair.open.is_empty() || pair.close.is_empty())
        {
            return Err(format!(
                "{} has a delimiter pair with an empty side",
                self.name
            ));
        }
        Ok(())
    }

    pub fn to_json(&self) -> Result<String, String> {
        serde_json::to_string_pretty(self)
            .map_err(|error| format!("could not export lexer profile: {error}"))
    }

    pub fn from_json(raw: &str) -> Result<Self, String> {
        let profile: Self = serde_json::from_str(raw)
            .map_err(|error| format!("invalid lexer profile JSON: {error}"))?;
        profile.validate()?;
        Ok(profile)
    }
}

/// Registry persisted as a single JSON document.
#[derive(Debug, Clone, PartialEq, Eq, Serialize, Deserialize)]
#[serde(default)]
pub struct LexerConfig {
    pub profiles: Vec<LexerProfile>,
}

impl Default for LexerConfig {
    fn default() -> Self {
        Self {
            profiles: builtin_profiles(),
        }
    }
}

impl LexerConfig {
    pub fn new(profiles: Vec<LexerProfile>) -> Result<Self, String> {
        let config = Self { profiles };
        config.validate()?;
        Ok(config)
    }

    pub fn validate(&self) -> Result<(), String> {
        let mut names = BTreeSet::new();
        let builtins = builtin_profiles();
        for profile in &self.profiles {
            profile.validate()?;
            let canonical = builtins.iter().find(|builtin| {
                profile.name.eq_ignore_ascii_case(&builtin.name)
                    || profile.id.eq_ignore_ascii_case(&builtin.id)
            });
            if let Some(builtin) = canonical {
                if !profile.builtin
                    || !profile.name.eq_ignore_ascii_case(&builtin.name)
                    || !profile.id.eq_ignore_ascii_case(&builtin.id)
                {
                    return Err(format!(
                        "built-in lexer identity is protected: {}",
                        builtin.name
                    ));
                }
            } else if profile.builtin {
                return Err(format!(
                    "custom lexer profile cannot claim built-in status: {}",
                    profile.name
                ));
            }
            if !names.insert(profile.name.to_ascii_lowercase()) {
                return Err(format!("duplicate lexer profile name: {}", profile.name));
            }
        }
        Ok(())
    }

    pub fn get(&self, name: &str) -> Option<&LexerProfile> {
        self.profiles
            .iter()
            .find(|profile| profile.name.eq_ignore_ascii_case(name))
    }

    pub fn get_mut(&mut self, name: &str) -> Option<&mut LexerProfile> {
        self.profiles
            .iter_mut()
            .find(|profile| profile.name.eq_ignore_ascii_case(name))
    }

    pub fn is_builtin_profile(&self, name: &str) -> bool {
        self.get(name)
            .is_some_and(|profile| profile.builtin || is_builtin_identity(profile))
    }

    pub fn profile_for_path(
        &self,
        path: &Path,
        override_name: Option<&str>,
    ) -> Option<Arc<LexerProfile>> {
        if let Some(name) = override_name {
            return self.get(name).cloned().map(Arc::new);
        }
        let extension = path.extension().and_then(std::ffi::OsStr::to_str);
        let profile = self.profiles.iter().find(|profile| {
            extension.is_some_and(|extension| {
                profile
                    .extensions
                    .iter()
                    .any(|candidate| candidate.eq_ignore_ascii_case(extension))
            })
        });
        profile
            .cloned()
            .or_else(|| self.get("Plain Text").cloned())
            .or_else(|| {
                builtin_profiles()
                    .into_iter()
                    .find(|profile| profile.name.eq_ignore_ascii_case("Plain Text"))
            })
            .map(Arc::new)
    }

    pub fn upsert(&mut self, profile: LexerProfile) -> Result<(), String> {
        profile.validate()?;
        let canonical = builtin_profiles().into_iter().find(|builtin| {
            profile.name.eq_ignore_ascii_case(&builtin.name)
                || profile.id.eq_ignore_ascii_case(&builtin.id)
        });
        if let Some(builtin) = canonical {
            return Err(format!(
                "cannot import over protected built-in lexer profile {}",
                builtin.name
            ));
        }
        if profile.builtin {
            return Err(format!(
                "custom lexer profile cannot claim built-in status: {}",
                profile.name
            ));
        }
        if let Some(existing) = self.get_mut(&profile.name) {
            if existing.builtin || is_builtin_identity(existing) {
                return Err(format!(
                    "cannot replace protected built-in lexer profile {}",
                    existing.name
                ));
            }
            *existing = profile;
        } else {
            self.profiles.push(profile);
        }
        Ok(())
    }

    /// Removes a user profile. Built-ins are protected independently of the serialized flag.
    pub fn remove_user_profile(&mut self, name: &str) -> Result<LexerProfile, String> {
        let index = self
            .profiles
            .iter()
            .position(|profile| profile.name.eq_ignore_ascii_case(name))
            .ok_or_else(|| format!("lexer profile not found: {name}"))?;
        let profile = &self.profiles[index];
        if profile.builtin || is_builtin_identity(profile) {
            return Err(format!(
                "built-in lexer profile cannot be removed: {}",
                profile.name
            ));
        }
        Ok(self.profiles.remove(index))
    }

    pub fn to_json(&self) -> Result<String, String> {
        self.validate()?;
        serde_json::to_string_pretty(self)
            .map_err(|error| format!("could not export lexer registry: {error}"))
    }

    pub fn from_json(raw: &str) -> Result<Self, String> {
        let shape: serde_json::Value = serde_json::from_str(raw).map_err(|e| e.to_string())?;
        if !shape
            .get("profiles")
            .is_some_and(serde_json::Value::is_array)
        {
            return Err("lexer registry must contain a profiles array".to_string());
        }
        let mut config: Self = serde_json::from_str(raw)
            .map_err(|error| format!("invalid lexer registry JSON: {error}"))?;
        config.upgrade_legacy_builtins();
        config.validate()?;
        Ok(config)
    }

    /// Upgrade only the known defective shipped grammar, preserving custom rules and word lists.
    fn upgrade_legacy_builtins(&mut self) {
        for profile in self.profiles.iter_mut().filter(|p| p.builtin) {
            let legacy_quote = profile.strings.len() == 1
                && profile.strings[0].token == "\""
                && profile.strings[0].escape.as_deref() == Some("\\\\");
            if legacy_quote && matches!(profile.id.as_str(), "rust" | "cpp" | "python") {
                profile.strings = language_string_rules(&profile.name);
            }
            if profile.id == "python" {
                profile.case_sensitive = true;
            }
            if profile.id == "cpp"
                && !profile
                    .extensions
                    .iter()
                    .any(|ext| ext.eq_ignore_ascii_case("c"))
            {
                profile.extensions.push("c".into());
            }
        }
    }

    /// Imports old single-profile JSON, registry JSON or Notepad++ XML atomically.
    /// Returns the selected imported index; errors leave the registry unchanged.
    pub fn import_text(&mut self, raw: &str) -> Result<usize, String> {
        let profiles = if raw.trim_start().starts_with('<') {
            vec![Self::import_notepadpp_xml(raw)?]
        } else {
            let shape: serde_json::Value = serde_json::from_str(raw).map_err(|e| e.to_string())?;
            if shape.get("profiles").is_some() {
                Self::from_json(raw)?.profiles
            } else {
                vec![LexerProfile::from_json(raw)?]
            }
        };
        let mut staged = self.clone();
        let mut selected = None;
        for mut profile in profiles {
            let name = profile.name.clone();
            if staged.is_builtin_profile(&name) {
                if staged.get(&name) != Some(&profile) {
                    return Err(format!(
                        "Импорт не может заменять встроенный профиль «{name}»."
                    ));
                }
            } else {
                if profile.id.trim().is_empty() {
                    profile.id = name.to_lowercase().replace(' ', "-");
                }
                if profile.badge.trim().is_empty() {
                    profile.badge = name.clone();
                }
                staged.upsert(profile)?;
            }
            selected = staged
                .profiles
                .iter()
                .position(|p| p.name.eq_ignore_ascii_case(&name));
        }
        let selected =
            selected.ok_or_else(|| "Импортируемый JSON не содержит профилей".to_string())?;
        staged.validate()?;
        *self = staged;
        Ok(selected)
    }

    /// Write through a sibling temporary file and rename it into place.
    pub fn save_to_file(&self, path: impl AsRef<Path>) -> Result<(), String> {
        self.validate()?;
        let path = path.as_ref();
        let json = self.to_json()?;
        let (temp_path, mut file) = create_temp_sibling(path)?;
        let result = (|| {
            file.write_all(json.as_bytes())?;
            file.sync_all()?;
            drop(file);
            fs::rename(&temp_path, path)?;
            Ok::<(), std::io::Error>(())
        })();
        if let Err(error) = result {
            let _ = fs::remove_file(&temp_path);
            return Err(format!(
                "could not save lexer registry {}: {error}",
                path.display()
            ));
        }
        Ok(())
    }

    /// Missing or malformed files use built-ins; valid older registries gain new built-ins.
    pub fn load_or_default(path: impl AsRef<Path>) -> Self {
        Self::load_with_warning(path).0
    }

    pub fn load_with_warning(path: impl AsRef<Path>) -> (Self, Option<String>) {
        crate::model::config_io::load_checked(path.as_ref(), |raw| {
            let mut config = Self::from_json(raw)?;
            for profile in builtin_profiles() {
                if config.get(&profile.name).is_none() {
                    config.profiles.push(profile);
                }
            }
            config.validate()?;
            Ok(config)
        })
    }

    /// Import a Notepad++ User Defined Language XML document.
    pub fn import_notepadpp_xml(raw: &str) -> Result<LexerProfile, String> {
        import_notepadpp_xml(raw)
    }
}

fn is_builtin_identity(profile: &LexerProfile) -> bool {
    builtin_profiles().iter().any(|builtin| {
        profile.name.eq_ignore_ascii_case(&builtin.name)
            || profile.id.eq_ignore_ascii_case(&builtin.id)
    })
}

static TEMP_COUNTER: AtomicU64 = AtomicU64::new(0);

fn create_temp_sibling(path: &Path) -> Result<(std::path::PathBuf, File), String> {
    let parent = path
        .parent()
        .filter(|parent| !parent.as_os_str().is_empty())
        .unwrap_or_else(|| Path::new("."));
    let file_name = path
        .file_name()
        .and_then(std::ffi::OsStr::to_str)
        .unwrap_or("lexer-config");
    for _ in 0..32 {
        let id = TEMP_COUNTER.fetch_add(1, Ordering::Relaxed);
        let temp = parent.join(format!(".{file_name}.{}.{}.tmp", std::process::id(), id));
        match OpenOptions::new().write(true).create_new(true).open(&temp) {
            Ok(file) => return Ok((temp, file)),
            Err(error) if error.kind() == std::io::ErrorKind::AlreadyExists => continue,
            Err(error) => return Err(format!("could not create temporary registry file: {error}")),
        }
    }
    Err("could not allocate a temporary registry filename".to_string())
}

/// Resolve a built-in profile from a filename suffix.
pub fn builtin_profile_for_extension(extension: &str) -> Option<Arc<LexerProfile>> {
    builtin_profiles()
        .into_iter()
        .find(|profile| {
            profile
                .extensions
                .iter()
                .any(|candidate| candidate.eq_ignore_ascii_case(extension))
        })
        .map(Arc::new)
}

/// Built-in starter profiles for the common languages supported by the editor.
pub fn builtin_profiles() -> Vec<LexerProfile> {
    vec![
        profile(
            "Rust",
            &["rs"],
            "as async await break const continue crate dyn else enum extern false fn for if impl in let loop match mod move mut pub ref return self static struct super trait true type unsafe use where while",
            "Self String Vec Option Result Some None Ok Err Box Rc Arc RefCell HashMap HashSet Path PathBuf bool char f32 f64 i8 i16 i32 i64 i128 isize str u8 u16 u32 u64 u128 usize",
            &["//"],
            (&[("/*", "*/", true)], &[("{", "}"), ("(", ")"), ("[", "]")]),
            Some(
                r"(?:0[xX][0-9A-Fa-f_]+|0[bB][01_]+|0[oO][0-7_]+|[0-9][0-9_]*(?:\.[0-9][0-9_]*)?(?:[eE][+-]?[0-9_]+)?)",
            ),
        ),
        profile(
            "C++",
            &["c", "cpp", "cc", "cxx", "hpp", "h", "hh", "hxx"],
            "alignas alignof and asm auto bool break case catch char class const constexpr const_cast continue decltype default delete do double dynamic_cast else enum explicit export extern false float for friend goto if inline int long mutable namespace new noexcept not not_eq nullptr operator or private protected public register reinterpret_cast return short signed sizeof static static_assert static_cast struct switch template this thread_local throw true try typedef typeid typename union unsigned using virtual void volatile wchar_t while xor",
            "string vector map set unordered_map unordered_set size_t uint32_t uint64_t",
            &["//"],
            (
                &[("/*", "*/", false)],
                &[("{", "}"), ("(", ")"), ("[", "]")],
            ),
            Some(
                r"(?:0[xX][0-9A-Fa-f']+|0[bB][01']+|[0-9][0-9']*(?:\.[0-9][0-9']*)?(?:[eE][+-]?[0-9]+)?[uUlLfF]*)",
            ),
        ),
        profile(
            "Python",
            &["py", "pyw", "pyi"],
            "and as assert async await break class continue def del elif else except finally for from global if import in is lambda nonlocal not or pass raise return try while with yield False None True",
            "bool bytearray bytes complex dict float frozenset int list object set str tuple",
            &["#"],
            (&[], &[("(", ")"), ("[", "]"), ("{", "}")]),
            Some(
                r"(?:0[xX][0-9A-Fa-f_]+|0[bB][01_]+|0[oO][0-7_]+|(?:[0-9][0-9_]*(?:\.[0-9_]+)?|\.[0-9][0-9_]*)(?:[eE][+-]?[0-9_]+)?)",
            ),
        ),
        profile(
            "Pascal",
            &["pas", "pp", "p"],
            "absolute and array as asm begin case const constructor destructor div do downto else end except exports file finalization finally for function goto if implementation in inherited initialization inline interface is label library mod nil not object of on operator or packed procedure program property raise record repeat resourcestring set shl shr string then threadvar to try type unit until uses var while with xor",
            "boolean byte char cardinal integer longint pointer real shortint single string word",
            &["//"],
            (
                &[("{", "}", false), ("(*", "*)", false)],
                &[("(", ")"), ("[", "]")],
            ),
            Some(r"(?:\$[0-9A-Fa-f]+|%[01]+|&[0-7]+|[0-9]+(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?)"),
        ),
        profile(
            "SQL",
            &["sql"],
            "all alter and any as asc authorization backup begin between by cascade case cast check close collate column commit constraint create cross current_date current_time database default delete desc distinct drop else end escape except exists fetch for foreign from full grant group having in index inner insert intersect into is join key left like limit not null offset on open or order outer primary procedure references right rollback row select set table then to trigger union unique update values view when where with",
            "bigint binary bit boolean char date decimal double float int integer json numeric real serial smallint text time timestamp uuid varchar",
            &["--"],
            (&[("/*", "*/", false)], &[("(", ")"), ("[", "]")]),
            Some(r"(?:0[xX][0-9A-Fa-f]+|[0-9]+(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?)"),
        ),
        profile(
            "COBOL",
            &["cob", "cbl", "cpy"],
            "accept add as assign at call cancel close compute continue copy data delete display divide division else end evaluate exit file for from function go goback if initialize input inspect move multiply of open perform read redefines replace return rewrite set stop string subtract then to until when write",
            "binary boolean comp comp-1 comp-2 comp-3 comp-4 comp-5 decimal display index integer national numeric packed-decimal pointer unsigned",
            &["*>"],
            (&[], &[("(", ")")]),
            Some(r"[0-9]+(?:\.[0-9]+)?"),
        ),
        profile(
            "Fortran",
            &["f", "for", "ftn", "f77", "f90", "f95", "f03", "f08"],
            "allocate allocate_source assign associate block call case class close contains continue cycle deallocate default do else elseif end enddo endfile endif endinterface endmodule endprogram endselect endsubroutine endtype endwhere entry exit external format function if implicit in inquire intent interface module namelist none only open operator parameter pause print private procedure program public read real recursive result return rewind save select stop subroutine then use where while write",
            "character complex double precision integer logical real",
            &["!"],
            (&[], &[("(", ")"), ("[", "]")]),
            Some(r"(?:\d+(?:\.\d*)?|\.\d+)(?:[eEdD][+-]?\d+)?"),
        ),
        profile(
            "BASIC",
            &["bas", "basic"],
            "and as boolean byref byval call case const dim do each else elseif end endif enum eqv erase error exit false for function get gosub goto if implements in input is let like loop mod new next not object on option or private property public raiseevent rem resume return select set shared static step stop sub then to true type until variant wend while with xor",
            "boolean byte currency date double integer long object single string variant",
            &["'", "REM"],
            (&[], &[("(", ")")]),
            Some(r"(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?"),
        ),
        profile(
            "Visual Basic",
            &["vb", "vbs", "vbscript"],
            "addhandler addressof and as boolean byref byte byval call case catch class const continue declare default delegate dim do each else elseif end endif enum erase event exit false finally for friend function get handles if implements imports in inherits interface is let lib loop me mod module mustinherit mustoverride namespace new next not nothing object on operator option or overloads overrides paramarray partial private property protected public raiseevent readonly redim rem removehandler resume return select set shared static step stop structure sub then throw to true try typeof until using variant when while wend with xor",
            "boolean byte char date decimal double integer long object short single string uint16 uint32 uint64 uint8 ulong ushort",
            &["'", "REM"],
            (&[], &[("(", ")"), ("[", "]")]),
            Some(r"(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?"),
        ),
        profile(
            "Assembly",
            &["asm", "s", "S", "inc", "nasm"],
            "aaa aad aam aas adc add and call cbw cdq clc cld cli cmc cmp cmpsb cmpsd cmpsw cwd daa das dec div enter hlt idiv imul in inc int int3 into invd invlpg iret ja jae jb jbe jc jcxz je jg jge jl jle jmp jne jno jnp jns jo jp js lea leave lodsb lodsd lodsw loop loopne loope mov movsb movsd movsw movsx movzx mul neg nop not or out pop popa popad popf push pusha pushad pushf rcl rcr rep repe repne ret rol ror sal sar sbb scasb scasd scasw shl shr stosb stosd stosw sub test xchg xor",
            "byte dword qword tbyte word",
            &[";", "#"],
            (&[], &[("(", ")"), ("[", "]")]),
            Some(r"(?:0[xX][0-9A-Fa-f]+|[01][bB]|[0-9]+(?:\.[0-9]+)?|[0-9][0-9A-Fa-f]*[hH])"),
        ),
        profile(
            "Structured Text",
            &["st", "stx"],
            "and array at by case config constant continue do else elsif end_case end_configuration end_for end_function end_if end_program end_repeat end_resource end_step end_struct end_task end_type end_var end_while exit false for from function if implements mod not of or override program repeat return step struct then to true type until var var_access var_config var_external var_global var_input var_in_out var_output var_temp while with xor",
            "bool byte date_and_time dint dword int ldate_and_time lint lreal lword real sint string time uint udint uint ulint usint word wstring",
            &["//"],
            (&[("(*", "*)", false)], &[("(", ")"), ("[", "]")]),
            Some(r"(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?"),
        ),
        profile(
            "Siemens SCL",
            &["scl"],
            "and array at begin by case const continue do else elseif end_case end_for end_function end_if end_organization_block end_repeat end_region end_struct end_type end_var end_while exit for from function goto if implementation of or organization_block repeat return then to until var while xor",
            "bool byte char date_and_time dint dword int lint lreal lword real sint string time uint udint ulint usint word",
            &["//"],
            (&[("(*", "*)", false)], &[("(", ")"), ("[", "]")]),
            Some(r"(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?"),
        ),
        profile(
            "Siemens STL/AWL",
            &["awl", "stl"],
            "a an and andn awl awln b bcd bld c cdb cdw clr cn ct db di dii dnb dnw eb ed ew fp fn i l lb ld ldb ldw lreal lword m mb md mw n nop not ob od ow p p# pi pid po pod pow r rb rd rdb rdw s sb sd sdb sdw si slc slw spbn spb spbb spbnc spbno spbzc spbzo spn spnc spnd spnuc spnz spz sr ss st t tb td tdb tdw ti tn tr un uo x xnor xor",
            "bool byte char dint dword int real sint time udint uint word",
            &["//"],
            (&[("/*", "*/", false)], &[("(", ")"), ("[", "]")]),
            Some(r"(?:0[xX][0-9A-Fa-f]+|[0-9]+(?:\.[0-9]+)?)"),
        ),
        profile("Plain Text", &[], "", "", &[], (&[], &[]), None),
    ]
}

type ProfileSyntax<'a> = (&'a [(&'a str, &'a str, bool)], &'a [(&'a str, &'a str)]);

fn profile(
    name: &str,
    extensions: &[&str],
    keywords: &str,
    types: &str,
    line_comments: &[&str],
    syntax: ProfileSyntax<'_>,
    number: Option<&str>,
) -> LexerProfile {
    let (blocks, delimiters) = syntax;
    LexerProfile {
        id: if name == "C++" {
            "cpp".to_string()
        } else {
            name.to_ascii_lowercase()
        },
        name: name.to_string(),
        badge: match name {
            "Rust" => "RS",
            "C++" => "C++",
            "Python" => "PY",
            "Pascal" => "PAS",
            "SQL" => "SQL",
            "COBOL" => "COB",
            "Fortran" => "F",
            "BASIC" => "BAS",
            "Visual Basic" => "VB",
            "Assembly" => "ASM",
            "Structured Text" => "ST",
            "Siemens SCL" => "SCL",
            "Siemens STL/AWL" => "STL",
            "Plain Text" => "TEXT",
            _ => "UDL",
        }
        .to_string(),
        extensions: extensions
            .iter()
            .map(|value| (*value).to_string())
            .collect(),
        case_sensitive: !matches!(
            name,
            "Pascal"
                | "SQL"
                | "COBOL"
                | "Fortran"
                | "BASIC"
                | "Visual Basic"
                | "Structured Text"
                | "Siemens SCL"
                | "Siemens STL/AWL"
        ),
        builtin: true,
        keywords: words(keywords),
        types: words(types),
        types_and_builtins: words(types),
        upper_camel_types: matches!(name, "Rust" | "C++"),
        macro_suffixes: if name == "Rust" {
            vec!["!".to_string()]
        } else {
            Vec::new()
        },
        line_comments: line_comments
            .iter()
            .map(|value| (*value).to_string())
            .collect(),
        line_comment_rules: line_comments
            .iter()
            .map(|value| LexicalRule {
                token: (*value).to_string(),
                category: TokenCategory::Comment,
                ..LexicalRule::default()
            })
            .collect(),
        block_comments: blocks
            .iter()
            .map(|(open, close, nested)| BlockComment {
                open: (*open).to_string(),
                close: (*close).to_string(),
                nested: *nested,
                category: TokenCategory::Comment,
                ..BlockComment::default()
            })
            .collect(),
        strings: language_string_rules(name),
        delimiters: delimiters
            .iter()
            .map(|(open, close)| DelimiterPair {
                open: (*open).to_string(),
                close: (*close).to_string(),
                ..DelimiterPair::default()
            })
            .collect(),
        delimiter_chars: Vec::new(),
        folders: Vec::new(),
        regex: LexerRegex {
            identifier: match name {
                "Plain Text" => None,
                "SQL" => Some(r"[A-Za-z_][A-Za-z0-9_$]*".to_string()),
                _ => Some(r"[A-Za-z_][A-Za-z0-9_]*".to_string()),
            },
            number: number.map(str::to_string),
            string: None,
            custom: Vec::new(),
        },
        ..LexerProfile::default()
    }
}

fn language_string_rules(name: &str) -> Vec<LexicalRule> {
    let tokens: &[&str] = match name {
        "Plain Text" => &[],
        "Python" => &["\"\"\"", "'''", "\"", "'"],
        "C++" | "Rust" => &["\"", "'"],
        _ => &["\"", "'"],
    };
    tokens
        .iter()
        .map(|token| LexicalRule {
            token: (*token).to_string(),
            escape: Some("\\".to_string()),
            multiline: name == "Python" && token.len() == 3,
            category: TokenCategory::StringLiteral,
        })
        .collect()
}

fn words(value: &str) -> Vec<String> {
    value.split_whitespace().map(str::to_string).collect()
}

/// Compact standard-library-only XML reader for Notepad++ `<UserLang>` files.
pub fn import_notepadpp_xml(raw: &str) -> Result<LexerProfile, String> {
    let root = parse_xml(raw)?;
    if !root.name.eq_ignore_ascii_case("UserLang") {
        return Err("expected a Notepad++ <UserLang> root element".to_string());
    }
    let mut profile = LexerProfile {
        name: root.attrs.get("name").cloned().unwrap_or_default(),
        extensions: parse_notepadpp_extensions(root.attrs.get("ext").map(String::as_str)),
        ..LexerProfile::default()
    };
    if profile.name.trim().is_empty() {
        return Err("Notepad++ UserLang is missing its name".to_string());
    }

    for node in root.descendants() {
        if node.name.eq_ignore_ascii_case("Comment") {
            apply_notepadpp_comment_node(&mut profile, node);
        } else if node.name.eq_ignore_ascii_case("Keywords") {
            apply_notepadpp_keywords_node(&mut profile, node);
        }
    }
    profile.line_comments.sort();
    profile.line_comments.dedup();
    profile.keywords.sort();
    profile.keywords.dedup();
    profile.validate()?;
    Ok(profile)
}

fn parse_notepadpp_extensions(raw_ext: Option<&str>) -> Vec<String> {
    raw_ext
        .map(|ext| {
            ext.split_whitespace()
                .flat_map(|part| part.split(';'))
                .filter(|part| !part.is_empty())
                .map(|part| part.trim_start_matches('.').to_string())
                .collect()
        })
        .unwrap_or_default()
}

fn apply_notepadpp_comment_node(profile: &mut LexerProfile, node: &XmlNode) {
    if let Some(line) = node
        .attrs
        .get("lineComment")
        .filter(|value| !value.is_empty())
    {
        profile.line_comments.push(line.clone());
    }
    let open = node
        .attrs
        .get("open")
        .or_else(|| node.attrs.get("start"))
        .or_else(|| node.attrs.get("blockComment"));
    let close = node.attrs.get("close").or_else(|| node.attrs.get("end"));
    if let (Some(open), Some(close)) = (open, close)
        && !open.is_empty()
        && !close.is_empty()
    {
        profile.block_comments.push(BlockComment {
            open: open.clone(),
            close: close.clone(),
            nested: false,
            category: TokenCategory::Comment,
            ..BlockComment::default()
        });
    }
}

fn apply_notepadpp_keywords_node(profile: &mut LexerProfile, node: &XmlNode) {
    let Some(kind) = node.attrs.get("name") else {
        return;
    };
    let key = kind.to_ascii_lowercase();
    let value = node.text.trim();
    if key.starts_with("keywords2") {
        profile.types.extend(words(value));
    } else if key.starts_with("keywords") {
        profile.keywords.extend(words(value));
    } else if key.contains("delimiter") {
        profile.delimiter_chars.extend(words(value));
    } else if key.starts_with("folders in code") {
        apply_notepadpp_folder_keywords(profile, &key, value);
    } else if key.starts_with("numbers") && !value.is_empty() {
        append_notepadpp_number_regex(profile, value);
    }
}

fn apply_notepadpp_folder_keywords(profile: &mut LexerProfile, key: &str, value: &str) {
    let normalized = words(value).join(" ");
    let folder_index = key
        .find("code")
        .and_then(|start| {
            key[start + 4..]
                .chars()
                .take_while(char::is_ascii_digit)
                .collect::<String>()
                .parse::<usize>()
                .ok()
        })
        .unwrap_or(1)
        .saturating_sub(1);
    if key.contains("open") {
        get_or_create_folder(profile, folder_index).open = normalized;
    } else if key.contains("close") {
        get_or_create_folder(profile, folder_index).close = normalized;
    }
}

fn append_notepadpp_number_regex(profile: &mut LexerProfile, value: &str) {
    let alternatives = words(value)
        .iter()
        .map(|word| regex_escape(word))
        .collect::<Vec<_>>()
        .join("|");
    let pattern = format!("(?:{alternatives})[0-9A-Fa-f_]*");
    profile.regex.number = Some(match profile.regex.number.take() {
        Some(previous) => format!("(?:{previous})|(?:{pattern})"),
        None => pattern,
    });
}

fn get_or_create_folder(profile: &mut LexerProfile, index: usize) -> &mut DelimiterPair {
    while profile.folders.len() <= index {
        profile.folders.push(DelimiterPair::default());
    }
    &mut profile.folders[index]
}

fn regex_escape(value: &str) -> String {
    let mut escaped = String::new();
    for ch in value.chars() {
        if "\\.+*?()|[]{}^$".contains(ch) {
            escaped.push('\\');
        }
        escaped.push(ch);
    }
    escaped
}

#[derive(Debug, Default)]
struct XmlNode {
    name: String,
    attrs: std::collections::BTreeMap<String, String>,
    text: String,
    children: Vec<XmlNode>,
}

impl XmlNode {
    fn descendants(&self) -> Vec<&XmlNode> {
        let mut result = Vec::new();
        let mut pending = self.children.iter().collect::<Vec<_>>();
        while let Some(node) = pending.pop() {
            result.push(node);
            pending.extend(node.children.iter());
        }
        result
    }
}

fn parse_xml(raw: &str) -> Result<XmlNode, String> {
    let mut roots = Vec::<XmlNode>::new();
    let mut stack = Vec::<XmlNode>::new();
    let mut cursor = 0usize;
    while cursor < raw.len() {
        let Some(relative) = raw[cursor..].find('<') else {
            append_xml_text(&mut stack, &mut roots, &raw[cursor..])?;
            break;
        };
        let start = cursor + relative;
        if start > cursor {
            append_xml_text(&mut stack, &mut roots, &raw[cursor..start])?;
        }
        if raw[start..].starts_with("<!--") {
            let end = raw[start + 4..]
                .find("-->")
                .ok_or_else(|| "unterminated XML comment".to_string())?;
            cursor = start + 4 + end + 3;
            continue;
        }
        if raw[start..].starts_with("<![CDATA[") {
            let end = raw[start + 9..]
                .find("]]>")
                .ok_or_else(|| "unterminated CDATA section".to_string())?;
            if let Some(parent) = stack.last_mut() {
                parent.text.push_str(&raw[start + 9..start + 9 + end]);
            }
            cursor = start + 9 + end + 3;
            continue;
        }
        let end = find_tag_end(raw, start + 1).ok_or_else(|| "unterminated XML tag".to_string())?;
        let inside = raw[start + 1..end].trim();
        cursor = end + 1;
        if inside.starts_with('?') || inside.starts_with('!') {
            continue;
        }
        if let Some(close) = inside.strip_prefix('/') {
            let name = close.trim();
            let node = stack
                .pop()
                .ok_or_else(|| format!("unexpected closing XML tag </{name}>"))?;
            if node.name != name {
                return Err(format!(
                    "mismatched XML closing tag </{name}> for <{}>",
                    node.name
                ));
            }
            append_xml_node(&mut stack, &mut roots, node);
            continue;
        }
        let self_closing = inside.ends_with('/');
        let body = inside.strip_suffix('/').unwrap_or(inside).trim();
        let (name, attrs) = parse_tag_attributes(body)?;
        let node = XmlNode {
            name,
            attrs,
            text: String::new(),
            children: Vec::new(),
        };
        if self_closing {
            append_xml_node(&mut stack, &mut roots, node);
        } else {
            stack.push(node);
        }
    }
    if let Some(open) = stack.last() {
        return Err(format!("unclosed XML tag <{}>", open.name));
    }
    if roots.len() != 1 {
        return Err("expected exactly one XML root element".to_string());
    }
    Ok(roots.remove(0))
}

fn find_tag_end(raw: &str, mut cursor: usize) -> Option<usize> {
    let bytes = raw.as_bytes();
    let mut quote = None;
    while cursor < bytes.len() {
        let byte = bytes[cursor];
        if Some(byte) == quote {
            quote = None;
        } else if quote.is_none() && (byte == b'\'' || byte == b'"') {
            quote = Some(byte);
        } else if quote.is_none() && byte == b'>' {
            return Some(cursor);
        }
        cursor += 1;
    }
    None
}

fn parse_tag_attributes(
    raw: &str,
) -> Result<(String, std::collections::BTreeMap<String, String>), String> {
    let mut cursor = 0usize;
    let name = take_xml_word(raw, &mut cursor);
    if name.is_empty() {
        return Err("XML tag has no name".to_string());
    }
    let mut attrs = std::collections::BTreeMap::new();
    while cursor < raw.len() {
        skip_xml_space(raw, &mut cursor);
        if cursor >= raw.len() {
            break;
        }
        let key = take_xml_word(raw, &mut cursor);
        if key.is_empty() {
            return Err("malformed XML attribute name".to_string());
        }
        skip_xml_space(raw, &mut cursor);
        if raw.as_bytes().get(cursor) != Some(&b'=') {
            return Err(format!("XML attribute {key} is missing '='"));
        }
        cursor += 1;
        skip_xml_space(raw, &mut cursor);
        let quote = *raw
            .as_bytes()
            .get(cursor)
            .ok_or_else(|| format!("XML attribute {key} has no value"))?;
        if quote != b'\'' && quote != b'"' {
            return Err(format!("XML attribute {key} must be quoted"));
        }
        cursor += 1;
        let remaining = raw
            .get(cursor..)
            .ok_or_else(|| "invalid UTF-8 boundary in XML attribute".to_string())?;
        let length = remaining
            .as_bytes()
            .iter()
            .position(|byte| *byte == quote)
            .ok_or_else(|| format!("unterminated XML attribute {key}"))?;
        let value = decode_xml_entities(&remaining[..length])?;
        if attrs.insert(key.clone(), value).is_some() {
            return Err(format!("duplicate XML attribute {key}"));
        }
        cursor += length + 1;
    }
    Ok((name, attrs))
}

fn take_xml_word(raw: &str, cursor: &mut usize) -> String {
    let start = *cursor;
    while let Some(byte) = raw.as_bytes().get(*cursor) {
        if byte.is_ascii_whitespace() || *byte == b'=' {
            break;
        }
        *cursor += 1;
    }
    raw[start..*cursor].to_string()
}

fn skip_xml_space(raw: &str, cursor: &mut usize) {
    while raw
        .as_bytes()
        .get(*cursor)
        .is_some_and(u8::is_ascii_whitespace)
    {
        *cursor += 1;
    }
}

fn append_xml_text(
    stack: &mut [XmlNode],
    _roots: &mut Vec<XmlNode>,
    raw: &str,
) -> Result<(), String> {
    let text = decode_xml_entities(raw)?;
    if let Some(parent) = stack.last_mut() {
        parent.text.push_str(&text);
    } else if !text.trim().is_empty() {
        return Err("non-whitespace text outside XML root".to_string());
    }
    Ok(())
}

fn append_xml_node(stack: &mut [XmlNode], roots: &mut Vec<XmlNode>, node: XmlNode) {
    if let Some(parent) = stack.last_mut() {
        parent.children.push(node);
    } else {
        roots.push(node);
    }
}

fn decode_xml_entities(raw: &str) -> Result<String, String> {
    let mut out = String::with_capacity(raw.len());
    let mut cursor = 0usize;
    while let Some(relative) = raw[cursor..].find('&') {
        let start = cursor + relative;
        out.push_str(&raw[cursor..start]);
        let end = raw[start..]
            .find(';')
            .map(|offset| start + offset)
            .ok_or_else(|| "unterminated XML entity".to_string())?;
        let entity = &raw[start + 1..end];
        let decoded = match entity {
            "amp" => '&',
            "lt" => '<',
            "gt" => '>',
            "quot" => '"',
            "apos" => '\'',
            value if value.starts_with("#x") || value.starts_with("#X") => {
                u32::from_str_radix(&value[2..], 16)
                    .ok()
                    .and_then(char::from_u32)
                    .ok_or_else(|| format!("invalid XML entity &{entity};"))?
            }
            value if value.starts_with('#') => value[1..]
                .parse::<u32>()
                .ok()
                .and_then(char::from_u32)
                .ok_or_else(|| format!("invalid XML entity &{entity};"))?,
            _ => return Err(format!("unknown XML entity &{entity};")),
        };
        out.push(decoded);
        cursor = end + 1;
    }
    out.push_str(&raw[cursor..]);
    Ok(out)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn builtins_cover_requested_languages_and_compile_regexes() {
        let config = LexerConfig::default();
        assert_eq!(config.profiles.len(), 14);
        for profile in &config.profiles {
            profile.validate().unwrap();
        }
        assert!(config.get("rust").is_some());
        assert!(config.get("C++").is_some());
        assert!(config.get("python").is_some());
        assert!(config.get("Pascal").is_some());
        assert!(config.get("sql").is_some());
        assert!(config.get("COBOL").is_some());
        assert!(config.get("Fortran").is_some());
        assert!(config.get("BASIC").is_some());
        assert!(config.get("Visual Basic").is_some());
        assert!(config.get("Assembly").is_some());
        assert!(config.get("Structured Text").is_some());
        assert!(config.get("Siemens SCL").is_some());
        assert!(config.get("Siemens STL/AWL").is_some());
    }

    #[test]
    fn legacy_profiles_have_unique_ids_extensions_and_comment_metadata() {
        let config = LexerConfig::default();
        let ids = config
            .profiles
            .iter()
            .map(|profile| profile.id.as_str())
            .collect::<BTreeSet<_>>();
        assert_eq!(ids.len(), config.profiles.len());

        for (extension, profile_name) in [
            ("cbl", "COBOL"),
            ("f90", "Fortran"),
            ("bas", "BASIC"),
            ("vb", "Visual Basic"),
            ("asm", "Assembly"),
            ("st", "Structured Text"),
            ("scl", "Siemens SCL"),
            ("awl", "Siemens STL/AWL"),
        ] {
            assert_eq!(
                builtin_profile_for_extension(extension).unwrap().name,
                profile_name
            );
        }

        for name in [
            "COBOL",
            "Fortran",
            "BASIC",
            "Visual Basic",
            "Structured Text",
            "Siemens SCL",
            "Siemens STL/AWL",
        ] {
            assert!(!config.get(name).unwrap().case_sensitive, "{name}");
        }
        assert!(
            config
                .get("COBOL")
                .unwrap()
                .line_comments
                .contains(&"*>".into())
        );
        assert!(
            config
                .get("Fortran")
                .unwrap()
                .line_comments
                .contains(&"!".into())
        );
        assert!(
            config
                .get("BASIC")
                .unwrap()
                .line_comments
                .contains(&"'".into())
        );
        assert!(
            config
                .get("Structured Text")
                .unwrap()
                .block_comments
                .iter()
                .any(|comment| comment.open == "(*" && comment.close == "*)")
        );
        assert!(config.get("Assembly").unwrap().case_sensitive);
    }

    #[test]
    fn profile_and_registry_json_round_trip_and_reject_bad_regex() {
        let profile = LexerConfig::default().get("Rust").unwrap().clone();
        assert_eq!(
            LexerProfile::from_json(&profile.to_json().unwrap()).unwrap(),
            profile
        );
        let config = LexerConfig::default();
        assert_eq!(
            LexerConfig::from_json(&config.to_json().unwrap()).unwrap(),
            config
        );
        let invalid = r#"{"name":"bad","regex":{"number":"("}}"#;
        assert!(LexerProfile::from_json(invalid).is_err());
        assert!(LexerConfig::from_json("{").is_err());
    }

    #[test]
    fn registry_save_load_and_malformed_file_fall_back_to_builtins() {
        let dir = tempfile::tempdir().unwrap();
        let path = dir.path().join("lexer.json");
        let config = LexerConfig::default();
        config.save_to_file(&path).unwrap();
        assert_eq!(LexerConfig::load_or_default(&path), config);
        fs::write(&path, "not json").unwrap();
        assert_eq!(LexerConfig::load_or_default(&path), LexerConfig::default());
        assert_eq!(
            LexerConfig::load_or_default(dir.path().join("missing.json")),
            LexerConfig::default()
        );
    }

    #[test]
    fn loading_old_registry_adds_missing_builtins_without_overwriting_profiles() {
        let dir = tempfile::tempdir().unwrap();
        let path = dir.path().join("editor_lexers.json");
        let mut customized_rust = builtin_profiles()
            .into_iter()
            .find(|profile| profile.name == "Rust")
            .unwrap();
        customized_rust.keywords.push("user_keyword".into());
        let plain_text = builtin_profiles()
            .into_iter()
            .find(|profile| profile.name == "Plain Text")
            .unwrap();
        let mut custom = profile("My DSL", &["mydsl"], "custom", "", &[], (&[], &[]), None);
        custom.builtin = false;
        let previous_registry =
            LexerConfig::new(vec![customized_rust.clone(), plain_text, custom.clone()]).unwrap();
        fs::write(&path, previous_registry.to_json().unwrap()).unwrap();

        let migrated = LexerConfig::load_or_default(&path);
        assert_eq!(migrated.get("Rust"), Some(&customized_rust));
        assert_eq!(migrated.get("My DSL"), Some(&custom));
        assert!(migrated.get("Siemens SCL").is_some());
        assert_eq!(migrated.profiles.len(), 15);
        migrated.validate().unwrap();
    }

    #[test]
    fn user_profiles_can_be_removed_but_builtin_identities_are_protected() {
        let mut config = LexerConfig::default();
        let mut custom_profiles = Vec::new();
        for (name, extension) in [("First", "one"), ("Middle", "two"), ("Last", "three")] {
            let mut custom = profile(name, &[extension], "custom", "", &[], (&[], &[]), None);
            custom.builtin = false;
            config.upsert(custom.clone()).unwrap();
            custom_profiles.push(custom);
        }

        for custom in [
            &custom_profiles[2],
            &custom_profiles[1],
            &custom_profiles[0],
        ] {
            assert!(!config.is_builtin_profile(&custom.name));
            assert_eq!(config.remove_user_profile(&custom.name).unwrap(), *custom);
            assert!(config.get(&custom.name).is_none());
        }

        let mut config = LexerConfig::default();
        let builtin_names = config
            .profiles
            .iter()
            .map(|profile| profile.name.clone())
            .collect::<Vec<_>>();
        for name in builtin_names {
            assert!(config.remove_user_profile(&name).is_err());
        }

        let mut forged = config.get("Rust").unwrap().clone();
        forged.builtin = false;
        assert!(config.upsert(forged.clone()).is_err());
        assert!(LexerConfig::new(vec![forged]).is_err());

        let mut custom = profile("User", &["usr"], "user", "", &[], (&[], &[]), None);
        custom.builtin = true;
        assert!(config.upsert(custom.clone()).is_err());
        assert!(LexerConfig::new(vec![custom]).is_err());
    }

    #[test]
    fn removed_profile_falls_back_by_path_and_survives_registry_round_trip() {
        let dir = tempfile::tempdir().unwrap();
        let path = dir.path().join("editor_lexers.json");
        let mut config = LexerConfig::default();
        let mut custom = profile(
            "Temporary",
            &["tmpx"],
            "temporary",
            "",
            &[],
            (&[], &[]),
            None,
        );
        custom.builtin = false;
        config.upsert(custom).unwrap();
        assert_eq!(
            config
                .profile_for_path(Path::new("source.tmpx"), None)
                .unwrap()
                .name,
            "Temporary"
        );

        config.remove_user_profile("Temporary").unwrap();
        config.save_to_file(&path).unwrap();
        let loaded = LexerConfig::load_or_default(&path);
        assert!(loaded.get("Temporary").is_none());
        assert_eq!(
            loaded
                .profile_for_path(Path::new("source.tmpx"), None)
                .unwrap()
                .name,
            "Plain Text"
        );
    }

    #[test]
    fn imports_notepadpp_comments_keywords_numbers_delimiters_and_folders() {
        let xml = r#"<UserLang name="Demo &amp; Lang" ext="demo;dm">
          <Settings><Comments><Comment lineComment="//"/><Comment open="/*" close="*/"/></Comments></Settings>
          <KeywordLists>
            <Keywords name="Keywords1">if else while</Keywords>
            <Keywords name="Delimiters">( ) [ ]</Keywords>
            <Keywords name="Numbers, prefix1">0x 0b</Keywords>
            <Keywords name="Folders in code1, open">BEGIN</Keywords>
            <Keywords name="Folders in code1, close">END</Keywords>
          </KeywordLists></UserLang>"#;
        let profile = import_notepadpp_xml(xml).unwrap();
        assert_eq!(profile.name, "Demo & Lang");
        assert_eq!(profile.extensions, ["demo", "dm"]);
        assert_eq!(profile.keywords, ["else", "if", "while"]);
        assert_eq!(profile.line_comments, ["//"]);
        assert_eq!(profile.block_comments[0].close, "*/");
        assert_eq!(profile.delimiter_chars.len(), 4);
        assert_eq!(
            profile.folders[0],
            DelimiterPair {
                open: "BEGIN".into(),
                close: "END".into(),
                ..DelimiterPair::default()
            }
        );
        assert!(profile.regex.number.is_some());
    }

    #[test]
    fn malformed_xml_and_invalid_profile_fields_are_reported() {
        assert!(import_notepadpp_xml("<UserLang name='bad'>").is_err());
        assert!(import_notepadpp_xml("<Wrong name='bad'/>").is_err());
        assert!(import_notepadpp_xml("<UserLang name='bad' unknown='&bogus;' />").is_err());
        let mut profile = LexerProfile {
            name: "invalid".into(),
            ..LexerProfile::default()
        };
        profile.block_comments.push(BlockComment {
            open: "/*".into(),
            close: String::new(),
            nested: false,
            ..BlockComment::default()
        });
        assert!(profile.validate().is_err());
    }
}
