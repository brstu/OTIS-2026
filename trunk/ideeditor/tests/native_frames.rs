//! Pixel regression for FLTK's hard-coded native frames, across every palette/skin.
use fltk::{
    app, draw,
    enums::{Color, FrameType},
    menu::Choice,
    prelude::*,
    surface::ImageSurface,
    window::Window,
};
use ideeditor::{
    model::style_config::{EditorStyleConfig, ThemePreset, UiSkin},
    ui::theme::{apply_global_fltk_theme, fltk_rgb, register_custom_frames, style_choice},
};

fn verify_flat_native_frames(cfg: &EditorStyleConfig) {
    let chrome = cfg.chrome_palette();
    let color = fltk_rgb(
        chrome.surface_bg.0,
        chrome.surface_bg.1,
        chrome.surface_bg.2,
    );
    for frame in [
        FrameType::UpBox,
        FrameType::DownBox,
        FrameType::ThinUpBox,
        FrameType::ThinDownBox,
        FrameType::EngravedBox,
        FrameType::EmbossedBox,
    ] {
        let surface = ImageSurface::new(40, 30, false);
        ImageSurface::push_current(&surface);
        draw::draw_rect_fill(0, 0, 40, 30, color);
        draw::draw_box(frame, 2, 2, 36, 26, color);
        let image = surface.image().unwrap();
        ImageSurface::pop_current();
        for pixel in image.to_rgb_data().as_chunks::<3>().0 {
            assert_eq!(
                *pixel,
                [
                    chrome.surface_bg.0,
                    chrome.surface_bg.1,
                    chrome.surface_bg.2
                ],
                "native {frame:?} restored a bevel in {:?}/{:?}",
                cfg.matching_preset(),
                cfg.ui_skin
            );
        }
    }
}

fn verify_choice_pixels(cfg: &EditorStyleConfig, choice: &mut Choice) {
    style_choice(choice, cfg);
    let surface = ImageSurface::new(260, 44, false);
    ImageSurface::push_current(&surface);
    surface.draw(choice, 0, 0);
    let image = surface.image().unwrap();
    ImageSurface::pop_current();
    let pixels = image.to_rgb_data();
    let width = image.data_w() as usize;
    let height = image.data_h() as usize;
    // The skin capsule is intentionally inset inside the widget, so the outer
    // ring carries the widget background while the body is the skin surface.
    // A native 3-D bevel would make that ring non-uniform.
    let border_reference = &pixels[(height / 2 * width + width - 2) * 3..][..3];
    for (x, y) in (0..width)
        .flat_map(|x| [(x, 0), (x, height - 1)])
        .chain((0..height).flat_map(|y| [(0, y), (width - 1, y)]))
    {
        assert_eq!(
            &pixels[(y * width + x) * 3..][..3],
            border_reference,
            "Choice border at ({x},{y}) in {:?}/{:?}",
            cfg.matching_preset(),
            cfg.ui_skin
        );
    }
    // The former raised arrow rectangle must not add a separate top band;
    // compare it with the body at the same columns, below the glyph.
    for x in [width - 22, width - 21, width - 20] {
        assert_eq!(
            &pixels[(3 * width + x) * 3..][..3],
            &pixels[(height / 2 * width + x) * 3..][..3],
            "Choice arrow bevel in {:?}/{:?}",
            cfg.matching_preset(),
            cfg.ui_skin
        );
    }
}

#[test]
fn native_controls_have_no_bevels_in_all_75_theme_skin_combinations() {
    if cfg!(target_os = "linux") && std::env::var_os("DISPLAY").is_none() {
        eprintln!(
            "native frame pixel test needs DISPLAY; run with xvfb-run -a cargo test --test native_frames"
        );
        return;
    }
    let _app = app::App::default();
    register_custom_frames();
    let mut window = Window::new(0, 0, 300, 80, "Native control regression");
    let mut choice = Choice::new(0, 0, 260, 44, None);
    choice.add_choice("Rust|C++|Custom DSL");
    choice.set_value(1);
    window.end();
    window.show();
    app::check();
    let mut count = 0;
    for preset in ThemePreset::ALL {
        for skin in UiSkin::ALL {
            let mut cfg = EditorStyleConfig::from_preset(preset);
            cfg.ui_skin = skin;
            apply_global_fltk_theme(&cfg);
            verify_flat_native_frames(&cfg);
            verify_choice_pixels(&cfg, &mut choice);
            count += 1;
        }
    }
    assert_eq!(count, 75);
    // Repeat the original dark palette after light/dark and skin switches.
    let cfg = EditorStyleConfig {
        background_rgb: (11, 15, 12),
        ..EditorStyleConfig::default()
    };
    apply_global_fltk_theme(&cfg);
    verify_flat_native_frames(&cfg);
    verify_choice_pixels(&cfg, &mut choice);
    window.hide();
    app::set_color(Color::Foreground, 0, 0, 0);
    println!(
        "PASS: all 75 palette/skin combinations; native frame pixels and Choice outer/arrow edges are flat"
    );
}
