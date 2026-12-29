// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.

use crate::rust_player_view_text::mokagram_player_text_lyric_progress;
use crate::{Point, Rect, Selection as PaintRect, Size};

const LEAD_MS: i64 = 120;
const UNTIMED_MS: i64 = -1;

#[repr(C)]
pub struct TimedLine {
    start: i64,
    end: i64,
    index: i32,
}

#[repr(C)]
pub struct Selection {
    anchor: i32,
    current: i32,
}

// Matches Music::LyricWord. Character offsets index Qt's UTF-16 text.
#[repr(C)]
pub struct Word {
    start: i64,
    end: i64,
    from: i32,
    to: i32,
}

#[repr(C)]
pub struct Progress {
    start: i64,
    end: i64,
    next: i64,
    position: i64,
    length: i32,
    words: *const Word,
    count: usize,
}

#[repr(C)]
pub struct Frame {
    scroll: f64,
    fill: f64,
    fading_count: usize,
    current: i32,
    scroll_ready: bool,
    changed: bool,
    layout_changed: bool,
    fill_changed: bool,
}

#[repr(C)]
pub struct Tick {
    target: f64,
    elapsed: f64,
    fill: f64,
    current: i32,
    animated: bool,
    manual: bool,
}

#[repr(C)]
pub struct Status {
    label: Rect,
    bar: PaintRect,
    fill_width: f64,
}

#[repr(C)]
pub struct CommentRange {
    begin: usize,
    end: usize,
}

#[repr(C)]
pub struct CommentSlot {
    rect: Rect,
    end: i32,
}

#[repr(C)]
pub struct CommentMetrics {
    area: Size,
    step: i32,
    side: i32,
    join: i32,
}

/// # Safety
/// The caller supplies `count` initialized comments ordered by descending timestamp.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_karaoke_comment_range(
    comments: *const TimedLine,
    count: usize,
    position: i64,
) -> CommentRange {
    // SAFETY: the Qt view keeps the ordered comment buffer alive for the call.
    let comments = unsafe { input_slice(comments, count) };
    let boundary = |at| comments.partition_point(|comment| comment.start > at);
    CommentRange {
        begin: boundary(position),
        end: boundary(position.max(0) - 7000),
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_karaoke_comment_slot(
    metrics: &CommentMetrics,
    first: i32,
    count: i32,
    result: &mut CommentSlot,
) {
    let step = metrics.step.max(1);
    let side = metrics.side.min(metrics.area.height);
    let last_bin = (metrics.area.width / step).max(1) - 1;
    let position =
        |bin: i32| (bin * step + (step - side) / 2).clamp(0, (metrics.area.width - side).max(0));
    let bin = first.min(last_bin);
    let x = position(bin);
    let mut end = first + 1;
    while end < count {
        let next_bin = end.min(last_bin);
        // QRect::right() denotes the last pixel, including for a clamped slot.
        if next_bin != bin && x + side - 1 + metrics.join < position(next_bin) {
            break;
        }
        if next_bin == last_bin {
            end = count;
            break;
        }
        end += 1;
    }
    *result = CommentSlot {
        rect: Rect::new(x, (metrics.area.height - side) / 2, side, side),
        end,
    };
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_karaoke_comment_cycle(selected: i32, count: i32, forward: bool) -> i32 {
    if count <= 1 {
        return 0;
    }
    (selected.rem_euclid(count) + if forward { 1 } else { -1 }).rem_euclid(count)
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_karaoke_comment_card(
    anchor: Rect,
    area: Size,
    card: Size,
    margin: i32,
    gap: i32,
    position: &mut Point,
) {
    let top = anchor.y - gap - card.height;
    let top = if top >= margin {
        top
    } else {
        anchor.end_y() + gap
    };
    position.x = anchor
        .x
        .clamp(margin, (area.width - margin - card.width).max(margin));
    position.y = top.clamp(margin, (area.height - margin - card.height).max(margin));
}

fn valid_buffer<T>(buffer: *const T, count: usize) -> bool {
    !buffer.is_null() && buffer.is_aligned() && count <= isize::MAX as usize / size_of::<T>()
}

/// # Safety
/// A nonempty accepted buffer must contain `count` initialized values for this call.
unsafe fn input_slice<'a, T>(buffer: *const T, count: usize) -> &'a [T] {
    if count == 0 || !valid_buffer(buffer, count) {
        return &[];
    }
    // SAFETY: the caller keeps the initialized, shared buffer alive for this call.
    unsafe { core::slice::from_raw_parts(buffer, count) }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_karaoke_live_position(
    position: i64,
    elapsed: i64,
    speed: f64,
    playing: bool,
) -> i64 {
    if !playing {
        return position;
    }
    let advance = elapsed.min(600) as f64 * speed;
    position.saturating_add((advance + 0.5_f64.copysign(advance)) as i64)
}

/// # Safety
/// The caller supplies `count` initialized lines sorted by start time.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_karaoke_selection(
    lines: *const TimedLine,
    count: usize,
    position: i64,
) -> Selection {
    // SAFETY: the Qt view owns the sorted timing buffer throughout the call.
    let lines = unsafe { input_slice(lines, count) };
    let at = position.saturating_add(LEAD_MS);
    let next = lines.partition_point(|line| line.start <= at);
    let Some(line) = next.checked_sub(1).and_then(|i| lines.get(i)) else {
        return Selection {
            anchor: -1,
            current: -1,
        };
    };
    Selection {
        anchor: line.index,
        current: if line.end != 0 && at >= line.end {
            -1
        } else {
            line.index
        },
    }
}

/// # Safety
/// `input.words` points to `input.count` initialized words sorted by start time.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_karaoke_progress(input: &Progress) -> f64 {
    // SAFETY: the Qt view keeps the current line's words alive for this call.
    let words = unsafe { input_slice(input.words, input.count) };
    if !words.is_empty() {
        let next = words.partition_point(|word| word.start <= input.position);
        let Some(word) = next.checked_sub(1).and_then(|i| words.get(i)) else {
            return 0.;
        };
        if next == words.len() && input.position >= word.end {
            return 1.;
        }
        return mokagram_player_text_lyric_progress(
            input.position,
            word.start,
            word.end.saturating_sub(word.start),
            word.from,
            word.to,
            input.length,
        );
    }

    let mut span = i64::from(input.length.max(1)) * 85;
    if input.end != 0 {
        span = span.min(input.end.saturating_sub(input.start));
    } else if input.next != UNTIMED_MS {
        span = span.min(input.next.saturating_sub(input.start).saturating_sub(150));
    }
    mokagram_player_text_lyric_progress(
        input.position.saturating_add(LEAD_MS),
        input.start,
        span.max(250),
        0,
        1,
        1,
    )
}

fn eased_fraction(elapsed: f64, rate: f64) -> f64 {
    // SAFETY: libm exp accepts any scalar argument.
    1. - unsafe { crate::exp(-elapsed * rate) }
}

fn advance_weight(weight: &mut f32, goal: f32, fade: f32) -> bool {
    let changed = (goal - *weight).abs() > 0.001;
    *weight += (goal - *weight) * fade;
    if (goal - *weight).abs() <= 0.000_001 {
        *weight = goal;
    }
    changed
}

fn step(frame: &mut Frame, tick: &Tick, weights: &mut [f32], fading: &mut [i32]) {
    frame.changed = frame.current != tick.current;
    frame.layout_changed = frame.changed;
    if frame.changed {
        let mut length = 0;
        for i in 0..frame.fading_count.min(fading.len()) {
            let index = fading[i];
            if index != tick.current
                && let Some(slot) = fading.get_mut(length)
            {
                *slot = index;
                length += 1;
            }
        }
        if weights
            .get(frame.current as usize)
            .is_some_and(|&weight| weight > 0.)
            && let Some(slot) = fading.get_mut(length)
        {
            *slot = frame.current;
            length += 1;
        }
        frame.fading_count = length;
        frame.current = tick.current;
    }

    let snap = !frame.scroll_ready;
    let elapsed = tick.elapsed.clamp(0., 0.1);
    if snap {
        frame.layout_changed = true;
        frame.scroll = tick.target;
        frame.scroll_ready = true;
    }
    if !tick.manual {
        let distance = tick.target - frame.scroll;
        frame.changed |= distance.abs() > 0.1;
        let next = if distance.abs() <= 0.001 || !tick.animated {
            tick.target
        } else {
            frame.scroll + distance * eased_fraction(elapsed, 6.5)
        };
        frame.layout_changed |= frame.scroll != next;
        frame.scroll = next;
    }
    let changing = weights.get_mut(frame.current as usize).filter(|weight| **weight != 1.);
    let fading_count = frame.fading_count.min(fading.len());
    let fade = if tick.animated && !snap && (changing.is_some() || fading_count != 0) {
        eased_fraction(elapsed, 9.) as f32
    } else {
        1.
    };
    if let Some(weight) = changing {
        frame.changed |= advance_weight(weight, 1., fade);
    }
    let mut length = 0;
    for i in 0..fading_count {
        let index = fading[i];
        if let Some(weight) = weights.get_mut(index as usize) {
            frame.changed |= advance_weight(weight, 0., fade);
            if *weight != 0.
                && let Some(slot) = fading.get_mut(length)
            {
                *slot = index;
                length += 1;
            }
        }
    }
    frame.fading_count = length;
    frame.fill_changed = (tick.fill - frame.fill).abs() > 0.0005;
    frame.fill = tick.fill;
}

/// # Safety
/// Both buffers contain `count` initialized values and are exclusive for the call.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_karaoke_tick(
    frame: &mut Frame,
    tick: &Tick,
    weights: *mut f32,
    fading: *mut i32,
    count: usize,
) {
    if count == 0 || !valid_buffer(weights, count) || !valid_buffer(fading, count) {
        return;
    }
    // SAFETY: the view owns two separate initialized buffers of the same length.
    let (weights, fading) = unsafe {
        (
            core::slice::from_raw_parts_mut(weights, count),
            core::slice::from_raw_parts_mut(fading, count),
        )
    };
    step(frame, tick, weights, fading);
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_karaoke_scroll(
    current: f64,
    pixel_delta: i32,
    angle_delta: i32,
    has_pixels: bool,
    minimum: f64,
    maximum: f64,
) -> f64 {
    let delta = if has_pixels {
        -f64::from(pixel_delta)
    } else {
        -f64::from(angle_delta) / 120. * 48.
    };
    (current + delta).min(maximum.max(minimum)).max(minimum)
}

/// # Safety
/// The caller supplies `count` initialized row tops sorted in increasing order.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_karaoke_line_at(
    tops: *const f64,
    count: usize,
    offset: f64,
) -> i32 {
    // SAFETY: Qt keeps the row tops alive for the call.
    let tops = unsafe { input_slice(tops, count) };
    tops.partition_point(|&top| top <= offset) as i32 - 1
}

/// # Safety
/// The caller supplies `count` initialized words belonging to the selected line.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_karaoke_seek(
    words: *const Word,
    count: usize,
    cursor: i32,
    row_time: i64,
    timing_offset: i64,
) -> i64 {
    // SAFETY: Qt keeps the selected line's words alive for the call.
    let words = unsafe { input_slice(words, count) };
    let time = if cursor < 0 {
        row_time
    } else {
        words
            .iter()
            .find(|word| cursor >= word.from && cursor < word.to)
            .map_or(row_time, |word| word.start)
    };
    time.saturating_sub(timing_offset).max(0)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn comments_keep_tie_order_and_exclude_the_older_window_boundary() {
        let comments = [
            TimedLine {
                start: 10000,
                end: 0,
                index: 3,
            },
            TimedLine {
                start: 9000,
                end: 0,
                index: 1,
            },
            TimedLine {
                start: 9000,
                end: 0,
                index: 2,
            },
            TimedLine {
                start: 2001,
                end: 0,
                index: 4,
            },
            TimedLine {
                start: 2000,
                end: 0,
                index: 0,
            },
        ];
        // SAFETY: the sorted array is initialized and lives through the call.
        let range =
            unsafe { mokagram_karaoke_comment_range(comments.as_ptr(), comments.len(), 9000) };
        assert_eq!((range.begin, range.end), (1, 4));
        assert_eq!(
            comments[range.begin..range.end]
                .iter()
                .map(|line| line.index)
                .collect::<Vec<_>>(),
            [1, 2, 4]
        );
    }

    #[test]
    fn comment_slots_group_overflow_and_remain_clickable_when_narrow() {
        let mut metrics = CommentMetrics {
            area: Size {
                width: 96,
                height: 32,
            },
            step: 32,
            side: 28,
            join: 4,
        };
        let mut slot = CommentSlot {
            rect: Rect::default(),
            end: 0,
        };
        mokagram_karaoke_comment_slot(&metrics, 0, 6, &mut slot);
        assert_eq!((slot.rect.x, slot.rect.y, slot.end), (2, 2, 1));
        mokagram_karaoke_comment_slot(&metrics, 2, 6, &mut slot);
        assert_eq!((slot.rect.x, slot.rect.y, slot.end), (66, 2, 6));
        metrics.area.width = 20;
        mokagram_karaoke_comment_slot(&metrics, 0, 6, &mut slot);
        assert_eq!((slot.rect.x, slot.rect.y, slot.end), (0, 2, 6));
        assert_eq!(mokagram_karaoke_comment_cycle(0, 6, false), 5);
        assert_eq!(mokagram_karaoke_comment_cycle(5, 6, true), 0);
    }

    #[test]
    fn comment_card_uses_space_below_when_it_does_not_fit_above() {
        let mut position = Point::default();
        let area = Size {
            width: 300,
            height: 350,
        };
        let card = Size {
            width: 200,
            height: 150,
        };
        mokagram_karaoke_comment_card(Rect::new(220, 30, 0, 32), area, card, 14, 8, &mut position);
        assert_eq!((position.x, position.y), (86, 70));
        mokagram_karaoke_comment_card(Rect::new(50, 200, 0, 32), area, card, 14, 8, &mut position);
        assert_eq!((position.x, position.y), (50, 42));
    }

    #[test]
    fn duplicate_timestamps_choose_the_last_line_and_cutoff_leaves_a_gap() {
        let lines = [
            TimedLine {
                start: 1000,
                end: 0,
                index: 0,
            },
            TimedLine {
                start: 1000,
                end: 1800,
                index: 2,
            },
            TimedLine {
                start: 2300,
                end: 0,
                index: 4,
            },
        ];
        let choose = |position| {
            // SAFETY: the test supplies a sorted slice of initialized lines.
            unsafe { mokagram_karaoke_selection(lines.as_ptr(), lines.len(), position) }
        };
        assert_eq!(choose(879).current, -1);
        assert_eq!(choose(880).current, 2);
        assert_eq!(choose(1680).current, -1);
        assert_eq!(choose(1680).anchor, 2);
        assert_eq!(choose(2180).current, 4);
    }

    #[test]
    fn words_use_actual_time_and_plain_lrc_uses_the_line_lead() {
        let words = [
            Word {
                start: 1100,
                end: 1300,
                from: 0,
                to: 4,
            },
            Word {
                start: 1500,
                end: 1700,
                from: 5,
                to: 10,
            },
        ];
        let progress = |position, count| {
            // SAFETY: the test supplies a prefix of a sorted two-word buffer.
            unsafe {
                mokagram_karaoke_progress(&Progress {
                    start: 1000,
                    end: 0,
                    next: 1650,
                    position,
                    length: 10,
                    words: words.as_ptr(),
                    count,
                })
            }
        };
        assert_eq!(progress(1000, 2), 0.);
        assert_eq!(progress(1200, 2), 0.2);
        assert_eq!(progress(1400, 2), 0.4);
        assert_eq!(progress(1700, 2), 1.);
        assert_eq!(progress(1130, 0), 0.5);
    }

    #[test]
    fn seeking_uses_utf16_word_offsets_or_the_line_and_clamps_at_zero() {
        let word = Word {
            start: 1600,
            end: 1800,
            from: 4,
            to: 8,
        };
        let seek = |cursor, offset| {
            // SAFETY: the test supplies one initialized word.
            unsafe { mokagram_karaoke_seek(&word, 1, cursor, 1000, offset) }
        };
        assert_eq!(seek(4, 200), 1400);
        assert_eq!(seek(8, 200), 800);
        assert_eq!(seek(-1, 1500), 0);
    }

    #[test]
    fn manual_scroll_blocks_following_and_a_reselected_line_stops_fading() {
        let mut frame = Frame {
            scroll: 20.,
            fill: 0.,
            current: 0,
            fading_count: 0,
            scroll_ready: true,
            changed: false,
            layout_changed: false,
            fill_changed: false,
        };
        let mut weights = [1., 0.];
        let mut fading = [0; 2];
        let mut tick = Tick {
            target: 100.,
            elapsed: 0.1,
            fill: 0.5,
            current: 1,
            animated: true,
            manual: true,
        };
        step(&mut frame, &tick, &mut weights, &mut fading);
        assert_eq!(frame.scroll, 20.);
        assert_eq!(frame.current, 1);
        assert_eq!(&fading[..frame.fading_count], &[0]);
        assert!(frame.fill_changed);
        assert!((0. < weights[0]) && (weights[0] < weights[1]) && (weights[1] < 1.));

        tick.current = 0;
        tick.manual = false;
        step(&mut frame, &tick, &mut weights, &mut fading);
        assert!((20. < frame.scroll) && (frame.scroll < 100.));
        assert_eq!(&fading[..frame.fading_count], &[1]);
        assert!(frame.layout_changed);

        tick.animated = false;
        step(&mut frame, &tick, &mut weights, &mut fading);
        assert_eq!(frame.scroll, 100.);
        assert_eq!(weights, [1., 0.]);
        assert_eq!(frame.fading_count, 0);
    }

    #[test]
    fn progress_bar_uses_the_available_height_and_fraction() {
        let mut status = Status {
            label: Rect::default(),
            bar: PaintRect {
                x: 0.,
                y: 0.,
                width: 0.,
                height: 0.,
            },
            fill_width: 0.,
        };
        mokagram_karaoke_status(
            Rect::new(8, 200, 300, 32),
            160,
            2,
            4,
            18,
            0.25,
            true,
            &mut status,
        );
        assert_eq!(status.label.height, 26);
        assert_eq!(status.bar.x, 78.);
        assert_eq!(status.bar.y, 226.);
        assert_eq!(status.fill_width, 40.);
        mokagram_karaoke_status(
            Rect::new(8, 200, 300, 20),
            160,
            2,
            4,
            18,
            0.25,
            true,
            &mut status,
        );
        assert_eq!(status.label.height, 20);
        assert_eq!(status.fill_width, 0.);
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_karaoke_status(
    area: Rect,
    max_bar_width: i32,
    bar_height: i32,
    gap: i32,
    font_height: i32,
    fraction: f64,
    recognizing: bool,
    result: &mut Status,
) {
    let extra = bar_height + gap;
    result.label = area;
    result.bar = PaintRect {
        x: 0.,
        y: 0.,
        width: 0.,
        height: 0.,
    };
    result.fill_width = 0.;
    if recognizing && area.height >= font_height + extra {
        let width = area.width.min(max_bar_width);
        result.label.height -= extra;
        result.bar = PaintRect {
            x: f64::from(area.x) + f64::from(area.width - width) / 2.,
            y: f64::from(area.y)
                + f64::from(result.label.height + font_height) / 2.
                + f64::from(gap),
            width: f64::from(width),
            height: f64::from(bar_height),
        };
        result.fill_width = f64::from(width) * fraction;
    }
}
