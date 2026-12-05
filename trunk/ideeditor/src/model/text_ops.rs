use crate::model::document::LineEnding;
use std::error::Error;
use std::fmt;
use std::ops::Range;

/// Errors returned when a text operation receives an invalid byte range or position.
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum TextOpError {
    /// A selection is reversed or extends beyond the text length.
    InvalidRange {
        start: usize,
        end: usize,
        len: usize,
    },
    /// A cursor position extends beyond the text length.
    InvalidPosition { position: usize, len: usize },
    /// A byte index falls inside a UTF-8 code point.
    NotCharBoundary { index: usize },
    /// A line-comment prefix must not be empty.
    EmptyCommentPrefix,
}

impl fmt::Display for TextOpError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::InvalidRange { start, end, len } => {
                write!(
                    f,
                    "invalid byte range {start}..{end} for text of length {len}"
                )
            }
            Self::InvalidPosition { position, len } => {
                write!(
                    f,
                    "invalid byte position {position} for text of length {len}"
                )
            }
            Self::NotCharBoundary { index } => {
                write!(f, "byte index {index} is not a UTF-8 character boundary")
            }
            Self::EmptyCommentPrefix => write!(f, "line-comment prefix must not be empty"),
        }
    }
}

impl Error for TextOpError {}

/// Detects CRLF when it accounts for at least half of all LF bytes.
pub fn detect_line_ending(text: &str) -> LineEnding {
    let bytes = text.as_bytes();
    let mut crlf_count = 0usize;
    let mut total_lf_count = 0usize;
    for (index, &byte) in bytes.iter().enumerate() {
        if byte == b'\n' {
            total_lf_count += 1;
            if index > 0 && bytes[index - 1] == b'\r' {
                crlf_count += 1;
            }
        }
    }
    if crlf_count > 0 && crlf_count * 2 >= total_lf_count {
        LineEnding::CrLf
    } else {
        LineEnding::Lf
    }
}

/// Converts CRLF pairs to LF and preserves bare CR characters.
pub fn normalize_to_lf(text: &str) -> String {
    let bytes = text.as_bytes();
    let mut normalized = String::with_capacity(text.len());
    let mut index = 0;
    while index < bytes.len() {
        if bytes[index] == b'\r' && bytes.get(index + 1) == Some(&b'\n') {
            normalized.push('\n');
            index += 2;
        } else {
            let character = text[index..].chars().next().expect("valid UTF-8 boundary");
            normalized.push(character);
            index += character.len_utf8();
        }
    }
    normalized
}

/// Maps a raw UTF-8 byte position into the LF-normalized snapshot.
/// Bare CR is intentionally data, not a line ending.
pub fn normalized_position(text: &str, position: usize) -> usize {
    let end = text.floor_char_boundary(position.min(text.len()));
    normalize_to_lf(&text[..end]).len()
}

/// Compatibility helper returning normalized text and its dominant source ending.
pub fn normalize_line_endings(text: &str) -> (String, LineEnding) {
    (normalize_to_lf(text), detect_line_ending(text))
}

/// Encodes LF-normalized editor text using the requested on-disk convention.
pub fn encode_line_endings(text: &str, line_ending: LineEnding) -> String {
    match line_ending {
        LineEnding::Lf => text.to_owned(),
        LineEnding::CrLf => text.replace('\n', "\r\n"),
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SelectedBlockMove {
    pub text: String,
    pub selection: Range<usize>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct MovedBlockOutcome {
    pub text: String,
    pub cursor: usize,
    pub selection: Option<Range<usize>>,
}

#[derive(Debug, Clone, Copy)]
struct Line {
    start: usize,
    content_end: usize,
    full_end: usize,
}

/// Toggles `prefix` on the non-blank lines intersected by the byte `selection`.
///
/// Prefixes are inserted after leading Unicode whitespace. If every selected
/// non-blank line already has the prefix there, it is removed from all of them;
/// otherwise it is added to all of them. Newlines, including CRLF, are retained
/// byte-for-byte. A zero-length selection targets the line at its position.
/// Invalid/out-of-bounds or non-UTF-8-boundary ranges return an error.
pub fn toggle_line_comments(
    text: &str,
    selection: Range<usize>,
    prefix: &str,
) -> Result<String, TextOpError> {
    validate_range(text, &selection)?;
    if prefix.is_empty() {
        return Err(TextOpError::EmptyCommentPrefix);
    }

    let lines = lines(text);
    let first = line_index_at(&lines, selection.start);
    let mut last = line_index_at(&lines, selection.end);
    if selection.start != selection.end && last > first && selection.end == lines[last].start {
        last -= 1;
    }

    let selected: Vec<usize> = (first..=last)
        .filter(|&index| {
            let line = lines[index];
            !text[line.start..line.content_end].trim().is_empty()
        })
        .collect();
    let remove = !selected.is_empty()
        && selected.iter().all(|&index| {
            let line = lines[index];
            let body = &text[line.start..line.content_end];
            let indent = indentation_end(body);
            body[indent..].starts_with(prefix)
        });

    let mut result = text.to_owned();
    for index in selected.into_iter().rev() {
        let line = lines[index];
        let body = &text[line.start..line.content_end];
        let indent = indentation_end(body);
        let prefix_start = line.start + indent;
        let already_commented = body[indent..].starts_with(prefix);
        if remove {
            result.replace_range(prefix_start..prefix_start + prefix.len(), "");
        } else if !already_commented {
            result.insert_str(prefix_start, prefix);
        }
    }
    Ok(result)
}

/// Duplicates the exact byte selection immediately after itself.
///
/// Empty selections are unchanged. Ranges are UTF-8 byte offsets; invalid,
/// out-of-bounds, or non-character-boundary ranges return an error.
pub fn duplicate_selection(text: &str, selection: Range<usize>) -> Result<String, TextOpError> {
    validate_range(text, &selection)?;
    if selection.is_empty() {
        return Ok(text.to_owned());
    }
    let selected = &text[selection.clone()];
    let mut result = String::with_capacity(text.len() + selected.len());
    result.push_str(&text[..selection.end]);
    result.push_str(selected);
    result.push_str(&text[selection.end..]);
    Ok(result)
}

/// Duplicates the line containing byte position `cursor` immediately below it.
///
/// The cursor may be at EOF. Existing line-ending bytes are preserved; when a
/// final unterminated line is duplicated, the nearest existing line ending is
/// used as its separator (or LF if the text has none). An empty document is
/// unchanged. Invalid or non-character-boundary positions return an error.
pub fn duplicate_current_line(text: &str, cursor: usize) -> Result<String, TextOpError> {
    validate_position(text, cursor)?;
    let lines = lines(text);
    let index = line_index_at(&lines, cursor);
    let line = lines[index];

    if text.is_empty() {
        return Ok(text.to_owned());
    }

    let mut result = String::with_capacity(text.len() + (line.full_end - line.start) + 2);
    result.push_str(&text[..line.full_end]);
    if line.full_end > line.content_end {
        result.push_str(&text[line.start..line.full_end]);
    } else {
        let ending = nearest_line_ending(text, &lines, index);
        result.push_str(ending);
        result.push_str(&text[line.start..line.content_end]);
    }
    result.push_str(&text[line.full_end..]);
    Ok(result)
}

/// Deletes the line containing byte position `cursor`.
///
/// Its line terminator is removed with it. For a final unterminated line (or
/// the empty trailing line after a final newline), the preceding terminator is
/// removed instead. Deleting the only line yields an empty string. Invalid or
/// non-character-boundary positions return an error.
pub fn delete_current_line(text: &str, cursor: usize) -> Result<String, TextOpError> {
    validate_position(text, cursor)?;
    let lines = lines(text);
    let index = line_index_at(&lines, cursor);
    let line = lines[index];

    let (start, end) = if lines.len() == 1 || line.full_end > line.content_end {
        (line.start, line.full_end)
    } else {
        let previous = lines[index - 1];
        (previous.content_end, line.content_end)
    };

    let mut result = String::with_capacity(text.len() - (end - start));
    result.push_str(&text[..start]);
    result.push_str(&text[end..]);
    Ok(result)
}

/// Moves the line containing byte position `cursor` one line up.
///
/// At the first line the text is unchanged. Line-ending bytes stay in their
/// original positions, including mixed LF/CRLF documents. Invalid or
/// non-character-boundary positions return an error.
pub fn move_current_line_up(text: &str, cursor: usize) -> Result<String, TextOpError> {
    move_current_line(text, cursor, -1)
}

/// Moves the line containing byte position `cursor` one line down.
///
/// At the last line the text is unchanged. Line-ending bytes stay in their
/// original positions, including mixed LF/CRLF documents. Invalid or
/// non-character-boundary positions return an error.
pub fn move_current_line_down(text: &str, cursor: usize) -> Result<String, TextOpError> {
    move_current_line(text, cursor, 1)
}

/// Moves the selected logical-line block up and returns its new selection range.
pub fn move_selected_block_up(
    text: &str,
    selection: Range<usize>,
) -> Result<SelectedBlockMove, TextOpError> {
    move_selected_block(text, selection, -1)
}

/// Moves the selected logical-line block down and returns its new selection range.
pub fn move_selected_block_down(
    text: &str,
    selection: Range<usize>,
) -> Result<SelectedBlockMove, TextOpError> {
    move_selected_block(text, selection, 1)
}

/// Moves the cursor line or selected line block up, retaining the cursor column.
pub fn move_lines_up_with_selection(
    text: &str,
    cursor: usize,
    selection: Option<Range<usize>>,
) -> Result<MovedBlockOutcome, TextOpError> {
    move_lines_with_selection(text, cursor, selection, -1)
}

/// Moves the cursor line or selected line block down, retaining the cursor column.
pub fn move_lines_down_with_selection(
    text: &str,
    cursor: usize,
    selection: Option<Range<usize>>,
) -> Result<MovedBlockOutcome, TextOpError> {
    move_lines_with_selection(text, cursor, selection, 1)
}

fn move_lines_with_selection(
    text: &str,
    cursor: usize,
    selection: Option<Range<usize>>,
    direction: isize,
) -> Result<MovedBlockOutcome, TextOpError> {
    validate_position(text, cursor)?;
    if let Some(range) = selection.as_ref() {
        validate_range(text, range)?;
        if !range.is_empty() {
            let moved = move_selected_block(text, range.clone(), direction)?;
            if moved.text == text {
                return Ok(MovedBlockOutcome {
                    text: moved.text,
                    cursor,
                    selection: Some(range.clone()),
                });
            }
            let old_lines = lines(text);
            let first = line_index_at(&old_lines, range.start);
            let mut last = line_index_at(&old_lines, range.end);
            if last > first && range.end == old_lines[last].start {
                last -= 1;
            }
            let cursor_line = line_index_at(&old_lines, cursor);
            let target_line =
                remap_moved_line(cursor_line, first, last, old_lines.len(), direction);
            let new_lines = lines(&moved.text);
            let new_cursor = remap_line_position(
                &moved.text,
                &old_lines,
                &new_lines,
                cursor_line,
                target_line,
                cursor,
                false,
            );
            return Ok(MovedBlockOutcome {
                text: moved.text,
                cursor: new_cursor,
                selection: Some(moved.selection),
            });
        }
    }

    let old_lines = lines(text);
    let current = line_index_at(&old_lines, cursor);
    let adjacent = current as isize + direction;
    let moved_text = if adjacent < 0 || adjacent >= old_lines.len() as isize {
        text.to_owned()
    } else {
        move_current_line(text, cursor, direction)?
    };
    if moved_text == text {
        return Ok(MovedBlockOutcome {
            text: moved_text,
            cursor,
            selection,
        });
    }
    let target = adjacent as usize;
    let new_lines = lines(&moved_text);
    let new_cursor = remap_line_position(
        &moved_text,
        &old_lines,
        &new_lines,
        current,
        target,
        cursor,
        false,
    );
    let mapped_selection = selection.map(|range| {
        let line = line_index_at(&old_lines, range.start);
        let target_line = remap_moved_line(line, current, current, old_lines.len(), direction);
        let position = remap_line_position(
            &moved_text,
            &old_lines,
            &new_lines,
            line,
            target_line,
            range.start,
            false,
        );
        position..position
    });
    Ok(MovedBlockOutcome {
        text: moved_text,
        cursor: new_cursor,
        selection: mapped_selection,
    })
}

fn remap_moved_line(
    line: usize,
    first: usize,
    last: usize,
    line_count: usize,
    direction: isize,
) -> usize {
    if direction < 0 {
        if first == 0 {
            line
        } else if line == first - 1 {
            last
        } else if (first..=last).contains(&line) {
            line - 1
        } else {
            line
        }
    } else if last + 1 >= line_count {
        line
    } else if line == last + 1 {
        first
    } else if (first..=last).contains(&line) {
        line + 1
    } else {
        line
    }
}

fn position_with_column(text: &str, start: usize, column: usize, content_end: usize) -> usize {
    let mut position = start + column.min(content_end.saturating_sub(start));
    while position > start && !text.is_char_boundary(position) {
        position -= 1;
    }
    position
}

fn remap_line_position(
    new_text: &str,
    old_lines: &[Line],
    new_lines: &[Line],
    old_line_index: usize,
    new_line_index: usize,
    position: usize,
    full_line_end: bool,
) -> usize {
    let old_line = old_lines[old_line_index];
    let new_line = new_lines[new_line_index];
    if full_line_end {
        return if new_line.full_end > new_line.content_end {
            new_line.full_end
        } else {
            new_line.content_end
        };
    }
    if position >= old_line.content_end {
        let separator_offset = position.saturating_sub(old_line.content_end);
        return new_line.content_end
            + separator_offset.min(new_line.full_end.saturating_sub(new_line.content_end));
    }
    position_with_column(
        new_text,
        new_line.start,
        position.saturating_sub(old_line.start),
        new_line.content_end,
    )
}

fn move_selected_block(
    text: &str,
    selection: Range<usize>,
    direction: isize,
) -> Result<SelectedBlockMove, TextOpError> {
    validate_range(text, &selection)?;
    if selection.is_empty() {
        return Ok(SelectedBlockMove {
            text: text.to_owned(),
            selection,
        });
    }
    let spans = lines(text);
    let first = line_index_at(&spans, selection.start);
    let mut last = line_index_at(&spans, selection.end);
    let end_is_full_line_boundary = last > first && selection.end == spans[last].start;
    if end_is_full_line_boundary {
        last -= 1;
    }
    let adjacent = if direction < 0 {
        first.checked_sub(1)
    } else {
        (last + 1 < spans.len()).then_some(last + 1)
    };
    let Some(adjacent) = adjacent else {
        return Ok(SelectedBlockMove {
            text: text.to_owned(),
            selection,
        });
    };

    let contents: Vec<_> = spans
        .iter()
        .map(|line| &text[line.start..line.content_end])
        .collect();
    let mut reordered = contents;
    if direction < 0 {
        reordered[adjacent..=last].rotate_left(1);
    } else {
        reordered[first..=adjacent].rotate_right(1);
    }
    let mut result = String::with_capacity(text.len());
    for (position, content) in reordered.iter().enumerate() {
        result.push_str(content);
        if position + 1 < spans.len() {
            result.push_str(&text[spans[position].content_end..spans[position].full_end]);
        }
    }
    let new_spans = lines(&result);
    let map_line = |line| remap_moved_line(line, first, last, spans.len(), direction);
    let new_start = remap_line_position(
        &result,
        &spans,
        &new_spans,
        first,
        map_line(first),
        selection.start,
        false,
    );
    let end_line = if end_is_full_line_boundary {
        last
    } else {
        line_index_at(&spans, selection.end)
    };
    let end_is_full_line = end_is_full_line_boundary
        || (selection.end == spans[end_line].full_end
            && spans[end_line].full_end > spans[end_line].content_end);
    let new_end = remap_line_position(
        &result,
        &spans,
        &new_spans,
        end_line,
        map_line(end_line),
        selection.end,
        end_is_full_line,
    );
    Ok(SelectedBlockMove {
        text: result,
        selection: new_start..new_end,
    })
}

/// Copies bookmarked lines in document order, retaining their line terminators.
pub fn extract_bookmarked_lines(
    text: &str,
    bookmarks: &std::collections::BTreeSet<usize>,
) -> String {
    select_bookmarked_lines(text, bookmarks, true, false)
}

/// Removes bookmarked lines, retaining all other line bytes and terminators.
pub fn remove_bookmarked_lines(
    text: &str,
    bookmarks: &std::collections::BTreeSet<usize>,
) -> String {
    select_bookmarked_lines(text, bookmarks, false, true)
}

/// Removes every line that does not have a bookmark.
pub fn remove_unbookmarked_lines(
    text: &str,
    bookmarks: &std::collections::BTreeSet<usize>,
) -> String {
    let mut result = select_bookmarked_lines(text, bookmarks, true, false);
    let last_real_line = line_count_without_terminal_sentinel(text);
    let last_kept_line = bookmarks
        .iter()
        .copied()
        .filter(|line| (1..=last_real_line).contains(line))
        .max();
    if last_kept_line.is_some_and(|line| line < last_real_line) {
        trim_one_terminal_line_ending(&mut result);
    }
    result
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum BookmarkFilter {
    RemoveMarked,
    KeepOnlyMarked,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct BookmarkFilterResult {
    pub text: String,
    pub bookmarks: std::collections::BTreeSet<usize>,
}

/// Applies a destructive bookmark filter and computes its resulting bookmark set.
pub fn filter_bookmarked_lines(
    text: &str,
    bookmarks: &std::collections::BTreeSet<usize>,
    filter: BookmarkFilter,
) -> BookmarkFilterResult {
    let (result, after) = match filter {
        BookmarkFilter::RemoveMarked => (
            remove_bookmarked_lines(text, bookmarks),
            std::collections::BTreeSet::new(),
        ),
        BookmarkFilter::KeepOnlyMarked => {
            let result = remove_unbookmarked_lines(text, bookmarks);
            let real_line_count = line_count_without_terminal_sentinel(text);
            let kept_count = bookmarks
                .iter()
                .filter(|line| (1..=real_line_count).contains(line))
                .count();
            (result, (1..=kept_count).collect())
        }
    };
    BookmarkFilterResult {
        text: result,
        bookmarks: after,
    }
}

/// Number of document rows excluding the synthetic position after a final newline.
pub fn line_count_without_terminal_sentinel(text: &str) -> usize {
    if text.is_empty() {
        1
    } else {
        text.split('\n').count() - usize::from(text.ends_with('\n'))
    }
}

fn trim_one_terminal_line_ending(text: &mut String) {
    if text.ends_with("\r\n") {
        text.truncate(text.len() - 2);
    } else if text.ends_with('\n') {
        text.pop();
    }
}

fn select_bookmarked_lines(
    text: &str,
    bookmarks: &std::collections::BTreeSet<usize>,
    keep_marked: bool,
    trim_preceding_ending_for_removed_final_unterminated_line: bool,
) -> String {
    let mut segments = Vec::new();
    let mut start = 0;
    for (index, byte) in text.bytes().enumerate() {
        if byte == b'\n' {
            let content_end = if index > start && text.as_bytes()[index - 1] == b'\r' {
                index - 1
            } else {
                index
            };
            segments.push((&text[start..content_end], &text[content_end..index + 1]));
            start = index + 1;
        }
    }
    if start < text.len() || segments.is_empty() {
        segments.push((&text[start..], ""));
    }

    let final_line_unterminated = segments.last().is_some_and(|(_, ending)| ending.is_empty());
    let final_line_removed =
        final_line_unterminated && (bookmarks.contains(&segments.len()) == !keep_marked);
    let mut result = String::with_capacity(text.len());
    for (index, (content, ending)) in segments.iter().enumerate() {
        if bookmarks.contains(&(index + 1)) == keep_marked {
            result.push_str(content);
            result.push_str(ending);
        }
    }
    if trim_preceding_ending_for_removed_final_unterminated_line && final_line_removed {
        if result.ends_with("\r\n") {
            result.truncate(result.len() - 2);
        } else if result.ends_with('\n') {
            result.pop();
        }
    }
    result
}

/// Moves a 1-based line marker with its line when a line is moved up or down.
pub fn move_line_marker(markers: &mut std::collections::HashSet<usize>, from: usize, to: usize) {
    if from == 0 || to == 0 || from == to {
        return;
    }
    let source_was_marked = markers.remove(&from);
    let lower = from.min(to);
    let upper = from.max(to);
    let shift = if from < to { -1isize } else { 1isize };
    let mut remapped = std::collections::HashSet::with_capacity(markers.len() + 1);
    for line in markers.drain() {
        let line = if (lower..=upper).contains(&line) {
            (line as isize + shift) as usize
        } else {
            line
        };
        remapped.insert(line);
    }
    if source_was_marked {
        remapped.insert(to);
    }
    *markers = remapped;
}

fn move_current_line(text: &str, cursor: usize, direction: isize) -> Result<String, TextOpError> {
    validate_position(text, cursor)?;
    let line_spans = lines(text);
    let index = line_index_at(&line_spans, cursor);
    let adjacent = index as isize + direction;
    if adjacent < 0 || adjacent >= line_spans.len() as isize {
        return Ok(text.to_owned());
    }

    let contents: Vec<&str> = line_spans
        .iter()
        .map(|line| &text[line.start..line.content_end])
        .collect();
    let mut contents = contents;
    contents.swap(index, adjacent as usize);

    let mut result = String::with_capacity(text.len());
    for (position, content) in contents.iter().enumerate() {
        result.push_str(content);
        if position < line_spans.len() - 1 {
            let line = line_spans[position];
            result.push_str(&text[line.content_end..line.full_end]);
        }
    }
    Ok(result)
}

fn validate_range(text: &str, range: &Range<usize>) -> Result<(), TextOpError> {
    if range.start > range.end || range.end > text.len() {
        return Err(TextOpError::InvalidRange {
            start: range.start,
            end: range.end,
            len: text.len(),
        });
    }
    validate_boundary(text, range.start)?;
    validate_boundary(text, range.end)
}

fn validate_position(text: &str, position: usize) -> Result<(), TextOpError> {
    if position > text.len() {
        return Err(TextOpError::InvalidPosition {
            position,
            len: text.len(),
        });
    }
    validate_boundary(text, position)
}

fn validate_boundary(text: &str, index: usize) -> Result<(), TextOpError> {
    if text.is_char_boundary(index) {
        Ok(())
    } else {
        Err(TextOpError::NotCharBoundary { index })
    }
}

fn indentation_end(line: &str) -> usize {
    line.char_indices()
        .take_while(|&(_, character)| character.is_whitespace())
        .map(|(index, character)| index + character.len_utf8())
        .last()
        .unwrap_or(0)
}

fn line_index_at(lines: &[Line], position: usize) -> usize {
    lines
        .iter()
        .rposition(|line| line.start <= position)
        .unwrap_or(0)
}

fn lines(text: &str) -> Vec<Line> {
    let bytes = text.as_bytes();
    let mut result = Vec::new();
    let mut start = 0;
    loop {
        let mut cursor = start;
        while cursor < bytes.len() && bytes[cursor] != b'\n' && bytes[cursor] != b'\r' {
            cursor += 1;
        }
        let content_end = cursor;
        let full_end = if cursor == bytes.len() {
            cursor
        } else if bytes[cursor] == b'\r' && bytes.get(cursor + 1) == Some(&b'\n') {
            cursor + 2
        } else {
            cursor + 1
        };
        result.push(Line {
            start,
            content_end,
            full_end,
        });
        if full_end == bytes.len() {
            if full_end > content_end {
                result.push(Line {
                    start: full_end,
                    content_end: full_end,
                    full_end,
                });
            }
            break;
        }
        start = full_end;
    }
    result
}

fn nearest_line_ending<'a>(text: &'a str, lines: &[Line], index: usize) -> &'a str {
    for distance in 0..lines.len() {
        let candidate = if index >= distance {
            Some(index - distance)
        } else {
            index
                .checked_add(distance)
                .filter(|&value| value < lines.len())
        };
        if let Some(candidate) = candidate {
            let line = lines[candidate];
            if line.full_end > line.content_end {
                return &text[line.content_end..line.full_end];
            }
        }
    }
    "\n"
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn comment_toggle_preserves_indent_unicode_and_crlf() {
        let text = "  fn café() {}\r\n\tlet 値 = 1;\r\n";
        let commented = toggle_line_comments(text, 0..text.len(), "//").unwrap();
        assert_eq!(commented, "  //fn café() {}\r\n\t//let 値 = 1;\r\n");
        assert_eq!(
            toggle_line_comments(&commented, 0..commented.len(), "//").unwrap(),
            text
        );
    }

    #[test]
    fn comment_toggle_uncomments_all_or_comments_all_nonblank_lines() {
        assert_eq!(
            toggle_line_comments("//a\n  b\n\n", 0..6, "//").unwrap(),
            "//a\n  //b\n\n"
        );
        assert_eq!(
            toggle_line_comments("  //a\n//b\n", 0..9, "//").unwrap(),
            "  a\nb\n"
        );
        assert_eq!(toggle_line_comments("", 0..0, "//").unwrap(), "");
    }

    #[test]
    fn selection_end_at_next_line_start_excludes_that_line() {
        assert_eq!(toggle_line_comments("a\nb", 0..2, "#").unwrap(), "#a\nb");
    }

    #[test]
    fn duplicate_selection_and_current_line_are_utf8_safe() {
        assert_eq!(duplicate_selection("a🙂b", 1..5).unwrap(), "a🙂🙂b");
        assert_eq!(duplicate_selection("a\nb", 0..0).unwrap(), "a\nb");
        assert_eq!(duplicate_current_line("a\r\nb", 4).unwrap(), "a\r\nb\r\nb");
        assert_eq!(duplicate_current_line("終", 0).unwrap(), "終\n終");
        assert_eq!(duplicate_current_line("a\n", 2).unwrap(), "a\n\n");
        assert_eq!(duplicate_current_line("", 0).unwrap(), "");
    }

    #[test]
    fn delete_current_line_handles_eof_and_crlf() {
        assert_eq!(delete_current_line("a\r\nb\r\nc", 3).unwrap(), "a\r\nc");
        assert_eq!(delete_current_line("a\r\nb", 4).unwrap(), "a");
        assert_eq!(delete_current_line("a\n", 2).unwrap(), "a");
        assert_eq!(delete_current_line("solo", 0).unwrap(), "");
        assert_eq!(delete_current_line("", 0).unwrap(), "");
    }

    #[test]
    fn moves_lines_and_preserves_mixed_endings() {
        assert_eq!(move_current_line_up("a\r\nb\nc", 3).unwrap(), "b\r\na\nc");
        assert_eq!(move_current_line_down("a\nb\r\nc", 0).unwrap(), "b\na\r\nc");
        assert_eq!(move_current_line_up("a\nb", 0).unwrap(), "a\nb");
        assert_eq!(move_current_line_down("a\nb", 2).unwrap(), "a\nb");
        assert_eq!(move_current_line_up("a\n", 2).unwrap(), "\na");
    }

    #[test]
    fn normalizes_and_encodes_supported_line_endings() {
        let mixed = "one\r\ntwo\rthree\n";
        let (normalized, ending) = normalize_line_endings(mixed);
        assert_eq!(normalized, "one\ntwo\rthree\n");
        assert_eq!(ending, LineEnding::CrLf);
        assert_eq!(
            encode_line_endings(&normalized, LineEnding::CrLf),
            "one\r\ntwo\rthree\r\n"
        );
        assert_eq!(normalize_line_endings("one\r\ntwo\r\n").1, LineEnding::CrLf);
        assert_eq!(normalize_line_endings("one\r\ntwo\n").1, LineEnding::CrLf);
        assert_eq!(normalize_line_endings("a\r\nb\nc\n").1, LineEnding::Lf);
        assert_eq!(normalize_line_endings("bare\rreturn").1, LineEnding::Lf);
        assert_eq!(normalize_to_lf("bare\rreturn"), "bare\rreturn");
        assert_eq!(normalize_line_endings("").1, LineEnding::Lf);
    }

    #[test]
    fn selected_block_moves_keep_text_and_report_new_selection() {
        let moved = move_selected_block_down("a\nb\nc", 0..1).unwrap();
        assert_eq!(moved.text, "b\na\nc");
        assert_eq!(moved.selection, 2..3);

        let moved = move_selected_block_up("a\nb\nc", 2..5).unwrap();
        assert_eq!(moved.text, "b\nc\na");
        assert_eq!(moved.selection, 0..3);

        let unchanged = move_selected_block_up("a\nb", 0..1).unwrap();
        assert_eq!(unchanged.text, "a\nb");
        assert_eq!(unchanged.selection, 0..1);

        let moved = move_selected_block_down("a\nb\nc\nd", 2..5).unwrap();
        assert_eq!(moved.text, "a\nd\nb\nc");
        assert_eq!(moved.selection, 4..7);

        let partial = move_selected_block_down("aa\nbb\ncc\ndd", 4..7).unwrap();
        assert_eq!(partial.text, "aa\ndd\nbb\ncc");
        assert_eq!(partial.selection, 7..10);

        let full_line = move_selected_block_down("a\nb\nc\nd", 2..6).unwrap();
        assert_eq!(full_line.text, "a\nd\nb\nc");
        assert_eq!(full_line.selection, 4..7);
    }

    #[test]
    fn selection_aware_line_moves_track_cursor_and_selection() {
        let moved = move_lines_up_with_selection("a\nb\nc", 2, Some(2..3)).unwrap();
        assert_eq!(moved.text, "b\na\nc");
        assert_eq!(moved.cursor, 0);
        assert_eq!(moved.selection, Some(0..1));

        let moved = move_lines_down_with_selection("a\nb\nc", 2, None).unwrap();
        assert_eq!(moved.text, "a\nc\nb");
        assert_eq!(moved.cursor, 4);
        assert_eq!(moved.selection, None);

        let boundary = move_lines_up_with_selection("a\nb", 1, Some(0..2)).unwrap();
        assert_eq!(boundary.text, "a\nb");
        assert_eq!(boundary.cursor, 1);
        assert_eq!(boundary.selection, Some(0..2));
    }

    #[test]
    fn bookmark_line_helpers_preserve_endings_and_remove_final_unterminated_lines() {
        use std::collections::BTreeSet;

        let text = "α\nβ\n終";
        assert_eq!(extract_bookmarked_lines(text, &BTreeSet::from([1])), "α\n");
        assert_eq!(remove_bookmarked_lines(text, &BTreeSet::from([1])), "β\n終");
        assert_eq!(remove_unbookmarked_lines(text, &BTreeSet::from([1])), "α");

        assert_eq!(extract_bookmarked_lines(text, &BTreeSet::from([2])), "β\n");
        assert_eq!(remove_bookmarked_lines(text, &BTreeSet::from([2])), "α\n終");
        assert_eq!(remove_unbookmarked_lines(text, &BTreeSet::from([2])), "β");

        assert_eq!(extract_bookmarked_lines(text, &BTreeSet::from([3])), "終");
        assert_eq!(remove_bookmarked_lines(text, &BTreeSet::from([3])), "α\nβ");
        assert_eq!(remove_unbookmarked_lines(text, &BTreeSet::from([3])), "終");
        assert_eq!(
            remove_bookmarked_lines(text, &BTreeSet::from([1, 2, 3])),
            ""
        );

        let crlf = "α\r\nβ\r\n終\r\n";
        assert_eq!(
            extract_bookmarked_lines(crlf, &BTreeSet::from([2])),
            "β\r\n"
        );
        assert_eq!(
            remove_bookmarked_lines(crlf, &BTreeSet::from([2])),
            "α\r\n終\r\n"
        );
        assert_eq!(
            remove_unbookmarked_lines(crlf, &BTreeSet::from([1, 3])),
            "α\r\n終\r\n"
        );
        assert_eq!(remove_bookmarked_lines("α\r\nβ", &BTreeSet::from([2])), "α");
    }

    #[test]
    fn keep_only_marked_omits_terminal_sentinel_but_preserves_real_empty_rows() {
        use std::collections::BTreeSet;

        let lf = "строка 1\nстрока 2\nстрока 3\nстрока 4\nстрока 5\nстрока 6";
        let lf_terminated = format!("{lf}\n");
        for source in [lf, lf_terminated.as_str()] {
            assert_eq!(
                remove_unbookmarked_lines(source, &BTreeSet::from([2, 4])),
                "строка 2\nстрока 4"
            );
        }

        let crlf = "один\r\nдва\r\nтри\r\n";
        assert_eq!(
            remove_unbookmarked_lines(crlf, &BTreeSet::from([1, 3])),
            "один\r\nтри\r\n"
        );
        assert_eq!(
            remove_unbookmarked_lines("α\n\nβ", &BTreeSet::from([2])),
            ""
        );
        assert_eq!(
            remove_unbookmarked_lines("α\n\nβ", &BTreeSet::from([2, 3])),
            "\nβ"
        );
        assert_eq!(line_count_without_terminal_sentinel("α\n\n"), 2);
        assert_eq!(line_count_without_terminal_sentinel(""), 1);
    }

    #[test]
    fn bookmark_line_markers_follow_a_line_move() {
        let mut bookmarks = std::collections::HashSet::from([1, 2]);
        move_line_marker(&mut bookmarks, 2, 1);
        assert_eq!(bookmarks, std::collections::HashSet::from([1, 2]));
    }

    #[test]
    fn rejects_invalid_ranges_positions_and_utf8_boundaries() {
        assert!(matches!(
            duplicate_selection("abc", Range { start: 2, end: 1 }),
            Err(TextOpError::InvalidRange { .. })
        ));
        assert!(matches!(
            duplicate_selection("abc", 0..4),
            Err(TextOpError::InvalidRange { .. })
        ));
        assert_eq!(
            duplicate_selection("🙂", 1..4),
            Err(TextOpError::NotCharBoundary { index: 1 })
        );
        assert_eq!(
            move_current_line_down("🙂", 1),
            Err(TextOpError::NotCharBoundary { index: 1 })
        );
        assert!(matches!(
            delete_current_line("", 1),
            Err(TextOpError::InvalidPosition { .. })
        ));
        assert_eq!(
            toggle_line_comments("x", 0..1, ""),
            Err(TextOpError::EmptyCommentPrefix)
        );
    }
}
