// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
#![cfg_attr(not(test), no_std)]

#[cfg(all(not(test), target_os = "linux"))]
#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! {
    unsafe extern "C" {
        fn abort() -> !;
    }
    // SAFETY: libc abort never returns or unwinds into C++.
    unsafe { abort() }
}

pub mod rust_button_widget;
pub mod rust_compact_player_host;
pub mod rust_compact_player_icons;
pub mod rust_compact_player_menu;
pub mod rust_compact_player_view;
pub mod rust_fullscreen_widget;
pub mod rust_home_view;
pub mod rust_island_view;
pub mod rust_karaoke_view;
pub mod rust_player_controls;
pub mod rust_player_view_input;
pub mod rust_player_view_paint;
pub mod rust_player_view_raster;
pub mod rust_player_view_text;
pub mod rust_seek_widget;

#[derive(Clone, Copy)]
#[repr(C)]
#[cfg_attr(test, derive(Default))]
pub struct Point {
    x: i32,
    y: i32,
}

#[derive(Clone, Copy)]
#[repr(C)]
#[cfg_attr(test, derive(Default))]
pub struct Size {
    width: i32,
    height: i32,
}

#[derive(Clone, Copy, Default)]
#[repr(C)]
pub struct Rect {
    x: i32,
    y: i32,
    width: i32,
    height: i32,
}

impl Rect {
    fn new(x: i32, y: i32, width: i32, height: i32) -> Self {
        Self {
            x,
            y,
            width,
            height,
        }
    }

    fn end_x(self) -> i32 {
        self.x + self.width
    }

    fn end_y(self) -> i32 {
        self.y + self.height
    }

    fn is_empty(self) -> bool {
        self.width <= 0 || self.height <= 0
    }
}

#[derive(Default)]
#[repr(C)]
pub struct ResultRowLayout {
    art: Rect,
    title: Rect,
    subtitle: Rect,
    heart: Rect,
    duration: Rect,
    menu: Rect,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_result_row(
    row: Size,
    art_size: i32,
    duration_width: i32,
    telegram: bool,
    output: &mut ResultRowLayout,
) {
    let art = Rect::new(20, (row.height - art_size) / 2, art_size, art_size);
    let duration = Rect::new(
        row.width - 72 - duration_width,
        0,
        duration_width,
        row.height,
    );
    let heart = Rect::new(duration.x - 14 - 28, (row.height - 28) / 2, 28, 28);
    // QRect::right() uses the last pixel of the cover.
    let text_left = art.end_x() - 1 + 16;
    let text_right = if telegram {
        duration.x - 14
    } else {
        heart.x - 12
    };
    let text_width = (text_right - text_left).max(0);
    *output = ResultRowLayout {
        art,
        title: Rect::new(text_left, row.height / 2 - 24, text_width, 22),
        subtitle: Rect::new(text_left, row.height / 2 + 2, text_width, 20),
        heart,
        duration,
        menu: Rect::new(row.width - 48, (row.height - 32) / 2, 32, 32),
    };
}

#[repr(C)]
#[cfg_attr(test, derive(Default))]
pub struct Metrics {
    space2: i32,
    space4: i32,
    space8: i32,
    space12: i32,
    space16: i32,
    space24: i32,
    space32: i32,
    header_height: i32,
    header_double_height: i32,
    back_width: i32,
    nav_min_width: i32,
    nav_max_width: i32,
    vertical_nav_width: i32,
    detail_nav_width: i32,
    bar_height: i32,
    bar_max_width: i32,
    bar_cover: i32,
    ultra_width: i32,
    compact_width: i32,
    bar_info_max_width: i32,
    queue_min_width: i32,
    queue_max_width: i32,
    wide_cover_width: i32,
    cover_column_min: i32,
    cover_column_max: i32,
    wide_cover_max: i32,
    narrow_cover_height_max: i32,
    cover_min: i32,
    cover_info_height: i32,
    time_width: i32,
    seek_row_max_width: i32,
    volume_width: i32,
    list_max_width: i32,
}

#[repr(C)]
#[cfg_attr(test, derive(Default))]
pub struct LayoutInput {
    window: Size,
    collapse: Size,
    queue: Size,
    heart: Size,
    filter_width: i32,
    play_height: i32,
    seek_height: i32,
    volume_height: i32,
    queue_progress: f64,
    bar_progress: f64,
    now: bool,
    home: bool,
    home_detail: bool,
    search: bool,
    missing_lyrics: bool,
    has_track: bool,
}

#[repr(C)]
#[cfg_attr(test, derive(Default))]
pub struct Layout {
    nav: Rect,
    home_back: Rect,
    center: Rect,
    bar: Rect,
    cover: Rect,
    info: Rect,
    lyrics: Rect,
    queue_panel: Rect,
    bar_cover: Rect,
    bar_info: Rect,
    seek: Rect,
    time_now: Rect,
    time_total: Rect,
    volume: Rect,
    heart: Point,
    queue: Point,
    collapse: Point,
    controls_left: i32,
    controls_width: i32,
    controls_top: i32,
    content_bottom: i32,
    scroll_width: i32,
    scroll_bottom: i32,
    bottom_padding: i32,
    vertical_nav: bool,
    compact: bool,
    ultra: bool,
    bar_shown: bool,
    secondary_controls: bool,
    volume_visible: bool,
    lyrics_visible: bool,
    pages_visible: bool,
}

unsafe extern "C" {
    fn round(value: f64) -> f64;
    fn sqrt(value: f64) -> f64;
    fn cos(value: f64) -> f64;
    fn sin(value: f64) -> f64;
    fn exp(value: f64) -> f64;
}

// Qt's qRound on Apple Clang adds a signed half before truncating.
fn qt_round(value: f64) -> i32 {
    (value + 0.5_f64.copysign(value)) as i32
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_layout(m: &Metrics, i: &LayoutInput, out: &mut Layout) {
    let Size { width, height } = i.window;
    let margin = if width < m.ultra_width {
        m.space8
    } else {
        m.space16
    };
    let gap = m.space12;
    let pad = m.space16;
    let queue_width = (width - 2 * margin)
        .max(0)
        .min((width / 4).max(m.queue_min_width).min(m.queue_max_width));
    let panel_width = queue_width.min(((width - 3 * margin) / 2).max(0));
    let content_right = width - margin - qt_round(f64::from(panel_width + gap) * i.queue_progress);
    let content_width = (content_right - margin).max(0);

    let bar_width = content_width.min(m.bar_max_width);
    let content_bottom = height
        - gap
        - if i.has_track {
            margin + m.bar_height
        } else {
            0
        };
    // SAFETY: the system math routine takes a scalar and has no preconditions.
    let bar_offset = unsafe { round(f64::from(margin + m.bar_height) * i.bar_progress) } as i32;
    let bar = Rect::new(
        margin + (content_width - bar_width) / 2,
        height - bar_offset,
        bar_width,
        m.bar_height,
    );

    let back = Rect::new(
        margin + i.filter_width + m.space8,
        margin,
        m.back_width,
        m.header_height,
    );
    let reserve = margin + i.collapse.width + m.space8;
    let left_reserve = if i.home_detail {
        back.end_x() + m.space8
    } else {
        reserve
    };
    let tabs_below = i.home_detail && width - left_reserve - reserve < m.nav_min_width;
    let (nav_left, nav_right) = if tabs_below {
        (margin, margin)
    } else {
        (left_reserve, reserve)
    };
    let nav_width = (width - nav_left - nav_right).max(0).min(m.nav_max_width);
    let vertical_nav =
        width < m.vertical_nav_width || (i.home_detail && nav_width < m.detail_nav_width);
    let nav = Rect::new(
        ((width - nav_width) / 2).max(nav_left),
        if tabs_below {
            margin + m.header_height + gap
        } else {
            margin
        },
        nav_width,
        if vertical_nav {
            m.header_double_height
        } else {
            m.header_height
        },
    );
    let collapse = Point {
        x: width - margin - i.collapse.width,
        y: margin + (m.header_height - i.collapse.height) / 2,
    };
    let top = nav.end_y() + gap;
    let area_height = (content_bottom - top).max(0);
    let queue_panel = Rect::new(width - margin - panel_width, top, panel_width, area_height);

    let (center, cover, info, lyrics) = if i.now {
        let mut lyrics_left = margin;
        let mut lyrics_top = top;
        let mut cover = Rect::default();
        if content_right + margin >= m.wide_cover_width {
            let column_width = ((f64::from(content_right + margin) * 0.29) as i32)
                .max(m.cover_column_min)
                .min(m.cover_column_max);
            let side = (column_width - 2 * pad)
                .min((area_height - pad).max(0) * 4 / 5)
                .min(m.wide_cover_max)
                .max(0);
            let cover_height = side * 5 / 4;
            cover = Rect::new(
                margin + (column_width - side) / 2,
                top + ((area_height - cover_height) / 2).max(0),
                side,
                cover_height,
            );
            lyrics_left = if i.missing_lyrics {
                cover.end_x() + gap
            } else {
                margin + column_width + m.space32
            };
        } else {
            let cover_height = (area_height * 2 / 5).min(m.narrow_cover_height_max);
            let side = (content_width - 2 * pad).min(cover_height * 4 / 5);
            if side >= m.cover_min {
                cover = Rect::new(margin + (content_width - side) / 2, top, side, side * 5 / 4);
                lyrics_top += cover.height + gap;
            }
        }
        let info = if cover.is_empty() {
            Rect::default()
        } else {
            let inset = m.space24.min(cover.width / 4);
            Rect::new(
                cover.x + inset,
                cover.y + (cover.height - m.cover_info_height - m.space24).max(0),
                cover.width - 2 * inset,
                m.cover_info_height.min(cover.height),
            )
        };
        let lyrics = Rect::new(
            lyrics_left,
            lyrics_top,
            (content_right - lyrics_left).max(0),
            (content_bottom - lyrics_top).max(0),
        );
        (Rect::default(), cover, info, lyrics)
    } else {
        (
            Rect::new(margin, top, content_width, area_height),
            Rect::default(),
            Rect::default(),
            Rect::default(),
        )
    };

    let bar_inset = (bar.height - m.bar_cover) / 2;
    let ultra = bar.width < m.ultra_width;
    let compact = bar.width < m.compact_width;
    let left_width = if ultra {
        0
    } else if compact {
        bar_inset + m.bar_cover + pad / 2
    } else {
        ((f64::from(bar.width) * 0.3) as i32)
            .max(m.queue_min_width)
            .min(m.bar_info_max_width)
    };
    let right_width = pad
        + i.queue.width
        + m.space2
        + i.heart.width
        + pad
        + if compact { 0 } else { m.volume_width + gap };
    let side_width = left_width.max(right_width);
    let controls_width = (bar.width
        - if ultra {
            right_width + pad
        } else {
            2 * side_width
        })
    .max(0);
    let controls_left = bar.x
        + if ultra {
            pad
        } else {
            (bar.width - controls_width) / 2
        };
    let controls_top = bar.y + (bar.height - i.play_height - i.seek_height) / 2;
    let seek_top = controls_top + i.play_height;
    let row_width = (if ultra {
        bar.width - 2 * pad
    } else {
        controls_width - pad
    })
    .min(m.seek_row_max_width)
    .max(0);
    let row_left = if ultra {
        bar.x + (bar.width - row_width) / 2
    } else {
        controls_left + (controls_width - row_width) / 2
    };
    let action_top = |action: Size| {
        if ultra {
            controls_top + (i.play_height - action.height) / 2
        } else {
            bar.y + (bar.height - action.height) / 2
        }
    };
    let queue = Point {
        x: bar.end_x() - bar_inset - i.queue.width,
        y: action_top(i.queue),
    };
    let heart = Point {
        x: queue.x - m.space2 - i.heart.width,
        y: action_top(i.heart),
    };
    let bar_cover = if ultra {
        Rect::default()
    } else {
        Rect::new(
            bar.x + bar_inset,
            bar.y + bar_inset,
            m.bar_cover,
            m.bar_cover,
        )
    };
    let info_left = bar_cover.end_x() + pad;
    let bar_shown = i.has_track || i.bar_progress > 0.;
    *out = Layout {
        nav,
        home_back: if i.home_detail { back } else { Rect::default() },
        center,
        bar,
        cover,
        info,
        lyrics,
        queue_panel,
        bar_cover,
        bar_info: if ultra {
            Rect::default()
        } else {
            Rect::new(
                info_left,
                bar_cover.y,
                (bar.x + left_width - info_left - m.space8).max(0),
                m.bar_cover,
            )
        },
        seek: Rect::new(
            row_left + m.time_width,
            seek_top,
            (row_width - 2 * m.time_width).max(0),
            i.seek_height,
        ),
        time_now: Rect::new(row_left, seek_top, m.time_width - m.space4, i.seek_height),
        time_total: Rect::new(
            row_left + row_width - m.time_width + m.space4,
            seek_top,
            m.time_width - m.space4,
            i.seek_height,
        ),
        volume: if compact {
            Rect::default()
        } else {
            Rect::new(
                heart.x - gap - m.volume_width,
                bar.y + (bar.height - i.volume_height) / 2,
                m.volume_width,
                i.volume_height,
            )
        },
        heart,
        queue,
        collapse,
        controls_left,
        controls_width,
        controls_top,
        content_bottom,
        scroll_width: if i.home_detail || i.search {
            center.width.min(m.list_max_width)
        } else {
            center.width
        },
        scroll_bottom: if i.home {
            if i.has_track { height } else { content_bottom }
        } else {
            center.end_y() - gap
        },
        bottom_padding: if i.home && i.has_track {
            height - content_bottom
        } else {
            0
        },
        vertical_nav,
        compact,
        ultra,
        bar_shown,
        secondary_controls: bar_shown && !ultra,
        volume_visible: bar_shown && !compact,
        lyrics_visible: i.now && !i.missing_lyrics,
        pages_visible: !i.now,
    };
}

const NAV_TABS: usize = 5;

fn nav_column(index: usize, columns: usize) -> f64 {
    let row_start = index / columns * columns;
    let row_size = columns.min(NAV_TABS - row_start);
    (index % columns) as f64 + (columns - row_size) as f64 / 2.
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_nav_items(
    m: &Metrics,
    nav: Rect,
    vertical: bool,
    items: &mut [Rect; NAV_TABS],
) {
    let columns = if vertical { 3 } else { NAV_TABS };
    let inner = f64::from((nav.width - 2 * m.space4).max(0));
    for (index, item) in items.iter_mut().enumerate() {
        let at = nav_column(index, columns);
        let left = (inner * at / columns as f64) as i32;
        let right = (inner * (at + 1.) / columns as f64) as i32;
        *item = Rect::new(
            nav.x + m.space4 + left,
            nav.y + m.header_height * (index / columns) as i32,
            right - left,
            m.header_height,
        );
    }
}

#[repr(C)]
#[cfg_attr(test, derive(Default))]
pub struct Selection {
    x: f64,
    y: f64,
    width: f64,
    height: f64,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_nav_selection(
    m: &Metrics,
    nav: Rect,
    vertical: bool,
    selected: i32,
    position: f64,
    velocity: f64,
    stiffness: f64,
    out: &mut Selection,
) {
    let columns = if vertical { 3 } else { NAV_TABS };
    let segment = f64::from((nav.width - 2 * m.space4).max(0)) / columns as f64;
    let last = (NAV_TABS - 1) as f64;
    let selected = selected.clamp(0, NAV_TABS as i32 - 1) as usize;
    let (at, stretch) = if vertical {
        (nav_column(selected, columns), 0.)
    } else {
        let at = position.clamp(0., last);
        // SAFETY: sqrt takes a scalar and does not access memory.
        let speed = (velocity.abs() / unsafe { sqrt(stiffness) }).min(1.);
        (at, segment * (0.18 * speed).min(2. * at.min(last - at)))
    };
    *out = Selection {
        x: f64::from(nav.x + m.space4) + segment * at - stretch / 2.,
        y: f64::from(nav.y + m.space4 + m.header_height * (selected / columns) as i32),
        width: segment + stretch,
        height: f64::from(m.header_height - 2 * m.space4),
    };
}

#[repr(C)]
pub struct Transport {
    shuffle: Point,
    previous: Point,
    play: Point,
    next: Point,
    repeat: Point,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_transport(
    width: i32,
    origin: Point,
    ultra: bool,
    &[shuffle, previous, play, next, repeat]: &[Size; 5],
    min_gap: i32,
    max_gap: i32,
    out: &mut Transport,
) {
    let widths = previous.width
        + play.width
        + next.width
        + if ultra {
            0
        } else {
            shuffle.width + repeat.width
        };
    let gaps = if ultra { 2 } else { 4 };
    let gap = ((width - widths) / gaps).max(min_gap).min(max_gap);
    let mut x = origin.x + (width - widths - gap * gaps) / 2;
    let mut place = |button: Size| {
        let point = Point {
            x,
            y: origin.y + (play.height - button.height) / 2,
        };
        x += button.width + gap;
        point
    };
    *out = Transport {
        shuffle: if ultra { origin } else { place(shuffle) },
        previous: place(previous),
        play: place(play),
        next: place(next),
        repeat: if ultra { origin } else { place(repeat) },
    };
}

#[repr(C)]
pub struct QueuePanel {
    geometry: Rect,
    tabs: Rect,
    first: Rect,
    second: Rect,
    search_width: i32,
    search_top: i32,
    shown: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_queue_panel(
    m: &Metrics,
    target: Rect,
    window_width: i32,
    open: bool,
    progress: f64,
    out: &mut QueuePanel,
) {
    if target.is_empty() || (!open && progress <= 0.) {
        out.shown = false;
        return;
    }
    let offset = qt_round(f64::from(window_width - target.x) * (1. - progress));
    let tab_width = (target.width - 2 * m.space16).max(0);
    let inner = (tab_width - 2 * m.space4).max(0);
    let first = inner / 2;
    *out = QueuePanel {
        geometry: Rect {
            x: target.x + offset,
            ..target
        },
        tabs: Rect::new(m.space16, m.space12, tab_width, m.header_height),
        first: Rect::new(m.space4, 0, first, m.header_height),
        second: Rect::new(m.space4 + first, 0, inner - first, m.header_height),
        search_width: tab_width.max(1),
        search_top: m.space12 + m.header_height + m.space8,
        shown: true,
    };
}

#[repr(C)]
pub struct Spring {
    value: f64,
    velocity: f64,
    target: f64,
    decay: f64,
    oscillation: f64,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_spring_start(
    state: &mut Spring,
    from: f64,
    target: f64,
    damping: f64,
    stiffness: f64,
    running: bool,
) -> bool {
    if !running {
        state.value = from;
        state.velocity = 0.;
    }
    state.target = target;
    if state.value == target && state.velocity == 0. {
        return false;
    }
    // SAFETY: both are scalar calls to libm; the caller provides valid spring coefficients.
    let (frequency, ratio) = unsafe { (sqrt(stiffness), sqrt(1. - damping * damping)) };
    state.decay = damping * frequency;
    state.oscillation = ratio * frequency;
    true
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_spring_tick(state: &mut Spring, seconds: f64) -> bool {
    if seconds > 0. {
        let x = state.value - state.target;
        let y = state.velocity + state.decay * x;
        let angle = state.oscillation * seconds;
        // SAFETY: these libm functions take scalar values and have no preconditions.
        let (c, s, envelope) = unsafe {
            let (c, s) = if state.oscillation != 0. {
                (cos(angle), sin(angle) / state.oscillation)
            } else {
                (1., seconds)
            };
            (c, s, exp(-state.decay * seconds))
        };
        let next = (x * c + y * s) * envelope;
        let crossed = state.oscillation == 0. && x * next < 0.;
        state.value = if crossed {
            state.target
        } else {
            state.target + next
        };
        state.velocity = if crossed {
            0.
        } else {
            (y * c - x * state.oscillation * state.oscillation * s) * envelope - state.decay * next
        };
    }
    (state.value - state.target).abs() >= 0.001 || state.velocity.abs() >= 0.02
}

#[cfg(test)]
mod tests {
    use super::*;

    fn rect_values(rect: Rect) -> (i32, i32, i32, i32) {
        (rect.x, rect.y, rect.width, rect.height)
    }

    #[test]
    fn soundcloud_result_row_reserves_space_for_heart_and_menu() {
        let mut layout = ResultRowLayout::default();
        let row = Size {
            width: 392,
            height: 76,
        };
        mokagram_player_view_result_row(row, 56, 26, false, &mut layout);
        assert_eq!(rect_values(layout.art), (20, 10, 56, 56));
        assert_eq!(rect_values(layout.title), (91, 14, 149, 22));
        assert_eq!(rect_values(layout.subtitle), (91, 40, 149, 20));
        assert_eq!(rect_values(layout.heart), (252, 24, 28, 28));
        assert_eq!(rect_values(layout.duration), (294, 0, 26, 76));
        assert_eq!(rect_values(layout.menu), (344, 22, 32, 32));
    }

    #[test]
    fn chat_result_row_uses_the_heart_column_for_text() {
        let mut layout = ResultRowLayout::default();
        let row = Size {
            width: 392,
            height: 75,
        };
        mokagram_player_view_result_row(row, 56, 26, true, &mut layout);
        assert_eq!(rect_values(layout.title), (91, 13, 189, 22));
        assert_eq!(rect_values(layout.subtitle), (91, 39, 189, 20));
    }

    #[test]
    fn narrow_result_row_clamps_text_width_to_zero() {
        let mut layout = ResultRowLayout::default();
        let row = Size {
            width: 110,
            height: 76,
        };
        for telegram in [false, true] {
            mokagram_player_view_result_row(row, 56, 26, telegram, &mut layout);
            assert_eq!(layout.title.width, 0);
            assert_eq!(layout.subtitle.width, 0);
        }
    }

    const NAV: Rect = Rect {
        x: 10,
        y: 20,
        width: 308,
        height: 80,
    };
    fn metrics() -> Metrics {
        Metrics {
            space4: 4,
            header_height: 40,
            ..Metrics::default()
        }
    }

    #[test]
    fn navigation_centers_the_last_row() {
        let mut items = [Rect::default(); NAV_TABS];
        mokagram_player_view_nav_items(&metrics(), NAV, false, &mut items);
        assert_eq!(
            items.map(|r| (r.x, r.y, r.width)),
            [
                (14, 20, 60),
                (74, 20, 60),
                (134, 20, 60),
                (194, 20, 60),
                (254, 20, 60),
            ]
        );
        mokagram_player_view_nav_items(&metrics(), NAV, true, &mut items);
        assert_eq!(
            items.map(|r| (r.x, r.y, r.width)),
            [
                (14, 20, 100),
                (114, 20, 100),
                (214, 20, 100),
                (64, 60, 100),
                (164, 60, 100),
            ]
        );
    }

    #[test]
    fn navigation_selection_stretches_only_in_a_single_row() {
        let mut selection = Selection::default();
        mokagram_player_view_nav_selection(
            &metrics(),
            NAV,
            false,
            4,
            2.,
            100.,
            100.,
            &mut selection,
        );
        assert!(selection.width > 60.);
        assert_eq!(selection.x + selection.width / 2., 164.);
        mokagram_player_view_nav_selection(
            &metrics(),
            NAV,
            false,
            4,
            5.,
            100.,
            100.,
            &mut selection,
        );
        assert_eq!((selection.x, selection.width), (254., 60.));
        mokagram_player_view_nav_selection(
            &metrics(),
            NAV,
            true,
            4,
            2.,
            100.,
            100.,
            &mut selection,
        );
        assert_eq!(
            (selection.x, selection.y, selection.width, selection.height),
            (164., 64., 100., 32.)
        );
    }

    #[test]
    fn fullscreen_visibility_follows_track_lyrics_and_available_width() {
        let m = Metrics {
            bar_max_width: 1040,
            compact_width: 900,
            ultra_width: 560,
            ..metrics()
        };
        let mut i = LayoutInput {
            window: Size {
                width: 1040,
                height: 800,
            },
            now: true,
            has_track: true,
            ..LayoutInput::default()
        };
        let mut out = Layout::default();
        mokagram_player_view_layout(&m, &i, &mut out);
        assert!(
            out.bar_shown && out.secondary_controls && out.volume_visible && out.lyrics_visible
        );
        assert!(!out.pages_visible);

        i.window.width = 550;
        i.missing_lyrics = true;
        mokagram_player_view_layout(&m, &i, &mut out);
        assert!(out.bar_shown);
        assert!(!out.secondary_controls && !out.volume_visible && !out.lyrics_visible);

        i.now = false;
        i.has_track = false;
        mokagram_player_view_layout(&m, &i, &mut out);
        assert!(out.pages_visible);
        assert!(!out.bar_shown && !out.lyrics_visible);
    }
}
