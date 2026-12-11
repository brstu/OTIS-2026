//! Build the syntax menu without parsing profile names as FLTK menu paths.
use crate::{model::lexer_config::LexerConfig, ui::editor_tab::AppMsg};
use fltk::{
    app,
    enums::Shortcut,
    menu::{MenuBar, MenuFlag},
    prelude::*,
};

pub fn rebuild_syntax_menu(menu: &mut MenuBar, config: &LexerConfig, sender: app::Sender<AppMsg>) {
    let index = menu.find_index("Синтаксис");
    if index >= 0 && menu.clear_submenu(index).is_err() {
        return;
    }
    menu.add_emit(
        "Синтаксис/Обычный текст",
        Shortcut::None,
        MenuFlag::Normal,
        sender,
        AppMsg::SelectPlainTextLexer,
    );
    menu.add_emit(
        "Синтаксис/Настроить пользовательский синтаксис...",
        Shortcut::None,
        MenuFlag::MenuDivider,
        sender,
        AppMsg::OpenLexerDialog,
    );
    // Install all placeholders before replacing labels: even profile names equal
    // to a command label or a placeholder must remain separate menu items.
    let mut labels = Vec::new();
    for (i, profile) in config
        .profiles
        .iter()
        .enumerate()
        .filter(|(_, p)| !p.name.eq_ignore_ascii_case("Plain Text"))
    {
        let index = menu.add_emit(
            &format!("Синтаксис/__lexer_profile_{i}"),
            Shortcut::None,
            MenuFlag::Normal,
            sender,
            AppMsg::SelectLexerProfile(profile.name.clone()),
        );
        labels.push((index, profile.name.replace('&', "&&")));
    }
    for (index, label) in labels {
        if let Some(mut item) = menu.at(index) {
            item.set_label(&label);
        }
    }
}
