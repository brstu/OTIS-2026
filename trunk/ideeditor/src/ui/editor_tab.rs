use crate::{
    model::{
        analyzer::SearchMatch,
        document::{LineChangeKind, LineEnding},
        history::TextEditCommand,
        lexer::{TokenCategory, highlight_rust_to_style_string},
        lexer_config::LexerConfig,
        style_config::{
            CursorShape, EditorStyleConfig, FontFamily, FontSlantWeight, ThemePreset, UiSkin,
        },
    },
    ui::{
        minimap::{
            DocumentMinimap, MinimapChange, MinimapChangeKind, MinimapColors, MinimapMarkers,
        },
        theme::fltk_rgb,
    },
};
use fltk::{
    app, draw,
    enums::{Align, Event, Font, FrameType, Key, LabelType, Shortcut},
    group::{Flex, FlexType, Group},
    prelude::*,
    text::{PositionType, StyleTableEntryExt, TextAttr, TextBuffer, TextEditor, WrapMode},
};
use std::{
    cell::{Cell, RefCell},
    collections::{BTreeMap, BTreeSet, HashSet},
    rc::{Rc, Weak},
};

/// Сообщения графического интерфейса (передаются через канал `app::channel`).
#[derive(Debug, Clone)]
pub enum AppMsg {
    FileNew,
    FileOpen,
    FileSave,
    FileSaveAs,
    CloseActiveTab,
    CloseTab(usize),
    ActivateTab(usize),
    WindowResized,
    AppExit,
    TabSwitched,
    BufferChanged(usize),
    BufferEdited(usize, TextEditCommand),
    HighlightReady,
    CursorMoved(usize),
    EditUndo,
    EditRedo,
    EditCut,
    EditCopy,
    EditPaste,
    EditSelectAll,
    ToggleComment,
    DuplicateLineOrSelection,
    DeleteCurrentLine,
    MoveLineUp,
    MoveLineDown,
    FormatCode,
    ToggleBreakpointCurrent,
    ToggleBreakpoint(usize, usize),
    ToggleBookmark(usize, usize),
    ToggleBookmarkCurrent,
    BookmarkNext,
    BookmarkPrev,
    ToggleTokenStyle(usize),
    ClearTokenStyles,
    BookmarkCopyLines,
    BookmarkCutLines,
    BookmarkRemoveMarkedLines,
    BookmarkKeepOnlyMarkedLines,
    BookmarkClearAll,
    SearchMarkAll,
    ToggleMinimap,
    ToggleWhitespace,
    ToggleLineEnding,
    SetLineEnding(LineEnding),
    ToggleSidebar,
    ToggleBottomPanel,
    ToggleTerminalCorner,
    HideBottomPanel,
    ShowSearchPanel,
    ShowInfoPanel,
    SidebarSymbolChosen,
    SearchFind,
    SearchQueryChanged,
    SearchNext,
    SearchReplace,
    SearchReplaceAll,
    SearchResultChosen,
    BreakpointItemChosen,
    ConsoleItemChosen,
    RunCurrent,
    RunnerReady,
    DebuggerReady,
    DebugContinue,
    DebugStep,
    DebugStop,
    ZoomFontDelta(i32),
    ZoomFontReset,
    OpenStyleDialog,
    OpenLexerDialog,
    SelectLexerProfile(String),
    SelectPlainTextLexer,
    LexerConfigApplied(LexerConfig),
    CloseStyleDialog,
    StyleApplyPreset(ThemePreset),
    StyleApplySkin(UiSkin),
    StylePresetChoiceChanged,
    StyleSkinChanged,
    StyleWindowControlsChanged,
    StyleCursorShapeChanged,
    StyleGuidesChanged,
    StyleFontChanged,
    StyleFontSizeChanged,
    StylePickBackground,
    StylePickWhitespaceMarker,
    StyleResetWhitespaceMarker,
    StylePickTokenColor(TokenCategory),
    StyleWeightChanged(TokenCategory),
    StyleImportClipboardJson,
    StyleImportedJsonText(String),
    StyleImportFileJson,
}

#[derive(Clone, Copy)]
struct OverlayRenderState {
    ruler_columns: Option<usize>,
    bg_rgb: (u8, u8, u8),
    border_rgb: (u8, u8, u8),
    error_bg_rgb: (u8, u8, u8),
    error_fg_rgb: (u8, u8, u8),
    muted_rgb: (u8, u8, u8),
    gutter_bg_rgb: (u8, u8, u8),
    line_ending_label: &'static str,
}

struct OverlayData<'a> {
    index: &'a CachedTextIndex,
    breakpoints: &'a HashSet<usize>,
    bookmarks: &'a BTreeSet<usize>,
    line_changes: &'a BTreeMap<usize, LineChangeKind>,
    show_whitespace: bool,
    paused_line: usize,
    diagnostics: &'a BTreeMap<usize, String>,
    state: OverlayRenderState,
}

/// Преобразует начертание шрифта в слот FLTK `Courier..CourierBoldItalic`,
/// к которому `theme::bind_code_font_family` привязывает выбранный современный шрифт.
pub fn resolve_fltk_font(_family: FontFamily, weight: FontSlantWeight) -> Font {
    match weight {
        FontSlantWeight::Regular => Font::Courier,
        FontSlantWeight::Bold => Font::CourierBold,
        FontSlantWeight::Italic => Font::CourierItalic,
        FontSlantWeight::BoldItalic => Font::CourierBoldItalic,
    }
}

fn resolve_fltk_cursor(shape: CursorShape) -> fltk::text::Cursor {
    match shape {
        CursorShape::Line => fltk::text::Cursor::Simple,
        CursorShape::Block => fltk::text::Cursor::Block,
        CursorShape::Heavy => fltk::text::Cursor::Heavy,
        CursorShape::Caret => fltk::text::Cursor::Caret,
    }
}

type Rgb = (u8, u8, u8);
type TokenMarkerColorPair = (Rgb, Rgb, Rgb, Rgb);

const TOKEN_MARKER_COLOR_PAIRS: [TokenMarkerColorPair; 5] = [
    (
        (18, 96, 122),
        (214, 248, 255),
        (186, 238, 252),
        (10, 62, 82),
    ),
    ((118, 84, 16), (255, 238, 190), (254, 235, 168), (92, 58, 4)),
    ((20, 98, 58), (210, 252, 226), (190, 244, 212), (12, 72, 38)),
    (
        (88, 44, 128),
        (240, 220, 255),
        (228, 204, 252),
        (64, 22, 102),
    ),
    (
        (124, 52, 32),
        (255, 224, 212),
        (255, 210, 194),
        (104, 32, 14),
    ),
];

/// Формирует расширенную таблицу стилей FLTK (21 слот `'A'..'U'`):
/// * `'A'..'F'` — 6 категорий синтаксиса;
/// * `'G'` — совпадение поиска (`BgColor`);
/// * `'H'` — строка с ошибкой компиляции (`BgColorExt`);
/// * `'I'..'N'` — те же 6 категорий синтаксиса на активной строке курсора (`BgColorExt`);
/// * `'O'` — парные скобки `{}`, `()`, `[]` рядом с курсором (`BgColor`);
/// * `'P'` — текущая строка выполнения (`BgColorExt`);
/// * `'Q'..'U'` — пять слотов маркеров токенов.
pub fn build_fltk_style_table(cfg: &EditorStyleConfig) -> Vec<StyleTableEntryExt> {
    let chrome = cfg.chrome_palette();
    let background = fltk_rgb(
        cfg.background_rgb.0,
        cfg.background_rgb.1,
        cfg.background_rgb.2,
    );
    let mut entries = Vec::with_capacity(21);

    // 'A'..'F' (0..6): базовые категории синтаксиса
    for &category in &TokenCategory::ALL {
        let rule = cfg.rule(category);
        entries.push(StyleTableEntryExt {
            color: fltk_rgb(rule.rgb.0, rule.rgb.1, rule.rgb.2),
            font: resolve_fltk_font(cfg.font_family, rule.weight),
            size: cfg.font_size,
            attr: TextAttr::None,
            bgcolor: background,
        });
    }

    // 'G' (6): найденное совпадение поиска
    let plain = cfg.rule(TokenCategory::Plain);
    let search_bg = fltk_rgb(
        chrome.search_bg_rgb.0,
        chrome.search_bg_rgb.1,
        chrome.search_bg_rgb.2,
    );
    entries.push(StyleTableEntryExt {
        color: fltk_rgb(plain.rgb.0, plain.rgb.1, plain.rgb.2),
        font: resolve_fltk_font(cfg.font_family, FontSlantWeight::Bold),
        size: cfg.font_size,
        attr: TextAttr::BgColor,
        bgcolor: search_bg,
    });

    // 'H' (7): строка с точкой останова (Breakpoint)
    let breakpoint_bg = fltk_rgb(
        chrome.breakpoint_bg_rgb.0,
        chrome.breakpoint_bg_rgb.1,
        chrome.breakpoint_bg_rgb.2,
    );
    let bp_fg = if chrome.is_dark {
        fltk_rgb(255, 168, 178)
    } else {
        fltk_rgb(185, 28, 48)
    };
    entries.push(StyleTableEntryExt {
        color: bp_fg,
        font: resolve_fltk_font(cfg.font_family, plain.weight),
        size: cfg.font_size,
        attr: TextAttr::BgColorExt,
        bgcolor: breakpoint_bg,
    });

    // 'I'..'N' (8..14): категории синтаксиса на активной строке курсора (с сохранением цветов токенов)
    let active_line_bg = fltk_rgb(
        chrome.active_line_bg_rgb.0,
        chrome.active_line_bg_rgb.1,
        chrome.active_line_bg_rgb.2,
    );
    for &category in &TokenCategory::ALL {
        let rule = cfg.rule(category);
        entries.push(StyleTableEntryExt {
            color: fltk_rgb(rule.rgb.0, rule.rgb.1, rule.rgb.2),
            font: resolve_fltk_font(cfg.font_family, rule.weight),
            size: cfg.font_size,
            attr: TextAttr::BgColorExt,
            bgcolor: active_line_bg,
        });
    }

    // 'O' (14): парные скобки (), [], {} у позиции курсора
    let bracket_fg = if chrome.is_dark {
        fltk_rgb(chrome.neon_rgb.0, chrome.neon_rgb.1, chrome.neon_rgb.2)
    } else {
        fltk_rgb(chrome.text_fg.0, chrome.text_fg.1, chrome.text_fg.2)
    };
    let bracket_bg = fltk_rgb(
        chrome.accent_rgb.0,
        chrome.accent_rgb.1,
        chrome.accent_rgb.2,
    );
    entries.push(StyleTableEntryExt {
        color: bracket_fg,
        font: resolve_fltk_font(cfg.font_family, FontSlantWeight::Bold),
        size: cfg.font_size,
        attr: TextAttr::BgColor,
        bgcolor: bracket_bg,
    });

    // 'P' (15): текущая строка выполнения при остановке отладчика.
    let paused_bg = if chrome.is_dark {
        fltk_rgb(104, 76, 24)
    } else {
        fltk_rgb(255, 236, 179)
    };
    entries.push(StyleTableEntryExt {
        color: fltk_rgb(plain.rgb.0, plain.rgb.1, plain.rgb.2),
        font: resolve_fltk_font(cfg.font_family, plain.weight),
        size: cfg.font_size,
        attr: TextAttr::BgColorExt,
        bgcolor: paused_bg,
    });

    // 'Q'..'U' (16..20): token marker slots, independent of syntax categories.
    for (dark_bg, dark_fg, light_bg, light_fg) in TOKEN_MARKER_COLOR_PAIRS {
        let (background_rgb, foreground_rgb) = if chrome.is_dark {
            (dark_bg, dark_fg)
        } else {
            (light_bg, light_fg)
        };
        entries.push(StyleTableEntryExt {
            color: fltk_rgb(foreground_rgb.0, foreground_rgb.1, foreground_rgb.2),
            font: resolve_fltk_font(cfg.font_family, FontSlantWeight::Bold),
            size: cfg.font_size,
            attr: TextAttr::BgColor,
            bgcolor: fltk_rgb(background_rgb.0, background_rgb.1, background_rgb.2),
        });
    }

    entries
}

/// Cached UTF-8 line index shared by an editor tab and its draw/event callbacks.
#[derive(Debug, Default)]
pub struct CachedTextIndex {
    text: String,
    /// Byte offsets of line starts; `line_starts[0] == 0` for line 1.
    line_starts: Vec<usize>,
    revision: u64,
}

impl CachedTextIndex {
    pub fn rebuild(&mut self, text: String) {
        self.line_starts.clear();
        self.line_starts.push(0);
        self.line_starts.extend(
            text.bytes()
                .enumerate()
                .filter_map(|(idx, byte)| (byte == b'\n').then_some(idx + 1)),
        );
        self.text = text;
        self.revision = self.revision.wrapping_add(1);
    }

    pub fn text(&self) -> &str {
        &self.text
    }

    pub fn line_count(&self) -> usize {
        self.line_starts.len().max(1)
    }

    pub fn line_start_byte(&self, line: usize) -> usize {
        line.checked_sub(1)
            .and_then(|idx| self.line_starts.get(idx))
            .copied()
            .unwrap_or(self.text.len())
    }

    pub fn line_range(&self, line: usize) -> Option<(usize, usize)> {
        if line == 0 || line > self.line_count() {
            return None;
        }
        let start = self.line_start_byte(line);
        let end = self
            .line_starts
            .get(line)
            .copied()
            .unwrap_or(self.text.len());
        Some((start, end))
    }

    pub fn line_at_byte(&self, byte_pos: usize) -> usize {
        self.line_starts
            .partition_point(|&start| start <= byte_pos.min(self.text.len()))
            .max(1)
    }

    fn revision(&self) -> u64 {
        self.revision
    }
}

struct ModifyContext {
    buffer: TextBuffer,
    text_index: Rc<RefCell<CachedTextIndex>>,
    styles: TextBuffer,
    syntax: Rc<RefCell<String>>,
    replaying: Rc<Cell<bool>>,
    minimap: Rc<RefCell<DocumentMinimap>>,
    minimap_revision: Rc<Cell<u64>>,
    minimap_colors: Rc<Cell<MinimapColors>>,
    minimap_markers: Rc<RefCell<MinimapMarkers>>,
}

#[derive(Default)]
struct MinimapViewportWatch {
    active: bool,
    timeout: Option<app::TimeoutHandle>,
    last_viewport: Option<(usize, usize)>,
}

/// Визуальный компонент одной вкладки редактора внутри контейнера `Tabs`.
#[derive(Clone)]
pub struct EditorTab {
    pub doc_id: usize,
    pub container: Flex,
    pub editor: TextEditor,
    pub buffer: TextBuffer,
    pub style_buffer: TextBuffer,
    editor_host: Group,
    syntax_styles: Rc<RefCell<String>>,
    text_index: Rc<RefCell<CachedTextIndex>>,
    search_ranges: Vec<(usize, usize)>,
    search_active: bool,
    smart_highlight_ranges: Vec<(usize, usize)>,
    breakpoints: Rc<RefCell<HashSet<usize>>>,
    bookmarks: Rc<RefCell<BTreeSet<usize>>>,
    line_changes: Rc<RefCell<BTreeMap<usize, LineChangeKind>>>,
    marked_tokens: Rc<RefCell<[BTreeSet<String>; 5]>>,
    show_whitespace: Rc<Cell<bool>>,
    line_ending: LineEnding,
    minimap: Rc<RefCell<DocumentMinimap>>,
    minimap_visible: bool,
    minimap_revision: Rc<Cell<u64>>,
    minimap_colors: Rc<Cell<MinimapColors>>,
    minimap_markers: Rc<RefCell<MinimapMarkers>>,
    minimap_viewport_watch: Rc<RefCell<MinimapViewportWatch>>,
    paused_line: Rc<Cell<usize>>,

    diagnostics: Rc<RefCell<BTreeMap<usize, String>>>,
    overlay_state: Rc<Cell<OverlayRenderState>>,
    highlight_active_line: bool,
    highlight_matching_brackets: bool,
    last_decorated_cursor: Cell<i32>,
    last_selection: Rc<Cell<Option<(i32, i32)>>>,
    last_cursor: Rc<Cell<i32>>,
    last_smart_revision: Rc<Cell<u64>>,
    is_replaying_history: Rc<Cell<bool>>,
    modify_context: Rc<RefCell<Option<ModifyContext>>>,
}

impl EditorTab {
    pub fn new(
        doc_id: usize,
        tab_title: &str,
        initial_text: &str,
        style_cfg: &EditorStyleConfig,
        area: (i32, i32, i32, i32),
        sender: app::Sender<AppMsg>,
    ) -> Self {
        let (x, y, w, h) = area;
        let mut container = Flex::new(x, y, w, h, None).with_type(FlexType::Row);
        container.set_label(&format!("  {}  ", tab_title));
        container.set_label_type(LabelType::None);
        container.set_margins(0, 0, 0, 0);
        container.set_pad(0);

        let mut buffer = TextBuffer::default();
        buffer.set_tab_distance(4);
        buffer.can_undo(false);

        let initial_styles = if initial_text.is_empty() {
            String::new()
        } else if initial_text.len() <= 64 * 1024 {
            highlight_rust_to_style_string(initial_text)
        } else {
            "A".repeat(initial_text.len())
        };
        let syntax_styles = Rc::new(RefCell::new(initial_styles.clone()));

        let mut style_buffer = TextBuffer::default();
        style_buffer.set_text(&initial_styles);
        if !initial_text.is_empty() {
            buffer.set_text(initial_text);
        }
        let text_index = Rc::new(RefCell::new(CachedTextIndex::default()));
        text_index.borrow_mut().rebuild(initial_text.to_owned());

        let mut editor_host = Group::default();
        let mut editor = TextEditor::new(
            editor_host.x(),
            editor_host.y(),
            editor_host.w(),
            editor_host.h(),
            None,
        );
        editor.set_frame(FrameType::FlatBox);
        editor.set_cursor_style(resolve_fltk_cursor(style_cfg.cursor_shape));
        editor.wrap_mode(WrapMode::None, 0);
        editor.set_scrollbar_size(14);
        editor.set_linenumber_width(68);
        editor.set_linenumber_font(resolve_fltk_font(
            style_cfg.font_family,
            FontSlantWeight::Regular,
        ));
        editor.set_linenumber_size(style_cfg.font_size);
        editor.set_linenumber_align(Align::Right);
        editor.set_buffer(buffer.clone());
        editor.maintain_absolute_top_line_number(true);

        let chrome = style_cfg.chrome_palette();
        let overlay_state = Rc::new(Cell::new(OverlayRenderState {
            ruler_columns: style_cfg.column_ruler.columns(),
            bg_rgb: style_cfg.background_rgb,
            border_rgb: chrome.border_rgb,
            error_bg_rgb: chrome.breakpoint_bg_rgb,
            error_fg_rgb: chrome.text_fg,
            muted_rgb: whitespace_marker_source(style_cfg.whitespace_marker_rgb, chrome.muted_fg),
            gutter_bg_rgb: style_cfg.gutter_bg_rgb,
            line_ending_label: "LF",
        }));

        let breakpoints = Rc::new(RefCell::new(HashSet::<usize>::new()));
        let bookmarks = Rc::new(RefCell::new(BTreeSet::<usize>::new()));
        let line_changes = Rc::new(RefCell::new(BTreeMap::<usize, LineChangeKind>::new()));
        let marked_tokens = Rc::new(RefCell::new(std::array::from_fn(|_| BTreeSet::new())));
        let show_whitespace = Rc::new(Cell::new(false));
        let paused_line = Rc::new(Cell::new(0usize));
        let diagnostics = Rc::new(RefCell::new(BTreeMap::<usize, String>::new()));
        let minimap_colors = Rc::new(Cell::new(minimap_colors_for_style(style_cfg)));
        let minimap_revision = Rc::new(Cell::new(0u64));
        let minimap_markers = Rc::new(RefCell::new(MinimapMarkers::default()));
        let minimap_viewport_watch = Rc::new(RefCell::new(MinimapViewportWatch::default()));

        editor_host.end();
        let parent = container
            .as_group()
            .expect("Flex container must expose its group widget");
        let mut minimap_widget = DocumentMinimap::builder(parent, (x, y, w, h))
            .editor(editor.clone())
            .editor_host(editor_host.clone())
            .sender(sender, doc_id)
            .text_index(Rc::clone(&text_index))
            .build();
        minimap_widget.set_visible(false);
        container.fixed(minimap_widget.widget(), 0);
        let minimap = Rc::new(RefCell::new(minimap_widget));
        container.end();
        container.layout();
        editor.resize(
            editor_host.x(),
            editor_host.y(),
            editor_host.w(),
            editor_host.h(),
        );
        {
            let mut resize_editor = editor.clone();
            editor_host.resize_callback(move |_host, x, y, w, h| {
                resize_editor.resize(x, y, w, h);
            });
        }
        {
            let marker_editor = editor.clone();
            let marker_index = Rc::clone(&text_index);
            let marker_breakpoints = Rc::clone(&breakpoints);
            let marker_bookmarks = Rc::clone(&bookmarks);
            let marker_line_changes = Rc::clone(&line_changes);
            let marker_whitespace = Rc::clone(&show_whitespace);
            let marker_paused_line = Rc::clone(&paused_line);
            let marker_diagnostics = Rc::clone(&diagnostics);
            let render_state = Rc::clone(&overlay_state);
            editor_host.draw(move |host| {
                host.draw_children();
                let breakpoints = marker_breakpoints.borrow();
                let bookmarks = marker_bookmarks.borrow();
                let line_changes = marker_line_changes.borrow();
                let diagnostics = marker_diagnostics.borrow();
                let index = marker_index.borrow();
                draw_editor_overlays(
                    &marker_editor,
                    OverlayData {
                        index: &index,
                        breakpoints: &breakpoints,
                        bookmarks: &bookmarks,
                        line_changes: &line_changes,
                        show_whitespace: marker_whitespace.get(),
                        paused_line: marker_paused_line.get(),
                        diagnostics: &diagnostics,
                        state: render_state.get(),
                    },
                );
            });
        }

        let is_replaying_history = Rc::new(Cell::new(false));
        let modify_context = Rc::new(RefCell::new(Some(ModifyContext {
            buffer: buffer.clone(),
            text_index: Rc::clone(&text_index),
            styles: style_buffer.clone(),
            syntax: Rc::clone(&syntax_styles),
            replaying: Rc::clone(&is_replaying_history),
            minimap: Rc::clone(&minimap),
            minimap_revision: Rc::clone(&minimap_revision),
            minimap_colors: Rc::clone(&minimap_colors),
            minimap_markers: Rc::clone(&minimap_markers),
        })));
        // FLTK 1.5.24 does not expose a callback registration token. A weak reference
        // keeps this callback from retaining its own native text buffer.
        let weak_context = Rc::downgrade(&modify_context);
        let sender_modify = sender;
        buffer.add_modify_callback(move |pos, inserted, deleted, _restyled, deleted_text| {
            handle_buffer_modified(
                &weak_context,
                doc_id,
                sender_modify,
                (pos, inserted, deleted),
                deleted_text,
            );
        });

        let buffer_for_events = buffer.clone();
        let text_index_for_events = Rc::clone(&text_index);
        let last_selection = Rc::new(Cell::new(buffer.selection_position()));
        let last_cursor = Rc::new(Cell::new(editor.insert_position()));
        let last_smart_revision = Rc::new(Cell::new(0));
        let last_selection_for_events = Rc::clone(&last_selection);
        let last_cursor_for_events = Rc::clone(&last_cursor);
        let mut host_events = editor_host.clone();
        let minimap_for_events = Rc::clone(&minimap);
        editor.handle(move |ed, event| {
            let mut minimap = minimap_for_events.borrow_mut();
            let mut context = EditorEventContext {
                doc_id,
                index: &text_index_for_events,
                last_selection: &last_selection_for_events,
                last_cursor: &last_cursor_for_events,
                host: &mut host_events,
                minimap: &mut minimap,
                sender,
            };
            handle_editor_event(ed, event, &buffer_for_events, &mut context)
        });

        let mut tab = Self {
            doc_id,
            container,
            editor,
            buffer,
            style_buffer,
            editor_host,
            syntax_styles,
            text_index,
            search_ranges: Vec::new(),
            search_active: false,
            smart_highlight_ranges: Vec::new(),
            breakpoints,
            bookmarks,
            line_changes,
            marked_tokens,
            show_whitespace,
            line_ending: LineEnding::Lf,
            minimap,
            minimap_visible: false,
            minimap_revision,
            minimap_colors,
            minimap_markers,
            minimap_viewport_watch,
            paused_line,
            diagnostics,
            overlay_state,
            highlight_active_line: style_cfg.highlight_active_line,
            highlight_matching_brackets: style_cfg.highlight_matching_brackets,
            last_decorated_cursor: Cell::new(-1),
            last_selection,
            last_cursor,
            last_smart_revision,
            is_replaying_history,
            modify_context,
        };
        tab.apply_style_config(style_cfg);
        tab.adjust_gutter_width();
        tab.start_minimap_viewport_watch();
        tab
    }

    fn start_minimap_viewport_watch(&mut self) {
        self.minimap_viewport_watch.borrow_mut().active = true;
        let timeout = schedule_minimap_viewport_poll(
            Rc::clone(&self.minimap_viewport_watch),
            self.editor.clone(),
            Rc::clone(&self.text_index),
            Rc::clone(&self.minimap),
            0.05,
        );
        self.minimap_viewport_watch.borrow_mut().timeout = Some(timeout);
    }

    /// Delete the detached widget tree with its buffers still alive.
    pub fn dispose(self) {
        self.modify_context.borrow_mut().take();
        let mut watch = self.minimap_viewport_watch.borrow_mut();
        watch.active = false;
        if let Some(timeout) = watch.timeout.take() {
            app::remove_timeout3(timeout);
        }
        drop(watch);
        if !self.container.was_deleted() {
            Flex::delete(self.container);
        }
    }

    pub fn apply_style_config(&mut self, cfg: &EditorStyleConfig) {
        let (bg_r, bg_g, bg_b) = cfg.background_rgb;
        let (gbg_r, gbg_g, gbg_b) = cfg.gutter_bg_rgb;
        let (gfg_r, gfg_g, gfg_b) = cfg.gutter_fg_rgb;
        let chrome = cfg.chrome_palette();
        let plain = cfg.rule(TokenCategory::Plain);

        self.highlight_active_line = cfg.highlight_active_line;
        self.highlight_matching_brackets = cfg.highlight_matching_brackets;
        self.minimap_colors.set(minimap_colors_for_style(cfg));
        self.overlay_state.set(OverlayRenderState {
            ruler_columns: cfg.column_ruler.columns(),
            bg_rgb: cfg.background_rgb,
            border_rgb: chrome.border_rgb,
            error_bg_rgb: chrome.breakpoint_bg_rgb,
            error_fg_rgb: chrome.text_fg,
            muted_rgb: whitespace_marker_source(cfg.whitespace_marker_rgb, chrome.muted_fg),
            gutter_bg_rgb: cfg.gutter_bg_rgb,
            line_ending_label: self.overlay_state.get().line_ending_label,
        });

        self.container.set_color(fltk_rgb(bg_r, bg_g, bg_b));
        self.container.set_selection_color(fltk_rgb(
            chrome.inactive_tab_bg.0,
            chrome.inactive_tab_bg.1,
            chrome.inactive_tab_bg.2,
        ));
        self.container.set_label_color(fltk_rgb(
            chrome.muted_fg.0,
            chrome.muted_fg.1,
            chrome.muted_fg.2,
        ));

        self.editor.set_color(fltk_rgb(bg_r, bg_g, bg_b));
        self.editor
            .set_text_font(resolve_fltk_font(cfg.font_family, plain.weight));
        self.editor.set_text_size(cfg.font_size);
        crate::ui::theme::style_text_scrollbars(&mut self.editor, cfg);
        self.editor
            .set_text_color(fltk_rgb(plain.rgb.0, plain.rgb.1, plain.rgb.2));
        self.editor
            .set_cursor_style(resolve_fltk_cursor(cfg.cursor_shape));
        self.editor.set_cursor_color(fltk_rgb(
            chrome.cursor_rgb.0,
            chrome.cursor_rgb.1,
            chrome.cursor_rgb.2,
        ));
        self.editor.set_selection_color(fltk_rgb(
            chrome.accent_rgb.0,
            chrome.accent_rgb.1,
            chrome.accent_rgb.2,
        ));

        self.editor
            .set_linenumber_bgcolor(fltk_rgb(gbg_r, gbg_g, gbg_b));
        self.editor
            .set_linenumber_fgcolor(fltk_rgb(gfg_r, gfg_g, gfg_b));
        self.editor
            .set_linenumber_font(resolve_fltk_font(cfg.font_family, FontSlantWeight::Regular));
        self.editor.set_linenumber_size(cfg.font_size);

        self.adjust_gutter_width();
        self.editor
            .set_highlight_data_ext(self.style_buffer.clone(), build_fltk_style_table(cfg));
        self.rebuild_display_styles();
        self.refresh_minimap_snapshot();
        self.editor.redisplay_range(0, self.buffer.length());
        self.editor.redraw();
        self.editor_host.redraw();
    }

    pub fn apply_highlight_string(&mut self, style_str: &str) {
        if style_str.len() != self.buffer.length().max(0) as usize {
            return;
        }
        *self.syntax_styles.borrow_mut() = style_str.to_string();
        self.rebuild_display_styles();
        self.refresh_minimap_snapshot();
    }

    pub fn refresh_cursor_decorations(&mut self) {
        let cursor = self.editor.insert_position().max(0);
        self.last_cursor.set(cursor);
        let selection = self.buffer.selection_position();
        let index = self.text_index.borrow();
        let revision = index.revision();
        let smart_changed =
            self.last_selection.get() != selection || self.last_smart_revision.get() != revision;
        if smart_changed {
            self.smart_highlight_ranges = smart_highlight_matches(index.text(), selection);
            self.last_selection.set(selection);
            self.last_smart_revision.set(revision);
        }
        drop(index);
        if smart_changed
            || (self.last_decorated_cursor.get() != cursor
                && (self.highlight_active_line || self.highlight_matching_brackets))
        {
            self.rebuild_display_styles();
        } else {
            self.editor_host.redraw();
        }
        self.refresh_minimap_viewport();
    }

    pub fn set_search_matches(&mut self, matches: &[SearchMatch]) {
        self.search_active = true;
        self.search_ranges = matches
            .iter()
            .map(|found| (found.byte_start, found.byte_end))
            .collect();
        self.rebuild_display_styles();
        self.refresh_minimap_snapshot();
    }

    pub fn clear_search_highlights(&mut self) {
        if self.search_active || !self.search_ranges.is_empty() {
            self.search_active = false;
            self.search_ranges.clear();
            self.rebuild_display_styles();
            self.refresh_minimap_snapshot();
        }
    }

    pub fn set_breakpoints(&mut self, breakpoints: &HashSet<usize>) {
        if *self.breakpoints.borrow() == *breakpoints {
            return;
        }
        *self.breakpoints.borrow_mut() = breakpoints.clone();
        self.refresh_minimap_snapshot();
        self.editor_host.redraw();
    }

    pub fn set_bookmarks(&mut self, bookmarks: &BTreeSet<usize>) {
        if *self.bookmarks.borrow() == *bookmarks {
            return;
        }
        *self.bookmarks.borrow_mut() = bookmarks.clone();
        self.refresh_minimap_snapshot();
        self.editor_host.redraw();
    }

    pub fn set_line_changes(&mut self, changes: &BTreeMap<usize, LineChangeKind>) {
        if *self.line_changes.borrow() == *changes {
            return;
        }
        *self.line_changes.borrow_mut() = changes.clone();
        self.refresh_minimap_snapshot();
        self.editor_host.redraw();
    }

    pub fn set_token_markers<const N: usize>(&mut self, marked_tokens: &[BTreeSet<String>; N]) {
        if self
            .marked_tokens
            .borrow()
            .iter()
            .enumerate()
            .all(|(slot, current)| {
                marked_tokens
                    .get(slot)
                    .map_or_else(|| current.is_empty(), |incoming| current == incoming)
            })
        {
            return;
        }
        *self.marked_tokens.borrow_mut() =
            std::array::from_fn(|slot| marked_tokens.get(slot).cloned().unwrap_or_default());
        self.rebuild_display_styles();
        self.refresh_minimap_snapshot();
    }

    pub fn set_show_whitespace(&mut self, visible: bool) {
        if self.show_whitespace.replace(visible) == visible {
            return;
        }
        self.editor_host.redraw();
    }

    pub fn set_line_ending_label(&mut self, label: &'static str) {
        let label = if label.eq_ignore_ascii_case("CRLF") {
            "CRLF"
        } else {
            "LF"
        };
        if self.overlay_state.get().line_ending_label == label {
            return;
        }
        self.line_ending = if label == "CRLF" {
            LineEnding::CrLf
        } else {
            LineEnding::Lf
        };
        let mut state = self.overlay_state.get();
        state.line_ending_label = label;
        self.overlay_state.set(state);
        self.editor_host.redraw();
    }

    /// Read-only viewport state for navigation and end-to-end verification.
    pub fn minimap_viewport_lines(&self) -> (usize, usize) {
        self.minimap.borrow().viewport_lines()
    }

    pub fn set_minimap_visible(&mut self, visible: bool) {
        if self.minimap_visible == visible {
            return;
        }
        self.minimap_visible = visible;
        {
            let mut minimap = self.minimap.borrow_mut();
            minimap.set_visible(visible);
            self.container.fixed(
                minimap.widget(),
                if visible {
                    crate::ui::minimap::MINIMAP_WIDTH
                } else {
                    0
                },
            );
        }
        self.container.layout();
        self.editor.resize(
            self.editor_host.x(),
            self.editor_host.y(),
            self.editor_host.w(),
            self.editor_host.h(),
        );
        self.refresh_minimap_snapshot();
        self.editor_host.redraw();
    }

    pub fn set_paused_line(&mut self, line: Option<usize>) {
        let line = line.filter(|line| *line > 0).unwrap_or(0);
        if self.paused_line.replace(line) == line {
            return;
        }
        self.rebuild_display_styles();
        if line > 0 {
            let index = self.text_index.borrow();
            let position = byte_position_for_line_column(&index, line, 1) as i32;
            drop(index);
            self.editor.set_insert_position(position);
            self.editor.show_insert_position();
            self.refresh_cursor_decorations();
        }
        self.editor_host.redraw();
    }

    pub fn set_diagnostics(&mut self, diagnostics: &BTreeMap<usize, String>) {
        if *self.diagnostics.borrow() == *diagnostics {
            return;
        }
        *self.diagnostics.borrow_mut() = diagnostics.clone();
        self.rebuild_display_styles();
        self.refresh_minimap_snapshot();
    }

    pub fn clear_diagnostics(&mut self) {
        if !self.diagnostics.borrow().is_empty() {
            self.diagnostics.borrow_mut().clear();
            self.rebuild_display_styles();
            self.refresh_minimap_snapshot();
        }
    }

    pub fn replace_text_without_history(&mut self, text: &str, cursor_pos: i32) {
        self.is_replaying_history.set(true);
        self.buffer.set_text(text);
        self.is_replaying_history.set(false);
        let text_changed = self.text_index.borrow().text() != text;
        if text_changed {
            self.text_index.borrow_mut().rebuild(text.to_owned());
        }
        *self.syntax_styles.borrow_mut() = "A".repeat(text.len());
        self.search_ranges.clear();
        self.search_active = false;
        self.smart_highlight_ranges.clear();
        self.editor
            .set_insert_position(cursor_pos.clamp(0, self.buffer.length()));
        self.last_cursor.set(self.editor.insert_position());
        self.editor.show_insert_position();
        self.adjust_gutter_width();
        self.rebuild_display_styles();
        self.refresh_minimap_snapshot();
    }

    pub fn update_tab_label(&mut self, tab_title: &str) {
        self.container.set_label(&format!("  {}  ", tab_title));
    }

    pub fn adjust_gutter_width(&mut self) {
        let total_lines = self.text_index.borrow().line_count();
        let digits = total_lines.to_string().len().max(3) as i32;
        draw::set_font(self.editor.linenumber_font(), self.editor.linenumber_size());
        let measured_digit_width = self
            .editor
            .window()
            .filter(|window| window.shown())
            .map(|_| draw::width("0").ceil() as i32)
            .unwrap_or(0);
        let digit_w = measured_digit_width
            .max((self.editor.linenumber_size() * 3) / 4)
            .max(9);
        let target_width = 48 + digits * digit_w;
        if self.editor.linenumber_width() != target_width {
            self.editor.set_linenumber_width(target_width);
            self.editor.redraw();
        }
    }

    pub fn cursor_line_col(&self) -> (usize, usize) {
        let pos = self.editor.insert_position().max(0) as usize;
        let index = self.text_index.borrow();
        let line = index.line_at_byte(pos);
        let line_start = index.line_start_byte(line);
        let col = index
            .text()
            .get(line_start..pos.min(index.text().len()))
            .map(|text| text.chars().count() + 1)
            .unwrap_or(1);
        (line, col)
    }

    pub fn current_line(&self) -> usize {
        self.cursor_line_col().0
    }

    pub fn goto_line(&mut self, line: usize, column: usize) {
        let index = self.text_index.borrow();
        let position = byte_position_for_line_column(&index, line, column) as i32;
        drop(index);
        self.editor.set_insert_position(position);
        self.editor.show_insert_position();
        let _ = self.editor.take_focus();
        self.refresh_cursor_decorations();
    }

    fn refresh_minimap_viewport(&mut self) {
        let index = self.text_index.borrow();
        let (first, last) = visible_line_range(&self.editor, &index);
        self.minimap.borrow_mut().set_viewport_lines(first, last);
    }

    fn refresh_minimap_snapshot(&mut self) {
        // FLTK position conversion is not initialized until the first widget draw;
        // the minimap starts at line 1 and interaction events update its viewport.
        let index = self.text_index.borrow();
        let text = index.text();
        let markers = self.build_minimap_markers(text);
        *self.minimap_markers.borrow_mut() = markers.clone();
        let styles = self.syntax_styles.borrow().clone();
        let revision = self.minimap_revision.get();
        {
            let mut minimap = self.minimap.borrow_mut();
            minimap.set_document_snapshot(
                text,
                &styles,
                revision,
                self.minimap_colors.get(),
                markers,
            );
        }
    }

    fn build_minimap_markers(&self, text: &str) -> MinimapMarkers {
        let mut markers = MinimapMarkers {
            breakpoints: self.breakpoints.borrow().iter().copied().collect(),
            errors: self.diagnostics.borrow().keys().copied().collect(),
            bookmarks: self.bookmarks.borrow().iter().copied().collect(),
            ..MinimapMarkers::default()
        };
        if self.search_active {
            markers.search = lines_for_ranges(text, &self.search_ranges);
        }
        for (slot, tokens) in self.marked_tokens.borrow().iter().enumerate() {
            let ranges = collect_token_marker_ranges(text, tokens);
            markers.tokens[slot] = lines_for_ranges(text, &ranges);
        }
        for (&line, kind) in self.line_changes.borrow().iter() {
            let (kind, _) = minimap_change_style(kind);
            markers.changes.push(MinimapChange { line, kind });
        }
        markers
    }

    fn rebuild_display_styles(&mut self) {
        let index = self.text_index.borrow();
        let text = index.text();
        let selection = self.buffer.selection_position();
        let revision = index.revision();
        if self.last_selection.get() != selection || self.last_smart_revision.get() != revision {
            self.smart_highlight_ranges = smart_highlight_matches(text, selection);
            self.last_selection.set(selection);
            self.last_smart_revision.set(revision);
        }
        let cursor = self.editor.insert_position().clamp(0, text.len() as i32);
        self.last_decorated_cursor.set(cursor);

        let syntax_raw = self.syntax_styles.borrow();
        let mut styles = syntax_raw.as_bytes().to_vec();
        styles.resize(text.len(), b'A');
        styles.truncate(text.len());

        if self.highlight_active_line {
            apply_active_line_styles(&mut styles, &index, cursor.max(0) as usize);
        }
        if self.highlight_matching_brackets {
            apply_matching_bracket_styles(&mut styles, text, &syntax_raw, cursor as usize);
        }
        let highlight_ranges = if self.search_active {
            &self.search_ranges
        } else {
            &self.smart_highlight_ranges
        };
        apply_range_styles(&mut styles, highlight_ranges, b'G');
        apply_token_marker_styles(&mut styles, text, &self.marked_tokens.borrow());
        apply_diagnostic_and_pause_styles(
            &mut styles,
            &index,
            &self.diagnostics.borrow(),
            self.paused_line.get(),
        );

        let style_text = String::from_utf8(styles).unwrap_or_else(|_| "A".repeat(text.len()));
        self.style_buffer.set_text(&style_text);
        drop(syntax_raw);
        drop(index);
        self.editor.redisplay_range(0, self.buffer.length());
        self.editor.redraw();
        self.editor_host.redraw();
    }
}

fn apply_active_line_styles(styles: &mut [u8], index: &CachedTextIndex, cursor_byte: usize) {
    if styles.is_empty() {
        return;
    }
    let active_line = index.line_at_byte(cursor_byte);
    let Some((start, end)) = index.line_range(active_line) else {
        return;
    };
    for slot in &mut styles[start..end] {
        if (b'A'..=b'F').contains(slot) {
            *slot = *slot - b'A' + b'I';
        }
    }
}

fn apply_matching_bracket_styles(
    styles: &mut [u8],
    text: &str,
    syntax_raw: &str,
    cursor_byte: usize,
) {
    if let Some((b1, b2)) =
        find_matching_brackets(text.as_bytes(), syntax_raw.as_bytes(), cursor_byte)
        && b1 < styles.len()
        && b2 < styles.len()
    {
        styles[b1] = b'O';
        styles[b2] = b'O';
    }
}

fn apply_range_styles(styles: &mut [u8], ranges: &[(usize, usize)], style_byte: u8) {
    for &(start, end) in ranges {
        if start <= end && end <= styles.len() {
            styles[start..end].fill(style_byte);
        }
    }
}

fn apply_token_marker_styles(styles: &mut [u8], text: &str, token_sets: &[BTreeSet<String>; 5]) {
    for (slot, tokens) in token_sets.iter().enumerate() {
        let ranges = collect_token_marker_ranges(text, tokens);
        apply_range_styles(styles, &ranges, b'Q' + slot as u8);
    }
}

fn apply_diagnostic_and_pause_styles(
    styles: &mut [u8],
    index: &CachedTextIndex,
    diagnostics: &BTreeMap<usize, String>,
    paused_line: usize,
) {
    for &line in diagnostics.keys() {
        if let Some((start, end)) = index.line_range(line)
            && start < end
        {
            styles[start..end].fill(b'H');
        }
    }
    if let Some((start, end)) = index.line_range(paused_line) {
        styles[start..end].fill(b'P');
    }
}

fn minimap_colors_for_style(cfg: &EditorStyleConfig) -> MinimapColors {
    let chrome = cfg.chrome_palette();
    MinimapColors {
        background: cfg.background_rgb,
        border: chrome.border_rgb,
        foreground: cfg.rule(TokenCategory::Plain).rgb,
        viewport: chrome.active_line_bg_rgb,
        accent: chrome.neon_rgb,
        breakpoint: (235, 28, 44),
        error: (235, 28, 44),
        bookmark: (38, 139, 255),
        search: chrome.search_bg_rgb,
        tokens: std::array::from_fn(|slot| {
            let (_, dark_fg, _, light_fg) = TOKEN_MARKER_COLOR_PAIRS[slot];
            if chrome.is_dark { dark_fg } else { light_fg }
        }),
        unsaved: (245, 158, 11),
        saved_in_session: (34, 197, 94),
        syntax: std::array::from_fn(|index| cfg.rule(TokenCategory::ALL[index]).rgb),
    }
}

fn minimap_change_style(kind: &LineChangeKind) -> (MinimapChangeKind, (u8, u8, u8)) {
    match kind {
        LineChangeKind::Unsaved => (MinimapChangeKind::Unsaved, (245, 158, 11)),
        LineChangeKind::SavedInSession => (MinimapChangeKind::SavedInSession, (34, 197, 94)),
    }
}

fn lines_for_ranges(text: &str, ranges: &[(usize, usize)]) -> Vec<usize> {
    let mut lines = BTreeSet::new();
    for &(start, end) in ranges {
        if start > end
            || end > text.len()
            || !text.is_char_boundary(start)
            || !text.is_char_boundary(end)
        {
            continue;
        }
        let end = end.min(text.len());
        let first_line = text[..start].bytes().filter(|byte| *byte == b'\n').count() + 1;
        let last_position = if end > start {
            text[..end]
                .char_indices()
                .next_back()
                .map(|(position, _)| position)
                .unwrap_or(end)
        } else {
            end
        };
        let last_line = text[..last_position]
            .bytes()
            .filter(|byte| *byte == b'\n')
            .count()
            + 1;
        lines.extend(first_line..=last_line);
    }
    lines.into_iter().collect()
}

#[derive(Clone, Copy)]
struct VisibleGrid {
    top_line: usize,
    bottom_line: usize,
    top_y: i32,
    step_h: i32,
}

impl VisibleGrid {
    fn line_y(self, editor: &TextEditor, index: &CachedTextIndex, line: usize) -> Option<i32> {
        if !(self.top_line..=self.bottom_line).contains(&line) {
            return None;
        }
        let byte = index.line_start_byte(line).min(i32::MAX as usize) as i32;
        Some(editor.position_to_xy(byte).1)
    }
}

fn compute_visible_grid(editor: &TextEditor, index: &CachedTextIndex) -> Option<VisibleGrid> {
    if editor.w() <= 0 || editor.h() <= 0 || editor.text_size() <= 0 {
        return None;
    }
    let total_lines = index.line_count();
    let text_height = (editor.h() - 16).max(1);
    // xy_to_position divides by FLTK's mMaxsize, which is zero before the
    // first native draw. Timers can run before that draw, even in a shown window.
    // The maintained absolute top line is valid without native font metrics.
    let top_line = (editor.get_absolute_top_line_number().max(1) as usize).clamp(1, total_lines);
    let top_pos = index.line_start_byte(top_line).min(i32::MAX as usize) as i32;
    let top_byte = index.line_start_byte(top_line).min(i32::MAX as usize) as i32;
    let (top_x_pos, mut top_y) = editor.position_to_xy(top_byte);
    if top_x_pos <= 0 || top_y <= 0 {
        let (_, fallback_y) = editor.position_to_xy(top_pos.max(0));
        top_y = fallback_y;
    }
    let mut step_h = 0;
    for line in top_line.saturating_add(1)..=top_line.saturating_add(6).min(total_lines) {
        let byte = index.line_start_byte(line).min(i32::MAX as usize) as i32;
        let (_, y) = editor.position_to_xy(byte);
        if y > top_y {
            step_h = ((y - top_y) / (line - top_line) as i32).max(12);
            break;
        }
    }
    if step_h == 0 {
        step_h = if editor.window().is_some_and(|window| window.shown()) {
            draw::set_font(editor.text_font(), editor.text_size());
            draw::height().max(editor.text_size() + 3).max(12)
        } else {
            (editor.text_size() + 3).max(12)
        };
    }
    let rows = (text_height / step_h).max(0) as usize + 2;
    Some(VisibleGrid {
        top_line,
        bottom_line: top_line.saturating_add(rows).min(total_lines),
        top_y,
        step_h,
    })
}

fn schedule_minimap_viewport_poll(
    watch: Rc<RefCell<MinimapViewportWatch>>,
    editor: TextEditor,
    index: Rc<RefCell<CachedTextIndex>>,
    minimap: Rc<RefCell<DocumentMinimap>>,
    interval: f64,
) -> app::TimeoutHandle {
    app::add_timeout3(interval, move |_timeout| {
        {
            let mut state = watch.borrow_mut();
            if !state.active {
                return;
            }
            state.timeout = None;
        }
        if editor.was_deleted() {
            watch.borrow_mut().active = false;
            return;
        }

        let visible = editor.visible_r();
        if visible {
            let viewport = visible_line_range(&editor, &index.borrow());
            let changed = {
                let mut state = watch.borrow_mut();
                if state.last_viewport == Some(viewport) {
                    false
                } else {
                    state.last_viewport = Some(viewport);
                    true
                }
            };
            if changed {
                minimap
                    .borrow_mut()
                    .set_viewport_lines(viewport.0, viewport.1);
            }
        }

        let next_interval = if visible { 0.05 } else { 0.5 };
        let next = schedule_minimap_viewport_poll(
            Rc::clone(&watch),
            editor.clone(),
            Rc::clone(&index),
            Rc::clone(&minimap),
            next_interval,
        );
        let mut state = watch.borrow_mut();
        if state.active {
            state.timeout = Some(next);
        } else {
            app::remove_timeout3(next);
        }
    })
}

fn visible_line_range(editor: &TextEditor, index: &CachedTextIndex) -> (usize, usize) {
    if editor.w() <= 0 || editor.h() <= 0 || editor.window().is_none_or(|window| !window.shown()) {
        let first = (editor.get_absolute_top_line_number().max(1) as usize).min(index.line_count());
        let row_height = (editor.text_size() + 3).max(12) as usize;
        let rows = ((editor.h() - 16).max(1) as usize / row_height).saturating_add(2);
        return (first, first.saturating_add(rows).min(index.line_count()));
    }
    compute_visible_grid(editor, index)
        .map(|grid| (grid.top_line, grid.bottom_line))
        .unwrap_or((1, index.line_count()))
}

fn refresh_minimap_viewport(
    minimap: &mut DocumentMinimap,
    editor: &TextEditor,
    index: &CachedTextIndex,
) {
    let (first, last) = visible_line_range(editor, index);
    minimap.set_viewport_lines(first, last);
}

fn update_minimap_snapshot(context: &ModifyContext) {
    let revision = context.minimap_revision.get().wrapping_add(1);
    context.minimap_revision.set(revision);
    let index = context.text_index.borrow();
    let text = index.text();
    let styles = context.syntax.borrow().clone();
    let colors = context.minimap_colors.get();
    let markers = context.minimap_markers.borrow().clone();
    context
        .minimap
        .borrow_mut()
        .set_document_snapshot(text, &styles, revision, colors, markers);
}

fn collect_token_marker_ranges(text: &str, tokens: &BTreeSet<String>) -> Vec<(usize, usize)> {
    if tokens.is_empty() {
        return Vec::new();
    }

    let identifier_tokens = tokens
        .iter()
        .filter(|token| !token.is_empty() && token.chars().all(is_identifier_char))
        .cloned()
        .collect::<BTreeSet<_>>();
    let substring_tokens = tokens
        .iter()
        .filter(|token| !token.is_empty() && !token.chars().all(is_identifier_char));
    let mut ranges = BTreeSet::new();

    let mut token_start = None;
    for (position, character) in text.char_indices() {
        if is_identifier_char(character) {
            token_start.get_or_insert(position);
        } else if let Some(start) = token_start.take() {
            let token = &text[start..position];
            if identifier_tokens.contains(token) {
                ranges.insert((start, position));
            }
        }
    }
    if let Some(start) = token_start
        && identifier_tokens.contains(&text[start..])
    {
        ranges.insert((start, text.len()));
    }

    for token in substring_tokens {
        for (start, matched) in text.match_indices(token) {
            ranges.insert((start, start + matched.len()));
        }
    }
    ranges.into_iter().collect()
}

fn smart_highlight_matches(text: &str, selection: Option<(i32, i32)>) -> Vec<(usize, usize)> {
    let Some((start, end)) = selection else {
        return Vec::new();
    };
    let start = start.min(end).max(0) as usize;
    let end = start.max(end.max(0) as usize);
    let Some(word) = text.get(start..end) else {
        return Vec::new();
    };
    let char_count = word.chars().count();
    if !(2..=64).contains(&char_count) || !word.chars().all(is_identifier_char) {
        return Vec::new();
    }

    text.match_indices(word)
        .filter_map(|(match_start, matched)| {
            let match_end = match_start + matched.len();
            let is_whole_identifier =
                !has_identifier_before(text, match_start) && !has_identifier_after(text, match_end);
            (is_whole_identifier && (match_start, match_end) != (start, end))
                .then_some((match_start, match_end))
        })
        .collect()
}

fn has_identifier_before(text: &str, position: usize) -> bool {
    text[..position]
        .chars()
        .next_back()
        .is_some_and(is_identifier_char)
}

fn has_identifier_after(text: &str, position: usize) -> bool {
    text[position..]
        .chars()
        .next()
        .is_some_and(is_identifier_char)
}

fn is_identifier_char(character: char) -> bool {
    character == '_' || character.is_alphanumeric()
}

fn draw_editor_overlays(editor: &TextEditor, data: OverlayData<'_>) {
    let Some(grid) = compute_visible_grid(editor, data.index) else {
        return;
    };
    if let Some(cols) = data.state.ruler_columns {
        draw_column_ruler(editor, cols, data.state);
    }
    if data.show_whitespace {
        draw_whitespace_markers(
            editor,
            data.index,
            grid,
            data.state.muted_rgb,
            data.state.bg_rgb,
        );
    }
    if !data.breakpoints.is_empty() {
        draw_breakpoint_markers(editor, data.index, grid, data.breakpoints);
    }
    if !data.bookmarks.is_empty() {
        draw_bookmark_markers(
            editor,
            data.index,
            grid,
            data.bookmarks,
            data.state.gutter_bg_rgb,
        );
    }
    if !data.line_changes.is_empty() {
        draw_line_change_markers(editor, data.index, grid, data.line_changes);
    }
    if data.paused_line > 0 {
        draw_paused_marker(editor, data.index, grid, data.paused_line);
    }
    if !data.diagnostics.is_empty() {
        draw_diagnostic_overlays(
            editor,
            data.index,
            grid,
            data.diagnostics,
            data.state,
            data.show_whitespace,
        );
    }
}

#[derive(Clone, Copy)]
struct WhitespacePalette {
    core: (u8, u8, u8),
    halo: (u8, u8, u8),
    tab: (u8, u8, u8),
    eol: (u8, u8, u8),
}

fn draw_whitespace_markers(
    editor: &TextEditor,
    index: &CachedTextIndex,
    grid: VisibleGrid,
    muted_rgb: (u8, u8, u8),
    bg_rgb: (u8, u8, u8),
) {
    let text = index.text();
    let visible_height = (editor.h() - 16).max(0);
    let (first_line, last_line) = (grid.top_line, grid.bottom_line);
    let text_left = editor.x() + editor.linenumber_width();
    let width = (editor.w() - editor.linenumber_width() - 16).max(0);
    draw::push_clip(text_left, editor.y(), width, visible_height);
    draw::set_font(editor.text_font(), editor.text_size());
    let font_h = draw::height().max(editor.text_size());
    let descent = draw::descent().max(2);
    let marker_scale = whitespace_marker_scale(editor, font_h);
    let palette = WhitespacePalette {
        core: blend_overlay_rgb(muted_rgb, bg_rgb, 78),
        halo: blend_overlay_rgb(muted_rgb, bg_rgb, 25),
        tab: blend_overlay_rgb(muted_rgb, bg_rgb, 78),
        eol: blend_overlay_rgb(muted_rgb, bg_rgb, 78),
    };
    for line in first_line..=last_line {
        let Some((start, end)) = index.line_range(line) else {
            continue;
        };
        let content_end = text[start..end].trim_end_matches(['\r', '\n']).len() + start;
        let (row_y, center_y) = whitespace_row_metrics(editor, start, font_h, descent);
        if row_y + font_h < editor.y() || row_y > editor.y() + visible_height {
            continue;
        }
        draw_whitespace_line(
            editor,
            text,
            (start, content_end),
            (row_y, center_y),
            text_left,
            palette,
            marker_scale,
        );
        if end > content_end {
            draw_eol_marker(editor, content_end, center_y, palette.eol, marker_scale);
        }
    }
    draw::pop_clip();
}

fn whitespace_marker_scale(editor: &TextEditor, font_height: i32) -> f32 {
    let dpi = editor
        .window()
        .map(|window| app::screen_scale(window.screen_num()))
        .unwrap_or(1.0);
    whitespace_marker_scale_for_metrics(font_height, dpi)
}

fn whitespace_marker_scale_for_metrics(font_height: i32, dpi: f32) -> f32 {
    (font_height as f32 / 14.0 * dpi.clamp(1.0, 3.0)).clamp(0.9, 3.5)
}

fn whitespace_row_metrics(
    editor: &TextEditor,
    start: usize,
    font_h: i32,
    descent: i32,
) -> (i32, i32) {
    let (_, row_y) = editor.position_to_xy(start.min(i32::MAX as usize) as i32);
    let baseline_y = row_y + font_h - descent;
    let center_offset = (editor.text_size().saturating_mul(35) + 50) / 100;
    (row_y, baseline_y - center_offset.max(3))
}

fn draw_whitespace_line(
    editor: &TextEditor,
    text: &str,
    range: (usize, usize),
    row: (i32, i32),
    text_left: i32,
    palette: WhitespacePalette,
    marker_scale: f32,
) {
    let (start, end) = range;
    let (row_y, center_y) = row;
    let line = &text[start..end];
    let mut offset = 0usize;
    while offset < line.len() {
        let character = line.as_bytes()[offset];
        if character == b' ' {
            let run_start = offset;
            while line.as_bytes().get(offset) == Some(&b' ') {
                offset += 1;
            }
            draw_space_run(
                editor,
                (start + run_start, start + offset),
                (row_y, center_y),
                text_left,
                palette,
                marker_scale,
            );
        } else {
            if character == b'\t' {
                draw_tab_marker(editor, start + offset, center_y, palette.tab, marker_scale);
            }
            offset += line[offset..].chars().next().map_or(1, char::len_utf8);
        }
    }
}

fn draw_space_run(
    editor: &TextEditor,
    range: (usize, usize),
    row: (i32, i32),
    text_left: i32,
    palette: WhitespacePalette,
    marker_scale: f32,
) {
    let (run_start, run_end) = range;
    let (row_y, center_y) = row;
    let visible_start = editor
        .xy_to_position(text_left, row_y + 1, PositionType::Character)
        .max(run_start.min(i32::MAX as usize) as i32) as usize;
    let visible_start = visible_start.min(run_end);
    let count = run_end.saturating_sub(visible_start);
    if count == 0 {
        return;
    }
    let (x_start, _) = editor.position_to_xy(visible_start.min(i32::MAX as usize) as i32);
    let (x_end, _) = editor.position_to_xy(run_end.min(i32::MAX as usize) as i32);
    if x_end <= x_start {
        return;
    }
    let span = i64::from(x_end - x_start);
    let count_i64 = count as i64;
    let denominator = 2 * count_i64;
    for index in 0..count_i64 {
        let numerator = (2 * index + 1) * span + denominator / 2;
        let center_x = x_start + (numerator / denominator) as i32;
        draw_soft_space_dot(center_x, center_y, palette.core, palette.halo, marker_scale);
    }
}

#[cfg(test)]
fn interpolate_space_centers(x_start: i32, x_end: i32, count: usize) -> Vec<i32> {
    let span = i64::from(x_end - x_start);
    let count = count as i64;
    if span <= 0 || count <= 0 {
        return Vec::new();
    }
    let denominator = 2 * count;
    (0..count)
        .map(|index| {
            let numerator = (2 * index + 1) * span + denominator / 2;
            x_start + (numerator / denominator) as i32
        })
        .collect()
}

fn draw_soft_space_dot(cx: i32, cy: i32, core: (u8, u8, u8), halo: (u8, u8, u8), scale: f32) {
    let radius = (scale * 0.65).round().max(1.0) as i32;
    let halo_radius = radius + (scale * 0.55).round().max(1.0) as i32;
    draw::set_draw_color(fltk_rgb(halo.0, halo.1, halo.2));
    draw::draw_rectf(cx - halo_radius, cy, halo_radius * 2 + 1, 1);
    draw::draw_rectf(cx, cy - halo_radius, 1, halo_radius * 2 + 1);
    draw::set_draw_color(fltk_rgb(core.0, core.1, core.2));
    draw::draw_rectf(cx - radius, cy - radius, radius * 2 + 1, radius * 2 + 1);
}

fn draw_tab_marker(
    editor: &TextEditor,
    byte: usize,
    center_y: i32,
    color: (u8, u8, u8),
    scale: f32,
) {
    let (x1, _) = editor.position_to_xy(byte.min(i32::MAX as usize) as i32);
    let (x2, _) = editor.position_to_xy(byte.saturating_add(1).min(i32::MAX as usize) as i32);
    let thickness = (scale * 0.7).round().max(1.0) as i32;
    if x2 - x1 < thickness * 4 + 2 {
        return;
    }
    let inset = (scale * 1.5).round().max(1.0) as i32;
    draw::set_draw_color(fltk_rgb(color.0, color.1, color.2));
    draw::draw_rectf(
        x1 + inset,
        center_y,
        (x2 - x1 - inset * 2).max(1),
        thickness,
    );
    draw::draw_rectf(
        x2 - inset - thickness,
        center_y - thickness,
        thickness,
        thickness,
    );
    draw::draw_rectf(
        x2 - inset - thickness,
        center_y + thickness,
        thickness,
        thickness,
    );
}

fn draw_eol_marker(
    editor: &TextEditor,
    byte: usize,
    center_y: i32,
    color: (u8, u8, u8),
    scale: f32,
) {
    let (eol_x, _) = editor.position_to_xy(byte.min(i32::MAX as usize) as i32);
    let unit = scale.round().max(1.0) as i32;
    let gx = eol_x + unit * 2;
    draw::set_draw_color(fltk_rgb(color.0, color.1, color.2));
    draw::draw_rectf(gx + unit * 3, center_y - unit * 2, unit, unit * 3);
    draw::draw_rectf(gx + unit, center_y + unit, unit * 3, unit);
    draw::draw_rectf(gx + unit, center_y, unit, unit);
    draw::draw_rectf(gx + unit, center_y + unit * 2, unit, unit);
}

fn whitespace_marker_source(
    override_rgb: Option<(u8, u8, u8)>,
    theme_muted_rgb: (u8, u8, u8),
) -> (u8, u8, u8) {
    override_rgb.unwrap_or(theme_muted_rgb)
}

fn blend_overlay_rgb(
    foreground: (u8, u8, u8),
    background: (u8, u8, u8),
    weight: u16,
) -> (u8, u8, u8) {
    let inverse = 100 - weight;
    (
        ((u16::from(foreground.0) * weight + u16::from(background.0) * inverse) / 100) as u8,
        ((u16::from(foreground.1) * weight + u16::from(background.1) * inverse) / 100) as u8,
        ((u16::from(foreground.2) * weight + u16::from(background.2) * inverse) / 100) as u8,
    )
}

fn draw_diagnostic_overlays(
    editor: &TextEditor,
    index: &CachedTextIndex,
    grid: VisibleGrid,
    diagnostics: &BTreeMap<usize, String>,
    state: OverlayRenderState,
    line_endings_visible: bool,
) {
    let text_left = editor.x() + editor.linenumber_width();
    let text_width = (editor.w() - editor.linenumber_width() - 16).max(0);
    let text_height = (editor.h() - 16).max(0);
    if text_width <= 0 || text_height <= 0 {
        return;
    }
    let text = index.text();
    draw::push_clip(text_left, editor.y(), text_width, text_height);
    for (&line, message) in diagnostics.range(grid.top_line..=grid.bottom_line) {
        let Some(row_y) = grid.line_y(editor, index, line) else {
            continue;
        };
        let Some((start, end)) = index.line_range(line) else {
            continue;
        };
        let content_end = text[start..end].trim_end_matches(['\r', '\n']).len() + start;
        if start == content_end && line == index.line_count() {
            draw::set_draw_color(fltk_rgb(
                state.error_bg_rgb.0,
                state.error_bg_rgb.1,
                state.error_bg_rgb.2,
            ));
            draw::draw_rectf(text_left, row_y, text_width, grid.step_h);
        }
        let (end_x, _) = editor.position_to_xy(content_end.min(i32::MAX as usize) as i32);
        let label_offset = if line_endings_visible && end > content_end {
            14
        } else {
            22
        };
        let draw_x = end_x.max(text_left) + label_offset;
        draw::set_font(Font::CourierItalic, (editor.text_size() - 1).max(10));
        draw::set_draw_color(fltk_rgb(
            state.error_fg_rgb.0,
            state.error_fg_rgb.1,
            state.error_fg_rgb.2,
        ));
        let label_y = row_y + grid.step_h - draw::descent();
        draw::draw_text2("//", draw_x, label_y, 14, grid.step_h, Align::Left);
        draw::draw_text2(
            message,
            draw_x + 14,
            label_y,
            (text_left + text_width - draw_x - 14).max(0),
            grid.step_h,
            Align::Left,
        );
    }
    draw::pop_clip();
}

fn draw_column_ruler(editor: &TextEditor, cols: usize, st: OverlayRenderState) {
    let gutter_w = editor.linenumber_width();
    let text_left = editor.x() + gutter_w;
    let text_w = (editor.w() - gutter_w - 16).max(0);
    let text_h = (editor.h() - 16).max(0);
    if text_w <= 24 || text_h <= 10 {
        return;
    }

    draw::set_font(Font::Courier, editor.text_size());
    let char_w = draw::width("0").max(4.0);
    let horizontal_offset = (editor.scroll_col().max(0) as f64 * char_w).round() as i32;
    let base_x = text_left + 3 - horizontal_offset;
    let ruler_x = (base_x as f64 + char_w * (cols as f64)).round() as i32;
    if ruler_x < text_left || ruler_x >= text_left + text_w {
        return;
    }

    let rr = ((st.bg_rgb.0 as u16 * 3 + st.border_rgb.0 as u16 * 2) / 5) as u8;
    let rg = ((st.bg_rgb.1 as u16 * 3 + st.border_rgb.1 as u16 * 2) / 5) as u8;
    let rb = ((st.bg_rgb.2 as u16 * 3 + st.border_rgb.2 as u16 * 2) / 5) as u8;
    draw::push_clip(text_left, editor.y(), text_w, text_h);
    draw::set_draw_rgb_color(rr, rg, rb);
    draw::draw_yxline(ruler_x, editor.y(), editor.y() + text_h - 1);
    draw::pop_clip();
}

const BP_DOT_SIZE: i32 = 10;
const BP_DOT_BORDER_RGB: (u8, u8, u8) = (150, 12, 24);
const BP_DOT_FILL_RGB: (u8, u8, u8) = (235, 28, 44);

fn draw_breakpoint_markers(
    editor: &TextEditor,
    index: &CachedTextIndex,
    grid: VisibleGrid,
    breakpoints: &HashSet<usize>,
) {
    let gutter_width = editor.linenumber_width().min(editor.w()).max(0);
    let text_height = (editor.h() - 16).max(0);
    let dot_x = editor.x() + 4;
    let border_color = fltk_rgb(
        BP_DOT_BORDER_RGB.0,
        BP_DOT_BORDER_RGB.1,
        BP_DOT_BORDER_RGB.2,
    );
    let fill_color = fltk_rgb(BP_DOT_FILL_RGB.0, BP_DOT_FILL_RGB.1, BP_DOT_FILL_RGB.2);
    draw::push_clip(editor.x(), editor.y(), gutter_width, text_height);
    for line in grid.top_line..=grid.bottom_line {
        if !breakpoints.contains(&line) {
            continue;
        }
        let Some(row_y) = grid.line_y(editor, index, line) else {
            continue;
        };
        let dot_y = row_y + ((grid.step_h - BP_DOT_SIZE) / 2).max(1);
        if dot_y + BP_DOT_SIZE >= editor.y() && dot_y < editor.y() + text_height {
            draw::draw_circle_fill(dot_x, dot_y, BP_DOT_SIZE, border_color);
            draw::draw_circle_fill(dot_x + 1, dot_y + 1, BP_DOT_SIZE - 2, fill_color);
        }
    }
    draw::pop_clip();
}

fn draw_bookmark_markers(
    editor: &TextEditor,
    index: &CachedTextIndex,
    grid: VisibleGrid,
    bookmarks: &BTreeSet<usize>,
    gutter_bg_rgb: (u8, u8, u8),
) {
    let gutter_width = editor.linenumber_width().min(editor.w()).max(0);
    let text_height = (editor.h() - 16).max(0);
    draw::push_clip(editor.x(), editor.y(), gutter_width, text_height);
    for &line in bookmarks.range(grid.top_line..=grid.bottom_line) {
        let Some(row_y) = grid.line_y(editor, index, line) else {
            continue;
        };
        let top = row_y + ((grid.step_h - 12) / 2).max(1);
        let left = editor.x() + 17;
        draw::set_draw_color(fltk_rgb(16, 74, 158));
        draw::draw_rectf(left, top, 10, 12);
        draw::set_draw_color(fltk_rgb(gutter_bg_rgb.0, gutter_bg_rgb.1, gutter_bg_rgb.2));
        draw::draw_polygon(left, top + 11, left + 5, top + 8, left + 10, top + 11);
        draw::set_draw_color(fltk_rgb(38, 139, 255));
        draw::draw_rectf(left + 1, top + 1, 8, 10);
        draw::set_draw_color(fltk_rgb(gutter_bg_rgb.0, gutter_bg_rgb.1, gutter_bg_rgb.2));
        draw::draw_polygon(left + 1, top + 10, left + 5, top + 8, left + 9, top + 10);
    }
    draw::pop_clip();
}

fn draw_line_change_markers(
    editor: &TextEditor,
    index: &CachedTextIndex,
    grid: VisibleGrid,
    changes: &BTreeMap<usize, LineChangeKind>,
) {
    let gutter_width = editor.linenumber_width().min(editor.w()).max(0);
    let text_height = (editor.h() - 16).max(0);
    let seam_x = editor.x() + gutter_width;
    draw::push_clip(editor.x(), editor.y(), gutter_width + 4, text_height);
    for (&line, kind) in changes.range(grid.top_line..=grid.bottom_line) {
        let (_, color) = minimap_change_style(kind);
        let Some(row_y) = grid.line_y(editor, index, line) else {
            continue;
        };
        draw::set_draw_color(fltk_rgb(color.0, color.1, color.2));
        draw::draw_rectf(seam_x, row_y, 3, grid.step_h);
    }
    draw::pop_clip();
}

fn draw_paused_marker(
    editor: &TextEditor,
    index: &CachedTextIndex,
    grid: VisibleGrid,
    line: usize,
) {
    let gutter_width = editor.linenumber_width().min(editor.w()).max(0);
    let text_height = (editor.h() - 16).max(0);
    draw::push_clip(editor.x(), editor.y(), gutter_width, text_height);
    let Some(row_y) = grid.line_y(editor, index, line) else {
        draw::pop_clip();
        return;
    };
    let center_y = row_y + (grid.step_h / 2).max(1);
    let left_x = editor.x() + 3;
    let tip_x = (editor.x() + 15).min(editor.x() + gutter_width - 1);
    let mid_x = tip_x - 5;
    draw::set_draw_color(fltk_rgb(255, 196, 48));
    draw::draw_line(left_x, center_y, mid_x, center_y);
    draw::draw_line(mid_x, center_y - 5, tip_x, center_y);
    draw::draw_line(tip_x, center_y, mid_x, center_y + 5);
    draw::pop_clip();
}

fn send_ctrl_wheel_zoom(sender: app::Sender<AppMsg>) {
    match app::event_dy() {
        app::MouseWheel::Up => sender.send(AppMsg::ZoomFontDelta(1)),
        app::MouseWheel::Down => sender.send(AppMsg::ZoomFontDelta(-1)),
        _ => {}
    }
}

fn is_pointer_in_rect(x: i32, y: i32, w: i32, h: i32) -> bool {
    let mx = app::event_x();
    let my = app::event_y();
    mx >= x && mx < x + w && my >= y && my < y + h
}

fn handle_buffer_modified(
    weak_context: &Weak<RefCell<Option<ModifyContext>>>,
    doc_id: usize,
    sender: app::Sender<AppMsg>,
    delta: (i32, i32, i32),
    deleted_text: &str,
) {
    let (pos, inserted, deleted) = delta;
    if inserted <= 0 && deleted <= 0 {
        return;
    }
    let Some(context_rc) = weak_context.upgrade() else {
        return;
    };
    let mut context_guard = context_rc.borrow_mut();
    let Some(context) = context_guard.as_mut() else {
        return;
    };

    // Build canonical history coordinates before the cached pre-edit snapshot is replaced.
    let raw_after = context.buffer.text();
    let canonical_command = if raw_after.contains("\r\n")
        || deleted_text.contains("\r\n")
        || context.text_index.borrow().text().contains("\r\n")
    {
        let mut raw_before = raw_after.clone();
        let start = pos.max(0) as usize;
        let end = start.saturating_add(inserted.max(0) as usize);
        if raw_before.get(start..end).is_some() {
            raw_before.replace_range(start..end, deleted_text);
            Some(TextEditCommand::between(
                &crate::model::text_ops::normalize_to_lf(&raw_before),
                &crate::model::text_ops::normalize_to_lf(&raw_after),
                crate::model::text_ops::normalized_position(
                    &raw_before,
                    start + deleted.max(0) as usize,
                ) as i32,
                crate::model::text_ops::normalized_position(&raw_after, end) as i32,
            ))
        } else {
            None
        }
    } else {
        None
    };
    sync_modified_style_buffers(context, pos, inserted, deleted);
    context
        .text_index
        .borrow_mut()
        .rebuild(context.buffer.text());
    update_minimap_snapshot(context);
    if context.replaying.get() {
        return;
    }

    let inserted_text = if inserted > 0 {
        context
            .buffer
            .text_range(pos, pos + inserted)
            .unwrap_or_default()
    } else {
        String::new()
    };
    let command = TextEditCommand::new(
        pos.max(0) as usize,
        deleted_text,
        inserted_text,
        pos.saturating_add(deleted),
        pos.saturating_add(inserted),
    );
    sender.send(AppMsg::BufferEdited(
        doc_id,
        canonical_command.unwrap_or(command),
    ));
}

fn sync_modified_style_buffers(context: &mut ModifyContext, pos: i32, inserted: i32, deleted: i32) {
    if deleted > 0 {
        context.styles.remove(pos, pos + deleted);
    }
    if inserted > 0 {
        context.styles.insert(pos, &"A".repeat(inserted as usize));
    }

    let mut syntax = context.syntax.borrow_mut();
    let start = pos.max(0) as usize;
    let end = start.saturating_add(deleted.max(0) as usize);
    if end <= syntax.len() {
        syntax.replace_range(start..end, &"A".repeat(inserted.max(0) as usize));
    } else {
        *syntax = "A".repeat(context.buffer.length().max(0) as usize);
    }
}

struct EditorEventContext<'a> {
    doc_id: usize,
    index: &'a Rc<RefCell<CachedTextIndex>>,
    last_selection: &'a Cell<Option<(i32, i32)>>,
    last_cursor: &'a Cell<i32>,
    host: &'a mut Group,
    minimap: &'a mut DocumentMinimap,
    sender: app::Sender<AppMsg>,
}

fn handle_editor_event(
    ed: &mut TextEditor,
    event: Event,
    buffer: &TextBuffer,
    context: &mut EditorEventContext<'_>,
) -> bool {
    match event {
        Event::Push => {
            let index = context.index.borrow();
            let handled = handle_editor_gutter_click(ed, &index, context.doc_id, context.sender);
            refresh_minimap_viewport(context.minimap, ed, &index);
            drop(index);
            if !handled
                && selection_or_cursor_changed(
                    ed,
                    buffer,
                    context.last_selection,
                    context.last_cursor,
                )
            {
                context.sender.send(AppMsg::CursorMoved(context.doc_id));
            }
            handled
        }
        Event::MouseWheel => {
            let index = context.index.borrow();
            handle_editor_wheel(ed, &index, context.host, context.minimap, context.sender)
        }
        Event::KeyDown => handle_editor_key_down(ed, buffer, context.doc_id, context.sender),
        Event::KeyUp | Event::Released | Event::Drag => {
            let index = context.index.borrow();
            context.host.redraw();
            refresh_minimap_viewport(context.minimap, ed, &index);
            let mut widget = context.minimap.widget().clone();
            widget.redraw();
            drop(index);
            if selection_or_cursor_changed(ed, buffer, context.last_selection, context.last_cursor)
            {
                context.sender.send(AppMsg::CursorMoved(context.doc_id));
            }
            false
        }
        _ => false,
    }
}

fn selection_or_cursor_changed(
    editor: &TextEditor,
    buffer: &TextBuffer,
    last_selection: &Cell<Option<(i32, i32)>>,
    last_cursor: &Cell<i32>,
) -> bool {
    let selection = buffer.selection_position();
    let cursor = editor.insert_position();
    let changed = last_selection.get() != selection || last_cursor.get() != cursor;
    last_selection.set(selection);
    last_cursor.set(cursor);
    changed
}

fn gutter_line_at_y(editor: &TextEditor, index: &CachedTextIndex, mouse_y: i32) -> usize {
    let Some(grid) = compute_visible_grid(editor, index) else {
        return 1;
    };
    let raw_offset = (mouse_y - grid.top_y).div_euclid(grid.step_h);
    let mut line = (grid.top_line as i32 + raw_offset)
        .clamp(1, index.line_count().min(i32::MAX as usize) as i32) as usize;
    let current_y = grid.line_y(editor, index, line).unwrap_or(grid.top_y);
    if line < index.line_count()
        && grid
            .line_y(editor, index, line + 1)
            .is_some_and(|next_y| mouse_y >= next_y)
    {
        line += 1;
    } else if mouse_y < current_y && line > 1 {
        line -= 1;
    }
    line
}

fn handle_editor_gutter_click(
    ed: &TextEditor,
    index: &CachedTextIndex,
    doc_id: usize,
    sender: app::Sender<AppMsg>,
) -> bool {
    let mouse_x = app::event_x();
    if mouse_x < ed.x() || mouse_x >= ed.x() + ed.linenumber_width() {
        return false;
    }
    let button = app::event_mouse_button();
    let state = app::event_state();
    let ctrl = state.contains(Shortcut::Ctrl);
    let shift = state.contains(Shortcut::Shift);
    let alt = state.contains(Shortcut::Alt);
    let bookmark_click = !shift
        && !alt
        && ((ctrl && button == app::MouseButton::Left) || button == app::MouseButton::Right);
    if bookmark_click {
        let line = gutter_line_at_y(ed, index, app::event_y());
        sender.send(AppMsg::ToggleBookmark(doc_id, line));
        return true;
    }
    if button != app::MouseButton::Left || ctrl || shift || alt {
        return false;
    }
    let line = gutter_line_at_y(ed, index, app::event_y());
    sender.send(AppMsg::ToggleBreakpoint(doc_id, line));
    true
}

fn handle_editor_wheel(
    ed: &mut TextEditor,
    index: &CachedTextIndex,
    host: &mut Group,
    minimap: &mut DocumentMinimap,
    sender: app::Sender<AppMsg>,
) -> bool {
    if !is_pointer_in_rect(ed.x(), ed.y(), ed.w(), ed.h()) {
        return false;
    }
    if app::event_state().contains(Shortcut::Ctrl) {
        send_ctrl_wheel_zoom(sender);
        return true;
    }
    let (first, _) = visible_line_range(ed, index);
    let step = match app::event_dy() {
        app::MouseWheel::Up => -3isize,
        app::MouseWheel::Down => 3isize,
        _ => 0,
    };
    if step != 0 {
        let col = ed.scroll_col().max(0);
        ed.scroll(first.saturating_add_signed(step).max(1) as i32, col);
        refresh_minimap_viewport(minimap, ed, index);
        host.redraw();
        let mut widget = minimap.widget().clone();
        widget.redraw();
    }
    true
}

fn handle_editor_key_down(
    ed: &TextEditor,
    buffer: &TextBuffer,
    doc_id: usize,
    sender: app::Sender<AppMsg>,
) -> bool {
    let key = app::event_key();
    let state = app::event_state();
    let msg = bookmark_or_alt_shortcut_msg(key, state)
        .or_else(|| debug_shortcut_msg(key, state, ed, buffer, doc_id))
        .or_else(|| ctrl_editor_shortcut_msg(key, state));
    if let Some(message) = msg {
        sender.send(message);
        true
    } else {
        false
    }
}

fn bookmark_or_alt_shortcut_msg(key: Key, state: Shortcut) -> Option<AppMsg> {
    let has_shift = state.contains(Shortcut::Shift);
    let has_ctrl = state.contains(Shortcut::Ctrl);
    let has_alt = state.contains(Shortcut::Alt);
    if key == Key::F2 && !has_alt {
        return Some(match (has_ctrl, has_shift) {
            (true, true) => AppMsg::BookmarkClearAll,
            (true, false) => AppMsg::ToggleBookmarkCurrent,
            (false, true) => AppMsg::BookmarkPrev,
            (false, false) => AppMsg::BookmarkNext,
        });
    }
    if has_alt && !has_ctrl && !has_shift {
        return match key {
            Key::Up => Some(AppMsg::MoveLineUp),
            Key::Down => Some(AppMsg::MoveLineDown),
            _ => None,
        };
    }
    None
}

fn debug_shortcut_msg(
    key: Key,
    state: Shortcut,
    ed: &TextEditor,
    buffer: &TextBuffer,
    doc_id: usize,
) -> Option<AppMsg> {
    match key {
        Key::F5 => Some(if state.contains(Shortcut::Shift) {
            AppMsg::DebugStop
        } else {
            AppMsg::DebugContinue
        }),
        Key::F10 => Some(AppMsg::DebugStep),
        Key::F8 => {
            let position = ed.insert_position().max(0);
            let line = (buffer.count_lines(0, position) + 1) as usize;
            Some(AppMsg::ToggleBreakpoint(doc_id, line))
        }
        _ => None,
    }
}

fn ctrl_editor_shortcut_msg(key: Key, state: Shortcut) -> Option<AppMsg> {
    if !state.contains(Shortcut::Ctrl) {
        return None;
    }
    let has_shift = state.contains(Shortcut::Shift);
    if key == Key::from_char('/') {
        return Some(AppMsg::ToggleComment);
    }
    if key == Key::from_char('z') {
        return Some(if has_shift {
            AppMsg::EditRedo
        } else {
            AppMsg::EditUndo
        });
    }
    if key == Key::from_char('y') {
        return Some(AppMsg::EditRedo);
    }
    if has_shift {
        ctrl_shift_editor_shortcut_msg(key)
    } else {
        ctrl_plain_editor_shortcut_msg(key)
    }
}

fn ctrl_shift_editor_shortcut_msg(key: Key) -> Option<AppMsg> {
    if key == Key::from_char('k') {
        Some(AppMsg::DeleteCurrentLine)
    } else if key == Key::Up {
        Some(AppMsg::MoveLineUp)
    } else if key == Key::Down {
        Some(AppMsg::MoveLineDown)
    } else if key == Key::from_char('=') || key == Key::from_char('+') {
        Some(AppMsg::ZoomFontDelta(1))
    } else {
        None
    }
}

fn ctrl_plain_editor_shortcut_msg(key: Key) -> Option<AppMsg> {
    if key == Key::from_char('d') {
        Some(AppMsg::DuplicateLineOrSelection)
    } else if key == Key::from_char('=') || key == Key::from_char('+') {
        Some(AppMsg::ZoomFontDelta(1))
    } else if key == Key::from_char('-') {
        Some(AppMsg::ZoomFontDelta(-1))
    } else if key == Key::from_char('0') {
        Some(AppMsg::ZoomFontReset)
    } else {
        None
    }
}

fn find_matching_brackets(
    bytes: &[u8],
    syntax_styles: &[u8],
    cursor: usize,
) -> Option<(usize, usize)> {
    let anchor = resolve_bracket_anchor(bytes, syntax_styles, cursor)?;
    match bytes[anchor] {
        b'(' => scan_forward_bracket(bytes, syntax_styles, anchor, b'(', b')'),
        b'[' => scan_forward_bracket(bytes, syntax_styles, anchor, b'[', b']'),
        b'{' => scan_forward_bracket(bytes, syntax_styles, anchor, b'{', b'}'),
        b')' => scan_backward_bracket(bytes, syntax_styles, anchor, b'(', b')'),
        b']' => scan_backward_bracket(bytes, syntax_styles, anchor, b'[', b']'),
        b'}' => scan_backward_bracket(bytes, syntax_styles, anchor, b'{', b'}'),
        _ => None,
    }
}

#[inline]
fn is_code_style_byte(syntax_styles: &[u8], idx: usize) -> bool {
    !matches!(syntax_styles.get(idx).copied(), Some(b'D' | b'F'))
}

#[inline]
fn is_code_bracket_at(bytes: &[u8], syntax_styles: &[u8], idx: usize) -> bool {
    matches!(
        bytes.get(idx),
        Some(b'(' | b')' | b'[' | b']' | b'{' | b'}')
    ) && is_code_style_byte(syntax_styles, idx)
}

fn resolve_bracket_anchor(bytes: &[u8], syntax_styles: &[u8], cursor: usize) -> Option<usize> {
    if bytes.is_empty() {
        return None;
    }
    if is_code_bracket_at(bytes, syntax_styles, cursor) {
        Some(cursor)
    } else if cursor > 0 && is_code_bracket_at(bytes, syntax_styles, cursor - 1) {
        Some(cursor - 1)
    } else {
        None
    }
}

fn scan_forward_bracket(
    bytes: &[u8],
    syntax_styles: &[u8],
    anchor: usize,
    open: u8,
    close: u8,
) -> Option<(usize, usize)> {
    let limit = bytes.len().min(anchor.saturating_add(32 * 1024));
    let mut depth = 0i32;
    for (idx, &b) in bytes.iter().enumerate().take(limit).skip(anchor) {
        if !is_code_style_byte(syntax_styles, idx) {
            continue;
        }
        if b == open {
            depth += 1;
        } else if b == close {
            depth -= 1;
            if depth == 0 {
                return Some((anchor, idx));
            }
        }
    }
    None
}

fn scan_backward_bracket(
    bytes: &[u8],
    syntax_styles: &[u8],
    anchor: usize,
    open: u8,
    close: u8,
) -> Option<(usize, usize)> {
    let min_idx = anchor.saturating_sub(32 * 1024);
    let mut depth = 0i32;
    for idx in (min_idx..=anchor).rev() {
        if !is_code_style_byte(syntax_styles, idx) {
            continue;
        }
        let b = bytes[idx];
        if b == close {
            depth += 1;
        } else if b == open {
            depth -= 1;
            if depth == 0 {
                return Some((idx, anchor));
            }
        }
    }
    None
}

fn byte_position_for_line_column(index: &CachedTextIndex, line: usize, column: usize) -> usize {
    let Some((start, line_end)) = index.line_range(line.max(1)) else {
        return index.text().len();
    };
    let text = index.text();
    let content_end = text[start..line_end].trim_end_matches(['\r', '\n']).len() + start;
    let target_chars = column.saturating_sub(1);
    text[start..content_end]
        .char_indices()
        .nth(target_chars)
        .map(|(offset, _)| start + offset)
        .unwrap_or(content_end)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn token_marker_palette_matches_q_through_u_spec() {
        assert_eq!(
            TOKEN_MARKER_COLOR_PAIRS,
            [
                (
                    (18, 96, 122),
                    (214, 248, 255),
                    (186, 238, 252),
                    (10, 62, 82)
                ),
                ((118, 84, 16), (255, 238, 190), (254, 235, 168), (92, 58, 4)),
                ((20, 98, 58), (210, 252, 226), (190, 244, 212), (12, 72, 38)),
                (
                    (88, 44, 128),
                    (240, 220, 255),
                    (228, 204, 252),
                    (64, 22, 102)
                ),
                (
                    (124, 52, 32),
                    (255, 224, 212),
                    (255, 210, 194),
                    (104, 32, 14)
                ),
            ]
        );
    }

    #[test]
    fn lines_for_ranges_reject_non_boundary_utf8_offsets() {
        let text = "aéz";
        assert_eq!(lines_for_ranges(text, &[(1, 3)]), vec![1]);
        assert!(lines_for_ranges(text, &[(2, 3)]).is_empty());
        assert!(lines_for_ranges(text, &[(1, 2)]).is_empty());
    }

    #[test]
    fn smart_highlight_matches_whole_selected_identifiers_only() {
        let text = "word wordy word \u{043f}word word";
        let selected_start = 0i32;
        let selected_end = "word".len() as i32;
        assert_eq!(
            smart_highlight_matches(text, Some((selected_start, selected_end))),
            vec![(11, 15), (23, 27)]
        );
        assert!(smart_highlight_matches("identifier", Some((0, 1))).is_empty());
        assert!(smart_highlight_matches("a\nb", Some((0, 3))).is_empty());
    }

    #[test]
    fn line_and_column_navigation_is_utf8_safe() {
        let text = "первая\nабвг\nlast";
        let mut index = CachedTextIndex::default();
        index.rebuild(text.to_owned());
        assert_eq!(
            byte_position_for_line_column(&index, 2, 3),
            "первая\nаб".len()
        );
        assert_eq!(byte_position_for_line_column(&index, 99, 1), text.len());
    }

    #[test]
    fn line_ranges_include_newline_for_full_background() {
        let text = "one\ntwo\nthree";
        let mut index = CachedTextIndex::default();
        index.rebuild(text.to_owned());
        assert_eq!(index.line_range(2), Some((4, 8)));
        assert_eq!(&text[4..8], "two\n");
        assert_eq!(index.line_range(3), Some((8, 13)));
    }

    #[test]
    fn cached_text_index_handles_empty_unicode_and_trailing_lines() {
        let mut index = CachedTextIndex::default();
        assert_eq!(index.line_count(), 1);
        assert_eq!(index.line_range(1), Some((0, 0)));
        assert_eq!(index.line_at_byte(0), 1);
        index.rebuild("single".to_owned());
        assert_eq!(index.line_count(), 1);
        assert_eq!(index.line_range(1), Some((0, 6)));

        index.rebuild("привет\n世界\n".to_owned());
        assert_eq!(index.line_count(), 3);
        assert_eq!(index.line_start_byte(1), 0);
        assert_eq!(index.line_start_byte(2), "привет\n".len());
        assert_eq!(index.line_start_byte(3), "привет\n世界\n".len());
        assert_eq!(
            index.line_range(2),
            Some(("привет\n".len(), "привет\n世界\n".len()))
        );
        assert_eq!(
            index.line_range(3),
            Some((index.text().len(), index.text().len()))
        );
        assert_eq!(index.line_at_byte("привет\n世".len()), 2);
        assert_eq!(index.line_at_byte(index.text().len()), 3);
    }

    #[test]
    fn whitespace_marker_color_uses_theme_default_or_custom_override() {
        assert_eq!(
            whitespace_marker_source(None, (120, 130, 140)),
            (120, 130, 140)
        );
        assert_eq!(
            whitespace_marker_source(Some((10, 20, 30)), (120, 130, 140)),
            (10, 20, 30)
        );
    }

    #[test]
    fn whitespace_marker_geometry_scales_with_font_and_dpi() {
        let regular = whitespace_marker_scale_for_metrics(14, 1.0);
        let enlarged_font = whitespace_marker_scale_for_metrics(28, 1.0);
        let high_dpi = whitespace_marker_scale_for_metrics(14, 2.0);
        assert!(enlarged_font > regular);
        assert!(high_dpi > regular);
        assert_eq!(whitespace_marker_scale_for_metrics(10, 1.0), 0.9);
        assert_eq!(whitespace_marker_scale_for_metrics(28, 2.0), 3.5);
    }

    #[test]
    fn space_markers_interpolate_evenly_across_runs() {
        for count in [4, 8] {
            let centers = interpolate_space_centers(10, 10 + count as i32 * 8, count);
            let distances: Vec<_> = centers.windows(2).map(|pair| pair[1] - pair[0]).collect();
            let min_distance = *distances.iter().min().unwrap();
            let max_distance = *distances.iter().max().unwrap();
            assert!(max_distance - min_distance <= 1);
        }
        assert_eq!(interpolate_space_centers(10, 20, 1), vec![15]);
    }

    #[test]
    fn bracket_matcher_ignores_brackets_inside_strings_and_comments() {
        let code = "fn f() { let s = \"}\"; /* } */ }";
        let styles = highlight_rust_to_style_string(code);
        let open_brace = code.find('{').unwrap();
        let close_brace = code.rfind('}').unwrap();
        assert_eq!(
            find_matching_brackets(code.as_bytes(), styles.as_bytes(), open_brace),
            Some((open_brace, close_brace))
        );
        assert_eq!(
            find_matching_brackets(code.as_bytes(), styles.as_bytes(), close_brace + 1),
            Some((open_brace, close_brace))
        );
    }
}
