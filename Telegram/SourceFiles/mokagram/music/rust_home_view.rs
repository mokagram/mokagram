// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.

use super::{Rect, Size};

#[derive(Clone, Copy)]
#[repr(u8)]
pub enum HomeGridKind {
    Recent,
    Expanded,
    Carousel,
}

#[repr(C)]
pub struct HomeGridMetrics {
    side: i32,
    gap: i32,
    card_width: i32,
    card_height: i32,
    arrow: i32,
}

#[repr(C)]
pub struct HomeGridLayout {
    height: i32,
    content: Size,
    previous: Rect,
    next: Rect,
}

fn layout_grid(
    kind: HomeGridKind,
    width: i32,
    m: &HomeGridMetrics,
    cards: &mut [Rect],
) -> HomeGridLayout {
    let available = (width - 2 * m.side).max(1);
    let (columns, card_width) = match kind {
        HomeGridKind::Carousel => (cards.len().max(1), available.min(m.card_width)),
        HomeGridKind::Recent | HomeGridKind::Expanded => {
            let limit = if matches!(kind, HomeGridKind::Recent) {
                4
            } else {
                8
            };
            let columns = (available + m.gap)
                .checked_div(m.card_width + m.gap)
                .unwrap_or(1)
                .clamp(1, limit);
            (
                columns as usize,
                (available - (columns - 1) * m.gap) / columns,
            )
        }
    };
    let card_height = if matches!(kind, HomeGridKind::Recent) {
        m.card_height
    } else {
        card_width + m.card_height
    };
    let row_height = card_height + m.gap;
    let mut x = m.side;
    let mut y = 0;
    let mut column = 0;
    for rect in cards.iter_mut() {
        *rect = Rect::new(x, y, card_width, card_height);
        column += 1;
        if column == columns {
            column = 0;
            x = m.side;
            y += row_height;
        } else {
            x += card_width + m.gap;
        }
    }

    if matches!(kind, HomeGridKind::Carousel) {
        let y = (card_width - m.arrow) / 2;
        HomeGridLayout {
            height: row_height,
            content: Size {
                width: 2 * m.side + cards.len() as i32 * (card_width + m.gap) - m.gap,
                height: row_height,
            },
            previous: Rect::new(m.side, y, m.arrow, m.arrow),
            next: Rect::new((width - m.side - m.arrow).max(0), y, m.arrow, m.arrow),
        }
    } else {
        let trailing_gap = if matches!(kind, HomeGridKind::Recent) {
            m.gap
        } else {
            0
        };
        HomeGridLayout {
            height: y + if column != 0 { row_height } else { 0 } + trailing_gap,
            content: Size {
                width: 0,
                height: 0,
            },
            previous: Rect::default(),
            next: Rect::default(),
        }
    }
}

/// # Safety
/// For a nonempty layout, `cards` must point to `count` writable Rects.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_home_grid_layout(
    kind: HomeGridKind,
    width: i32,
    metrics: &HomeGridMetrics,
    cards: *mut Rect,
    count: usize,
    output: &mut HomeGridLayout,
) {
    let cards = if count == 0 {
        &mut []
    } else {
        // SAFETY: the C++ caller passes the storage and size of its rectangle vector.
        unsafe { core::slice::from_raw_parts_mut(cards, count) }
    };
    *output = layout_grid(kind, width, metrics, cards);
}

#[repr(C)]
pub struct HomeDiscographyMetrics {
    width: i32,
    toggle_natural_width: i32,
    row_height: i32,
    title_gap: i32,
    chip_height: i32,
    chip_gap: i32,
    chip_widths: [i32; 3],
}

#[derive(Default)]
#[repr(C)]
pub struct HomeDiscographyLayout {
    title_width: i32,
    toggle_width: i32,
    height: i32,
    chips: [Rect; 3],
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_discography_layout(
    m: &HomeDiscographyMetrics,
    out: &mut HomeDiscographyLayout,
) {
    out.toggle_width = m.toggle_natural_width.min(m.width / 2);
    out.title_width = (m.width - out.toggle_width - m.title_gap).max(0);
    let mut x = 0;
    let mut y = m.row_height;
    for (rect, width) in out.chips.iter_mut().zip(m.chip_widths) {
        let width = width.min(m.width);
        if x > 0 && x + width > m.width {
            x = 0;
            y += m.chip_height + m.chip_gap;
        }
        *rect = Rect::new(x, y, width, m.chip_height);
        x += width + m.chip_gap;
    }
    out.height = y + m.chip_height;
}

#[derive(Default)]
#[repr(u8)]
enum HomeChipFill {
    #[default]
    Surface,
    Hover,
    Ripple,
}

#[derive(Default)]
#[repr(C)]
pub struct HomeChoiceChipPaint {
    shape: Rect,
    selection_tint: f64,
    state_tint: f64,
    label_width: i32,
    legacy_fill: HomeChipFill,
    focus_ring: bool,
    emphasize_label: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_choice_chip_paint(
    area: Size,
    inset: super::Point,
    label_padding: i32,
    material: bool,
    selected: bool,
    hovered: bool,
    down: bool,
    focused: bool,
    out: &mut HomeChoiceChipPaint,
) {
    let width = area.width - 2 * inset.x;
    out.shape = Rect::new(inset.x, inset.y, width, area.height - 2 * inset.y);
    out.label_width = (width - label_padding).max(0);
    out.focus_ring = focused;
    out.emphasize_label = !material && selected;
    out.selection_tint = if selected { 0.24 } else { 0. };
    out.state_tint = if down {
        0.12
    } else if hovered {
        0.08
    } else {
        0.
    };
    out.legacy_fill = if down {
        HomeChipFill::Ripple
    } else if selected || hovered {
        HomeChipFill::Hover
    } else {
        HomeChipFill::Surface
    };
}

#[derive(Default)]
#[repr(C)]
pub struct HomeShelfActionPaint {
    label: Rect,
    shape_inset: f64,
    material_alpha: f64,
    legacy_fill: HomeChipFill,
    focus_ring: bool,
    emphasize_label: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_shelf_action_paint(
    area: Size,
    label_inset: i32,
    stroke: i32,
    material: bool,
    hovered: bool,
    down: bool,
    focused: bool,
    out: &mut HomeShelfActionPaint,
) {
    *out = HomeShelfActionPaint {
        label: Rect::new(label_inset, 0, area.width - 2 * label_inset, area.height),
        shape_inset: if focused { f64::from(stroke) / 2. } else { 0. },
        material_alpha: if down { 0.12 } else if hovered { 0.08 } else { 0. },
        legacy_fill: if down {
            HomeChipFill::Ripple
        } else if hovered {
            HomeChipFill::Hover
        } else {
            HomeChipFill::Surface
        },
        focus_ring: focused,
        emphasize_label: !material,
    };
}

#[derive(Default)]
#[repr(C)]
pub struct HomeCarouselArrowPaint {
    center_x: f64,
    center_y: f64,
    hover: f64,
    mirror_glyph: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_carousel_arrow_paint(
    area: Size,
    forward: bool,
    hovered: bool,
    out: &mut HomeCarouselArrowPaint,
) {
    *out = HomeCarouselArrowPaint {
        center_x: f64::from(area.width) / 2.,
        center_y: f64::from(area.height) / 2.,
        hover: if hovered { 1. } else { 0. },
        mirror_glyph: !forward,
    };
}

#[derive(Default)]
#[repr(C)]
pub struct HomeSectionHeaderLayout {
    label: Rect,
    focus: Rect,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_section_header_layout(
    area: Size,
    label_start: i32,
    label_reserve: i32,
    focus_inset: i32,
    out: &mut HomeSectionHeaderLayout,
) {
    *out = HomeSectionHeaderLayout {
        label: Rect::new(
            label_start,
            0,
            (area.width - label_reserve).max(0),
            area.height,
        ),
        focus: Rect::new(
            focus_inset,
            focus_inset,
            area.width - 2 * focus_inset,
            area.height - 2 * focus_inset,
        ),
    };
}

#[derive(Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum HomeSectionPress {
    Keep,
    Release,
    Press,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_section_press(
    down_changed: bool,
    down: bool,
    pointer: bool,
    was_pressed: bool,
) -> HomeSectionPress {
    let pressed = down && pointer;
    if !down_changed || pressed == was_pressed {
        HomeSectionPress::Keep
    } else if pressed {
        HomeSectionPress::Press
    } else {
        HomeSectionPress::Release
    }
}

#[repr(C)]
pub struct HomeRetryMetrics {
    side: i32,
    body_bottom: i32,
    text_side: i32,
    text_top: i32,
    text_bottom: i32,
    message_bottom: i32,
    action_height: i32,
}

#[derive(Default)]
#[repr(C)]
pub struct HomeRetryLayout {
    body: Rect,
    message: Rect,
    action: Rect,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_retry_wrap_width(width: i32, wrap_inset: i32) -> i32 {
    (width - 2 * wrap_inset).max(1)
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_retry_layout(
    area: Size,
    m: &HomeRetryMetrics,
    out: &mut HomeRetryLayout,
) {
    let body_width = area.width - 2 * m.side;
    let body_height = area.height - m.body_bottom;
    let x = m.side + m.text_side;
    let text_width = body_width - 2 * m.text_side;
    let text_height = body_height - m.text_top - m.text_bottom;
    *out = HomeRetryLayout {
        body: Rect::new(m.side, 0, body_width, body_height),
        message: Rect::new(x, m.text_top, text_width, text_height - m.message_bottom),
        action: Rect::new(x, m.text_top + text_height - m.action_height, text_width, m.action_height),
    };
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct HomeCardPlayState {
    shown: f64,
    current: bool,
    playing: bool,
    loading: bool,
}

#[derive(Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum HomeCardPlayUpdate {
    Keep,
    Repaint,
    Relabel,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_card_play_update(
    before: &HomeCardPlayState,
    after: &HomeCardPlayState,
) -> HomeCardPlayUpdate {
    if before.playing != after.playing || before.loading != after.loading {
        HomeCardPlayUpdate::Relabel
    } else if before.current != after.current || before.shown != after.shown {
        HomeCardPlayUpdate::Repaint
    } else {
        HomeCardPlayUpdate::Keep
    }
}

#[derive(Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum HomeCardPlayLabel {
    Play,
    Pause,
    Loading,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_card_play_label(state: &HomeCardPlayState) -> HomeCardPlayLabel {
    if state.loading {
        HomeCardPlayLabel::Loading
    } else if state.playing {
        HomeCardPlayLabel::Pause
    } else {
        HomeCardPlayLabel::Play
    }
}

#[derive(Default)]
#[repr(C)]
pub struct HomeCardPlayPaint {
    opacity: f64,
    draw: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_card_play_paint(
    state: &HomeCardPlayState,
    focused: bool,
    down: bool,
    out: &mut HomeCardPlayPaint,
) {
    let shown = if focused || down || state.loading { 1. } else { state.shown };
    *out = HomeCardPlayPaint {
        opacity: if state.loading { shown * 0.65 } else { shown },
        // Keep the original ordered comparison (a NaN was not treated as hidden).
        draw: state.playing || !(shown <= 0.),
    };
}

#[repr(C)]
pub struct HomeArtistLikesMetrics {
    artwork: Rect,
    natural_action_width: i32,
    compact_reserve: i32,
    artwork_gap: i32,
    action_inset: i32,
    action_gap: i32,
    action_top: i32,
    stacked_action_top: i32,
    action_height: i32,
    title_top: i32,
    title_height: i32,
    counts_top: i32,
    counts_height: i32,
}

#[derive(Default)]
#[repr(C)]
pub struct HomeArtistLikesLayout {
    artwork: Rect,
    title: Rect,
    counts: Rect,
    action: Rect,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_artist_likes_compact(
    width: i32,
    natural_action_width: i32,
    compact_reserve: i32,
) -> bool {
    width < natural_action_width + compact_reserve
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_artist_likes_layout(
    width: i32,
    m: &HomeArtistLikesMetrics,
    out: &mut HomeArtistLikesLayout,
) {
    let stacked = mokagram_home_artist_likes_compact(width, m.natural_action_width, m.compact_reserve);
    // Qt's QRect::right() is inclusive.
    let left = m.artwork.x + m.artwork.width - 1 + m.artwork_gap;
    let action_width = m.natural_action_width.min((width - 2 * m.action_inset).max(0));
    let action_x = width - m.action_inset - action_width;
    let right = if stacked { width - m.artwork.x } else { action_x - m.action_gap };
    let available = (right - left).max(0);
    *out = HomeArtistLikesLayout {
        artwork: m.artwork,
        title: Rect::new(left, m.title_top, available, m.title_height),
        counts: Rect::new(left, m.counts_top, available, m.counts_height),
        action: Rect::new(
            action_x,
            if stacked { m.stacked_action_top } else { m.action_top },
            action_width,
            m.action_height,
        ),
    };
}

#[repr(C)]
pub struct HomeAlbumHeroMetrics {
    outer_side: i32,
    gap4: i32,
    gap6: i32,
    gap8: i32,
    gap12: i32,
    gap16: i32,
    gap20: i32,
    artist_compact_below: i32,
    album_compact_below: i32,
    banner_min: i32,
    banner_max: i32,
    artist_art_compact: i32,
    artist_art_regular: i32,
    album_art_min: i32,
    album_art_max: i32,
    artist_title_compact: i32,
    artist_title_regular: i32,
    album_title_min: i32,
    album_title_max: i32,
    title_floor: i32,
    artist_line_compact: i32,
    artist_line_regular: i32,
    metadata_line: i32,
    metadata_double: i32,
    waffle_start: i32,
    waffle_center_width: i32,
    waffle_min: i32,
    waffle_max: i32,
}

#[derive(Default)]
#[repr(C)]
pub struct HomeAlbumHeroPlan {
    width: i32,
    side: i32,
    card_width: i32,
    inset: i32,
    art_side: i32,
    banner_height: i32,
    waffle_side: i32,
    title_size: i32,
    compact: bool,
    artist: bool,
}

#[repr(C)]
pub struct HomeAlbumHeroText {
    title_height: i32,
    title_width: i32,
    kind_height: i32,
    author_width: i32,
    facts_width: i32,
}

#[derive(Default)]
#[repr(C)]
pub struct HomeAlbumHeroLayout {
    card: Rect,
    banner: Rect,
    art: Rect,
    kind: Rect,
    title: Rect,
    author: Rect,
    separator: Rect,
    facts: Rect,
    waffles: [Rect; 4],
    title_size: i32,
    inline_facts: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_album_hero_plan(
    width: i32,
    m: &HomeAlbumHeroMetrics,
    artist: bool,
    banner: bool,
    waffles: bool,
    out: &mut HomeAlbumHeroPlan,
) {
    // Qt supplies ordered scale bounds. Avoid a panic dependency in the standalone view object.
    let waffle_side = if waffles && width >= m.waffle_start {
        ((width - m.waffle_center_width) / 2 - m.gap20)
            .max(m.waffle_min)
            .min(m.waffle_max)
    } else {
        0
    };
    let side = m.outer_side + if waffle_side != 0 { waffle_side + m.gap8 } else { 0 };
    let card_width = (width - 2 * side).max(0);
    let inset = m.gap16.min(card_width / 2);
    let available = card_width - 2 * inset;
    let compact = card_width < if artist { m.artist_compact_below } else { m.album_compact_below };
    let banner_height = if artist && banner {
        (card_width / 4).max(m.banner_min).min(m.banner_max)
    } else {
        0
    };
    let (art_limit, title_size) = if artist {
        if compact {
            (m.artist_art_compact, m.artist_title_compact)
        } else {
            (m.artist_art_regular, m.artist_title_regular)
        }
    } else {
        let art = (available / if compact { 2 } else { 3 })
            .max(m.album_art_min)
            .min(m.album_art_max);
        (art, (available / 12).max(m.album_title_min).min(m.album_title_max))
    };
    *out = HomeAlbumHeroPlan {
        width,
        side,
        card_width,
        inset,
        art_side: art_limit.min(available),
        banner_height,
        waffle_side,
        title_size,
        compact,
        artist,
    };
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_album_hero_layout(
    p: &HomeAlbumHeroPlan,
    m: &HomeAlbumHeroMetrics,
    t: &HomeAlbumHeroText,
    out: &mut HomeAlbumHeroLayout,
) {
    let mut result = HomeAlbumHeroLayout {
        banner: Rect::new(p.side, 0, p.card_width, p.banner_height),
        title_size: p.title_size,
        ..HomeAlbumHeroLayout::default()
    };
    let body = p.banner_height + p.inset;
    let left = p.side + p.inset;
    let right = p.side + p.card_width - p.inset;
    let art = p.art_side;
    let kind_height = t.kind_height;
    let row;
    if p.artist {
        let title_height = if p.compact { m.artist_line_compact } else { m.artist_line_regular };
        row = art.max(kind_height + title_height);
        let x = left + art + m.gap16;
        let width = (right - x).max(0);
        let y = body + (row - kind_height - title_height) / 2;
        result.art = Rect::new(left, body + (row - art) / 2, art, art);
        result.kind = Rect::new(x, y, width, kind_height);
        result.title = Rect::new(x, y + kind_height, width, title_height);
    } else {
        let x = if p.compact { left } else { left + art + m.gap20 };
        let width = (right - x).max(0);
        if t.title_width > width {
            result.title_size = m.title_floor.max(
                (i64::from(p.title_size) * i64::from(width) / i64::from(t.title_width)) as i32,
            );
        }
        let author = t.author_width;
        let facts = t.facts_width;
        let both = author > 0 && facts > 0;
        result.inline_facts = both && author + m.gap12 + facts <= width;
        let has_metadata = author > 0 || facts > 0;
        let metadata_height = if !has_metadata {
            0
        } else if both && !result.inline_facts {
            m.metadata_double
        } else {
            m.metadata_line
        };
        let details = kind_height + t.title_height + if has_metadata { m.gap6 } else { 0 };
        row = if p.compact {
            art + m.gap16 + details + metadata_height
        } else {
            art.max(details + metadata_height)
        };
        let y = if p.compact {
            body + art + m.gap16
        } else {
            body + (row - details - metadata_height) / 2
        };
        result.art = if p.compact {
            Rect::new(left + (right - left - art) / 2, body, art, art)
        } else {
            Rect::new(left, body + (row - art) / 2, art, art)
        };
        result.kind = Rect::new(x, y, width, kind_height);
        result.title = Rect::new(x, y + kind_height, width, t.title_height);
        let metadata_top = y + details;
        result.author = Rect::new(x, metadata_top, width.min(author), m.metadata_line);
        let facts_x = if result.inline_facts { x + author + m.gap12 } else { x };
        let facts_y = if result.inline_facts || author == 0 {
            metadata_top
        } else {
            metadata_top + m.metadata_line
        };
        result.separator = Rect::new(x + author + m.gap4, metadata_top, m.gap12 - m.gap4, m.metadata_line);
        result.facts = Rect::new(facts_x, facts_y, right - facts_x, if facts != 0 { m.metadata_line } else { 0 });
    }
    let height = body + row + p.inset;
    result.card = Rect::new(p.side, 0, p.card_width, height);
    if p.waffle_side > 0 {
        let side = p.waffle_side;
        for (i, waffle) in result.waffles.iter_mut().enumerate() {
            let x = if i < 2 { m.outer_side } else { p.width - m.outer_side - side };
            let center = height * (1 + 2 * (i as i32 % 2)) / 4;
            *waffle = Rect::new(x, center - side / 2, side, side);
        }
    }
    *out = result;
}

#[derive(Default)]
#[repr(C)]
pub struct HomeLoadingHeader {
    text: Rect,
    progress: Rect,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_loading_header(
    width: i32,
    side: i32,
    text_height: i32,
    progress_top: i32,
    progress_max: i32,
    progress_height: i32,
    out: &mut HomeLoadingHeader,
) {
    let available = (width - 2 * side).max(1);
    *out = HomeLoadingHeader {
        text: Rect::new(side, 0, available, text_height),
        progress: Rect::new(side, progress_top, available.min(progress_max), progress_height),
    };
}

#[repr(C)]
pub struct HomeLoadingShelfMetrics {
    side: i32,
    card_max: i32,
    art_inset: i32,
    top: i32,
    details_height: i32,
    gap: i32,
    title_top: i32,
    title_height: i32,
    subtitle_top: i32,
    subtitle_height: i32,
}

#[derive(Default)]
#[repr(C)]
pub struct HomeLoadingShelfPlan {
    card: Rect,
    artwork: Rect,
    title: Rect,
    subtitle: Rect,
    height: i32,
    step: i32,
    count: i32,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_loading_shelf(
    width: i32,
    m: &HomeLoadingShelfMetrics,
    out: &mut HomeLoadingShelfPlan,
) {
    let card_width = (width - 2 * m.side).max(1).min(m.card_max);
    let card_height = card_width + m.details_height;
    let art_side = (card_width - 2 * m.art_inset).max(0);
    let text_left = m.side + m.art_inset;
    let step = card_width + m.gap;
    let count = if width > m.side {
        (width - 1 - m.side).checked_div(step).unwrap_or(0) + 1
    } else {
        0
    };
    *out = HomeLoadingShelfPlan {
        card: Rect::new(m.side, m.top, card_width, card_height),
        artwork: Rect::new(text_left, m.top + m.art_inset, art_side, art_side),
        title: Rect::new(text_left, m.top + card_width + m.title_top, art_side * 3 / 4, m.title_height),
        subtitle: Rect::new(
            text_left,
            m.top + card_width + m.subtitle_top,
            art_side / 2,
            m.subtitle_height,
        ),
        height: m.top + card_height + m.gap,
        step,
        count,
    };
}

#[repr(C)]
pub struct HomeLoadingTrackMetrics {
    side: i32,
    top: i32,
    pitch: i32,
    lead_width: i32,
    leading_inset: i32,
    text_gap: i32,
    duration_inset: i32,
    duration_column: i32,
    action_size: i32,
    trailing_gap: i32,
    text_max: i32,
    number_width: i32,
    short_height: i32,
    short_half: i32,
    text_height: i32,
    text_half: i32,
    time_width: i32,
}

#[derive(Default)]
#[repr(C)]
pub struct HomeLoadingTrackRow {
    bounds: Rect,
    number: Rect,
    text: Rect,
    duration: Rect,
}

#[derive(Default)]
#[repr(C)]
pub struct HomeLoadingTrackPlan {
    panel: Rect,
    rows: [HomeLoadingTrackRow; 3],
    height: i32,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_loading_tracks(
    width: i32,
    m: &HomeLoadingTrackMetrics,
    out: &mut HomeLoadingTrackPlan,
) {
    let panel_width = (width - 2 * m.side).max(0);
    let panel_height = out.rows.len() as i32 * m.pitch;
    out.panel = Rect::new(m.side, m.top, panel_width, panel_height);
    out.height = m.top + panel_height;
    let lead_left = m.side + m.leading_inset;
    let text_left = lead_left + m.lead_width + m.text_gap;
    let duration_right = m.side + panel_width - m.duration_inset;
    let text_right = duration_right - m.duration_column - m.action_size - m.trailing_gap;
    let text_width = (text_right - text_left).max(0).min(m.text_max);
    for (i, row) in out.rows.iter_mut().enumerate() {
        let row_top = m.top + i as i32 * m.pitch;
        let center = row_top + m.pitch / 2;
        *row = HomeLoadingTrackRow {
            bounds: Rect::new(m.side, row_top, panel_width, m.pitch),
            number: Rect::new(
                lead_left + (m.lead_width - m.number_width) / 2,
                center - m.short_half,
                m.number_width,
                m.short_height,
            ),
            text: Rect::new(
                text_left,
                center - m.text_half,
                text_width * (4 - i as i32) / 4,
                m.text_height,
            ),
            duration: Rect::new(
                duration_right - m.time_width,
                center - m.short_half,
                m.time_width,
                m.short_height,
            ),
        };
    }
}

#[repr(C)]
pub struct HomeCoverPreviewMetrics {
    horizontal_reserve: i32,
    vertical_reserve: i32,
    side_limit: i32,
    vertical_shift: i32,
    label_gap: i32,
    label_height: i32,
}

#[cfg_attr(test, derive(Default))]
#[repr(C)]
pub struct HomeCoverPreviewGeometry {
    target: super::Selection,
    label: super::Selection,
    movement: super::Selection,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_cover_preview_geometry(
    area: Size,
    source: Rect,
    m: &HomeCoverPreviewMetrics,
    out: &mut HomeCoverPreviewGeometry,
) {
    use super::Selection;
    let side = (area.width - m.horizontal_reserve)
        .min(area.height - m.vertical_reserve)
        .min(m.side_limit)
        .max(0);
    let x = f64::from(area.width - side) / 2.;
    let y = f64::from(area.height - side - m.vertical_shift) / 2.;
    let side = f64::from(side);
    *out = HomeCoverPreviewGeometry {
        target: Selection {
            x,
            y,
            width: side,
            height: side,
        },
        label: Selection {
            x,
            y: y + side + f64::from(m.label_gap),
            width: side,
            height: f64::from(m.label_height),
        },
        movement: Selection {
            x: x - f64::from(source.x),
            y: y - f64::from(source.y),
            width: side - f64::from(source.width),
            height: side - f64::from(source.height),
        },
    };
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_cover_preview_outside(
    target: &super::Selection,
    pointer: super::Point,
) -> bool {
    let x = f64::from(pointer.x);
    let y = f64::from(pointer.y);
    // QRectF includes edges for positive extents, but rejects a zero extent.
    target.width <= 0. || target.height <= 0. ||
        x < target.x || x > target.x + target.width ||
        y < target.y || y > target.y + target.height
}

#[derive(Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum HomeCoverPreviewClose {
    Keep,
    Delete,
    Animate,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_cover_preview_close(
    closing: bool,
    skip_animation: bool,
) -> HomeCoverPreviewClose {
    if closing {
        HomeCoverPreviewClose::Keep
    } else if skip_animation {
        HomeCoverPreviewClose::Delete
    } else {
        HomeCoverPreviewClose::Animate
    }
}

#[derive(Clone, Copy)]
#[repr(u8)]
pub enum HomeCardKind {
    Track,
    Album,
    Artist,
}

#[repr(C)]
pub struct HomeCardRef {
    kind: HomeCardKind,
    index: usize,
}

#[repr(C)]
pub struct HomeCardOrder {
    tracks: usize,
    albums: usize,
    artists: usize,
    artist_key: u64,
    can_open_artist: bool,
}

/// # Safety
/// For a nonzero capacity, `cards` must point to `capacity` writable HomeCardRefs.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_home_card_order(
    input: &HomeCardOrder,
    cards: *mut HomeCardRef,
    capacity: usize,
) -> usize {
    if capacity == 0 {
        return 0;
    }
    // SAFETY: the C++ caller passes the storage and size of its card vector.
    let cards = unsafe { core::slice::from_raw_parts_mut(cards, capacity) };
    let artist_slot = 1 + (input.artist_key % 4) as usize;
    let (mut track, mut album, mut artist) = (0, 0, 0);
    for (slot, card) in cards.iter_mut().enumerate() {
        let (kind, index) = if artist < input.artists
            && input.can_open_artist
            && (slot % 4 == artist_slot || (track == input.tracks && album == input.albums))
        {
            (HomeCardKind::Artist, &mut artist)
        } else if album < input.albums && (slot % 3 == 2 || track == input.tracks) {
            (HomeCardKind::Album, &mut album)
        } else if track < input.tracks {
            (HomeCardKind::Track, &mut track)
        } else {
            return slot;
        };
        *card = HomeCardRef {
            kind,
            index: *index,
        };
        *index += 1;
    }
    capacity
}

#[derive(Clone, Copy)]
#[repr(u8)]
pub enum HomeWheelPhase {
    Discrete,
    Begin,
    Update,
    End,
}

#[derive(Clone, Copy)]
#[repr(u8)]
pub enum HomeWheelAxis {
    Unlocked,
    Horizontal,
    Vertical,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_wheel(
    axis: &mut HomeWheelAxis,
    phase: HomeWheelPhase,
    mut delta: super::Point,
    shift: bool,
    scroll_left: i32,
    target: &mut i32,
) -> bool {
    use HomeWheelAxis::*;

    if shift && delta.y.unsigned_abs() > delta.x.unsigned_abs() {
        delta.x = delta.y;
        delta.y = 0;
    }
    let dominant = if delta.x.unsigned_abs() > delta.y.unsigned_abs() {
        Horizontal
    } else {
        Vertical
    };
    let has_movement = delta.x != 0 || delta.y != 0;
    let effective = match phase {
        HomeWheelPhase::Discrete => {
            *axis = Unlocked;
            dominant
        }
        HomeWheelPhase::Begin => {
            *axis = if has_movement { dominant } else { Unlocked };
            dominant
        }
        HomeWheelPhase::Update => {
            if matches!(*axis, Unlocked) && has_movement {
                *axis = dominant;
            }
            *axis
        }
        HomeWheelPhase::End => core::mem::replace(axis, Unlocked),
    };
    if matches!(effective, Horizontal)
        || (matches!(effective, Unlocked) && matches!(dominant, Horizontal))
    {
        *target = scroll_left.saturating_sub(delta.x);
        true
    } else {
        false
    }
}

#[repr(C)]
pub struct HomeCarouselEdges {
    left: Rect,
    right: Rect,
    previous: bool,
    next: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_carousel_edges(
    viewport: Size,
    scroll_left: i32,
    scroll_max: i32,
    gap: i32,
    fade_limit: i32,
    out: &mut HomeCarouselEdges,
) {
    let height = (viewport.height - gap).max(0);
    let fade = fade_limit.min(viewport.width / 2).max(0);
    let overflow_right = scroll_max - scroll_left;
    let left = scroll_left.clamp(0, fade);
    let right = overflow_right.clamp(0, fade);
    *out = HomeCarouselEdges {
        left: Rect::new(0, 0, left, height),
        right: Rect::new(viewport.width - right, 0, right, height),
        previous: scroll_left > 0,
        next: overflow_right > 0,
    };
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_carousel_step(
    width: i32,
    scroll_left: i32,
    scroll_max: i32,
    forward: bool,
) -> i32 {
    let step = (i64::from(width) * 3 / 4) as i32;
    let delta = if forward { step } else { -step };
    scroll_left
        .saturating_add(delta)
        .clamp(0, scroll_max.max(0))
}

#[repr(C)]
pub struct HomePagination {
    failures: i32,
    queued: bool,
    loading: bool,
}

#[repr(C)]
pub struct HomePaginationViewport {
    height: i32,
    scroll_top: i32,
    scroll_max: i32,
    prefetch_distance: i32,
    feed_open: bool,
    has_pages: bool,
    waiting_to_retry: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_paginate(
    state: &mut HomePagination,
    view: &HomePaginationViewport,
    begin: bool,
) -> bool {
    if begin {
        state.queued = false;
    }
    if state.queued
        || state.loading
        || view.waiting_to_retry
        || !view.has_pages
        || !view.feed_open
        || view.height <= 0
        || view.scroll_max - view.scroll_top > view.prefetch_distance
    {
        return false;
    }
    state.queued = !begin;
    state.loading = begin;
    true
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_page_loaded(state: &mut HomePagination, has_tracks: bool) -> i32 {
    state.loading = false;
    if has_tracks {
        state.failures = 0;
        0
    } else {
        state.failures = state.failures.saturating_add(1).clamp(1, 6);
        1000 << state.failures
    }
}

#[derive(Clone, Copy)]
#[repr(u8)]
pub enum HomeFeedSection {
    Recent,
    SoundCloudLoading,
    Weekly,
    Trending,
    Daily,
    SoundCloudRetry,
    SeedRecommendations,
    Recommendations,
    RecommendationLoading,
    LoadRecommendations,
    RecommendationRetry,
    Favorites,
}

#[repr(C)]
pub struct HomeFeedInput {
    pages: usize,
    recent: bool,
    soundcloud_loading: bool,
    soundcloud_loaded: bool,
    weekly: bool,
    trending: bool,
    hide_trending: bool,
    daily: bool,
    cached_recommendations: bool,
    recommendations_loading: bool,
    recommendations_loaded: bool,
    favorites: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_feed(
    input: &HomeFeedInput,
    context: *mut core::ffi::c_void,
    emit: extern "C" fn(*mut core::ffi::c_void, HomeFeedSection, usize),
) {
    use HomeFeedSection::*;
    let add = |when, section| {
        if when {
            emit(context, section, 0);
        }
    };
    add(input.recent, Recent);
    add(input.soundcloud_loading, SoundCloudLoading);
    add(input.weekly, Weekly);
    add(input.trending && !input.hide_trending, Trending);
    add(input.daily, Daily);
    add(
        input.soundcloud_loaded && !input.trending && !input.weekly && !input.daily,
        SoundCloudRetry,
    );

    let seed = input.pages == 0 && input.cached_recommendations;
    add(seed, SeedRecommendations);
    let pages = input.pages.max(usize::from(seed));
    if pages == 0 {
        if input.recommendations_loaded {
            add(true, RecommendationRetry);
        } else {
            add(true, RecommendationLoading);
            add(!input.recommendations_loading, LoadRecommendations);
        }
        add(input.favorites, Favorites);
    } else {
        for page in 0..pages {
            emit(context, Recommendations, page);
            add(page == 0 && input.favorites, Favorites);
        }
    }
}

#[derive(Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum HomeExpandedShelfKind {
    ForYou = 0,
    Favorites = 2,
    Trending = 3,
    Weekly = 4,
    Daily = 5,
    RecommendationPage = 100,
}

#[repr(C)]
pub struct HomeExpandedShelf {
    page: i32,
    kind: HomeExpandedShelfKind,
    include_artists: bool,
    playback_controls: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_recommendation_shelf_id(page: i32) -> i32 {
    HomeExpandedShelfKind::RecommendationPage as i32 + 2 * page
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_expanded_shelf(
    section: i32,
    pages: i32,
    out: &mut HomeExpandedShelf,
) {
    use HomeExpandedShelfKind::*;
    let page_base = RecommendationPage as i32;
    if section >= page_base {
        let offset = section - page_base;
        let page = offset / 2;
        if offset % 2 == 0 && page < pages {
            *out = HomeExpandedShelf {
                page,
                kind: RecommendationPage,
                include_artists: true,
                playback_controls: page == 0,
            };
            return;
        }
    }
    let kind = match section {
        n if n == Favorites as i32 => Favorites,
        n if n == Trending as i32 => Trending,
        n if n == Weekly as i32 => Weekly,
        n if n == Daily as i32 => Daily,
        _ => ForYou,
    };
    *out = HomeExpandedShelf {
        page: 0,
        kind,
        include_artists: false,
        playback_controls: true,
    };
}

#[derive(Clone, Copy)]
#[repr(u8)]
pub enum HomeDiscoverSource {
    Playlists = 1,
    Trending = 2,
}

#[repr(C)]
pub struct HomeDiscover {
    generation: u64,
    pending: u8,
    loaded: bool,
}

#[repr(C)]
pub struct HomeDiscoverReply {
    accepted: bool,
    store_error: bool,
    finished: bool,
    show_empty_error: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_discover_reset(state: &mut HomeDiscover) {
    state.generation = state.generation.wrapping_add(1);
    state.pending = 0;
    state.loaded = false;
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_discover_begin(state: &mut HomeDiscover, feed_open: bool) -> bool {
    if !feed_open || state.pending != 0 || state.loaded {
        return false;
    }
    state.generation = state.generation.wrapping_add(1);
    state.pending = HomeDiscoverSource::Playlists as u8 | HomeDiscoverSource::Trending as u8;
    true
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_discover_reply(
    state: &mut HomeDiscover,
    generation: u64,
    source: HomeDiscoverSource,
    incoming_error: bool,
    current_error: bool,
    has_results: bool,
    out: &mut HomeDiscoverReply,
) {
    let accepted = state.generation == generation && state.pending & source as u8 != 0;
    let store_error = accepted
        && incoming_error
        && (matches!(source, HomeDiscoverSource::Playlists) || !current_error);
    if accepted {
        state.pending &= !(source as u8);
        state.loaded = state.pending == 0;
    }
    let finished = accepted && state.loaded;
    *out = HomeDiscoverReply {
        accepted,
        store_error,
        finished,
        show_empty_error: finished && !has_results && !current_error && !store_error,
    };
}

#[repr(C)]
pub struct HomeCardMetrics {
    inset: i32,
    gap: i32,
    action_inset: i32,
    action_size: i32,
    recent_cover: i32,
    recent_text_gap: i32,
    title_height: i32,
    subtitle_offset: i32,
    heart_size: i32,
    heart_reserve: i32,
}

#[repr(C)]
pub struct HomeCardScene {
    artwork: Rect,
    play: Rect,
    title: Rect,
    subtitle: Rect,
    heart: Rect,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_card_scene(
    area: Size,
    m: &HomeCardMetrics,
    recent: bool,
    has_heart: bool,
    out: &mut HomeCardScene,
) {
    let available = (area.width - 2 * m.inset).max(0);
    if recent {
        let side = available.min(m.recent_cover);
        let art = Rect::new(m.inset, (area.height - side) / 2, side, side);
        let play = Rect::new(
            area.width - m.action_inset - m.action_size,
            (area.height - m.action_size) / 2,
            m.action_size,
            m.action_size,
        );
        let left = art.end_x() + m.recent_text_gap;
        let space = (play.x - m.gap - left).max(0);
        let top = area.height / 2 - m.title_height;
        *out = HomeCardScene {
            artwork: art,
            play,
            title: Rect::new(left, top, space, m.title_height),
            subtitle: Rect::new(left, top + m.title_height, space, m.title_height),
            heart: Rect::default(),
        };
        return;
    }

    let art = Rect::new(m.inset, m.inset, available, available);
    let action_side = m.action_size.min((available - m.action_inset).max(0));
    let subtitle_width = if has_heart {
        (available - m.heart_reserve).max(0)
    } else {
        available
    };
    *out = HomeCardScene {
        artwork: art,
        play: Rect::new(
            art.end_x() - m.gap - action_side,
            art.end_y() - m.gap - action_side,
            action_side,
            action_side,
        ),
        title: Rect::new(art.x, art.end_y() - 1 + m.gap, art.width, m.title_height),
        subtitle: Rect::new(
            art.x,
            art.end_y() - 1 + m.subtitle_offset,
            subtitle_width,
            m.title_height,
        ),
        heart: Rect::new(
            area.width - m.gap - m.heart_size,
            area.height - m.gap - m.heart_size,
            m.heart_size,
            m.heart_size,
        ),
    };
}

#[repr(C)]
pub struct HomeShelfHeader {
    title: Rect,
    action: Rect,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_shelf_header(
    area: Size,
    side: i32,
    gap: i32,
    natural_action: Size,
    has_action: bool,
    out: &mut HomeShelfHeader,
) {
    let remaining = (area.width - 2 * side).max(0);
    let width = remaining.min(natural_action.width.max(0));
    let action = Rect::new(area.width - side - width, gap, width, natural_action.height);
    let right = if has_action {
        action.x - gap
    } else {
        area.width - side
    };
    *out = HomeShelfHeader {
        title: Rect::new(side, 0, (right - side).max(0), area.height),
        action,
    };
}

#[derive(Clone, Copy)]
#[repr(u8)]
pub enum HomeRecentClick {
    Open,
    Play,
    TogglePlayback,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_recent_click(
    action: &Rect,
    pointer: super::Point,
    album: bool,
    current: bool,
) -> HomeRecentClick {
    if action.is_empty()
        || pointer.x < action.x
        || pointer.y < action.y
        || pointer.x >= action.end_x()
        || pointer.y >= action.end_y()
    {
        HomeRecentClick::Open
    } else if !album && current {
        HomeRecentClick::TogglePlayback
    } else {
        HomeRecentClick::Play
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_action_opacity(
    width: i32,
    minimum_width: i32,
    shown: f64,
    playing: bool,
) -> f64 {
    if width < minimum_width {
        0.
    } else {
        shown.max(f64::from(u8::from(playing))).max(0.)
    }
}

/// # Safety
/// The caller supplies one writable, tightly packed ARGB32 row.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_home_carousel_fade(
    target: &super::rust_player_view_raster::RasterTarget,
    rgba: u32,
    right: bool,
) -> bool {
    use super::rust_player_view_raster::{premultiply, scale};
    if target.height != 1
        || target.width == 0
        || target.width > isize::MAX as usize / size_of::<u32>()
        || target.pixels.is_null()
        || !target.pixels.is_aligned()
    {
        return false;
    }
    // SAFETY: the C++ caller holds the one-row image alive for this call.
    let pixels = unsafe { core::slice::from_raw_parts_mut(target.pixels, target.width) };
    let color = premultiply(rgba);
    let slope = 255. / target.width as f64;
    for (x, pixel) in pixels.iter_mut().enumerate() {
        let distance = if right { x } else { target.width - 1 - x };
        *pixel = scale(color, ((distance as f64 + 0.5) * slope + 0.5) as u32);
    }
    true
}

#[derive(Clone, Copy)]
#[repr(u8)]
pub enum HomeMenuKind {
    RecentAlbum,
    RecentTrack,
    TrackCard,
}

#[derive(Clone, Copy)]
#[repr(u8)]
pub enum HomeMenuItem {
    Play,
    OpenAlbum,
    AlbumPlaylist,
    Radio,
    Favorite,
    Playlist,
    RemoveFromPlaylist,
    PlayNext,
    Enqueue,
    Forward,
    Chat,
    Download,
    Profile,
    CopyLink,
}

#[repr(C)]
pub struct HomeMenuState {
    kind: HomeMenuKind,
    unavailable: bool,
    playable: bool,
    in_playlist: bool,
    forward: bool,
    telegram: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_menu(
    state: &HomeMenuState,
    context: *const core::ffi::c_void,
    append: extern "C" fn(*const core::ffi::c_void, HomeMenuItem),
) {
    use HomeMenuItem::*;
    let add = |item| append(context, item);
    match state.kind {
        HomeMenuKind::RecentAlbum => {
            add(Play);
            add(OpenAlbum);
            add(AlbumPlaylist);
        }
        HomeMenuKind::RecentTrack | HomeMenuKind::TrackCard => {
            let recent = matches!(state.kind, HomeMenuKind::RecentTrack);
            if recent {
                add(Play);
                add(Radio);
            } else {
                if !state.unavailable {
                    add(Radio);
                }
                add(Play);
            }
            if recent || state.playable {
                add(Favorite);
                add(Playlist);
            }
            if !recent && state.in_playlist {
                add(RemoveFromPlaylist);
            }
            add(PlayNext);
            add(Enqueue);
            if recent || !state.unavailable {
                if state.forward {
                    add(Forward);
                }
                if !recent && state.telegram {
                    add(Chat);
                } else {
                    add(Download);
                    add(Profile);
                    add(CopyLink);
                }
            }
        }
    }
}

#[derive(Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum HomeDetail {
    Feed,
    Track,
    Album,
    Artist,
}

#[derive(Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum HomeBackTarget {
    Feed,
    Artist,
    Search,
}

#[repr(C)]
pub struct HomeNavigation {
    return_scroll: i32,
    artist_feed_scroll: i32,
    detail: HomeDetail,
    return_to_artist: bool,
    back_to_search: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_nav_close(state: &mut HomeNavigation, reset: bool) {
    state.detail = HomeDetail::Feed;
    if reset {
        state.return_to_artist = false;
        state.back_to_search = false;
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_nav_open(
    state: &mut HomeNavigation,
    detail: HomeDetail,
    scroll: i32,
) -> bool {
    let mut reset_artist = false;
    match detail {
        HomeDetail::Artist => {
            reset_artist = !state.return_to_artist;
            if reset_artist {
                state.artist_feed_scroll = scroll;
            }
            state.return_to_artist = false;
            state.return_scroll = state.artist_feed_scroll;
        }
        HomeDetail::Track => state.return_scroll = scroll,
        HomeDetail::Album => {
            state.return_to_artist = state.detail == HomeDetail::Artist;
            state.return_scroll = scroll;
        }
        HomeDetail::Feed => return false,
    }
    state.detail = detail;
    reset_artist
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_home_nav_back(state: &HomeNavigation) -> HomeBackTarget {
    if state.return_to_artist {
        HomeBackTarget::Artist
    } else if state.back_to_search {
        HomeBackTarget::Search
    } else {
        HomeBackTarget::Feed
    }
}

#[repr(C)]
pub struct HomeArtistCandidate {
    name: usize,
    excluded: bool,
}

fn select_artists(candidates: &[HomeArtistCandidate], seen: &mut [u8], out: &mut [usize]) -> usize {
    let selected = candidates.iter().enumerate().filter(|(_, candidate)| {
        let Some(slot) = candidate
            .name
            .checked_sub(1)
            .and_then(|index| seen.get_mut(index))
        else {
            return false;
        };
        let first = *slot == 0;
        *slot = 1;
        first && !candidate.excluded
    });
    out.iter_mut()
        .zip(selected)
        .fold(0, |count, (slot, (index, _))| {
            *slot = index;
            count + 1
        })
}

/// # Safety
/// For nonzero count, the caller provides three distinct buffers of count
/// elements. The bytes in seen must start at zero.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_home_select_artists(
    candidates: *const HomeArtistCandidate,
    count: usize,
    seen: *mut u8,
    output: *mut usize,
) -> usize {
    if count == 0 {
        return 0;
    }
    // SAFETY: the caller keeps the separate input and output buffers live.
    let candidates = unsafe { core::slice::from_raw_parts(candidates, count) };
    // SAFETY: seen refers to count initialized bytes, separate from both other buffers.
    let seen = unsafe { core::slice::from_raw_parts_mut(seen, count) };
    // SAFETY: output owns count writable elements for this call.
    let output = unsafe { core::slice::from_raw_parts_mut(output, count) };
    select_artists(candidates, seen, output)
}

#[repr(C)]
pub struct HomeCatalogTrack {
    id: usize,
    title: usize,
    credit_start: usize,
    credit_count: usize,
    duration_ms: i64,
}

fn same_catalog_track(a: &HomeCatalogTrack, b: &HomeCatalogTrack, credits: &[usize]) -> bool {
    if a.id != 0 && a.id == b.id {
        return true;
    }
    if a.title != b.title
        || (a.duration_ms > 0 && b.duration_ms > 0 && a.duration_ms.abs_diff(b.duration_ms) > 5000)
    {
        return false;
    }
    let names =
        |row: &HomeCatalogTrack| credits.iter().skip(row.credit_start).take(row.credit_count);
    names(a).any(|credit| names(b).any(|other| other == credit))
}

type CatalogBits = [u64; 64];

fn catalog_slot(value: usize) -> (usize, u64) {
    // IDs already come from a dense Qt-side interner. A collision makes
    // us do the original exact scan; it cannot change the selected rows.
    ((value >> 6) & 63, 1 << (value & 63))
}

fn catalog_mark(track: &HomeCatalogTrack, ids: &mut CatalogBits, titles: &mut CatalogBits) {
    let (word, mask) = catalog_slot(track.id);
    ids[word] |= mask;
    let (word, mask) = catalog_slot(track.title);
    titles[word] |= mask;
}

fn catalog_maybe_present(track: &HomeCatalogTrack, ids: &CatalogBits, titles: &CatalogBits) -> bool {
    let (id_word, id_mask) = catalog_slot(track.id);
    let (title_word, title_mask) = catalog_slot(track.title);
    (track.id != 0 && ids[id_word] & id_mask != 0) || titles[title_word] & title_mask != 0
}

fn merge_catalog(
    tracks: &[HomeCatalogTrack],
    primary_count: usize,
    credits: &[usize],
    kept: &mut [u8],
) {
    let primary_kept = primary_count.min(kept.len());
    let (primary, supplemental) = kept.split_at_mut(primary_kept);
    primary.fill(1);
    supplemental.fill(0);
    if supplemental.is_empty() {
        return;
    }
    let mut ids = [0_u64; 64];
    let mut titles = [0_u64; 64];
    for track in tracks.iter().take(primary_kept) {
        catalog_mark(track, &mut ids, &mut titles);
    }
    for (index, track) in tracks.iter().enumerate().skip(primary_count) {
        let Some((slot, earlier)) = kept
            .get_mut(..=index)
            .and_then(|prefix| prefix.split_last_mut())
        else {
            return;
        };
        let duplicate = catalog_maybe_present(track, &ids, &titles)
            && tracks
                .iter()
                .zip(earlier)
                .any(|(other, keep)| *keep != 0 && same_catalog_track(track, other, credits));
        *slot = u8::from(!duplicate);
        if !duplicate {
            catalog_mark(track, &mut ids, &mut titles);
        }
    }
}

#[test]
fn catalog_filter_does_not_skip_id_only_matches_or_compare_rejected_rows() {
    let tracks = [
        HomeCatalogTrack { id: 1, title: 10, credit_start: 0, credit_count: 1, duration_ms: 20_000 },
        HomeCatalogTrack { id: 1, title: 20, credit_start: 0, credit_count: 1, duration_ms: 20_000 },
        HomeCatalogTrack { id: 2, title: 20, credit_start: 0, credit_count: 1, duration_ms: 20_000 },
        HomeCatalogTrack { id: 4097, title: 4116, credit_start: 0, credit_count: 1, duration_ms: 20_000 },
        HomeCatalogTrack { id: 3, title: 20, credit_start: 0, credit_count: 1, duration_ms: 22_000 },
    ];
    let mut kept = [0; 5];
    merge_catalog(&tracks, 1, &[10], &mut kept);
    assert_eq!(kept, [1, 0, 1, 1, 0]);
}

/// # Safety
/// Tracks and kept must contain count elements. Credits must contain credit_count
/// elements when nonempty. The writable buffer must be separate from both inputs.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_home_merge_catalog(
    tracks: *const HomeCatalogTrack,
    count: usize,
    primary_count: usize,
    credits: *const usize,
    credit_count: usize,
    kept: *mut u8,
) {
    if count == 0 {
        return;
    }
    // SAFETY: the C++ caller holds the borrowed inputs and separate output live.
    let tracks = unsafe { core::slice::from_raw_parts(tracks, count) };
    let credits = if credit_count == 0 {
        &[]
    } else {
        // SAFETY: credit_count is the size of the initialized credit buffer.
        unsafe { core::slice::from_raw_parts(credits, credit_count) }
    };
    // SAFETY: the caller initialized count writable bytes.
    let kept = unsafe { core::slice::from_raw_parts_mut(kept, count) };
    merge_catalog(tracks, primary_count, credits, kept);
}

#[derive(Clone, Copy)]
#[repr(u8)]
pub enum DiscographyFilter {
    All,
    Albums,
    SinglesAndEps,
}

#[derive(Clone, Copy)]
#[repr(u8)]
pub enum HomeReleaseKind {
    Other,
    Album,
    Single,
    Ep,
    Compilation,
}

#[repr(C)]
pub struct HomeRelease {
    kind: HomeReleaseKind,
    youtube: bool,
}

fn select_releases(
    releases: &[HomeRelease],
    filter: DiscographyFilter,
    hide_youtube: bool,
    out: &mut [usize],
) -> usize {
    use HomeReleaseKind::*;
    let selected = releases.iter().enumerate().filter(|(_, release)| {
        !(hide_youtube && release.youtube)
            && match filter {
                DiscographyFilter::All => true,
                DiscographyFilter::Albums => matches!(release.kind, Album | Compilation),
                DiscographyFilter::SinglesAndEps => matches!(release.kind, Single | Ep),
            }
    });
    out.iter_mut()
        .zip(selected)
        .fold(0, |count, (slot, (index, _))| {
            *slot = index;
            count + 1
        })
}

/// # Safety
/// For nonzero count, releases and output must provide separate buffers of count elements.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_home_select_releases(
    releases: *const HomeRelease,
    count: usize,
    filter: DiscographyFilter,
    hide_youtube: bool,
    output: *mut usize,
) -> usize {
    if count == 0 {
        return 0;
    }
    // SAFETY: the C++ caller provides separate initialized buffers with count elements.
    let releases = unsafe { core::slice::from_raw_parts(releases, count) };
    // SAFETY: output refers to count writable elements for this call.
    let output = unsafe { core::slice::from_raw_parts_mut(output, count) };
    select_releases(releases, filter, hide_youtube, output)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn discography_preserves_provider_order_after_category_and_source_filters() {
        use HomeReleaseKind::*;
        let releases = [
            HomeRelease {
                kind: Compilation,
                youtube: false,
            },
            HomeRelease {
                kind: Album,
                youtube: true,
            },
            HomeRelease {
                kind: Other,
                youtube: false,
            },
            HomeRelease {
                kind: Ep,
                youtube: false,
            },
            HomeRelease {
                kind: Single,
                youtube: true,
            },
        ];
        let mut selected = [0; 5];
        let count = select_releases(&releases, DiscographyFilter::Albums, true, &mut selected);
        assert_eq!(&selected[..count], &[0]);
        let count = select_releases(
            &releases,
            DiscographyFilter::SinglesAndEps,
            false,
            &mut selected,
        );
        assert_eq!(&selected[..count], &[3, 4]);
        let count = select_releases(&releases, DiscographyFilter::All, true, &mut selected);
        assert_eq!(&selected[..count], &[0, 2, 3]);
    }

    #[test]
    fn catalog_retains_primary_duplicates_and_filters_only_later_matching_fallbacks() {
        let track = |id, title, credit_start, duration_ms| HomeCatalogTrack {
            id,
            title,
            credit_start,
            credit_count: 1,
            duration_ms,
        };
        let tracks = [
            track(1, 10, 0, 100_000),
            track(1, 10, 0, 100_000),
            track(2, 10, 0, 105_000),
            track(3, 10, 0, 105_001),
            track(4, 10, 0, 110_000),
            track(4, 10, 1, 110_000),
            track(3, 11, 1, 1),
            track(0, 10, 1, 0),
        ];
        let mut kept = [0; 8];
        merge_catalog(&tracks, 2, &[50, 60], &mut kept);
        assert_eq!(kept, [1, 1, 0, 1, 0, 1, 0, 0]);
    }

    #[test]
    fn artist_selection_keeps_first_credit_and_reserves_names_of_excluded_artists() {
        let candidates = [
            HomeArtistCandidate {
                name: 0,
                excluded: false,
            },
            HomeArtistCandidate {
                name: 1,
                excluded: true,
            },
            HomeArtistCandidate {
                name: 1,
                excluded: false,
            },
            HomeArtistCandidate {
                name: 2,
                excluded: false,
            },
            HomeArtistCandidate {
                name: 2,
                excluded: false,
            },
            HomeArtistCandidate {
                name: 3,
                excluded: false,
            },
        ];
        let mut result = [0; 6];
        let count = select_artists(&candidates, &mut [0; 6], &mut result);
        assert_eq!(&result[..count], &[3, 5]);
    }

    #[test]
    fn carousel_fade_mirrors_pixel_center_coverage() {
        let mut pixels = [0; 4];
        let target = super::super::rust_player_view_raster::RasterTarget {
            pixels: pixels.as_mut_ptr(),
            width: pixels.len(),
            height: 1,
        };
        // SAFETY: target refers to the live four-pixel array above.
        assert!(unsafe { mokagram_home_carousel_fade(&target, 0xffff_ffff, true) });
        assert_eq!(pixels, [0x2020_2020, 0x6060_6060, 0x9f9f_9f9f, 0xdfdf_dfdf]);
        let mut expected = pixels;
        expected.reverse();
        // SAFETY: the same array still backs target.
        assert!(unsafe { mokagram_home_carousel_fade(&target, 0xffff_ffff, false) });
        assert_eq!(pixels, expected);
    }

    #[test]
    fn recent_control_uses_visible_bounds_and_only_toggles_the_current_track() {
        use super::super::Point;
        let action = Rect::new(72, 10, 38, 38);
        assert!(matches!(
            mokagram_home_recent_click(&action, Point { x: 110, y: 20 }, false, true),
            HomeRecentClick::Open
        ));
        let pointer = Point { x: 72, y: 47 };
        assert!(matches!(
            mokagram_home_recent_click(&action, pointer, false, true),
            HomeRecentClick::TogglePlayback
        ));
        assert!(matches!(
            mokagram_home_recent_click(&action, pointer, true, true),
            HomeRecentClick::Play
        ));
        assert_eq!(mokagram_home_action_opacity(24, 24, 0.4, true), 1.);
        assert_eq!(mokagram_home_action_opacity(23, 24, 1., true), 0.);
    }

    #[test]
    fn navigation_returns_from_an_album_to_its_artist_and_then_to_search() {
        let mut state = HomeNavigation {
            return_scroll: 0,
            artist_feed_scroll: 0,
            detail: HomeDetail::Feed,
            return_to_artist: false,
            back_to_search: true,
        };
        assert!(mokagram_home_nav_open(&mut state, HomeDetail::Artist, 225));
        assert_eq!(state.return_scroll, 225);
        assert!(!mokagram_home_nav_open(&mut state, HomeDetail::Album, 490));
        assert_eq!(state.return_scroll, 490);
        assert!(mokagram_home_nav_back(&state) == HomeBackTarget::Artist);
        assert!(!mokagram_home_nav_open(&mut state, HomeDetail::Artist, 0));
        assert_eq!(state.return_scroll, 225);
        assert!(mokagram_home_nav_back(&state) == HomeBackTarget::Search);
        mokagram_home_nav_close(&mut state, true);
        assert!(mokagram_home_nav_back(&state) == HomeBackTarget::Feed);
        assert!(state.detail == HomeDetail::Feed);
    }

    #[test]
    fn discover_ignores_stale_and_duplicate_replies_and_keeps_playlist_error() {
        let mut state = HomeDiscover {
            generation: 0,
            pending: 0,
            loaded: false,
        };
        assert!(!mokagram_home_discover_begin(&mut state, false));
        assert!(mokagram_home_discover_begin(&mut state, true));
        let stale = state.generation;
        mokagram_home_discover_reset(&mut state);
        assert!(mokagram_home_discover_begin(&mut state, true));
        let active = state.generation;
        let mut reply = HomeDiscoverReply {
            accepted: false,
            store_error: false,
            finished: false,
            show_empty_error: false,
        };
        use HomeDiscoverSource::{Playlists, Trending};
        mokagram_home_discover_reply(&mut state, stale, Playlists, true, false, false, &mut reply);
        assert!(!reply.accepted);
        mokagram_home_discover_reply(&mut state, active, Trending, true, false, false, &mut reply);
        assert!(reply.accepted && reply.store_error && !reply.finished);
        mokagram_home_discover_reply(&mut state, active, Trending, false, true, false, &mut reply);
        assert!(!reply.accepted);
        mokagram_home_discover_reply(&mut state, active, Playlists, true, true, false, &mut reply);
        assert!(reply.accepted && reply.store_error && reply.finished && !reply.show_empty_error);
        assert!(!mokagram_home_discover_begin(&mut state, true));
    }
}

#[cfg(test)]
mod discography_tests {
    use super::*;

    #[test]
    fn exact_fit_and_one_pixel_narrower() {
        let mut m = HomeDiscographyMetrics {
            width: 194,
            toggle_natural_width: 120,
            row_height: 44,
            title_gap: 8,
            chip_height: 40,
            chip_gap: 8,
            chip_widths: [72, 54, 52],
        };
        let mut out = HomeDiscographyLayout::default();
        mokagram_home_discography_layout(&m, &mut out);
        assert_eq!((out.toggle_width, out.title_width), (97, 89));
        assert_eq!((out.chips[2].x, out.chips[2].y, out.height), (142, 44, 84));
        m.width -= 1;
        m.toggle_natural_width = 0;
        mokagram_home_discography_layout(&m, &mut out);
        assert_eq!((out.toggle_width, out.title_width), (0, 185));
        assert_eq!((out.chips[2].x, out.chips[2].y, out.height), (0, 92, 132));
    }

    #[test]
    fn chip_keeps_focus_when_pressed_and_does_not_elide_to_negative_width() {
        let mut out = HomeChoiceChipPaint::default();
        mokagram_home_choice_chip_paint(
            Size { width: 11, height: 40 },
            super::super::Point { x: 1, y: 4 },
            16,
            false,
            true,
            true,
            true,
            true,
            &mut out,
        );
        assert_eq!((out.shape.width, out.shape.height, out.label_width), (9, 32, 0));
        assert!(out.focus_ring && out.emphasize_label);
        assert!(matches!(out.legacy_fill, HomeChipFill::Ripple));
        assert_eq!((out.selection_tint, out.state_tint), (0.24, 0.12));
    }
    #[test]
    fn shelf_action_keeps_fractional_focus_and_pressed_precedence() {
        let area = Size { width: 25, height: 41 };
        let mut out = HomeShelfActionPaint::default();
        mokagram_home_shelf_action_paint(area, 16, 3, true, false, true, true, &mut out);
        assert_eq!((out.label.x, out.label.width, out.label.height), (16, -7, 41));
        assert_eq!((out.shape_inset, out.material_alpha), (1.5, 0.12));
        assert!(out.focus_ring && !out.emphasize_label);
        assert!(matches!(out.legacy_fill, HomeChipFill::Ripple));

        mokagram_home_shelf_action_paint(area, 16, 3, false, false, false, true, &mut out);
        assert_eq!(out.material_alpha, 0.);
        assert!(out.focus_ring && out.emphasize_label);
        assert!(matches!(out.legacy_fill, HomeChipFill::Surface));
    }

    #[test]
    fn carousel_arrow_preserves_half_pixel_center_and_back_direction() {
        let area = Size { width: 41, height: 39 };
        let mut out = HomeCarouselArrowPaint::default();
        mokagram_home_carousel_arrow_paint(area, false, true, &mut out);
        assert_eq!((out.center_x, out.center_y, out.hover), (20.5, 19.5, 1.));
        assert!(out.mirror_glyph);
        mokagram_home_carousel_arrow_paint(area, true, false, &mut out);
        assert_eq!(out.hover, 0.);
        assert!(!out.mirror_glyph);
    }

    #[test]
    fn section_header_keeps_pointer_only_press_and_empty_title() {
        let mut layout = HomeSectionHeaderLayout::default();
        mokagram_home_section_header_layout(
            Size { width: 31, height: 55 }, 12, 140, 2, &mut layout,
        );
        assert_eq!((layout.label.x, layout.label.width), (12, 0));
        assert_eq!((layout.focus.x, layout.focus.height), (2, 51));
        assert!(mokagram_home_section_press(true, true, true, false) == HomeSectionPress::Press);
        assert!(mokagram_home_section_press(true, true, false, false) == HomeSectionPress::Keep);
        assert!(mokagram_home_section_press(true, false, false, true) == HomeSectionPress::Release);
        assert!(mokagram_home_section_press(false, false, false, true) == HomeSectionPress::Keep);
    }

    #[test]
    fn retry_keeps_wrapping_floor_and_uses_the_action_footer() {
        let mut layout = HomeRetryLayout::default();
        let metrics = HomeRetryMetrics {
            side: 24,
            body_bottom: 8,
            text_side: 16,
            text_top: 12,
            text_bottom: 8,
            message_bottom: 36,
            action_height: 32,
        };
        assert_eq!(mokagram_home_retry_wrap_width(80, 40), 1);
        assert_eq!(mokagram_home_retry_wrap_width(82, 40), 2);
        mokagram_home_retry_layout(Size { width: 81, height: 93 }, &metrics, &mut layout);
        assert_eq!((layout.body.x, layout.body.width, layout.body.height), (24, 33, 85));
        assert_eq!((layout.message.x, layout.message.y, layout.message.width, layout.message.height),
            (40, 12, 1, 29));
        assert_eq!((layout.action.x, layout.action.y, layout.action.width, layout.action.height),
            (40, 45, 1, 32));
    }

    #[test]
    fn card_play_keeps_loading_label_and_refreshes_when_playback_changes() {
        let before = HomeCardPlayState {
            shown: -0.5,
            current: false,
            playing: false,
            loading: true,
        };
        let after = HomeCardPlayState { playing: true, ..before };
        assert!(mokagram_home_card_play_label(&before) == HomeCardPlayLabel::Loading);
        assert!(mokagram_home_card_play_label(&after) == HomeCardPlayLabel::Loading);
        assert!(mokagram_home_card_play_update(&before, &after) == HomeCardPlayUpdate::Relabel);
        let mut paint = HomeCardPlayPaint::default();
        mokagram_home_card_play_paint(&after, false, false, &mut paint);
        assert!(paint.draw);
        assert_eq!(paint.opacity, 0.65);
    }

    #[test]
    fn card_play_keeps_negative_and_unordered_visibility_rules() {
        let mut state = HomeCardPlayState {
            shown: -1.,
            current: false,
            playing: false,
            loading: false,
        };
        let mut paint = HomeCardPlayPaint::default();
        mokagram_home_card_play_paint(&state, false, false, &mut paint);
        assert!(!paint.draw);
        mokagram_home_card_play_paint(&state, false, true, &mut paint);
        assert!(paint.draw);
        assert_eq!(paint.opacity, 1.);
        state.shown = f64::NAN;
        mokagram_home_card_play_paint(&state, false, false, &mut paint);
        assert!(paint.draw && paint.opacity.is_nan());
    }

    #[test]
    fn artist_likes_keeps_inclusive_artwork_edge_and_exact_compact_cutoff() {
        let metrics = HomeArtistLikesMetrics {
            artwork: Rect::new(14, 14, 56, 56),
            natural_action_width: 89,
            compact_reserve: 244,
            artwork_gap: 15,
            action_inset: 16,
            action_gap: 12,
            action_top: 22,
            stacked_action_top: 78,
            action_height: 40,
            title_top: 16,
            title_height: 24,
            counts_top: 43,
            counts_height: 22,
        };
        let mut out = HomeArtistLikesLayout::default();
        mokagram_home_artist_likes_layout(332, &metrics, &mut out);
        assert_eq!((out.title.x, out.title.width, out.action.y), (84, 234, 78));
        mokagram_home_artist_likes_layout(333, &metrics, &mut out);
        assert_eq!((out.title.x, out.title.width, out.action.y), (84, 132, 22));
    }

    fn hero_metrics() -> HomeAlbumHeroMetrics {
        HomeAlbumHeroMetrics {
            outer_side: 24,
            gap4: 4, gap6: 6, gap8: 8, gap12: 12, gap16: 16, gap20: 20,
            artist_compact_below: 480,
            album_compact_below: 420,
            banner_min: 112, banner_max: 220,
            artist_art_compact: 64, artist_art_regular: 88,
            album_art_min: 128, album_art_max: 200,
            artist_title_compact: 28, artist_title_regular: 36,
            album_title_min: 32, album_title_max: 60, title_floor: 28,
            artist_line_compact: 40, artist_line_regular: 48,
            metadata_line: 24, metadata_double: 48,
            waffle_start: 560, waffle_center_width: 440, waffle_min: 48, waffle_max: 80,
        }
    }

    #[test]
    fn album_hero_keeps_the_preshrink_font_height_and_metadata_stack() {
        let metrics = hero_metrics();
        let mut plan = HomeAlbumHeroPlan::default();
        mokagram_home_album_hero_plan(400, &metrics, false, false, false, &mut plan);
        assert!(plan.compact);
        assert_eq!(plan.title_size, 32);
        let text = HomeAlbumHeroText {
            title_height: 39, title_width: 500, kind_height: 20, author_width: 140, facts_width: 180,
        };
        let mut result = HomeAlbumHeroLayout::default();
        mokagram_home_album_hero_layout(&plan, &metrics, &text, &mut result);
        assert_eq!((result.title_size, result.title.height, result.card.height), (28, 39, 321));
        assert_eq!((result.art.x, result.art.y, result.art.width), (120, 16, 160));
        assert_eq!((result.author.y, result.facts.y), (257, 281));
        assert!(!result.inline_facts);
    }

    #[test]
    fn artist_hero_banner_and_waffle_hit_targets_use_the_final_card_height() {
        let metrics = hero_metrics();
        let mut plan = HomeAlbumHeroPlan::default();
        let mut result = HomeAlbumHeroLayout::default();
        let text = HomeAlbumHeroText {
            title_height: 0, title_width: 0, kind_height: 20, author_width: 0, facts_width: 0,
        };
        mokagram_home_album_hero_plan(559, &metrics, true, true, true, &mut plan);
        mokagram_home_album_hero_layout(&plan, &metrics, &text, &mut result);
        assert_eq!(result.waffles[0].width, 0);
        mokagram_home_album_hero_plan(560, &metrics, true, true, true, &mut plan);
        mokagram_home_album_hero_layout(&plan, &metrics, &text, &mut result);
        assert_eq!((result.banner.height, result.art.width, result.card.height), (112, 64, 208));
        assert_eq!((result.waffles[0].x, result.waffles[0].y, result.waffles[0].width), (24, 28, 48));
        assert_eq!((result.waffles[3].x, result.waffles[3].y), (488, 132));
    }

    #[test]
    fn loading_shelf_keeps_a_partial_last_card_and_one_pixel_header_width() {
        let mut header = HomeLoadingHeader::default();
        mokagram_home_loading_header(0, 14, 24, 32, 240, 3, &mut header);
        assert_eq!((header.text.width, header.progress.width), (1, 1));
        let metrics = HomeLoadingShelfMetrics {
            side: 14, card_max: 200, art_inset: 10, top: 56, details_height: 56, gap: 8,
            title_top: 4, title_height: 10, subtitle_top: 28, subtitle_height: 8,
        };
        let mut shelf = HomeLoadingShelfPlan::default();
        mokagram_home_loading_shelf(14, &metrics, &mut shelf);
        assert_eq!((shelf.count, shelf.height), (0, 121));
        mokagram_home_loading_shelf(430, &metrics, &mut shelf);
        assert_eq!((shelf.count, shelf.step), (2, 208));
        mokagram_home_loading_shelf(431, &metrics, &mut shelf);
        assert_eq!((shelf.count, shelf.step), (3, 208));
        assert_eq!((shelf.artwork.x, shelf.artwork.width), (24, 180));
    }

    #[test]
    fn loading_tracks_keep_the_duration_and_shorten_each_placeholder() {
        let metrics = HomeLoadingTrackMetrics {
            side: 14, top: 56, pitch: 56, lead_width: 40, leading_inset: 16,
            text_gap: 12, duration_inset: 24, duration_column: 44, action_size: 40,
            trailing_gap: 8, text_max: 320, number_width: 12, short_height: 8,
            short_half: 4, text_height: 10, text_half: 5, time_width: 28,
        };
        let mut tracks = HomeLoadingTrackPlan::default();
        mokagram_home_loading_tracks(600, &metrics, &mut tracks);
        assert_eq!((tracks.panel.width, tracks.height), (572, 224));
        assert_eq!(tracks.rows.each_ref().map(|row| row.text.width), [320, 240, 160]);
        mokagram_home_loading_tracks(20, &metrics, &mut tracks);
        assert_eq!((tracks.panel.width, tracks.rows[0].text.width), (0, 0));
        assert_eq!(tracks.rows[0].duration.x, -38);
    }

    #[test]
    fn expanded_shelf_preserves_named_sections_and_stale_page_fallback() {
        use HomeExpandedShelfKind::*;
        let mut out = HomeExpandedShelf {
            page: 0,
            kind: ForYou,
            include_artists: false,
            playback_controls: true,
        };
        for (id, kind) in [
            (2, Favorites), (3, Trending), (4, Weekly), (5, Daily),
            (1, ForYou), (101, ForYou), (104, ForYou),
        ] {
            mokagram_home_expanded_shelf(id, 2, &mut out);
            assert!(out.kind == kind && !out.include_artists && out.playback_controls);
            assert_eq!(out.page, 0);
        }
    }

    #[test]
    fn recommendation_shelf_round_trips_and_only_first_page_has_play_controls() {
        use HomeExpandedShelfKind::*;
        let mut out = HomeExpandedShelf {
            page: 0,
            kind: ForYou,
            include_artists: false,
            playback_controls: true,
        };
        for page in 0..4 {
            let id = mokagram_home_recommendation_shelf_id(page);
            assert_eq!(id, 100 + 2 * page);
            mokagram_home_expanded_shelf(id, 4, &mut out);
            assert!(out.kind == RecommendationPage && out.include_artists);
            assert_eq!((out.page, out.playback_controls), (page, page == 0));
        }
    }

    #[test]
    fn cover_preview_keeps_half_pixel_fit_label_and_transition_displacement() {
        let metrics = HomeCoverPreviewMetrics {
            horizontal_reserve: 48, vertical_reserve: 100, side_limit: 600,
            vertical_shift: 40, label_gap: 12, label_height: 32,
        };
        let mut out = HomeCoverPreviewGeometry::default();
        mokagram_home_cover_preview_geometry(
            Size { width: 801, height: 701 }, Rect::new(28, 60, 101, 47), &metrics, &mut out,
        );
        assert_eq!((out.target.x, out.target.y, out.target.width), (100.5, 30.5, 600.));
        assert_eq!((out.label.y, out.label.height), (642.5, 32.));
        assert_eq!((out.movement.x, out.movement.y, out.movement.width, out.movement.height),
            (72.5, -29.5, 499., 553.));
        assert!(mokagram_home_cover_preview_outside(&out.target, super::super::Point {x: 100, y: 60}));
        assert!(!mokagram_home_cover_preview_outside(&out.target, super::super::Point {x: 101, y: 60}));
    }

    #[test]
    fn cover_preview_keeps_qt_edges_and_close_idempotence() {
        let mut target = super::super::Selection { x: 10., y: 10., width: 5., height: 5. };
        let edge = super::super::Point { x: 15, y: 15 };
        assert!(!mokagram_home_cover_preview_outside(&target, edge));
        target.width = 0.;
        assert!(mokagram_home_cover_preview_outside(&target, super::super::Point { x: 10, y: 12 }));
        assert!(mokagram_home_cover_preview_close(true, true) == HomeCoverPreviewClose::Keep);
        assert!(mokagram_home_cover_preview_close(false, true) == HomeCoverPreviewClose::Delete);
        assert!(mokagram_home_cover_preview_close(false, false) == HomeCoverPreviewClose::Animate);
    }

}
