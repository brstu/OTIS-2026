use fltk::{
    app, button::Button, group::Tabs, menu::Choice, prelude::*, text::TextAttr, window::Window,
};
use ideeditor::{
    model::{
        analyzer::{
            SearchMatch, SearchQuery, SourceLanguage, extract_symbols_for_document,
            find_all_matches,
        },
        document::Workspace,
        lexer_config::LexerConfig,
        style_config::{
            ColumnRuler, CursorShape, EditorStyleConfig, ThemePreset, UiSkin, WindowControlsStyle,
        },
    },
    ui::{
        bottom_panel::BottomPanel,
        editor_tab::{AppMsg, EditorTab, build_fltk_style_table},
        lexer_dialog::{LexerDialog, centered_position_in_work_area},
        sidebar::CodeSidebar,
        style_dialog::StyleDialog,
        tab_bar::IdeTabBar,
        theme::{apply_global_fltk_theme, register_custom_frames, style_button, style_choice},
        titlebar::{CustomTitleBar, SplitterAxis, create_panel_splitter},
    },
};
use std::{
    collections::{BTreeMap, HashSet},
    sync::Mutex,
};

static FLTK_TEST_LOCK: Mutex<()> = Mutex::new(());

#[test]
fn extended_style_table_contains_search_breakpoint_pause_and_five_token_layers() {
    let _fltk_guard = FLTK_TEST_LOCK.lock().unwrap();
    let config = EditorStyleConfig::default();
    let table = build_fltk_style_table(&config);
    assert_eq!(table.len(), 21);
    // 'A'..'F' (0..6): базовые категории синтаксиса
    for entry in &table[0..6] {
        assert_eq!(entry.attr, TextAttr::None);
    }
    // 'G' (6): совпадения поиска
    assert_eq!(table[6].attr, TextAttr::BgColor);
    // 'H' (7): ошибки компиляции
    assert_eq!(table[7].attr, TextAttr::BgColorExt);
    // 'I'..'N' (8..14): активная строка курсора с сохранением цветов токенов
    for idx in 0..6 {
        assert_eq!(table[8 + idx].attr, TextAttr::BgColorExt);
        assert_eq!(table[8 + idx].color, table[idx].color);
    }
    // 'O' (14): парные скобки
    assert_eq!(table[14].attr, TextAttr::BgColor);
    // 'P' (15): текущая строка отладки
    assert_eq!(table[15].attr, TextAttr::BgColorExt);
    // 'Q'..'U' (16..20): пять стилевых маркеров токенов
    for entry in &table[16..21] {
        assert_eq!(entry.attr, TextAttr::BgColor);
    }
}

#[test]
fn lexer_dialog_centering_clamps_to_monitor_work_area() {
    assert_eq!(
        centered_position_in_work_area((960, 540), (900, 660), (0, 0, 1920, 1080)),
        (510, 210)
    );
    assert_eq!(
        centered_position_in_work_area((1900, 1060), (900, 660), (0, 0, 1920, 1080)),
        (1008, 408)
    );
}

#[test]
fn all_15_presets_and_5_skins_build_valid_style_tables() {
    let _fltk_guard = FLTK_TEST_LOCK.lock().unwrap();
    assert_eq!(
        EditorStyleConfig::default().matching_preset(),
        Some(ThemePreset::PureBlack)
    );
    for preset in ThemePreset::ALL {
        let mut cfg = EditorStyleConfig::from_preset(preset);
        for skin in UiSkin::ALL {
            cfg.ui_skin = skin;
            let chrome = cfg.chrome_palette();
            assert_eq!(chrome.is_dark, preset.is_dark_preset());
            let table = build_fltk_style_table(&cfg);
            assert_eq!(table.len(), 21);
        }
    }
}

#[test]
fn editor_tab_reacts_to_edits_themes_guides_and_keeps_style_buffer_in_sync() {
    if !gui_environment_available() {
        // На headless Linux виджеты FLTK нельзя создать без X-сервера.
        // На Windows и под xvfb тест выполняется полностью.
        return;
    }

    let _fltk_guard = FLTK_TEST_LOCK.lock().unwrap();
    let _application = app::App::default();
    register_custom_frames();
    let (sender, receiver) = app::channel::<AppMsg>();
    let config = EditorStyleConfig {
        highlight_active_line: true,
        highlight_matching_brackets: true,
        column_ruler: ColumnRuler::Col100,
        ..Default::default()
    };
    apply_global_fltk_theme(&config);

    let window = Window::new(0, 0, 640, 420, None);
    let tabs = Tabs::new(0, 0, 640, 392, None);
    tabs.begin();
    let mut editor_tab = EditorTab::new(
        7,
        "test.rs",
        "fn main() {\n    println!(\"ok\");\n}\n",
        &config,
        (0, 28, 640, 392),
        sender,
    );
    tabs.end();
    window.end();

    verify_editor_zoom_and_style_layers(&mut editor_tab, &config, &receiver);
    verify_panels_themes_and_search(&mut editor_tab, &config, sender, &receiver);
    verify_wheel_scroll_isolation(&config, sender);
    verify_ide_header_and_controls(sender, &receiver);
    verify_minimap_follows_scrollbar_drag(&config, sender);
}

fn verify_editor_zoom_and_style_layers(
    editor_tab: &mut EditorTab,
    config: &EditorStyleConfig,
    receiver: &app::Receiver<AppMsg>,
) {
    for size in [12, 15, 20, 26] {
        let mut zoom_config = config.clone();
        zoom_config.font_size = size;
        editor_tab.apply_style_config(&zoom_config);
        assert_eq!(editor_tab.editor.linenumber_size(), size);
        assert_eq!(editor_tab.editor.text_size(), size);
        assert!(
            build_fltk_style_table(&zoom_config)
                .iter()
                .all(|entry| entry.size == size)
        );
    }
    editor_tab.apply_style_config(config);

    // На позиции '{' парные фигурные скобки получают слот 'O', а активная строка — слоты 'I'..'N'
    let brace_pos = editor_tab.buffer.text().find('{').unwrap() as i32;
    editor_tab.editor.set_insert_position(brace_pos);
    editor_tab.refresh_cursor_decorations();
    let initial_styles = editor_tab.style_buffer.text();
    assert_eq!(initial_styles.matches('O').count(), 2);
    assert!(
        initial_styles.chars().any(|c| ('I'..='N').contains(&c)),
        "Активная строка должна использовать слоты I..N"
    );

    editor_tab.buffer.insert(0, "// тест UTF-8\n");
    let message = receiver.recv().expect("Изменение должно отправить AppMsg");
    assert!(matches!(message, AppMsg::BufferEdited(7, _)));
    assert_eq!(
        editor_tab.buffer.length(),
        editor_tab.style_buffer.length(),
        "TextBuffer и HighlightBuf должны оставаться байт-в-байт синхронными"
    );

    let mut breakpoints = HashSet::new();
    breakpoints.insert(2);
    editor_tab.set_breakpoints(&breakpoints);
    assert!(!editor_tab.style_buffer.text().contains('H'));

    let buffer_before_diagnostics = editor_tab.buffer.text();
    editor_tab.set_diagnostics(&BTreeMap::from([(2, "expected expression".to_string())]));
    assert!(editor_tab.style_buffer.text().contains('H'));
    assert_eq!(editor_tab.buffer.text(), buffer_before_diagnostics);
    editor_tab.clear_diagnostics();
    assert!(!editor_tab.style_buffer.text().contains('H'));

    let match_start = editor_tab.buffer.text().find("println").unwrap();
    editor_tab.set_search_matches(&[SearchMatch {
        byte_start: match_start,
        byte_end: match_start + "println".len(),
        line: 3,
        col: 5,
        line_text: "    println!(\"ok\");".to_string(),
    }]);
    assert!(editor_tab.style_buffer.text().contains('G'));

    editor_tab.replace_text_without_history("fn changed() {}\n", 3);
    assert_eq!(editor_tab.buffer.text(), "fn changed() {}\n");
    assert_eq!(editor_tab.buffer.length(), editor_tab.style_buffer.length());
    editor_tab.set_paused_line(Some(1));
    assert!(editor_tab.style_buffer.text().contains('P'));
    assert_eq!(editor_tab.buffer.text(), "fn changed() {}\n");
    editor_tab.set_paused_line(None);
    assert!(!editor_tab.style_buffer.text().contains('P'));
}

fn verify_panels_themes_and_search(
    editor_tab: &mut EditorTab,
    config: &EditorStyleConfig,
    sender: app::Sender<AppMsg>,
    receiver: &app::Receiver<AppMsg>,
) {
    let panel_win = Window::new(0, 0, 800, 220, None);
    let mut bottom_panel = BottomPanel::new(config, sender);
    let search_text = "Main main";
    let case_sensitive_query = SearchQuery {
        pattern: "main".to_owned(),
        use_regex: false,
        case_sensitive: true,
    };
    bottom_panel.set_search_query(&case_sensitive_query);
    assert!(matches!(receiver.recv(), Some(AppMsg::SearchQueryChanged)));
    let case_sensitive_matches =
        find_all_matches(search_text, &bottom_panel.search_query()).unwrap();
    bottom_panel.set_search_results(case_sensitive_matches);
    assert_eq!(bottom_panel.search_match_count(), 1);
    let case_insensitive_query = SearchQuery {
        case_sensitive: false,
        ..case_sensitive_query
    };
    bottom_panel.set_search_query(&case_insensitive_query);
    assert!(matches!(receiver.recv(), Some(AppMsg::SearchQueryChanged)));
    let case_insensitive_matches =
        find_all_matches(search_text, &bottom_panel.search_query()).unwrap();
    bottom_panel.set_search_results(case_insensitive_matches);
    assert_eq!(bottom_panel.search_match_count(), 2);

    let mut sidebar = CodeSidebar::new(config, sender);
    panel_win.end();

    let mut style_dialog = StyleDialog::new(config, sender);
    let lexer_config = LexerConfig::default();
    let mut lexer_dialog = LexerDialog::new(&lexer_config, config, sender);
    lexer_dialog.apply_theme(&EditorStyleConfig::from_preset(ThemePreset::RosePine));
    lexer_dialog.sync_from_config(&lexer_config);
    assert_eq!(
        lexer_dialog.config().unwrap().profiles.len(),
        lexer_config.profiles.len()
    );
    lexer_dialog.hide();

    for (preset, skin, controls, cursor) in sample_theme_combinations() {
        let mut next_cfg = EditorStyleConfig::from_preset(preset);
        next_cfg.ui_skin = skin;
        next_cfg.window_controls = controls;
        next_cfg.cursor_shape = cursor;
        apply_global_fltk_theme(&next_cfg);
        editor_tab.apply_style_config(&next_cfg);
        bottom_panel.apply_theme(&next_cfg);
        sidebar.apply_theme(&next_cfg);
        style_dialog.sync_from_config(&next_cfg);
        assert_eq!(style_dialog.selected_preset(), Some(preset));
        assert_eq!(style_dialog.selected_ui_skin(), skin);
        assert_eq!(style_dialog.selected_window_controls(), controls);
        assert_eq!(style_dialog.selected_cursor_shape(), cursor);
    }

    verify_bottom_panel_search_invalidation(&mut bottom_panel);
}

fn sample_theme_combinations() -> [(ThemePreset, UiSkin, WindowControlsStyle, CursorShape); 13] {
    [
        (
            ThemePreset::PureBlack,
            UiSkin::BasicFlat,
            WindowControlsStyle::MacTrafficLights,
            CursorShape::Line,
        ),
        (
            ThemePreset::HatsuneMiku,
            UiSkin::LiquidGlass,
            WindowControlsStyle::MacTrafficLights,
            CursorShape::Line,
        ),
        (
            ThemePreset::AutumnRose,
            UiSkin::TactileMatte,
            WindowControlsStyle::MonochromeDots,
            CursorShape::Line,
        ),
        (
            ThemePreset::MidnightAiress,
            UiSkin::LiquidGlass,
            WindowControlsStyle::MacTrafficLights,
            CursorShape::Heavy,
        ),
        (
            ThemePreset::NvidiaGreenProDark,
            UiSkin::ZedSharp,
            WindowControlsStyle::MinimalGlyphs,
            CursorShape::Block,
        ),
        (
            ThemePreset::PureWhite,
            UiSkin::BasicFlat,
            WindowControlsStyle::MacTrafficLights,
            CursorShape::Line,
        ),
        (
            ThemePreset::RosePine,
            UiSkin::LiquidGlass,
            WindowControlsStyle::MacTrafficLights,
            CursorShape::Line,
        ),
        (
            ThemePreset::GruvboxMaterialDark,
            UiSkin::TactileMatte,
            WindowControlsStyle::MonochromeDots,
            CursorShape::Block,
        ),
        (
            ThemePreset::KanagawaWave,
            UiSkin::ZedSharp,
            WindowControlsStyle::MinimalGlyphs,
            CursorShape::Heavy,
        ),
        (
            ThemePreset::VesperOled,
            UiSkin::ZedSharp,
            WindowControlsStyle::MonochromeDots,
            CursorShape::Line,
        ),
        (
            ThemePreset::SynthWave84,
            UiSkin::NeonOutlined,
            WindowControlsStyle::MacTrafficLights,
            CursorShape::Caret,
        ),
        (
            ThemePreset::RosePineDawn,
            UiSkin::LiquidGlass,
            WindowControlsStyle::MacTrafficLights,
            CursorShape::Line,
        ),
        (
            ThemePreset::EverforestLight,
            UiSkin::TactileMatte,
            WindowControlsStyle::MinimalGlyphs,
            CursorShape::Line,
        ),
    ]
}

fn verify_bottom_panel_search_invalidation(bottom_panel: &mut BottomPanel) {
    let found = SearchMatch {
        byte_start: 0,
        byte_end: 2,
        line: 1,
        col: 1,
        line_text: "fn changed() {}".to_string(),
    };
    for next_context in [Some((8, 0)), Some((7, 1)), None] {
        bottom_panel.set_search_context(7, 0, bottom_panel.search_query());
        bottom_panel.set_search_results(vec![found.clone()]);
        assert_eq!(bottom_panel.invalidate_search_context(Some((7, 0))), None);
        assert_eq!(bottom_panel.search_match_count(), 1);
        assert_eq!(
            bottom_panel.invalidate_search_context(next_context),
            Some(7)
        );
        assert_eq!(bottom_panel.search_match_count(), 0);
        assert!(bottom_panel.next_search_match().is_none());
    }
    bottom_panel.set_search_context(7, 0, ideeditor::model::analyzer::SearchQuery::plain("fn"));
    bottom_panel.set_search_results(vec![found]);
    assert_eq!(
        bottom_panel.invalidate_search_context(Some((7, 0))),
        Some(7)
    );
    assert_eq!(bottom_panel.search_match_count(), 0);

    bottom_panel.update_info(3, 5, &[2, 7], &[]);
    bottom_panel.show_info_mode();
    for idx in 1..=45 {
        bottom_panel.append_log(&format!("error[E0308]: compiler line #{idx}"), None);
    }
    bottom_panel.set_console_top_line(1);
}

fn verify_wheel_scroll_isolation(config: &EditorStyleConfig, sender: app::Sender<AppMsg>) {
    let mut combined_win = Window::new(40, 40, 800, 600, None);
    let combined_tabs = Tabs::new(0, 0, 800, 360, None);
    combined_tabs.begin();
    let _combined_editor = EditorTab::new(
        99,
        "wheel_isolation.rs",
        "fn short_file() {}\n",
        config,
        (0, 28, 800, 332),
        sender,
    );
    combined_tabs.end();
    let mut combined_bottom = BottomPanel::new(config, sender);
    combined_bottom.root.resize(0, 360, 800, 240);
    combined_bottom.root.layout();
    combined_win.end();
    combined_win.show();
    let _ = app::wait_for(0.05);

    combined_bottom.show_info_mode();
    for idx in 1..=50 {
        combined_bottom.append_log(&format!("warning: diagnostic output line #{idx}"), None);
    }
    combined_bottom.set_console_top_line(1);
    let _ = app::wait_for(0.02);
    let initial_console_pos = combined_bottom.console_scroll_position();
    assert_eq!(initial_console_pos, 0);

    let win_x = combined_win.x();
    let win_y = combined_win.y();
    if run_xdotool_wheel(win_x + 300, win_y + 180, 12) {
        let _ = app::wait_for(0.08);
        assert_eq!(
            combined_bottom.console_scroll_position(),
            initial_console_pos,
            "Прокрутка колеса мыши в зоне кода не должна прокручивать строки компилятора!"
        );
        if run_xdotool_wheel(win_x + 550, win_y + 490, 6) {
            let _ = app::wait_for(0.08);
            assert!(
                combined_bottom.console_scroll_position() > initial_console_pos,
                "При наведении курсора на саму консоль компилятора колесо мыши должно её листать!"
            );
        }
    }
    combined_win.hide();
}

fn run_xdotool_wheel(x: i32, y: i32, repeats: usize) -> bool {
    std::process::Command::new("xdotool")
        .args([
            "mousemove",
            "--sync",
            &x.to_string(),
            &y.to_string(),
            "click",
            "--repeat",
            &repeats.to_string(),
            "--delay",
            "5",
            "5",
        ])
        .status()
        .is_ok_and(|s| s.success())
}

fn verify_ide_header_and_controls(sender: app::Sender<AppMsg>, receiver: &app::Receiver<AppMsg>) {
    assert!(
        !app::visible_focus(),
        "Пунктирная фокусная рамка FLTK должна быть глобально отключена"
    );
    let mut polish_win = Window::new(40, 40, 960, 620, "IDE UX Polish Verification");
    let live_cfg = std::rc::Rc::new(std::cell::RefCell::new(EditorStyleConfig::default()));
    let mut header = CustomTitleBar::new_ide_header(
        &polish_win,
        &EditorStyleConfig::default(),
        sender,
        || {},
        |_| {},
    );
    header.set_layout_state(true, true);
    let mut ide_bar = IdeTabBar::new(&EditorStyleConfig::default(), sender);
    let _v_split = create_panel_splitter(
        &polish_win,
        SplitterAxis::Vertical,
        std::rc::Rc::clone(&live_cfg),
        || 230,
        |_| {},
        || {},
    );
    let _h_split = create_panel_splitter(
        &polish_win,
        SplitterAxis::Horizontal,
        std::rc::Rc::clone(&live_cfg),
        || 210,
        |_| {},
        || {},
    );
    let mut test_choice = Choice::new(10, 120, 180, 28, None);
    let mut test_btn = Button::new(200, 120, 100, 28, "Тест");
    style_choice(&mut test_choice, &EditorStyleConfig::default());
    style_button(&mut test_btn, &EditorStyleConfig::default());
    assert!(!test_choice.has_visible_focus());
    assert!(!test_btn.has_visible_focus());
    let mut outline_sidebar = CodeSidebar::new(&EditorStyleConfig::default(), sender);
    polish_win.end();
    polish_win.show();

    let mut ws = Workspace::new();
    let id1 = ws.create_empty_doc();
    let id2 = ws.create_empty_doc();
    ws.get_mut(id1).unwrap().is_dirty = true;
    ide_bar.sync_from_workspace(&ws);
    assert_eq!(ws.active_doc().map(|d| d.id), Some(id2));

    let (py_lang, py_syms) = extract_symbols_for_document(
        Some(std::path::Path::new("model.py")),
        "class Net:\n    def forward(self, x):\n        return x\n",
    );
    assert_eq!(py_lang, SourceLanguage::Python);
    outline_sidebar.update_symbols_for_language(py_lang, py_syms);

    polish_win.resize(40, 40, 460, 400);
    header.set_layout_state(false, false);
    ide_bar.apply_theme(&EditorStyleConfig::from_preset(ThemePreset::RosePine));
    let _ = app::wait_for(0.03);

    header.apply_theme(&EditorStyleConfig::default());
    while receiver.recv().is_some() {}
    let mut run = header
        .bar
        .clone()
        .into_iter()
        .filter_map(|child| child.as_group())
        .flat_map(|group| group.into_iter())
        .find(|widget| widget.label().contains("F9"))
        .expect("one run control in the header");
    assert!(run.active());
    assert!(!run.has_visible_focus());
    run.do_callback();
    assert!(matches!(receiver.recv(), Some(AppMsg::RunCurrent)));

    header.set_run_busy(true);
    assert!(!run.active());
    assert_eq!(run.label(), "Выполняется…");
    header.apply_theme(&EditorStyleConfig::light_preset());
    assert!(!run.active());
    header.set_run_busy(false);
    assert!(run.active());
    assert!(run.label().contains("F9"));

    let mut pure_black_fg_light = EditorStyleConfig::from_preset(ThemePreset::PureWhite);
    let plain_rule = pure_black_fg_light.rule(ideeditor::model::lexer::TokenCategory::Plain);
    pure_black_fg_light.set_rule(
        ideeditor::model::lexer::TokenCategory::Plain,
        ideeditor::model::style_config::TokenStyleRule {
            rgb: (0, 0, 0),
            weight: plain_rule.weight,
        },
    );
    let mut test_btn = Button::new(0, 0, 100, 28, "Тест");
    style_button(&mut test_btn, &pure_black_fg_light);
    assert_ne!(test_btn.label_color().bits(), 0);

    polish_win.hide();
}

fn gui_environment_available() -> bool {
    #[cfg(target_os = "linux")]
    {
        std::env::var_os("DISPLAY").is_some() || std::env::var_os("WAYLAND_DISPLAY").is_some()
    }
    #[cfg(not(target_os = "linux"))]
    {
        true
    }
}

fn pump_gui_for(seconds: f64) {
    let end = std::time::Instant::now() + std::time::Duration::from_secs_f64(seconds);
    while std::time::Instant::now() < end {
        let _ = app::wait_for(0.01);
    }
}

fn verify_minimap_follows_scrollbar_drag(config: &EditorStyleConfig, sender: app::Sender<AppMsg>) {
    let mut window = Window::new(20, 20, 900, 560, "Minimap drag regression");
    let source = (1..=2000)
        .map(|n| format!("// line {n}\n"))
        .collect::<String>();
    let mut tab = EditorTab::new(700, "scroll.rs", &source, config, (0, 0, 900, 560), sender);
    tab.set_minimap_visible(true);
    window.end();
    window.show();
    pump_gui_for(0.08);
    let before = tab.minimap_viewport_lines();
    tab.editor.scroll(500, 0);
    pump_gui_for(0.08);
    assert!(
        tab.minimap_viewport_lines().0 > before.0,
        "native scroll must update minimap without cursor movement"
    );
    tab.editor.scroll(1, 0);
    pump_gui_for(0.06);
    let group = tab.editor.as_group().expect("FLTK text display group");
    assert_eq!(
        group.children(),
        2,
        "pinned FLTK must expose exactly its two scrollbar children"
    );
    let scrollbar = group.child(1).unwrap();
    assert_eq!(scrollbar.frame(), fltk::enums::FrameType::FlatBox);
    let x = window.x() + scrollbar.x() + scrollbar.w() / 2;
    let start = window.y() + scrollbar.y() + 20;
    let end = window.y() + scrollbar.y() + scrollbar.h() * 3 / 4;
    let available = std::process::Command::new("xdotool")
        .arg("--version")
        .output()
        .is_ok();
    if available {
        let result = std::process::Command::new("xdotool")
            .args([
                "mousemove",
                "--sync",
                &x.to_string(),
                &start.to_string(),
                "mousedown",
                "1",
                "mousemove",
                "--sync",
                &x.to_string(),
                &end.to_string(),
                "mouseup",
                "1",
            ])
            .status()
            .unwrap();
        assert!(result.success());
        pump_gui_for(0.12);
        assert!(
            tab.editor.get_absolute_top_line_number() > 1,
            "real scrollbar drag must scroll the editor"
        );
        assert!(
            tab.minimap_viewport_lines().0 > 1,
            "real scrollbar drag must update minimap"
        );
        eprintln!(
            "minimap actual scrollbar drag confirmed: {:?}",
            tab.minimap_viewport_lines()
        );
    } else {
        eprintln!(
            "xdotool unavailable: actual scrollbar drag skipped; native scroll polling was checked"
        );
    }
    window.hide();
    tab.dispose();
}
