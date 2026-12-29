// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.

use super::{Point, Rect, Size};

#[repr(C)]
pub struct CompactHeader {
    close: Point,
    search: Point,
    fullscreen: Point,
    title_width: i32,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_header(
    area: Size,
    close: Size,
    search: Size,
    fullscreen: Size,
    gap: i32,
    title_gap: i32,
    output: &mut CompactHeader,
) {
    let center = |height| (area.height - height) / 2;
    let close_x = area.width - close.width;
    let search_x = close_x - gap - search.width;
    let fullscreen_x = search_x - gap - fullscreen.width;
    *output = CompactHeader {
        close: Point {
            x: close_x,
            y: center(close.height),
        },
        search: Point {
            x: search_x,
            y: center(search.height),
        },
        fullscreen: Point {
            x: fullscreen_x,
            y: center(fullscreen.height),
        },
        title_width: (fullscreen_x - title_gap).max(0),
    };
}

#[repr(C)]
pub struct CompactTrackMetrics {
    pad: i32,
    space2: i32,
    space8: i32,
    space12: i32,
    cover_limit: i32,
    action_limit: i32,
    title_height: i32,
    artist_height: i32,
}

#[repr(C)]
pub struct CompactTrack {
    cover: Rect,
    title: Rect,
    artist: Rect,
    actions: [Rect; 4],
    height: i32,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_track(
    width: i32,
    metrics: &CompactTrackMetrics,
    owns_track: bool,
    artist_width: i32,
    output: &mut CompactTrack,
) {
    let cover_side = (width / 4).clamp(0, metrics.cover_limit);
    let left = metrics.pad + cover_side + metrics.space12;
    let top = 2 * metrics.space8;
    let text_width = (width - left - metrics.pad).max(0);
    let actions_top = top + metrics.title_height + metrics.artist_height + metrics.space8;
    let side = metrics.action_limit.min(text_width / 4);
    let action = |column| Rect::new(left + column * side, actions_top, side, side);
    let offset = if owns_track { 2 } else { 0 };
    *output = CompactTrack {
        cover: Rect::new(metrics.pad, metrics.space8, cover_side, cover_side),
        title: Rect::new(left, top, text_width, metrics.title_height),
        artist: Rect::new(
            left,
            top + metrics.title_height + metrics.space2,
            text_width.min(artist_width),
            metrics.artist_height,
        ),
        actions: [action(0), action(1), action(offset), action(offset + 1)],
        height: (metrics.space8 + cover_side).max(actions_top + side) + metrics.space8,
    };
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_transport(
    area: Size,
    spacing_limit: i32,
    buttons: &[Size; 5],
    output: &mut [Point; 5],
) {
    let spacing = spacing_limit.min(area.width / 5);
    for (i, (size, origin)) in buttons.iter().zip(output).enumerate() {
        *origin = Point {
            x: area.width / 2 + (i as i32 - 2) * spacing - size.width / 2,
            y: (area.height - size.height) / 2,
        };
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_seek(
    area: Size,
    start_width: i32,
    end_width: i32,
    gap: i32,
    output: &mut Rect,
) {
    let left = start_width + gap;
    *output = Rect::new(
        left,
        0,
        (area.width - left - end_width - gap).max(0),
        area.height,
    );
}

#[repr(C)]
pub struct CompactRowMetrics {
    art_size: i32,
    art_inset: i32,
    duration_inset: i32,
    duration_width: i32,
    heart_size: i32,
    duration_gap: i32,
    text_inset: i32,
    heart_gap: i32,
    title_height: i32,
    subtitle_height: i32,
}

#[repr(C)]
pub struct CompactRow {
    art: Rect,
    title: Rect,
    subtitle: Rect,
    heart: Rect,
    duration: Rect,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_row(
    area: Size,
    metrics: &CompactRowMetrics,
    output: &mut CompactRow,
) {
    let centered = |height| (area.height - height) / 2;
    let art = Rect::new(
        metrics.art_inset,
        centered(metrics.art_size),
        metrics.art_size,
        metrics.art_size,
    );
    let duration = Rect::new(
        area.width - metrics.duration_inset - metrics.duration_width,
        0,
        metrics.duration_width,
        area.height,
    );
    let heart = Rect::new(
        duration.x - metrics.duration_gap - metrics.heart_size,
        centered(metrics.heart_size),
        metrics.heart_size,
        metrics.heart_size,
    );
    let left = art.end_x() + metrics.text_inset;
    let width = (heart.x - metrics.heart_gap - left).max(0);
    let top = centered(metrics.title_height + metrics.subtitle_height);
    *output = CompactRow {
        art,
        title: Rect::new(left, top, width, metrics.title_height),
        subtitle: Rect::new(
            left,
            top + metrics.title_height,
            width,
            metrics.subtitle_height,
        ),
        heart,
        duration,
    };
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct CompactTimeLabel {
    ascii: [u8; 22],
    length: u8,
}

fn time_label(seconds: i64) -> CompactTimeLabel {
    let minutes = seconds / 60;
    let mut digits = [0; 19];
    let mut cursor = digits.len();
    let mut magnitude = minutes.unsigned_abs();
    loop {
        cursor -= 1;
        digits[cursor] = b'0' + (magnitude % 10) as u8;
        magnitude /= 10;
        if magnitude == 0 {
            break;
        }
    }
    let mut label = CompactTimeLabel {
        ascii: [0; 22],
        length: 0,
    };
    let sign = usize::from(minutes < 0);
    if sign != 0 {
        label.ascii[0] = b'-';
    }
    let end = sign + digits.len() - cursor;
    label.ascii[sign..end].copy_from_slice(&digits[cursor..]);
    label.ascii[end] = b':';

    let remainder = seconds % 60;
    let magnitude = remainder.unsigned_abs() as u8;
    let mut index = end + 1;
    if remainder < 0 {
        label.ascii[index] = b'-';
        index += 1;
    }
    if remainder >= 0 || magnitude >= 10 {
        label.ascii[index] = b'0' + magnitude / 10;
        index += 1;
    }
    label.ascii[index] = b'0' + magnitude % 10;
    label.length = (index + 1) as u8;
    label
}

#[repr(C)]
pub struct CompactPlayback {
    progress: f64,
    duration_ms: i64,
    position: CompactTimeLabel,
    length: CompactTimeLabel,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_playback(
    position: i64,
    length: i64,
    frequency: i64,
    output: &mut CompactPlayback,
) {
    *output = playback_timing(position, length, frequency, false);
}

fn playback_timing(
    position: i64,
    length: i64,
    frequency: i64,
    clamp_labels: bool,
) -> CompactPlayback {
    let frequency = frequency.max(1);
    let seconds = |value| {
        let value: i64 = value / frequency;
        if clamp_labels { value.max(0) } else { value }
    };
    CompactPlayback {
        progress: if length > 0 {
            position as f64 / length as f64
        } else {
            0.
        },
        duration_ms: length.saturating_mul(1000) / frequency,
        position: time_label(seconds(position)),
        length: time_label(seconds(length)),
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_seek_timing(
    position: i64,
    length: i64,
    frequency: i64,
    output: &mut CompactPlayback,
) {
    *output = playback_timing(position, length, frequency, true);
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_seek_label(seconds: i64, output: &mut CompactTimeLabel) {
    *output = time_label(seconds.max(0));
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_equalizer(phase: f64, bar_width: i32, heights: &mut [f64; 3]) {
    for (index, height) in heights.iter_mut().enumerate() {
        let index = index as f64;
        // SAFETY: libm sine accepts any f64 and accesses no caller memory.
        let wave = unsafe { super::sin(phase * (5. + index) + index * 2.1) };
        *height = (6. + 7. * (wave + 1.)) * (f64::from(bar_width) / 4.);
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_cover_crop(image: Size, output: &mut Rect) {
    let side = image.width.min(image.height);
    *output = Rect::new(
        (image.width - side) / 2,
        (image.height - side) / 2,
        side,
        side,
    );
}

#[repr(u8)]
#[derive(Clone, Copy, PartialEq, Eq)]
pub enum CompactTimerAction {
    Keep,
    Start,
    Stop,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_title_timer(
    active: bool,
    can_animate: bool,
    width: i32,
    title_width: f64,
    artist_width: f64,
) -> CompactTimerAction {
    let should_run = can_animate
        && width > 0
        && (title_width > f64::from(width) || artist_width > f64::from(width));
    match (active, should_run) {
        (false, true) => CompactTimerAction::Start,
        (true, false) => CompactTimerAction::Stop,
        _ => CompactTimerAction::Keep,
    }
}

#[repr(u8)]
#[derive(Clone, Copy, PartialEq, Eq)]
pub enum CompactRepeat {
    None,
    All,
    One,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_next_repeat(is_all: bool, is_one: bool) -> CompactRepeat {
    match (is_all, is_one) {
        (true, _) => CompactRepeat::One,
        (false, true) => CompactRepeat::None,
        (false, false) => CompactRepeat::All,
    }
}

#[repr(u8)]
#[derive(Clone, Copy)]
pub enum CompactCommand {
    Fullscreen,
    Artist,
    Share,
    Favorite,
    Previous,
    Next,
}

#[repr(u8)]
#[derive(Clone, Copy, PartialEq, Eq)]
pub enum CompactAction {
    None,
    FullscreenHome,
    FullscreenTrack,
    FindArtist,
    Share,
    Favorite,
    QueuePrevious,
    QueueNext,
    PlayerPrevious,
    PlayerNext,
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct CompactTrackState {
    has_track: bool,
    has_artist: bool,
    can_forward: bool,
    owns_track: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_action(
    command: CompactCommand,
    track: CompactTrackState,
) -> CompactAction {
    use CompactAction as Action;
    use CompactCommand as Command;
    match command {
        Command::Fullscreen if track.has_track => Action::FullscreenTrack,
        Command::Fullscreen => Action::FullscreenHome,
        Command::Artist if track.has_artist => Action::FindArtist,
        Command::Share if track.has_track && track.can_forward => Action::Share,
        Command::Favorite if track.has_track => Action::Favorite,
        Command::Previous if track.owns_track => Action::QueuePrevious,
        Command::Next if track.owns_track => Action::QueueNext,
        Command::Previous => Action::PlayerPrevious,
        Command::Next => Action::PlayerNext,
        _ => Action::None,
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_scroll(area: Size, header_height: i32, output: &mut Rect) {
    *output = Rect::new(
        0,
        header_height,
        area.width,
        (area.height - header_height).max(0),
    );
}

#[repr(C)]
pub struct CompactCaptionLayout {
    text_x: i32,
    text_y: i32,
    height: i32,
    elision_height: i32,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_caption(
    area: Size,
    text: Size,
    origin: Point,
    max_height: i32,
    natural_width: i32,
    line_height: i32,
    align: u8,
    output: &mut CompactCaptionLayout,
) {
    let limited = max_height > 0;
    let elide = limited && (text.height > max_height || text.width < natural_width);
    let text_x = if text.width == 0 {
        origin.x
    } else {
        match align {
            1 => (area.width - text.width) / 2,
            2 => area.width - origin.x - text.width,
            _ => origin.x,
        }
    };
    *output = CompactCaptionLayout {
        text_x,
        text_y: origin.y,
        height: if limited {
            text.height.min(max_height)
        } else {
            text.height
        },
        elision_height: if elide {
            max_height.max(line_height)
        } else {
            0
        },
    };
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn caption_keeps_the_native_height_cap_and_elision() {
        let mut layout = CompactCaptionLayout {
            text_x: 0,
            text_y: 0,
            height: 0,
            elision_height: 0,
        };
        mokagram_compact_caption(
            Size {
                width: 140,
                height: 28,
            },
            Size {
                width: 120,
                height: 38,
            },
            Point { x: 4, y: 2 },
            24,
            180,
            19,
            1,
            &mut layout,
        );
        assert_eq!((layout.text_x, layout.text_y), (10, 2));
        assert_eq!((layout.height, layout.elision_height), (24, 24));
    }

    #[test]
    fn track_commands_use_local_queue_and_guard_missing_metadata() {
        use CompactAction as Action;
        use CompactCommand as Command;
        let mut track = CompactTrackState {
            has_track: false,
            has_artist: false,
            can_forward: false,
            owns_track: false,
        };
        assert!(mokagram_compact_action(Command::Fullscreen, track) == Action::FullscreenHome);
        assert!(mokagram_compact_action(Command::Artist, track) == Action::None);
        assert!(mokagram_compact_action(Command::Share, track) == Action::None);
        assert!(mokagram_compact_action(Command::Previous, track) == Action::PlayerPrevious);
        track.has_track = true;
        track.has_artist = true;
        track.can_forward = true;
        track.owns_track = true;
        assert!(mokagram_compact_action(Command::Fullscreen, track) == Action::FullscreenTrack);
        assert!(mokagram_compact_action(Command::Artist, track) == Action::FindArtist);
        assert!(mokagram_compact_action(Command::Share, track) == Action::Share);
        assert!(mokagram_compact_action(Command::Favorite, track) == Action::Favorite);
        assert!(mokagram_compact_action(Command::Previous, track) == Action::QueuePrevious);
        assert!(mokagram_compact_action(Command::Next, track) == Action::QueueNext);
    }

    #[test]
    fn title_only_scrolls_while_visible_and_overflowing() {
        use CompactTimerAction::*;
        assert!(mokagram_compact_title_timer(false, true, 80, 80., 60.) == Keep);
        assert!(mokagram_compact_title_timer(false, true, 80, 80., 80.5) == Start);
        assert!(mokagram_compact_title_timer(true, false, 80, 90., 60.) == Stop);
        assert!(mokagram_compact_title_timer(true, true, 0, 90., 60.) == Stop);
    }

    #[test]
    fn playback_uses_native_sample_units_and_formats_unbounded_minutes() {
        let mut playback = CompactPlayback {
            progress: 0.,
            duration_ms: 0,
            position: time_label(0),
            length: time_label(0),
        };
        mokagram_compact_playback(57 * 48_000, 144 * 48_000, 48_000, &mut playback);
        assert_eq!(playback.progress, 57. / 144.);
        assert_eq!(playback.duration_ms, 144_000);
        let text = |label: CompactTimeLabel| {
            String::from_utf8_lossy(&label.ascii[..usize::from(label.length)]).into_owned()
        };
        assert_eq!(text(playback.position), "0:57");
        assert_eq!(text(playback.length), "2:24");
        assert_eq!(text(time_label(3_665)), "61:05");
        assert_eq!(text(time_label(-61)), "-1:-1");
        assert_eq!(text(time_label(i64::MIN)), "-153722867280912930:-8");

        mokagram_compact_playback(1, 0, 0, &mut playback);
        assert_eq!(playback.progress, 0.);
        assert_eq!(text(playback.position), "0:01");

        mokagram_player_seek_timing(-48_000, 144 * 48_000, 48_000, &mut playback);
        assert_eq!(playback.progress, -1. / 144.);
        assert_eq!(text(playback.position), "0:00");
        assert_eq!(text(playback.length), "2:24");
        mokagram_player_seek_label(3_665, &mut playback.position);
        assert_eq!(text(playback.position), "61:05");
    }

    #[test]
    fn repeat_cycles_through_all_tracks_and_current_track() {
        assert!(mokagram_compact_next_repeat(false, false) == CompactRepeat::All);
        assert!(mokagram_compact_next_repeat(true, false) == CompactRepeat::One);
        assert!(mokagram_compact_next_repeat(false, true) == CompactRepeat::None);
    }

    #[test]
    fn track_preserves_cover_spacing_and_action_order() {
        let metrics = CompactTrackMetrics {
            pad: 16,
            space2: 2,
            space8: 8,
            space12: 12,
            cover_limit: 88,
            action_limit: 32,
            title_height: 24,
            artist_height: 20,
        };
        let mut layout = CompactTrack {
            cover: Rect::default(),
            title: Rect::default(),
            artist: Rect::default(),
            actions: [Rect::default(); 4],
            height: 0,
        };
        mokagram_compact_track(392, &metrics, true, 200, &mut layout);
        assert_eq!(
            (layout.cover.width, layout.title.x, layout.height),
            (88, 116, 108)
        );
        assert_eq!((layout.artist.y, layout.artist.width), (42, 200));
        assert_eq!(layout.actions.map(|rect| rect.x), [116, 148, 180, 212]);

        mokagram_compact_track(80, &metrics, false, 200, &mut layout);
        assert_eq!((layout.cover.width, layout.title.width), (20, 16));
        assert_eq!((layout.actions[2].x, layout.actions[3].x), (48, 52));
        assert_eq!(layout.actions[0].width, 4);
    }

    #[test]
    fn row_keeps_heart_and_duration_separate_when_text_runs_out_of_space() {
        let metrics = CompactRowMetrics {
            art_size: 36,
            art_inset: 8,
            duration_inset: 12,
            duration_width: 26,
            heart_size: 32,
            duration_gap: 6,
            text_inset: 8,
            heart_gap: 4,
            title_height: 17,
            subtitle_height: 16,
        };
        let mut layout = CompactRow {
            art: Rect::default(),
            title: Rect::default(),
            subtitle: Rect::default(),
            heart: Rect::default(),
            duration: Rect::default(),
        };
        mokagram_compact_row(
            Size {
                width: 380,
                height: 56,
            },
            &metrics,
            &mut layout,
        );
        assert_eq!((layout.art.x, layout.art.y), (8, 10));
        assert_eq!((layout.title.x, layout.title.y), (52, 11));
        assert_eq!(layout.subtitle.y, 28);
        assert_eq!(layout.duration.x - layout.heart.end_x(), 6);

        mokagram_compact_row(
            Size {
                width: 130,
                height: 56,
            },
            &metrics,
            &mut layout,
        );
        assert_eq!(layout.title.width, 0);
        assert_eq!(layout.subtitle.width, 0);
    }
}
