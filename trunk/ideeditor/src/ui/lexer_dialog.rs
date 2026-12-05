use crate::{
    model::{
        lexer_config::{LexerConfig, LexerProfile},
        style_config::EditorStyleConfig,
    },
    ui::{
        editor_tab::{AppMsg, resolve_fltk_font},
        theme::{
            configure_frameless_os_window, draw_frameless_window_border, fltk_rgb, style_button,
            style_choice,
        },
        titlebar::{CustomTitleBar, TITLEBAR_HEIGHT},
    },
};
use fltk::{
    app,
    button::Button,
    dialog::{FileDialog, FileDialogAction, FileDialogOptions, FileDialogType, choice2_default},
    enums::{Align, Font, FrameType},
    frame::Frame,
    group::{Flex, FlexType},
    input::Input,
    menu::Choice,
    prelude::*,
    text::{TextBuffer, TextEditor},
    window::Window,
};
use std::{
    cell::{Cell, RefCell},
    path::PathBuf,
    rc::Rc,
};

const REGISTRY_FILE: &str = "editor_lexers.json";

pub fn centered_position_in_work_area(
    parent_center: (i32, i32),
    dialog_size: (i32, i32),
    work_area: (i32, i32, i32, i32),
) -> (i32, i32) {
    let (area_x, area_y, area_width, area_height) = work_area;
    let min_x = area_x + 12;
    let min_y = area_y + 12;
    let max_x = (area_x + area_width - dialog_size.0 - 12).max(min_x);
    let max_y = (area_y + area_height - dialog_size.1 - 12).max(min_y);
    (
        (parent_center.0 - dialog_size.0 / 2).clamp(min_x, max_x),
        (parent_center.1 - dialog_size.1 / 2).clamp(min_y, max_y),
    )
}

/// A profile editor for the lexer registry. Profiles are edited as JSON so every
/// model field remains accessible without coupling the UI to the lexer schema.
pub struct LexerDialog {
    window: Window,
    _titlebar: CustomTitleBar,
    config: Rc<RefCell<LexerConfig>>,
    live_style: Rc<RefCell<EditorStyleConfig>>,
    selected: Rc<Cell<usize>>,
    profile_choice: Choice,
    profile_label: Frame,
    name_label: Frame,
    new_name: Input,
    _editor: TextEditor,
    buffer: TextBuffer,
    status: Frame,
    buttons: Vec<Button>,
    surfaces: Vec<Flex>,
    root: Flex,
    panel: Flex,
}

impl LexerDialog {
    pub fn new(
        initial_config: &LexerConfig,
        style_config: &EditorStyleConfig,
        sender: app::Sender<AppMsg>,
    ) -> Self {
        Self::with_registry_path(
            initial_config,
            style_config,
            sender,
            PathBuf::from(REGISTRY_FILE),
        )
    }

    fn with_registry_path(
        initial_config: &LexerConfig,
        style_config: &EditorStyleConfig,
        sender: app::Sender<AppMsg>,
        registry_path: PathBuf,
    ) -> Self {
        let config = Rc::new(RefCell::new(initial_config.clone()));
        let live_style = Rc::new(RefCell::new(style_config.clone()));
        let selected = Rc::new(Cell::new(0));

        let mut window = Window::default()
            .with_size(900, 660)
            .with_label("Настройка пользовательского синтаксиса")
            .center_screen();
        window.set_border(false);
        window.make_resizable(true);
        window.size_range(720, 480, 0, 0);
        window.make_modal(false);
        let mut outer = Flex::default_fill().with_type(FlexType::Column);
        outer.set_margins(1, 0, 1, 1);
        outer.set_pad(0);

        let mut close_window = window.clone();
        let titlebar = CustomTitleBar::new(
            &window,
            "Настройка пользовательского синтаксиса",
            style_config,
            false,
            move || close_window.hide(),
            |_| {},
        );
        outer.fixed(&titlebar.bar, TITLEBAR_HEIGHT);

        let mut content = Flex::default_fill().with_type(FlexType::Column);
        content.set_margins(12, 10, 12, 10);
        content.set_pad(8);

        let mut header = Flex::default().with_type(FlexType::Row);
        header.set_pad(8);
        let mut profile_label = Frame::default()
            .with_label("Профиль:")
            .with_align(Align::Inside | Align::Left);
        profile_label.set_label_font(Font::HelveticaBold);
        header.fixed(&profile_label, 84);

        let profile_choice = Choice::default();
        header.end();
        content.fixed(&header, 38);

        let mut name_row = Flex::default().with_type(FlexType::Row);
        name_row.set_pad(8);
        let name_label = Frame::default()
            .with_label("Имя нового профиля:")
            .with_align(Align::Inside | Align::Left);
        name_row.fixed(&name_label, 180);
        let mut new_name = Input::default();
        new_name.set_value(&suggest_profile_name(initial_config));
        new_name.set_tooltip("Введите своё имя и нажмите «Новый профиль». Переименование существующего: поле name в JSON.");
        name_row.end();
        content.fixed(&name_row, 34);

        let mut actions = Flex::default().with_type(FlexType::Row);
        actions.set_pad(6);
        let mut import_button = Button::default().with_label("Импорт JSON/XML...");
        let mut export_button = Button::default().with_label("Экспорт JSON...");
        let mut add_button = Button::default().with_label("Новый профиль");
        let mut delete_button = Button::default().with_label("Удалить профиль");
        let mut save_button = Button::default().with_label("Сохранить реестр");
        actions.end();
        content.fixed(&actions, 40);

        let mut editor = TextEditor::default();
        editor.set_frame(FrameType::FlatBox);
        editor.set_scrollbar_size(14);
        editor.set_linenumber_width(54);
        editor.set_linenumber_align(Align::Right);
        editor.set_linenumber_font(Font::Courier);
        editor.set_linenumber_size((style_config.font_size - 2).max(10));
        let buffer = TextBuffer::default();
        editor.set_buffer(buffer.clone());

        let mut status = Frame::default()
            .with_label(
                "Редактируйте профиль в JSON; изменения проверяются при переключении и сохранении.",
            )
            .with_align(Align::Inside | Align::Left);
        status.set_label_size(12);
        content.fixed(&status, 28);
        content.end();
        outer.end();
        window.end();

        let border_config = Rc::clone(&live_style);
        window.draw(move |win| {
            win.draw_children();
            draw_frameless_window_border(win.w(), win.h(), &border_config.borrow());
        });

        let mut dialog = Self {
            window,
            _titlebar: titlebar,
            config,
            live_style,
            selected,
            profile_choice,
            profile_label,
            name_label,
            new_name,
            _editor: editor,
            buffer,
            status,
            buttons: vec![
                import_button.clone(),
                export_button.clone(),
                add_button.clone(),
                delete_button.clone(),
                save_button.clone(),
            ],
            surfaces: vec![header.clone(), name_row.clone(), actions.clone()],
            root: outer,
            panel: content,
        };
        dialog.apply_theme(style_config);
        dialog.rebuild_profile_choice();

        let choice_config = Rc::clone(&dialog.config);
        let choice_selected = Rc::clone(&dialog.selected);
        let mut choice_buffer = dialog.buffer.clone();
        let mut choice_status = dialog.status.clone();
        let mut choice_widget = dialog.profile_choice.clone();
        let mut choice_delete = delete_button.clone();
        dialog.profile_choice.set_callback(move |choice| {
            let Ok(next) = usize::try_from(choice.value()) else {
                return;
            };
            if choice_config.borrow().profiles.get(next).is_none() {
                choice_widget.set_value(choice_selected.get() as i32);
                choice_status.set_label("Недопустимый пункт списка профилей.");
                return;
            }
            let previous = choice_selected.get();
            if next == previous {
                return;
            }
            if let Err(error) = commit_profile(&choice_config, previous, &choice_buffer) {
                choice_widget.set_value(previous as i32);
                choice_status.set_label(&error);
                return;
            }
            rebuild_choice(&mut choice_widget, &choice_config.borrow());
            choice_widget.set_value(next as i32);
            choice_selected.set(next);
            let selected_name = choice_config.borrow().profiles[next].name.clone();
            if choice_config.borrow().is_builtin_profile(&selected_name) {
                choice_delete.deactivate();
            } else {
                choice_delete.activate();
            }
            let json = choice_config.borrow().profiles[next]
                .to_json()
                .unwrap_or_else(|error| format!("// Не удалось сериализовать профиль: {error}"));
            choice_buffer.set_text(&json);
            choice_status.set_label("Профиль загружен. Изменения сохраняются при переключении.");
        });

        let delete_config = Rc::clone(&dialog.config);
        let delete_selected = Rc::clone(&dialog.selected);
        let mut delete_buffer = dialog.buffer.clone();
        let mut delete_choice = dialog.profile_choice.clone();
        let mut delete_status = dialog.status.clone();
        let mut delete_control = delete_button.clone();
        delete_button.set_callback(move |_| {
            let index = delete_selected.get();
            let Some(name) = delete_config
                .borrow()
                .profiles
                .get(index)
                .map(|profile| profile.name.clone())
            else {
                delete_status.set_label("Выбранный профиль отсутствует в реестре.");
                return;
            };
            if delete_config.borrow().is_builtin_profile(&name) {
                delete_status.set_label("Встроенный профиль нельзя удалить.");
                delete_control.deactivate();
                return;
            }
            let confirmation = format!(
                "Удалить пользовательский профиль «{name}»?\nИзменение вступит в силу после сохранения реестра."
            );
            if !confirm_delete(&confirmation) {
                return;
            }
            if let Err(error) = commit_profile(&delete_config, index, &delete_buffer) {
                delete_status.set_label(&error);
                return;
            }
            let mut config = delete_config.borrow_mut();
            let committed_name = config.profiles[index].name.clone();
            if let Err(error) = config.remove_user_profile(&committed_name) {
                delete_status.set_label(&error);
                return;
            }
            let next = index.min(config.profiles.len().saturating_sub(1));
            let next_profile = config.profiles.get(next).cloned();
            rebuild_choice(&mut delete_choice, &config);
            delete_selected.set(next);
            if let Some(profile) = next_profile {
                delete_choice.set_value(next as i32);
                delete_buffer.set_text(&profile.to_json().unwrap_or_default());
                if config.is_builtin_profile(&profile.name) {
                    delete_control.deactivate();
                } else {
                    delete_control.activate();
                }
            } else {
                delete_choice.set_value(-1);
                delete_buffer.set_text("");
                delete_control.deactivate();
            }
            delete_status.set_label(&format!(
                "Профиль «{committed_name}» удалён. Реестр не сохранён на диск."
            ));
        });

        let import_config = Rc::clone(&dialog.config);
        let import_selected = Rc::clone(&dialog.selected);
        let mut import_buffer = dialog.buffer.clone();
        let mut import_choice = dialog.profile_choice.clone();
        let mut import_status = dialog.status.clone();
        let mut import_delete = delete_button.clone();
        import_button.set_callback(move |_| {
            if let Err(error) =
                commit_profile(&import_config, import_selected.get(), &import_buffer)
            {
                import_status.set_label(&error);
                return;
            }
            rebuild_choice(&mut import_choice, &import_config.borrow());
            import_choice.set_value(import_selected.get() as i32);
            sync_delete_control(
                &mut import_delete,
                &import_config.borrow(),
                import_selected.get(),
            );
            match choose_file(
                FileDialogType::BrowseFile,
                "Импорт профиля лексера",
                "JSON или Notepad++ XML\t*.{json,xml}\nВсе файлы\t*",
            ) {
                Ok(Some(path)) => match import_profile_file(&import_config, &path) {
                    Ok(index) => {
                        rebuild_choice(&mut import_choice, &import_config.borrow());
                        import_selected.set(index);
                        import_choice.set_value(index as i32);
                        sync_delete_control(&mut import_delete, &import_config.borrow(), index);
                        let json = import_config.borrow().profiles[index]
                            .to_json()
                            .unwrap_or_default();
                        import_buffer.set_text(&json);
                        import_status.set_label(&format!(
                            "Импортирован профиль: {}",
                            import_config.borrow().profiles[index].name
                        ));
                    }
                    Err(error) => import_status.set_label(&error),
                },
                Ok(None) => {}
                Err(error) => import_status.set_label(&error),
            }
        });

        let export_config = Rc::clone(&dialog.config);
        let export_selected = Rc::clone(&dialog.selected);
        let export_buffer = dialog.buffer.clone();
        let mut export_status = dialog.status.clone();
        let mut export_choice = dialog.profile_choice.clone();
        let mut export_delete = delete_button.clone();
        export_button.set_callback(move |_| {
            if let Err(error) =
                commit_profile(&export_config, export_selected.get(), &export_buffer)
            {
                export_status.set_label(&error);
                return;
            }
            rebuild_choice(&mut export_choice, &export_config.borrow());
            export_choice.set_value(export_selected.get() as i32);
            sync_delete_control(
                &mut export_delete,
                &export_config.borrow(),
                export_selected.get(),
            );
            let Some(profile) = export_config
                .borrow()
                .profiles
                .get(export_selected.get())
                .cloned()
            else {
                export_status.set_label("Нет профиля для экспорта.");
                return;
            };
            match choose_file(
                FileDialogType::BrowseSaveFile,
                "Экспорт JSON профиля",
                "JSON\t*.json",
            ) {
                Ok(Some(mut path)) => {
                    if path.extension().is_none() {
                        path.set_extension("json");
                    }
                    match profile.to_json().and_then(|json| {
                        std::fs::write(&path, json).map_err(|error| {
                            format!("Не удалось записать {}: {error}", path.display())
                        })
                    }) {
                        Ok(()) => export_status
                            .set_label(&format!("Профиль экспортирован: {}", path.display())),
                        Err(error) => export_status.set_label(&error),
                    }
                }
                Ok(None) => {}
                Err(error) => export_status.set_label(&error),
            }
        });

        let add_config = Rc::clone(&dialog.config);
        let add_selected = Rc::clone(&dialog.selected);
        let mut add_buffer = dialog.buffer.clone();
        let mut add_choice = dialog.profile_choice.clone();
        let mut add_status = dialog.status.clone();
        let mut add_delete = delete_button.clone();
        let mut add_name = dialog.new_name.clone();
        add_button.set_callback(move |_| {
            let index = match create_profile(
                &add_config,
                add_selected.get(),
                &add_buffer,
                &add_name.value(),
            ) {
                Ok(index) => index,
                Err(error) => {
                    add_status.set_label(&error);
                    return;
                }
            };
            add_name.set_value(&suggest_profile_name(&add_config.borrow()));
            rebuild_choice(&mut add_choice, &add_config.borrow());
            add_selected.set(index);
            add_choice.set_value(index as i32);
            sync_delete_control(&mut add_delete, &add_config.borrow(), index);
            add_buffer.set_text(
                &add_config.borrow().profiles[index]
                    .to_json()
                    .unwrap_or_default(),
            );
            add_status.set_label("Новый пустой профиль создан.");
        });

        let save_config = Rc::clone(&dialog.config);
        let save_selected = Rc::clone(&dialog.selected);
        let save_buffer = dialog.buffer.clone();
        let mut save_status = dialog.status.clone();
        let mut save_choice = dialog.profile_choice.clone();
        let mut save_delete = delete_button.clone();
        save_button.set_callback(move |_| {
            if let Err(error) = commit_profile(&save_config, save_selected.get(), &save_buffer) {
                save_status.set_label(&error);
                return;
            }
            rebuild_choice(&mut save_choice, &save_config.borrow());
            save_choice.set_value(save_selected.get() as i32);
            sync_delete_control(&mut save_delete, &save_config.borrow(), save_selected.get());
            let path = &registry_path;
            match save_config.borrow().save_to_file(path) {
                Ok(()) => {
                    save_status.set_label(&format!("Сохранено: {}", path.display()));
                    sender.send(AppMsg::LexerConfigApplied(save_config.borrow().clone()));
                }
                Err(error) => save_status.set_label(&error),
            }
        });

        dialog
    }

    pub fn show(&mut self) {
        self.window.show();
        configure_frameless_os_window(&self.window, false);
    }

    /// Center the hidden dialog on the monitor containing the parent, clamped to its work area.
    pub fn center_on_parent(&mut self, parent: &Window) {
        if self.window.shown() {
            return;
        }
        let parent_center = (parent.x() + parent.w() / 2, parent.y() + parent.h() / 2);
        let work_area = app::Screen::work_area_at(parent_center)
            .or_else(|_| app::Screen::work_area_num(parent.screen_num()))
            .unwrap_or_else(|_| app::Screen::work_area_mouse());
        let position = centered_position_in_work_area(
            parent_center,
            (self.window.w(), self.window.h()),
            (work_area.x, work_area.y, work_area.w, work_area.h),
        );
        self.window.set_pos(position.0, position.1);
    }

    /// Center the dialog on the parent before showing it.
    pub fn show_centered_on(&mut self, parent: &Window) {
        self.center_on_parent(parent);
        self.window.show();
        configure_frameless_os_window(&self.window, false);
    }

    pub fn hide(&mut self) {
        self.window.hide();
    }

    pub fn position(&self) -> (i32, i32) {
        (self.window.x(), self.window.y())
    }

    pub fn apply_theme(&mut self, cfg: &EditorStyleConfig) {
        *self.live_style.borrow_mut() = cfg.clone();
        let chrome = cfg.chrome_palette();
        let panel = fltk_rgb(chrome.panel_bg.0, chrome.panel_bg.1, chrome.panel_bg.2);
        let foreground = fltk_rgb(chrome.text_fg.0, chrome.text_fg.1, chrome.text_fg.2);
        self.window.set_color(panel);
        self.root.set_color(panel);
        self.panel.set_color(panel);
        for surface in &mut self.surfaces {
            surface.set_color(panel);
        }
        self.status.set_color(panel);
        self.status.set_label_color(foreground);
        self.profile_label.set_color(panel);
        self.profile_label.set_label_color(foreground);
        self.name_label.set_label_color(foreground);
        self.new_name.set_color(fltk_rgb(
            cfg.background_rgb.0,
            cfg.background_rgb.1,
            cfg.background_rgb.2,
        ));
        self.new_name.set_text_color(foreground);
        self.new_name.set_cursor_color(foreground);
        self.new_name.set_text_size(15);
        self.profile_choice.set_text_size(15);
        style_choice(&mut self.profile_choice, cfg);
        for button in &mut self.buttons {
            style_button(button, cfg);
        }
        crate::ui::theme::style_text_scrollbars(&mut self._editor, cfg);
        self._editor.set_color(fltk_rgb(
            cfg.background_rgb.0,
            cfg.background_rgb.1,
            cfg.background_rgb.2,
        ));
        self._editor.set_text_font(resolve_fltk_font(
            cfg.font_family,
            cfg.token_rules[0].weight,
        ));
        self._editor.set_text_size(cfg.font_size);
        self._editor.set_text_color(fltk_rgb(
            cfg.token_rules[0].rgb.0,
            cfg.token_rules[0].rgb.1,
            cfg.token_rules[0].rgb.2,
        ));
        self._editor.set_linenumber_bgcolor(fltk_rgb(
            cfg.gutter_bg_rgb.0,
            cfg.gutter_bg_rgb.1,
            cfg.gutter_bg_rgb.2,
        ));
        self._editor.set_linenumber_fgcolor(fltk_rgb(
            cfg.gutter_fg_rgb.0,
            cfg.gutter_fg_rgb.1,
            cfg.gutter_fg_rgb.2,
        ));
        self._editor
            .set_linenumber_size((cfg.font_size - 2).max(10));
        self._editor.set_selection_color(fltk_rgb(
            chrome.accent_rgb.0,
            chrome.accent_rgb.1,
            chrome.accent_rgb.2,
        ));
        self._editor.set_cursor_color(fltk_rgb(
            chrome.cursor_rgb.0,
            chrome.cursor_rgb.1,
            chrome.cursor_rgb.2,
        ));
        self._titlebar.apply_theme(cfg);
        self.window.redraw();
    }

    /// Replace the dialog's registry and refresh the selected profile editor.
    pub fn sync_from_config(&mut self, config: &LexerConfig) {
        *self.config.borrow_mut() = config.clone();
        self.selected.set(0);
        self.rebuild_profile_choice();
        self.status.set_label("Реестр профилей обновлён.");
    }

    /// Return the registry including the current editor contents, or validation error.
    pub fn config(&mut self) -> Result<LexerConfig, String> {
        commit_profile(&self.config, self.selected.get(), &self.buffer)?;
        let config = self.config.borrow().clone();
        config.validate()?;
        Ok(config)
    }

    fn rebuild_profile_choice(&mut self) {
        rebuild_choice(&mut self.profile_choice, &self.config.borrow());
        if !self.config.borrow().profiles.is_empty() {
            self.selected.set(
                self.selected
                    .get()
                    .min(self.config.borrow().profiles.len() - 1),
            );
            self.profile_choice.set_value(self.selected.get() as i32);
            let config = self.config.borrow();
            let profile = &config.profiles[self.selected.get()];
            self.buffer.set_text(&profile.to_json().unwrap_or_default());
            if config.is_builtin_profile(&profile.name) {
                if let Some(button) = self.buttons.get_mut(3) {
                    button.deactivate();
                }
            } else if let Some(button) = self.buttons.get_mut(3) {
                button.activate();
            }
        } else {
            self.buffer.set_text("");
            if let Some(button) = self.buttons.get_mut(3) {
                button.deactivate();
            }
        }
    }
}

fn suggest_profile_name(config: &LexerConfig) -> String {
    let mut name = "Новый профиль".to_string();
    let mut suffix = 2;
    while config.get(&name).is_some() {
        name = format!("Новый профиль {suffix}");
        suffix += 1;
    }
    name
}

fn create_profile(
    config: &Rc<RefCell<LexerConfig>>,
    selected: usize,
    buffer: &TextBuffer,
    name: &str,
) -> Result<usize, String> {
    let name = name.trim();
    if name.is_empty() {
        return Err("Введите имя нового профиля.".into());
    }
    let candidate = Rc::new(RefCell::new(config.borrow().clone()));
    commit_profile(&candidate, selected, buffer)?;
    let mut registry = candidate.borrow_mut();
    if registry.get(name).is_some() {
        return Err(format!("Профиль «{name}» уже существует."));
    }
    let mut id = "custom-profile".to_string();
    let mut suffix = 2;
    while registry
        .profiles
        .iter()
        .any(|p| p.id.eq_ignore_ascii_case(&id))
    {
        id = format!("custom-profile-{suffix}");
        suffix += 1;
    }
    registry.profiles.push(LexerProfile {
        name: name.to_string(),
        id,
        badge: name.to_string(),
        ..LexerProfile::default()
    });
    registry.validate()?;
    let index = registry.profiles.len() - 1;
    *config.borrow_mut() = registry.clone();
    Ok(index)
}

fn sync_delete_control(button: &mut Button, config: &LexerConfig, index: usize) {
    let removable = config
        .profiles
        .get(index)
        .is_some_and(|p| !config.is_builtin_profile(&p.name));
    if removable {
        button.activate();
    } else {
        button.deactivate();
    }
}

fn rebuild_choice(choice: &mut Choice, config: &LexerConfig) {
    choice.clear();
    // Do not feed display names to FLTK's path/list parser. In particular
    // Siemens STL/AWL used to create a submenu and shift every later index.
    for index in 0..config.profiles.len() {
        // No item callback: FLTK must dispatch the Choice widget callback.
        // Even an empty per-item closure overrides that callback on real input.
        choice.add_choice(&format!("profile-{index}"));
    }
    for (index, profile) in config.profiles.iter().enumerate() {
        let suffix = if profile.builtin {
            " (встроенный)"
        } else {
            ""
        };
        if let Some(mut item) = choice.at(index as i32) {
            item.set_label(&format!("{}{}", profile.name.replace('&', "&&"), suffix));
        }
    }
}

fn commit_profile(
    config: &Rc<RefCell<LexerConfig>>,
    index: usize,
    buffer: &TextBuffer,
) -> Result<(), String> {
    if config.borrow().profiles.is_empty() && buffer.text().trim().is_empty() {
        return Ok(());
    }
    let mut profile = LexerProfile::from_json(&buffer.text())?;
    let mut registry = config.borrow_mut();
    let existing = registry
        .profiles
        .get(index)
        .ok_or_else(|| "Выбранный профиль отсутствует в реестре".to_string())?;
    if existing.builtin && (profile.id != existing.id || profile.name != existing.name) {
        return Err("Идентификатор и имя встроенного профиля изменять нельзя.".to_string());
    }
    profile.builtin = existing.builtin;
    let mut candidate = registry.clone();
    candidate.profiles[index] = profile.clone();
    candidate.validate()?;
    registry.profiles[index] = profile;
    Ok(())
}

fn confirm_delete(message: &str) -> bool {
    #[cfg(test)]
    if let Some(result) = workflow_tests::DELETE_CONFIRMATION.with(|slot| slot.take()) {
        return result;
    }
    choice2_default(message, "Удалить", "Отмена", "") == Some(0)
}

fn choose_file(kind: FileDialogType, title: &str, filter: &str) -> Result<Option<PathBuf>, String> {
    #[cfg(test)]
    if let Some(result) = workflow_tests::FILE_SELECTION.with(|slot| slot.borrow_mut().take()) {
        return result;
    }
    let mut dialog = FileDialog::new(kind);
    dialog.set_title(title);
    dialog.set_filter(filter);
    if matches!(kind, FileDialogType::BrowseSaveFile) {
        dialog.set_option(FileDialogOptions::SaveAsConfirm | FileDialogOptions::NewFolder);
    }
    match dialog.try_show() {
        Ok(FileDialogAction::Success) => {
            let path = dialog.filename();
            if path.as_os_str().is_empty() {
                Ok(None)
            } else {
                Ok(Some(path))
            }
        }
        Ok(FileDialogAction::Cancelled) => Ok(None),
        Err(error) => Err(format!("Не удалось открыть системный диалог: {error}")),
    }
}

fn import_profile_file(config: &Rc<RefCell<LexerConfig>>, path: &PathBuf) -> Result<usize, String> {
    let raw = std::fs::read_to_string(path)
        .map_err(|error| format!("Не удалось прочитать {}: {error}", path.display()))?;
    config.borrow_mut().import_text(&raw)
}

#[cfg(test)]
mod workflow_tests {
    use super::*;
    use crate::ui::lexer_menu::rebuild_syntax_menu;
    use fltk::menu::MenuBar;

    thread_local! {
        pub(super) static FILE_SELECTION: RefCell<Option<Result<Option<PathBuf>, String>>> = const { RefCell::new(None) };
        pub(super) static DELETE_CONFIRMATION: Cell<Option<bool>> = const { Cell::new(None) };
    }

    fn select_file(path: Option<PathBuf>) {
        FILE_SELECTION.with(|slot| *slot.borrow_mut() = Some(Ok(path)));
    }

    fn assert_selected(dialog: &LexerDialog, index: usize) {
        assert_eq!(dialog.selected.get(), index);
        assert_eq!(dialog.profile_choice.value(), index as i32);
        assert_eq!(
            LexerProfile::from_json(&dialog.buffer.text()).unwrap(),
            dialog.config.borrow().profiles[index]
        );
        assert_eq!(
            dialog.buttons[3].active(),
            !dialog.config.borrow().profiles[index].builtin
        );
    }

    fn assert_menu(
        config: &LexerConfig,
        sender: app::Sender<AppMsg>,
        receiver: app::Receiver<AppMsg>,
    ) {
        let mut menu = MenuBar::default();
        for _ in 0..3 {
            rebuild_syntax_menu(&mut menu, config, sender);
            // Submenu title, two commands, all non-Plain Text profiles, two terminators.
            assert_eq!(
                menu.size(),
                config
                    .profiles
                    .iter()
                    .filter(|p| !p.name.eq_ignore_ascii_case("Plain Text"))
                    .count() as i32
                    + 5
            );
            let mut offset = 3;
            for profile in &config.profiles {
                if profile.name.eq_ignore_ascii_case("Plain Text") {
                    continue;
                }
                let mut item = menu.at(offset).unwrap();
                assert!(!item.is_submenu());
                assert_eq!(item.label().unwrap(), profile.name.replace('&', "&&"));
                item.do_callback(&menu);
                assert!(
                    matches!(receiver.recv(), Some(AppMsg::SelectLexerProfile(name)) if name == profile.name)
                );
                offset += 1;
            }
        }
        // Removed/renamed profiles must not accumulate as hidden entries.
        rebuild_syntax_menu(&mut menu, &LexerConfig::default(), sender);
        assert_eq!(
            menu.size(),
            LexerConfig::default().profiles.len() as i32 + 4
        );
    }

    fn create_and_validate_names(dialog: &mut LexerDialog) -> usize {
        for name in [
            "Мой язык",
            "_A/B|C\\D & E",
            "__lexer_profile_0",
            "Обычный текст",
            "Настроить пользовательский синтаксис...",
        ] {
            dialog.new_name.set_value(name);
            let previous_len = dialog.config.borrow().profiles.len();
            dialog.buttons[2].do_callback();
            assert_eq!(
                dialog.config.borrow().profiles.len(),
                previous_len + 1,
                "{}",
                dialog.status.label()
            );
            assert_selected(dialog, previous_len);
            assert_eq!(dialog.config.borrow().profiles[previous_len].name, name);
        }
        println!(
            "PASS: select every builtin, create Unicode and menu-metacharacter names through real Choice/Button callbacks"
        );
        let custom = dialog.selected.get();
        for name in [" ", "Rust", "Мой язык", "bad\nname", "bad\0name"] {
            let before = dialog.config.borrow().clone();
            // NUL input is truncated by the native Input API; validate the raw creation path separately.
            if name.contains('\0') {
                assert!(create_profile(&dialog.config, custom, &dialog.buffer, name).is_err());
            } else {
                dialog.new_name.set_value(name);
                dialog.buttons[2].do_callback();
            }
            assert_eq!(*dialog.config.borrow(), before);
        }
        dialog.buffer.set_text("{bad json");
        dialog.profile_choice.set_value(0);
        dialog.profile_choice.do_callback();
        assert_eq!(dialog.selected.get(), custom);
        assert_eq!(dialog.profile_choice.value(), custom as i32);
        dialog.new_name.set_value("Must not appear");
        dialog.buttons[2].do_callback();
        assert!(dialog.config.borrow().get("Must not appear").is_none());
        dialog
            .buffer
            .set_text(&dialog.config.borrow().profiles[custom].to_json().unwrap());

        custom
    }

    fn screenshot(dialog: &mut LexerDialog) {
        if let Some(path) = std::env::var_os("IDEEDITOR_LEXER_SCREENSHOT") {
            dialog.show();
            app::check();
            let surface = fltk::surface::ImageSurface::new(900, 660, false);
            fltk::surface::ImageSurface::push_current(&surface);
            surface.draw(&dialog.window, 0, 0);
            let image = surface.image().unwrap();
            fltk::surface::ImageSurface::pop_current();
            let mut bytes =
                format!("P6\n{} {}\n255\n", image.data_w(), image.data_h()).into_bytes();
            bytes.extend(image.to_rgb_data());
            std::fs::write(path, bytes).unwrap();
        }
    }

    fn verify_xml_import(dialog: &mut LexerDialog, directory: &std::path::Path) {
        let xml_path = directory.join("udl.xml");
        std::fs::write(&xml_path, r#"<UserLang name="XML/DSL" ext="xmltest"><KeywordLists><Keywords name="Keywords1">BEGIN END</Keywords></KeywordLists></UserLang>"#).unwrap();
        select_file(Some(xml_path));
        dialog.buttons[0].do_callback();
        assert_eq!(
            dialog.config.borrow().profiles[dialog.selected.get()].name,
            "XML/DSL"
        );
        assert_selected(dialog, dialog.selected.get());
        println!("PASS: Notepad++ UDL XML import through the actual Import callback");
    }

    // This optional Linux acceptance path sends X11 input to the actual popup.
    // Calling Choice::do_callback() would bypass per-item callback dispatch.
    fn native_input(args: &[String]) {
        use std::{
            process::Command,
            time::{Duration, Instant},
        };
        let mut child = Command::new("xdotool")
            .args(args)
            .spawn()
            .expect("install xdotool for native input acceptance");
        let deadline = Instant::now() + Duration::from_secs(5);
        while child.try_wait().unwrap().is_none() {
            if Instant::now() >= deadline {
                let _ = child.kill();
                panic!("xdotool timeout");
            }
            app::wait_for(0.01).unwrap();
        }
        assert!(child.wait().unwrap().success());
        for _ in 0..10 {
            app::wait_for(0.01).unwrap();
        }
    }

    fn mouse_click(dialog: &LexerDialog, widget: &impl WidgetExt, extra: &[&str]) {
        let mut args = vec![
            "mousemove".into(),
            (dialog.window.x() + widget.x() + widget.w() / 2).to_string(),
            (dialog.window.y() + widget.y() + widget.h() / 2).to_string(),
            "click".into(),
            "1".into(),
            "sleep".into(),
            "0.1".into(),
        ];
        args.extend(extra.iter().map(|s| s.to_string()));
        native_input(&args);
    }

    fn native_selection_and_creation(
        dialog: &mut LexerDialog,
        registry_path: &std::path::Path,
        receiver: app::Receiver<AppMsg>,
    ) {
        if std::env::var_os("IDEEDITOR_NATIVE_INPUT").is_none() {
            return;
        }
        dialog.window.set_pos(40, 40);
        dialog.show();
        for _ in 0..10 {
            app::wait_for(0.01).unwrap();
        }
        // Open the popup and click the next row with the mouse, not do_callback().
        fltk::draw::set_font(
            dialog.profile_choice.text_font(),
            dialog.profile_choice.text_size(),
        );
        let row_height = fltk::draw::height() + app::menu_linespacing();
        let x = (dialog.window.x() + dialog.profile_choice.x() + dialog.profile_choice.w() / 2)
            .to_string();
        let y = (dialog.window.y()
            + dialog.profile_choice.y()
            + dialog.profile_choice.h() / 2
            + row_height)
            .to_string();
        mouse_click(
            dialog,
            &dialog.profile_choice,
            &["mousemove", &x, &y, "click", "1"],
        );
        println!(
            "native selection: widget={} controller={} JSON={}",
            dialog.profile_choice.value(),
            dialog.selected.get(),
            LexerProfile::from_json(&dialog.buffer.text()).unwrap().name
        );
        assert_eq!(dialog.profile_choice.value(), 1);
        assert_selected(dialog, 1);
        mouse_click(
            dialog,
            &dialog.new_name,
            &[
                "key",
                "ctrl+a",
                "type",
                "--clearmodifiers",
                "Native mouse DSL",
            ],
        );
        assert_eq!(dialog.new_name.value(), "Native mouse DSL");
        mouse_click(dialog, &dialog.buttons[2], &[]);
        let custom = dialog.config.borrow().profiles.len() - 1;
        assert_selected(dialog, custom);
        assert_eq!(
            dialog.config.borrow().profiles[custom].name,
            "Native mouse DSL"
        );
        // From the last item move back to Rust via actual popup keyboard navigation.
        let mut up_keys = vec!["key"];
        up_keys.extend(std::iter::repeat_n("Up", custom));
        up_keys.push("Return");
        mouse_click(dialog, &dialog.profile_choice, &up_keys);
        assert_selected(dialog, 0);
        let mut down_keys = vec!["key"];
        down_keys.extend(std::iter::repeat_n("Down", custom));
        down_keys.push("Return");
        mouse_click(dialog, &dialog.profile_choice, &down_keys);
        assert_selected(dialog, custom);
        mouse_click(dialog, &dialog.buttons[4], &[]);
        let saved =
            LexerConfig::from_json(&std::fs::read_to_string(registry_path).unwrap()).unwrap();
        assert!(saved.get("Native mouse DSL").is_some());
        assert!(matches!(
            receiver.recv(),
            Some(AppMsg::LexerConfigApplied(_))
        ));
        dialog.sync_from_config(&saved);
        assert!(dialog.config.borrow().get("Native mouse DSL").is_some());
        dialog.sync_from_config(&LexerConfig::default());
        println!(
            "PASS native X11 input: real popup selection, typing a custom name, Add, switching away/back, Save and disk reload"
        );
        dialog.hide();
    }

    #[test]
    fn profile_choice_is_flat_and_every_profile_can_be_selected() {
        if cfg!(target_os = "linux") && std::env::var_os("DISPLAY").is_none() {
            eprintln!(
                "GUI workflow skipped: no DISPLAY; run with xvfb-run -a cargo test --lib profile_choice_is_flat"
            );
            return;
        }
        let _app = app::App::default();
        crate::ui::theme::register_custom_frames();
        crate::ui::theme::apply_global_fltk_theme(&EditorStyleConfig::default());
        let temp = tempfile::tempdir().unwrap();
        let registry_path = temp.path().join("registry.json");
        let (sender, receiver) = app::channel::<AppMsg>();
        let registry = LexerConfig::default();
        let mut dialog = LexerDialog::with_registry_path(
            &registry,
            &EditorStyleConfig::default(),
            sender,
            registry_path.clone(),
        );
        native_selection_and_creation(&mut dialog, &registry_path, receiver);
        assert_eq!(
            dialog.profile_choice.size(),
            registry.profiles.len() as i32 + 1,
            "no submenus"
        );
        for index in 0..registry.profiles.len() {
            dialog.profile_choice.set_value(index as i32);
            dialog.profile_choice.do_callback();
            assert_selected(&dialog, index);
        }

        let custom = create_and_validate_names(&mut dialog);

        let mut profile = dialog.config.borrow().profiles[custom].clone();
        profile.name = "Переименован/DSL|X".into();
        profile.extensions = vec!["customdsl".into()];
        profile.keywords = vec!["BEGIN".into(), "END".into()];
        dialog.buffer.set_text(&profile.to_json().unwrap());
        let export = temp.path().join("profile");
        select_file(Some(export.clone()));
        dialog.buttons[1].do_callback();
        let exported = export.with_extension("json");
        assert_eq!(
            LexerProfile::from_json(&std::fs::read_to_string(&exported).unwrap()).unwrap(),
            profile
        );
        assert_eq!(
            dialog.profile_choice.text(custom as i32).unwrap(),
            profile.name
        );
        assert_selected(&dialog, custom);
        // Apply via the actual Save button; persistence and the application message agree.
        dialog.buttons[4].do_callback();
        let on_disk =
            LexerConfig::from_json(&std::fs::read_to_string(&registry_path).unwrap()).unwrap();
        assert_eq!(on_disk, dialog.config().unwrap());
        assert!(
            matches!(receiver.recv(), Some(AppMsg::LexerConfigApplied(config)) if config == on_disk)
        );
        assert_eq!(
            on_disk
                .profile_for_path(std::path::Path::new("test.customdsl"), None)
                .unwrap()
                .name,
            profile.name
        );
        println!(
            "PASS: JSON edit/rename, export callback, Save callback, disk reload, applied message, extension association"
        );

        let mut imported = profile.clone();
        imported.name = "Imported/DSL".into();
        let import = temp.path().join("import.json");
        std::fs::write(&import, imported.to_json().unwrap()).unwrap();
        select_file(Some(import.clone()));
        dialog.buttons[0].do_callback();
        let imported_index = dialog.selected.get();
        assert_selected(&dialog, imported_index);
        assert_eq!(dialog.config.borrow().profiles[imported_index], imported);
        imported.keywords.push("UPDATED".into());
        std::fs::write(&import, imported.to_json().unwrap()).unwrap();
        select_file(Some(import.clone()));
        dialog.buttons[0].do_callback();
        assert_selected(&dialog, imported_index);
        assert_eq!(dialog.config.borrow().profiles[imported_index], imported);
        let before = dialog.config.borrow().clone();
        std::fs::write(&import, "{bad json").unwrap();
        select_file(Some(import));
        dialog.buttons[0].do_callback();
        assert_eq!(*dialog.config.borrow(), before);
        for button in [0, 1] {
            select_file(None);
            dialog.buttons[button].do_callback();
            assert_eq!(*dialog.config.borrow(), before);
        }
        DELETE_CONFIRMATION.with(|slot| slot.set(Some(false)));
        dialog.buttons[3].do_callback();
        assert_eq!(*dialog.config.borrow(), before);
        assert_menu(&before, sender, receiver);
        DELETE_CONFIRMATION.with(|slot| slot.set(Some(true)));
        dialog.buttons[3].do_callback();
        assert!(dialog.config.borrow().get("Imported/DSL").is_none());
        assert_selected(&dialog, dialog.selected.get());
        dialog.buttons[4].do_callback();
        assert!(matches!(
            receiver.recv(),
            Some(AppMsg::LexerConfigApplied(_))
        ));
        assert!(
            LexerConfig::load_or_default(&registry_path)
                .get("Imported/DSL")
                .is_none()
        );
        println!(
            "PASS: import/update, malformed import rollback, import/export cancellation, delete confirmation/cancellation, rebuilt main menu callbacks"
        );

        // Real menu item index validation and built-in identity protection.
        dialog.profile_choice.set_value(0);
        dialog.profile_choice.do_callback();
        let before = dialog.config.borrow().clone();
        let mut rust = before.profiles[0].clone();
        rust.name = "Not Rust".into();
        dialog.buffer.set_text(&rust.to_json().unwrap());
        dialog.buttons[4].do_callback();
        assert_eq!(*dialog.config.borrow(), before);
        dialog.sync_from_config(&before);
        // Save failure is reported and must not emit a successful apply message.
        std::fs::remove_file(&registry_path).unwrap();
        std::fs::create_dir(&registry_path).unwrap();
        dialog.buttons[4].do_callback();
        assert!(dialog.status.label().contains("could not save"));
        assert!(receiver.recv().is_none());

        // Empty registries and stale selection state must remain recoverable.
        dialog.selected.set(usize::MAX);
        dialog.rebuild_profile_choice();
        assert_selected(&dialog, before.profiles.len() - 1);
        dialog.sync_from_config(&LexerConfig { profiles: vec![] });
        dialog.new_name.set_value("First profile");
        dialog.buttons[2].do_callback();
        assert_selected(&dialog, 0);
        DELETE_CONFIRMATION.with(|slot| slot.set(Some(true)));
        dialog.buttons[3].do_callback();
        assert!(dialog.config.borrow().profiles.is_empty());
        select_file(Some(exported));
        dialog.buttons[0].do_callback();
        assert_selected(&dialog, 0);
        println!(
            "PASS: protected builtins, save error, empty registry creation/deletion/import and stale selection recovery"
        );
        verify_xml_import(&mut dialog, temp.path());

        screenshot(&mut dialog);
        dialog.hide();
    }
}
