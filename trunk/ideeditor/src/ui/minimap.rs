use super::editor_tab::{AppMsg, CachedTextIndex};
use fltk::{
    app,
    enums::{ColorDepth, Cursor, Event, FrameType},
    frame::Frame,
    group::Group,
    image::RgbImage,
    prelude::*,
    text::TextEditor,
};
use std::{cell::RefCell, rc::Rc};

/// Fixed width of the minimap gutter.
pub const MINIMAP_WIDTH: i32 = 84;
const LEFT_PAD: usize = 8;
const RIGHT_PAD: usize = 6;
const CODE_WIDTH: usize = 70;
const LINE_STRIDE: i32 = 3;
const LINE_MARK_HEIGHT: usize = 2;

#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub struct MinimapColors {
    pub background: (u8, u8, u8),
    pub border: (u8, u8, u8),
    pub foreground: (u8, u8, u8),
    pub viewport: (u8, u8, u8),
    pub accent: (u8, u8, u8),
    pub breakpoint: (u8, u8, u8),
    pub error: (u8, u8, u8),
    pub bookmark: (u8, u8, u8),
    pub search: (u8, u8, u8),
    /// Colors for token marker slots `Q` through `U`.
    pub tokens: [(u8, u8, u8); 5],
    pub unsaved: (u8, u8, u8),
    pub saved_in_session: (u8, u8, u8),
    /// Colors for syntax style slots `A` through `F`.
    pub syntax: [(u8, u8, u8); 6],
}

impl Default for MinimapColors {
    fn default() -> Self {
        Self {
            background: (30, 34, 42),
            border: (58, 65, 77),
            foreground: (190, 198, 210),
            viewport: (94, 115, 145),
            accent: (57, 197, 187),
            breakpoint: (235, 28, 44),
            error: (235, 28, 44),
            bookmark: (38, 139, 255),
            search: (70, 175, 240),
            tokens: [
                (214, 248, 255),
                (255, 238, 190),
                (210, 252, 226),
                (240, 220, 255),
                (255, 224, 212),
            ],
            unsaved: (245, 158, 11),
            saved_in_session: (34, 197, 94),
            syntax: [
                (190, 198, 210),
                (105, 185, 235),
                (180, 140, 230),
                (130, 200, 145),
                (225, 175, 105),
                (225, 125, 145),
            ],
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum MinimapChangeKind {
    Unsaved,
    SavedInSession,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct MinimapChange {
    /// One-based document line.
    pub line: usize,
    pub kind: MinimapChangeKind,
}

#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct MinimapMarkers {
    /// All marker line numbers are one-based.
    pub breakpoints: Vec<usize>,
    pub errors: Vec<usize>,
    pub bookmarks: Vec<usize>,
    pub search: Vec<usize>,
    /// One-based line numbers for token marker slots `Q` through `U`.
    pub tokens: [Vec<usize>; 5],
    pub changes: Vec<MinimapChange>,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
struct CacheKey {
    revision: u64,
    width: i32,
    strip_height: i32,
    syntax_len: usize,
    colors: MinimapColors,
}

struct CachedPixels {
    key: CacheKey,
    base_pixels: Vec<u8>,
}

struct MinimapState {
    text: String,
    styles: String,
    line_count: usize,
    revision: u64,
    colors: MinimapColors,
    markers: MinimapMarkers,
    first_visible_line: usize,
    last_visible_line: usize,
    hovered: bool,
    dragging: bool,
    drag_grab_offset: i32,
    last_drag_top: usize,
    cache: Option<CachedPixels>,
}

impl Default for MinimapState {
    fn default() -> Self {
        Self {
            text: String::new(),
            styles: String::new(),
            line_count: 1,
            revision: 0,
            colors: MinimapColors::default(),
            markers: MinimapMarkers::default(),
            first_visible_line: 1,
            last_visible_line: 20,
            hovered: false,
            dragging: false,
            drag_grab_offset: 0,
            last_drag_top: 1,
            cache: None,
        }
    }
}

impl MinimapState {
    fn line_count(&self) -> usize {
        self.line_count.max(1)
    }

    fn strip_height(&self) -> usize {
        self.line_count()
            .saturating_mul(LINE_STRIDE as usize)
            .clamp(1, 12_000)
    }

    fn line_y(&self, line: usize) -> usize {
        line.saturating_sub(1).saturating_mul(self.strip_height()) / self.line_count()
    }

    fn ensure_cache(&mut self, width: i32) {
        let key = CacheKey {
            revision: self.revision,
            width: width.max(1),
            strip_height: self.strip_height().min(i32::MAX as usize) as i32,
            syntax_len: self.styles.len(),
            colors: self.colors,
        };
        if self.cache.as_ref().is_some_and(|cached| cached.key == key) {
            return;
        }
        let input = RenderInput {
            text: &self.text,
            styles: &self.styles,
            colors: self.colors,
            width: key.width,
            height: key.strip_height,
            line_count: self.line_count(),
        };
        if let Some(base_pixels) = render_silhouette(input) {
            self.cache = Some(CachedPixels { key, base_pixels });
        }
    }
}

struct RenderInput<'a> {
    text: &'a str,
    styles: &'a str,
    colors: MinimapColors,
    width: i32,
    height: i32,
    line_count: usize,
}

/// FLTK minimap widget state and public update API.
#[derive(Clone)]
pub struct DocumentMinimap {
    frame: Frame,
    state: Rc<RefCell<MinimapState>>,
}

/// Builder used to attach a minimap alongside an editor and route navigation.
pub struct MinimapBuilder {
    parent: Group,
    bounds: (i32, i32, i32, i32),
    editor: Option<TextEditor>,
    editor_host: Option<Group>,
    sender: Option<(app::Sender<AppMsg>, usize)>,
    text_index: Option<Rc<RefCell<CachedTextIndex>>>,
}

impl MinimapBuilder {
    pub fn new(parent: Group, bounds: (i32, i32, i32, i32)) -> Self {
        Self {
            parent,
            bounds,
            editor: None,
            editor_host: None,
            sender: None,
            text_index: None,
        }
    }

    pub fn editor(mut self, editor: TextEditor) -> Self {
        self.editor = Some(editor);
        self
    }

    pub fn editor_host(mut self, editor_host: Group) -> Self {
        self.editor_host = Some(editor_host);
        self
    }

    pub fn sender(mut self, sender: app::Sender<AppMsg>, doc_id: usize) -> Self {
        self.sender = Some((sender, doc_id));
        self
    }

    pub fn text_index(mut self, text_index: Rc<RefCell<CachedTextIndex>>) -> Self {
        self.text_index = Some(text_index);
        self
    }

    pub fn build(mut self) -> DocumentMinimap {
        let (x, y, _, height) = self.bounds;
        let mut frame = Frame::new(x, y, MINIMAP_WIDTH, height, None);
        frame.set_frame(FrameType::FlatBox);
        self.parent.add(&frame);
        let state = Rc::new(RefCell::new(MinimapState::default()));
        let draw_state = Rc::clone(&state);
        frame.draw(move |widget| {
            draw_minimap(&draw_state, widget.x(), widget.y(), widget.w(), widget.h());
        });
        let mut interaction = InteractionContext {
            state: Rc::clone(&state),
            minimap: frame.clone(),
            editor: self.editor,
            editor_host: self.editor_host,
            sender: self.sender,
            text_index: self.text_index,
        };
        frame.handle(move |widget, event| {
            handle_minimap_event(
                &mut interaction,
                event,
                (widget.x(), widget.y(), widget.w(), widget.h()),
            )
        });
        DocumentMinimap { frame, state }
    }
}

fn sort_marker_lines(markers: &mut MinimapMarkers) {
    for lines in [
        &mut markers.breakpoints,
        &mut markers.errors,
        &mut markers.bookmarks,
        &mut markers.search,
    ] {
        lines.sort_unstable();
        lines.dedup();
    }
    for lines in &mut markers.tokens {
        lines.sort_unstable();
        lines.dedup();
    }
    markers.changes.sort_unstable_by_key(|change| change.line);
}

fn visible_marker_lines(lines: &[usize], first: usize, last: usize) -> &[usize] {
    let start = lines.partition_point(|line| *line < first);
    let end = start + lines[start..].partition_point(|line| *line <= last);
    &lines[start..end]
}

impl DocumentMinimap {
    pub fn builder(parent: Group, bounds: (i32, i32, i32, i32)) -> MinimapBuilder {
        MinimapBuilder::new(parent, bounds)
    }

    /// Replace the base document/syntax snapshot and marker sets.
    pub fn set_document_snapshot(
        &mut self,
        text: &str,
        styles: &str,
        revision: u64,
        mut colors: MinimapColors,
        mut markers: MinimapMarkers,
    ) {
        colors.background = minimap_background(colors.background);
        colors.breakpoint = (235, 28, 44);
        colors.error = colors.breakpoint;
        colors.bookmark = (38, 139, 255);
        colors.search = (245, 190, 60);
        let mut state = self.state.borrow_mut();
        let text_changed = state.text != text;
        let line_count = if text_changed {
            text.bytes().filter(|byte| *byte == b'\n').count() + 1
        } else {
            state.line_count
        };
        if state.text != text
            || state.styles != styles
            || state.revision != revision
            || state.colors != colors
        {
            state.cache = None;
        }
        if text_changed {
            state.text.clear();
            state.text.push_str(text);
        }
        if state.styles != styles {
            state.styles.clear();
            state.styles.push_str(styles);
        }
        state.line_count = line_count.max(1);
        state.revision = revision;
        state.colors = colors;
        sort_marker_lines(&mut markers);
        state.markers = markers;
        drop(state);
        self.frame.redraw();
    }

    pub fn viewport_lines(&self) -> (usize, usize) {
        let state = self.state.borrow();
        (state.first_visible_line, state.last_visible_line)
    }

    /// Set the one-based visible line range, inclusive.
    pub fn set_viewport_lines(&mut self, first_line: usize, last_line: usize) {
        let mut state = self.state.borrow_mut();
        state.first_visible_line = first_line.max(1);
        state.last_visible_line = last_line.max(state.first_visible_line);
        state.last_drag_top = state.first_visible_line;
        drop(state);
        self.frame.redraw();
    }

    pub fn set_visible(&mut self, visible: bool) {
        if visible {
            self.frame.show();
        } else {
            self.frame.hide();
        }
    }

    pub fn widget(&self) -> &Frame {
        &self.frame
    }
}

fn draw_minimap(state: &Rc<RefCell<MinimapState>>, x: i32, y: i32, width: i32, height: i32) {
    let mut state = state.borrow_mut();
    let scroll_px = minimap_scroll_px(&state, height);
    state.ensure_cache(width);
    let Some(cached) = &state.cache else {
        return;
    };
    let mut frame_pixels = vec![0; width.max(1) as usize * height.max(1) as usize * 3];
    fill_pixels(&mut frame_pixels, state.colors.background);
    draw_minimap_border(
        &mut frame_pixels,
        width.max(1) as usize,
        height.max(1) as usize,
        state.colors,
    );
    let row_stride = width.max(1) as usize * 3;
    let strip_height = cached.key.strip_height.max(1) as usize;
    for row in 0..height.max(1) as usize {
        let source_row = scroll_px.max(0) as usize + row;
        if source_row < strip_height {
            let source = source_row * row_stride;
            let target = row * row_stride;
            frame_pixels[target..target + row_stride]
                .copy_from_slice(&cached.base_pixels[source..source + row_stride]);
        }
    }
    let range = slider_range(&state, height, scroll_px);
    let colors = state.colors;
    blend_viewport(
        &mut frame_pixels,
        width,
        height,
        range,
        colors,
        is_dark(colors.background),
        state.hovered || state.dragging,
    );
    draw_marker_pixels(&state, &mut frame_pixels, width, height, scroll_px);
    if let Ok(mut image) =
        RgbImage::new(&frame_pixels, width.max(1), height.max(1), ColorDepth::Rgb8)
    {
        image.draw(x, y, width, height);
    }
}

struct InteractionContext {
    state: Rc<RefCell<MinimapState>>,
    minimap: Frame,
    editor: Option<TextEditor>,
    editor_host: Option<Group>,
    sender: Option<(app::Sender<AppMsg>, usize)>,
    text_index: Option<Rc<RefCell<CachedTextIndex>>>,
}

fn handle_minimap_event(
    context: &mut InteractionContext,
    event: Event,
    bounds: (i32, i32, i32, i32),
) -> bool {
    match event {
        Event::Enter | Event::Move => update_hover(context),
        Event::Leave => clear_hover(context),
        Event::Push if app::event_mouse_button() == app::MouseButton::Left => {
            let local_y = local_event_y(bounds);
            begin_viewport_drag(context, local_y, bounds);
            true
        }
        Event::Drag if context.state.borrow().dragging => {
            drag_viewport(context, local_event_y(bounds), bounds);
            true
        }
        Event::Released => finish_viewport_drag(context),
        Event::MouseWheel => scroll_from_wheel(context),
        _ => false,
    }
}

fn local_event_y(bounds: (i32, i32, i32, i32)) -> i32 {
    let (_, y, _, height) = bounds;
    clamp_local_y(app::event_y(), y, height)
}

fn clamp_local_y(event_y: i32, widget_y: i32, widget_height: i32) -> i32 {
    (event_y - widget_y).clamp(0, widget_height.saturating_sub(1).max(0))
}

fn update_hover(context: &mut InteractionContext) -> bool {
    let mut state = context.state.borrow_mut();
    if !state.hovered {
        state.hovered = true;
        context.minimap.redraw();
    }
    drop(state);
    if let Some(mut window) = context.minimap.window() {
        window.set_cursor(Cursor::Hand);
    }
    true
}

fn clear_hover(context: &mut InteractionContext) -> bool {
    let mut state = context.state.borrow_mut();
    state.hovered = false;
    context.minimap.redraw();
    drop(state);
    if let Some(mut window) = context.minimap.window() {
        window.set_cursor(Cursor::Default);
    }
    true
}

fn begin_viewport_drag(
    context: &mut InteractionContext,
    local_y: i32,
    bounds: (i32, i32, i32, i32),
) {
    let (_, _, _, height) = bounds;
    let (scroll_px, total_lines, visible_lines, content_height, top, bottom) = {
        let state = context.state.borrow();
        let scroll_px = minimap_scroll_px(&state, height);
        let (top, bottom) = slider_range(&state, height, scroll_px);
        (
            scroll_px,
            state.line_count(),
            viewport_span(&state),
            state.strip_height(),
            top,
            bottom,
        )
    };
    let in_slider = local_y >= top && local_y < bottom;
    {
        let mut state = context.state.borrow_mut();
        state.dragging = true;
        state.drag_grab_offset = if in_slider {
            local_y - top
        } else {
            (bottom - top) / 2
        };
    }
    if !in_slider {
        let (clicked_line, top_line) = click_navigation_target(
            local_y,
            height,
            total_lines,
            visible_lines,
            scroll_px,
            content_height,
        );
        navigate_to_clicked_line(context, clicked_line, top_line, visible_lines);
    }
    redraw_minimap_and_editor(context);
}

fn drag_viewport(context: &mut InteractionContext, local_y: i32, bounds: (i32, i32, i32, i32)) {
    let (_, _, _, height) = bounds;
    let (grab_offset, span, previous_top) = {
        let state = context.state.borrow();
        (
            state.drag_grab_offset,
            viewport_span(&state),
            state.last_drag_top,
        )
    };
    let top_line = {
        let state = context.state.borrow();
        let scroll_px = minimap_scroll_px(&state, height);
        let (top, bottom) = slider_range(&state, height, scroll_px);
        let slider_height = bottom.saturating_sub(top).max(1);
        let content_height = state.strip_height();
        drag_top_line(
            local_y - grab_offset,
            height,
            content_height,
            slider_height,
            state.line_count(),
            span,
        )
    };
    if top_line != previous_top {
        set_viewport_top(context, top_line, span);
        redraw_minimap_and_editor(context);
    }
}

fn finish_viewport_drag(context: &mut InteractionContext) -> bool {
    let mut state = context.state.borrow_mut();
    let was_dragging = state.dragging;
    state.dragging = false;
    if was_dragging {
        context.minimap.redraw();
    }
    was_dragging
}

fn scroll_from_wheel(context: &mut InteractionContext) -> bool {
    let delta = app::event_dy_value();
    if delta == 0 {
        return true;
    }
    let (target, span) = {
        let state = context.state.borrow();
        (
            state
                .first_visible_line
                .saturating_add_signed((delta * 3) as isize),
            viewport_span(&state),
        )
    };
    navigate_to_line(context, target.max(1), span);
    true
}

fn navigate_to_clicked_line(
    context: &mut InteractionContext,
    clicked_line: usize,
    top: usize,
    span: usize,
) {
    set_viewport_top(context, top, span);
    if let Some(editor) = &mut context.editor {
        let byte_pos = context
            .text_index
            .as_ref()
            .map(|index| index.borrow().line_start_byte(clicked_line))
            .unwrap_or_else(|| {
                let state = context.state.borrow();
                line_start_byte(&state.text, clicked_line)
            });
        editor.set_insert_position(byte_pos.min(i32::MAX as usize) as i32);
        let _ = editor.take_focus();
    }
    if let Some((sender, doc_id)) = &context.sender {
        sender.send(AppMsg::CursorMoved(*doc_id));
    }
}

fn line_start_byte(text: &str, line: usize) -> usize {
    if line <= 1 {
        return 0;
    }
    text.as_bytes()
        .iter()
        .enumerate()
        .filter(|(_, byte)| **byte == b'\n')
        .nth(line - 2)
        .map_or(text.len(), |(index, _)| index + 1)
}

fn navigate_to_line(context: &mut InteractionContext, line: usize, viewport_span: usize) {
    let (top, span) = {
        let state = context.state.borrow();
        let line_count = state.line_count();
        let span = viewport_span.max(1).min(line_count);
        let max_top = line_count.saturating_sub(span).saturating_add(1).max(1);
        (line.clamp(1, max_top), span)
    };
    set_viewport_top(context, top, span);
    redraw_minimap_and_editor(context);
}

fn set_viewport_top(context: &mut InteractionContext, top: usize, span: usize) {
    let top = {
        let mut state = context.state.borrow_mut();
        let line_count = state.line_count();
        let span = span.max(1).min(line_count);
        let max_top = line_count.saturating_sub(span).saturating_add(1).max(1);
        let top = top.max(1).min(max_top);
        state.first_visible_line = top;
        state.last_visible_line = top.saturating_add(span - 1).min(line_count);
        state.last_drag_top = top;
        top
    };
    if let Some(editor) = &mut context.editor {
        let col = editor.scroll_col().max(0);
        editor.scroll(top.min(i32::MAX as usize) as i32, col);
    }
}

fn redraw_minimap_and_editor(context: &mut InteractionContext) {
    if let Some(host) = &mut context.editor_host {
        host.redraw();
    }
    context.minimap.redraw();
}

fn click_navigation_target(
    local_y: i32,
    widget_height: i32,
    total_lines: usize,
    visible_lines: usize,
    scroll_px: i32,
    content_height: usize,
) -> (usize, usize) {
    let total_lines = total_lines.max(1);
    let visible_lines = visible_lines.max(1).min(total_lines);
    let local_y = local_y.clamp(0, widget_height.saturating_sub(1).max(0));
    let content_y = local_y.saturating_add(scroll_px.max(0)) as usize;
    let clicked_line = (content_y.saturating_mul(total_lines) / content_height.max(1))
        .saturating_add(1)
        .clamp(1, total_lines);
    let max_top_line = total_lines
        .saturating_sub(visible_lines)
        .saturating_add(1)
        .max(1);
    let new_top_line = clicked_line
        .saturating_sub(visible_lines / 2)
        .clamp(1, max_top_line);
    (clicked_line, new_top_line)
}

fn drag_top_line(
    desired_y: i32,
    widget_height: i32,
    content_height: usize,
    slider_height: i32,
    total_lines: usize,
    visible_lines: usize,
) -> usize {
    let total_lines = total_lines.max(1);
    let visible_lines = visible_lines.max(1).min(total_lines);
    let widget_height = widget_height.max(1);
    let max_slider_y = if content_height <= widget_height as usize {
        content_height.min(i32::MAX as usize) as i32 - slider_height
    } else {
        widget_height - slider_height
    }
    .max(0);
    let desired_y = desired_y.clamp(0, max_slider_y);
    let max_top_line = total_lines
        .saturating_sub(visible_lines)
        .saturating_add(1)
        .max(1);
    let top_line = if content_height <= widget_height as usize {
        (desired_y as usize * total_lines + content_height / 2) / content_height.max(1) + 1
    } else {
        1 + (desired_y as usize * max_top_line.saturating_sub(1)) / max_slider_y.max(1) as usize
    };
    top_line.clamp(1, max_top_line)
}

fn viewport_span(state: &MinimapState) -> usize {
    state
        .last_visible_line
        .saturating_sub(state.first_visible_line)
        .saturating_add(1)
        .max(1)
}

fn minimap_scroll_px(state: &MinimapState, height: i32) -> i32 {
    scroll_px_for(
        state.line_count(),
        state.first_visible_line,
        viewport_span(state),
        height,
        state.strip_height(),
    )
}

fn scroll_px_for(
    total_lines: usize,
    top_line: usize,
    visible_lines: usize,
    height: i32,
    content_height: usize,
) -> i32 {
    let height = height.max(1) as usize;
    if content_height <= height {
        return 0;
    }
    let max_top = total_lines
        .saturating_sub(visible_lines)
        .saturating_add(1)
        .max(1);
    let max_scroll = content_height.saturating_sub(height);
    let numerator = top_line
        .saturating_sub(1)
        .min(max_top)
        .saturating_mul(max_scroll);
    (numerator / max_top).min(i32::MAX as usize) as i32
}

fn slider_range(state: &MinimapState, height: i32, scroll_px: i32) -> (i32, i32) {
    slider_range_for(
        state.line_count(),
        state.first_visible_line,
        viewport_span(state),
        height,
        scroll_px,
        state.strip_height(),
    )
}

fn slider_range_for(
    total_lines: usize,
    top_line: usize,
    visible_lines: usize,
    height: i32,
    scroll_px: i32,
    content_height: usize,
) -> (i32, i32) {
    let height = height.max(1);
    let content_height = content_height.min(i32::MAX as usize) as i32;
    let line_count = total_lines.max(1) as i64;
    let top_px = (top_line.saturating_sub(1) as i64 * i64::from(content_height)) / line_count;
    let top = (top_px - i64::from(scroll_px)).clamp(0, i64::from(height - 1)) as i32;
    let span = (visible_lines as i64 * i64::from(content_height) / line_count)
        .max(18)
        .min(i32::MAX as i64) as i32;
    let lower_limit = if content_height < height {
        content_height.saturating_add(12).min(height)
    } else {
        height
    };
    let max_bottom = lower_limit.max(1);
    let min_bottom = top.saturating_add(14).min(max_bottom);
    let bottom = top.saturating_add(span).clamp(min_bottom, max_bottom);
    (top, bottom.min(height))
}

fn blend_viewport(
    pixels: &mut [u8],
    width: i32,
    height: i32,
    range: (i32, i32),
    colors: MinimapColors,
    dark: bool,
    active: bool,
) {
    let (top, bottom) = range;
    let highlight = if dark { (230, 238, 255) } else { (30, 48, 76) };
    let tint = mix_rgb(colors.viewport, highlight, 0.5);
    let alpha = match (dark, active) {
        (true, true) => 62,
        (true, false) => 42,
        (false, true) => 52,
        (false, false) => 34,
    };
    blend_rows(pixels, width, height, top, bottom, tint, alpha);
    blend_row(pixels, width, height, top, tint, 95);
    blend_row(pixels, width, height, bottom.saturating_sub(1), tint, 95);
    blend_columns(
        pixels,
        PixelSize { width, height },
        (top, bottom),
        (1, 3),
        colors.accent,
        135,
    );
}

fn blend_rows(
    pixels: &mut [u8],
    width: i32,
    height: i32,
    top: i32,
    bottom: i32,
    tint: (u8, u8, u8),
    alpha: u8,
) {
    for row in top.max(0)..bottom.min(height) {
        blend_row(pixels, width, height, row, tint, alpha);
    }
}

fn blend_columns(
    pixels: &mut [u8],
    size: PixelSize,
    rows: (i32, i32),
    columns: (i32, i32),
    tint: (u8, u8, u8),
    alpha: u8,
) {
    let (top, bottom) = rows;
    let (left, right) = columns;
    if size.width <= 1 {
        return;
    }
    for row in top.max(0)..bottom.min(size.height) {
        for column in left.max(1)..right.min(size.width) {
            let offset = ((row * size.width + column) * 3) as usize;
            let destination = (pixels[offset], pixels[offset + 1], pixels[offset + 2]);
            let blended = blend_rgb(destination, tint, alpha);
            pixels[offset..offset + 3].copy_from_slice(&[blended.0, blended.1, blended.2]);
        }
    }
}

fn blend_row(pixels: &mut [u8], width: i32, height: i32, row: i32, tint: (u8, u8, u8), alpha: u8) {
    if row < 0 || row >= height || width <= 1 {
        return;
    }
    for column in 1..width {
        let offset = ((row * width + column) * 3) as usize;
        let destination = (pixels[offset], pixels[offset + 1], pixels[offset + 2]);
        let blended = blend_rgb(destination, tint, alpha);
        pixels[offset..offset + 3].copy_from_slice(&[blended.0, blended.1, blended.2]);
    }
}

#[derive(Clone, Copy)]
struct PixelSize {
    width: i32,
    height: i32,
}

#[derive(Clone, Copy)]
struct LineMarker {
    row_y: i32,
    scroll_px: i32,
    x: i32,
    width: i32,
    color: (u8, u8, u8),
}

fn draw_marker_pixels(
    state: &MinimapState,
    pixels: &mut [u8],
    width: i32,
    height: i32,
    scroll_px: i32,
) {
    let size = PixelSize { width, height };
    let first = state.first_visible_line.saturating_sub(1).max(1);
    let last = state.last_visible_line.saturating_add(1);
    for &line in visible_marker_lines(&state.markers.breakpoints, first, last) {
        paint_line_marker(
            pixels,
            size,
            LineMarker {
                row_y: state.line_y(line).min(i32::MAX as usize) as i32,
                scroll_px,
                x: width - 5,
                width: 4,
                color: state.colors.breakpoint,
            },
        );
    }
    for &line in visible_marker_lines(&state.markers.errors, first, last) {
        paint_line_marker(
            pixels,
            size,
            LineMarker {
                row_y: state.line_y(line).min(i32::MAX as usize) as i32,
                scroll_px,
                x: width - 5,
                width: 4,
                color: state.colors.error,
            },
        );
    }
    for &line in visible_marker_lines(&state.markers.bookmarks, first, last) {
        paint_line_marker(
            pixels,
            size,
            LineMarker {
                row_y: state.line_y(line).min(i32::MAX as usize) as i32,
                scroll_px,
                x: width - 5,
                width: 4,
                color: state.colors.bookmark,
            },
        );
    }
    for &line in visible_marker_lines(&state.markers.search, first, last) {
        paint_line_marker(
            pixels,
            size,
            LineMarker {
                row_y: state.line_y(line).min(i32::MAX as usize) as i32,
                scroll_px,
                x: width - 5,
                width: 4,
                color: state.colors.search,
            },
        );
    }
    for (slot, lines) in state.markers.tokens.iter().enumerate() {
        for &line in visible_marker_lines(lines, first, last) {
            paint_line_marker(
                pixels,
                size,
                LineMarker {
                    row_y: state.line_y(line).min(i32::MAX as usize) as i32,
                    scroll_px,
                    x: width - 5,
                    width: 4,
                    color: state.colors.tokens[slot],
                },
            );
        }
    }
    let first_change = state
        .markers
        .changes
        .partition_point(|change| change.line < first);
    for change in state.markers.changes[first_change..]
        .iter()
        .take_while(|change| change.line <= last)
    {
        let color = match change.kind {
            MinimapChangeKind::Unsaved => state.colors.unsaved,
            MinimapChangeKind::SavedInSession => state.colors.saved_in_session,
        };
        paint_line_marker(
            pixels,
            size,
            LineMarker {
                row_y: state.line_y(change.line).min(i32::MAX as usize) as i32,
                scroll_px,
                x: 2,
                width: 3,
                color,
            },
        );
    }
}

fn paint_line_marker(pixels: &mut [u8], size: PixelSize, marker: LineMarker) {
    let top = marker.row_y.saturating_sub(marker.scroll_px);
    for row in top..top + LINE_MARK_HEIGHT as i32 {
        for column in marker.x.max(0)..(marker.x + marker.width).min(size.width) {
            if row >= 0 && row < size.height {
                let offset = ((row * size.width + column) * 3) as usize;
                pixels[offset..offset + 3].copy_from_slice(&[
                    marker.color.0,
                    marker.color.1,
                    marker.color.2,
                ]);
            }
        }
    }
}

fn render_silhouette(input: RenderInput<'_>) -> Option<Vec<u8>> {
    let width = input.width.max(1) as usize;
    let height = input.height.max(1) as usize;
    let mut pixels = vec![0u8; width.checked_mul(height)?.checked_mul(3)?];
    fill_pixels(&mut pixels, input.colors.background);
    draw_minimap_border(&mut pixels, width, height, input.colors);
    draw_code_rows(&mut pixels, width, height, &input);
    Some(pixels)
}

fn fill_pixels(pixels: &mut [u8], color: (u8, u8, u8)) {
    for pixel in pixels.as_chunks_mut::<3>().0 {
        *pixel = [color.0, color.1, color.2];
    }
}

fn draw_minimap_border(pixels: &mut [u8], width: usize, height: usize, colors: MinimapColors) {
    let border = blend_rgb(colors.background, colors.border, 56);
    for row in 0..height {
        let offset = row * width * 3;
        pixels[offset..offset + 3].copy_from_slice(&[border.0, border.1, border.2]);
    }
}

fn draw_code_rows(pixels: &mut [u8], width: usize, height: usize, input: &RenderInput<'_>) {
    let mut byte_offset = 0usize;
    for (line_index, line) in input.text.split('\n').enumerate() {
        let y = line_index.saturating_mul(height) / input.line_count.max(1);
        if y < height {
            draw_code_line(pixels, (width, height), y, line, byte_offset, input);
        }
        byte_offset = byte_offset.saturating_add(line.len() + 1);
    }
}

fn draw_code_line(
    pixels: &mut [u8],
    size: (usize, usize),
    row: usize,
    line: &str,
    byte_offset: usize,
    input: &RenderInput<'_>,
) {
    let (width, height) = size;
    let mut column = 0usize;
    for (byte_index, character) in line.char_indices() {
        if column >= CODE_WIDTH || LEFT_PAD + column >= width.saturating_sub(RIGHT_PAD) {
            break;
        }
        let style = input
            .styles
            .as_bytes()
            .get(byte_offset.saturating_add(byte_index))
            .copied()
            .unwrap_or(b'A');
        let advance = character_advance(character, column);
        if !character.is_whitespace() {
            let color = mix_rgb(
                input.colors.background,
                syntax_rgb(style, character, input.colors),
                syntax_weight(style, character),
            );
            paint_code_glyph(pixels, width, height, row, column, advance, color);
        }
        column = column.saturating_add(advance);
    }
}

fn paint_code_glyph(
    pixels: &mut [u8],
    width: usize,
    height: usize,
    row: usize,
    column: usize,
    advance: usize,
    color: (u8, u8, u8),
) {
    for x in column..column.saturating_add(advance).min(CODE_WIDTH) {
        for dy in 0..LINE_MARK_HEIGHT {
            let y = row + dy;
            let px = LEFT_PAD + x;
            if y < height && px < width.saturating_sub(RIGHT_PAD) {
                let offset = (y * width + px) * 3;
                pixels[offset..offset + 3].copy_from_slice(&[color.0, color.1, color.2]);
            }
        }
    }
}

fn character_advance(character: char, column: usize) -> usize {
    match character {
        '\t' => 4 - column % 4,
        ' ' | '\r' => 1,
        _ if character.is_ascii() => 1,
        _ => 2,
    }
}

fn syntax_rgb(style: u8, character: char, colors: MinimapColors) -> (u8, u8, u8) {
    match style {
        b'A'..=b'F' => colors.syntax[(style - b'A') as usize],
        b'Q'..=b'U' => colors.tokens[(style - b'Q') as usize],
        _ if character.is_ascii_punctuation() => colors.syntax[0],
        _ => colors.foreground,
    }
}

fn syntax_weight(style: u8, character: char) -> f32 {
    match style {
        b'B'..=b'E' => 0.62,
        b'F' => 0.45,
        b'A' if is_single_punctuation(character) => 0.35,
        b'A' => 0.55,
        _ => 0.55,
    }
}

fn is_single_punctuation(character: char) -> bool {
    matches!(character, ';' | ',' | '(' | ')' | '{' | '}' | '[' | ']')
}

fn minimap_background(color: (u8, u8, u8)) -> (u8, u8, u8) {
    let adjustment: i16 = if is_dark(color) { 4 } else { -4 };
    (
        adjust_channel(color.0, adjustment),
        adjust_channel(color.1, adjustment),
        adjust_channel(color.2, adjustment),
    )
}

fn is_dark(color: (u8, u8, u8)) -> bool {
    u16::from(color.0) + u16::from(color.1) + u16::from(color.2) < 384
}

fn adjust_channel(channel: u8, adjustment: i16) -> u8 {
    (i16::from(channel) + adjustment).clamp(0, 255) as u8
}

fn blend_rgb(destination: (u8, u8, u8), source: (u8, u8, u8), alpha: u8) -> (u8, u8, u8) {
    let inverse = 255u16 - u16::from(alpha);
    let alpha = u16::from(alpha);
    (
        ((u16::from(destination.0) * inverse + u16::from(source.0) * alpha) / 255) as u8,
        ((u16::from(destination.1) * inverse + u16::from(source.1) * alpha) / 255) as u8,
        ((u16::from(destination.2) * inverse + u16::from(source.2) * alpha) / 255) as u8,
    )
}

fn mix_rgb(background: (u8, u8, u8), syntax: (u8, u8, u8), syntax_weight: f32) -> (u8, u8, u8) {
    let bg_weight = 1.0 - syntax_weight;
    (
        (background.0 as f32 * bg_weight + syntax.0 as f32 * syntax_weight).round() as u8,
        (background.1 as f32 * bg_weight + syntax.1 as f32 * syntax_weight).round() as u8,
        (background.2 as f32 * bg_weight + syntax.2 as f32 * syntax_weight).round() as u8,
    )
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn short_document_keeps_two_pixel_lines_and_compact_viewport() {
        let colors = MinimapColors::default();
        let text = vec!["let value = 1;"; 30].join("\n");
        let styles = "A".repeat(text.len());
        let input = RenderInput {
            text: &text,
            styles: &styles,
            colors,
            width: MINIMAP_WIDTH,
            height: 90,
            line_count: 30,
        };
        let pixels = render_silhouette(input).unwrap();
        let background = colors.background;
        assert_ne!(
            pixel_at(&pixels, MINIMAP_WIDTH as usize, LEFT_PAD, 0),
            background
        );
        assert_eq!(
            pixel_at(&pixels, MINIMAP_WIDTH as usize, LEFT_PAD, 1),
            pixel_at(&pixels, MINIMAP_WIDTH as usize, LEFT_PAD, 0)
        );
        assert_eq!(
            pixel_at(&pixels, MINIMAP_WIDTH as usize, LEFT_PAD, 2),
            background
        );
        let slider = slider_range_for(30, 1, 10, 600, 0, 90);
        assert_eq!(slider.0, 0);
        assert!(slider.1 < 120);
    }

    #[test]
    fn cached_strip_is_independent_of_viewport_scroll() {
        let text = vec!["fn main() {}"; 100].join("\n");
        let mut state = MinimapState {
            text: text.clone(),
            styles: "A".repeat(text.len()),
            line_count: 100,
            revision: 1,
            ..MinimapState::default()
        };
        state.ensure_cache(MINIMAP_WIDTH);
        let first = state.cache.as_ref().unwrap().base_pixels.clone();
        state.first_visible_line = 50;
        state.last_visible_line = 70;
        state.ensure_cache(MINIMAP_WIDTH);
        assert_eq!(state.cache.as_ref().unwrap().base_pixels, first);
    }

    #[test]
    fn full_document_strip_is_capped_for_very_large_files() {
        let compressed = MinimapState {
            line_count: 5_000,
            ..MinimapState::default()
        };
        assert_eq!(compressed.strip_height(), 12_000);
        let state = MinimapState {
            line_count: 100_000,
            ..MinimapState::default()
        };
        assert_eq!(state.strip_height(), 12_000);
        assert!(state.line_y(state.line_count()) < state.strip_height());
    }

    #[test]
    fn viewport_blending_preserves_code_color_differences() {
        let first = (220, 80, 30);
        let second = (30, 140, 220);
        let blended_first = blend_rgb(first, (255, 255, 255), 24);
        let blended_second = blend_rgb(second, (255, 255, 255), 24);
        assert_ne!(blended_first, blended_second);
        assert!(blended_first.0 > first.0 && blended_first.1 > first.1);
        assert!(blended_second.0 > second.0 && blended_second.2 > second.2);
    }

    #[test]
    fn scroll_and_slider_ranges_follow_fixed_stride() {
        let scroll = scroll_px_for(1000, 500, 30, 600, 3_000);
        let (top, bottom) = slider_range_for(1000, 500, 30, 600, scroll, 3_000);
        assert!((0..600).contains(&top));
        assert!(bottom > top && bottom <= 600);
        assert_eq!(LINE_STRIDE, 3);
    }

    #[test]
    fn minimap_click_uses_widget_local_coordinates_and_clamps_short_documents() {
        let widget_y = 68;
        let local_y = clamp_local_y(68, widget_y, 600);
        assert_eq!(local_y, 0);
        assert_eq!(clamp_local_y(668, widget_y, 600), 599);

        assert_eq!(
            click_navigation_target(local_y, 600, 50, 20, 0, 150),
            (1, 1)
        );
        assert_eq!(click_navigation_target(75, 600, 50, 20, 0, 150), (26, 16));
        assert_eq!(click_navigation_target(599, 600, 50, 20, 0, 150), (50, 31));
    }

    #[test]
    fn minimap_click_maps_start_middle_and_end_of_long_documents() {
        let total_lines = 1500;
        let visible_lines = 40;
        let height = 600;
        let max_scroll = total_lines * LINE_STRIDE as usize - height as usize;

        assert_eq!(
            click_navigation_target(0, height, total_lines, visible_lines, 0, 4_500),
            (1, 1)
        );
        assert_eq!(
            click_navigation_target(300, height, total_lines, visible_lines, 0, 4_500),
            (101, 81)
        );
        assert_eq!(
            click_navigation_target(
                599,
                height,
                total_lines,
                visible_lines,
                max_scroll as i32,
                4_500
            ),
            (1500, 1461)
        );
    }

    #[test]
    fn minimap_slider_drag_maps_track_positions_to_document_top_lines() {
        assert_eq!(drag_top_line(0, 600, 4500, 120, 1500, 40), 1);
        assert_eq!(drag_top_line(240, 600, 4500, 120, 1500, 40), 731);
        assert_eq!(drag_top_line(480, 600, 4500, 120, 1500, 40), 1461);
        assert_eq!(drag_top_line(90, 600, 150, 60, 50, 20), 31);
    }

    #[test]
    fn viewport_blend_has_visible_edges_and_accent_marker() {
        let width = MINIMAP_WIDTH;
        let height = 30;
        let mut pixels = vec![20; (width * height * 3) as usize];
        let colors = MinimapColors::default();
        blend_viewport(&mut pixels, width, height, (5, 15), colors, true, false);
        let marker = pixel_at(&pixels, width as usize, 1, 8);
        let outside = pixel_at(&pixels, width as usize, 4, 8);
        let edge = pixel_at(&pixels, width as usize, 4, 5);
        let tint = mix_rgb(colors.viewport, (230, 238, 255), 0.5);
        let expected_marker = blend_rgb(blend_rgb((20, 20, 20), tint, 42), colors.accent, 135);
        assert_eq!(marker, expected_marker);
        assert_ne!(edge, outside);
    }

    fn pixel_at(pixels: &[u8], width: usize, x: usize, y: usize) -> (u8, u8, u8) {
        let offset = (y * width + x) * 3;
        (pixels[offset], pixels[offset + 1], pixels[offset + 2])
    }
}
