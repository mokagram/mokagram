// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.

use core::ffi::c_void;

#[derive(Clone, Copy)]
#[repr(C)]
pub struct Point {
    x: f64,
    y: f64,
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct Rect {
    x: f64,
    y: f64,
    width: f64,
    height: f64,
}

impl Rect {
    fn right(&self) -> f64 {
        self.x + self.width
    }

    fn blend(self, target: Self, progress: f64) -> Self {
        Self {
            x: lerp(self.x, target.x, progress),
            y: lerp(self.y, target.y, progress),
            width: lerp(self.width, target.width, progress),
            height: lerp(self.height, target.height, progress),
        }
    }

    // The hit rectangles have nonnegative dimensions. QRectF includes both
    // edges, but even a point on the edge cannot hit a zero-width track.
    fn contains(&self, point: Point) -> bool {
        let right = self.right();
        let bottom = self.y + self.height;
        self.x != right
            && self.y != bottom
            && point.x >= self.x
            && point.x <= right
            && point.y >= self.y
            && point.y <= bottom
    }
}

#[cfg_attr(test, derive(Default))]
#[repr(C)]
pub struct Metrics {
    compact_height: i32,
    expanded_height: i32,
    notch_inset: i32,
    notch_top: i32,
    floating_extra: i32,
    padding: i32,
    compact_cover: i32,
    compact_cover_inset: i32,
    desktop_cover: i32,
    desktop_cover_inset: i32,
    full_cover: i32,
    bars_width: i32,
    compact_bars_inset: i32,
    desktop_bars_inset: i32,
    bars_height: i32,
    desktop_bars_low: i32,
    desktop_bars_high: i32,
    title_inset: i32,
    title_gap: i32,
    info_height: i32,
    details_width: i32,
    progress_y: i32,
    desktop_progress_height: i32,
    track_height: i32,
    half_track_height: i32,
    volume_y: i32,
    volume_inset: i32,
    volume_trailing: i32,
    transport_y: i32,
    transport_far: i32,
    transport_near: i32,
    small: i32,
    small_slot: i32,
    small_gap: i32,
    heart_top: i32,
    desktop_control_inset: i32,
    speaker_inset: i32,
    large_hit: i32,
    small_hit: i32,
    track_hit_y: i32,
    volume_hit_x: i32,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
pub enum Part {
    None,
    Body,
    Cover,
    Heart,
    Shuffle,
    Previous,
    Play,
    Next,
    Repeat,
    Progress,
    Speaker,
    Volume,
    Filter,
    Lyrics,
    Queue,
}

#[repr(u8)]
pub enum HeaderRect {
    Cover,
    Bars,
    Title,
}

#[repr(u8)]
pub enum Track {
    Progress,
    Volume,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
pub enum PaintPass {
    Cover,
    Bars,
    Heart,
    CompactTitle,
    Expanded,
}

#[repr(u8)]
pub enum Damage {
    Cover,
    BarsOnly,
}

#[derive(Debug, PartialEq, Eq)]
#[repr(u8)]
pub enum Press {
    None,
    Seek,
    Volume,
    Highlight,
}

#[derive(Debug, PartialEq, Eq)]
#[repr(u8)]
pub enum Release {
    None,
    Seek,
    Volume,
    Activate,
}

#[repr(C)]
pub struct HitGeometry {
    context: *const c_void,
    full_frame: extern "C" fn(*const c_void) -> Rect,
    time_width: extern "C" fn(*const c_void) -> i32,
}

#[repr(C)]
pub struct PaintSink {
    context: *const c_void,
    needs_pass: extern "C" fn(*const c_void, Damage) -> bool,
    emit: extern "C" fn(*const c_void, PaintPass, f64),
}

unsafe extern "C" {
    fn fma(a: f64, b: f64, c: f64) -> f64;
}

// Apple Clang contracts the original geometry expressions into a single
// multiply-add. A split computation can cross a pixel boundary before Qt
// aligns the dirty rectangle.
fn fused(a: f64, b: f64, c: f64) -> f64 {
    // SAFETY: libm fma takes scalar values and has no preconditions.
    unsafe { fma(a, b, c) }
}

fn lerp(a: f64, b: f64, progress: f64) -> f64 {
    fused(b - a, progress, a)
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_island_view_shape(
    m: &Metrics,
    mut spring: Rect,
    desktop: bool,
    notch_height: i32,
    expanded: f64,
) -> Rect {
    spring.height += if notch_height != 0 {
        fused(
            -f64::from(m.compact_height),
            1. - expanded,
            f64::from(notch_height),
        )
    } else if desktop {
        f64::from(m.floating_extra) * expanded
    } else {
        0.
    };
    spring
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_island_view_frame(
    m: &Metrics,
    center: f64,
    origin: i32,
    width: i32,
    notch_height: i32,
    compact: bool,
) -> Rect {
    // SAFETY: libm round accepts every f64 value and has no pointer arguments.
    let x = unsafe { super::round(center - f64::from(width) / 2.) } - f64::from(origin);
    if compact {
        Rect {
            x,
            y: 0.,
            width: f64::from(width),
            height: f64::from(if notch_height != 0 {
                notch_height
            } else {
                m.compact_height
            }),
        }
    } else {
        let (inset, top) = if notch_height != 0 {
            (
                m.notch_inset,
                f64::from(notch_height) / 2. + f64::from(m.notch_top),
            )
        } else {
            (0, 0.)
        };
        Rect {
            x: x + f64::from(inset),
            y: top,
            width: f64::from(width - 2 * inset),
            height: f64::from(m.expanded_height) - top,
        }
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_island_view_header_rect(
    m: &Metrics,
    c: &Rect,
    f: &Rect,
    desktop: bool,
    expanded: f64,
    kind: HeaderRect,
) -> Rect {
    match kind {
        HeaderRect::Cover => {
            let (side, inset) = if desktop {
                (m.desktop_cover, m.desktop_cover_inset)
            } else {
                (m.compact_cover, m.compact_cover_inset)
            };
            let side = f64::from(side);
            let full_side = f64::from(m.full_cover);
            let padding = f64::from(m.padding);
            Rect {
                x: c.x + f64::from(inset),
                y: c.y + (c.height - side) / 2.,
                width: side,
                height: side,
            }
            .blend(
                Rect {
                    x: f.x + padding,
                    y: f.y + padding,
                    width: full_side,
                    height: full_side,
                },
                expanded,
            )
        }
        HeaderRect::Bars => {
            let width = f64::from(m.bars_width);
            let (height, inset) = if desktop {
                (
                    lerp(
                        m.desktop_bars_low.into(),
                        m.desktop_bars_high.into(),
                        expanded,
                    ),
                    m.desktop_bars_inset,
                )
            } else {
                (f64::from(m.bars_height), m.compact_bars_inset)
            };
            Rect {
                x: c.right() - f64::from(inset) - width,
                y: c.y + (c.height - height) / 2.,
                width,
                height,
            }
            .blend(
                Rect {
                    x: f.right() - f64::from(m.padding) - width,
                    y: f.y + f64::from(m.padding) + (f64::from(m.full_cover) - height) / 2.,
                    width,
                    height,
                },
                expanded,
            )
        }
        HeaderRect::Title => {
            let x = c.x + f64::from(m.title_inset);
            let right = c.right()
                - f64::from(m.compact_bars_inset)
                - f64::from(m.bars_width)
                - f64::from(m.title_gap);
            Rect {
                x,
                y: c.y,
                width: f64::from((right - x).max(0.) as i32),
                height: f64::from(m.compact_height),
            }
        }
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_island_view_center(
    m: &Metrics,
    f: &Rect,
    desktop: bool,
    part: Part,
) -> Point {
    let middle = f.x + f.width / 2.;
    let transport = f.y + f64::from(m.transport_y);
    let volume = f.y + f64::from(m.volume_y);
    let small_radius = f64::from(m.small) / 2.;
    let (x, y) = match part {
        Part::Heart if desktop => (f.x + f64::from(m.desktop_control_inset), transport),
        Part::Speaker if desktop => (f.right() - f64::from(m.desktop_control_inset), transport),
        Part::Heart => (
            f.right()
                - f64::from(m.padding)
                - f64::from(m.bars_width)
                - f64::from(m.small_gap)
                - small_radius,
            f.y + f64::from(m.heart_top),
        ),
        Part::Shuffle => (middle - f64::from(m.transport_far), transport),
        Part::Previous => (middle - f64::from(m.transport_near), transport),
        Part::Next => (middle + f64::from(m.transport_near), transport),
        Part::Repeat => (middle + f64::from(m.transport_far), transport),
        Part::Speaker => (f.x + f64::from(m.speaker_inset), volume),
        Part::Filter | Part::Lyrics | Part::Queue => {
            let right = f.right() - f64::from(m.padding) - small_radius;
            let offset = match part {
                Part::Filter => 2,
                Part::Lyrics => 1,
                _ => 0,
            };
            (right - f64::from(offset * m.small_slot), volume)
        }
        _ => (middle, transport),
    };
    Point { x, y }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_island_view_heart(
    m: &Metrics,
    c: &Rect,
    target: Point,
    expanded: f64,
) -> Point {
    let x = c.right() - f64::from(m.compact_bars_inset) - f64::from(m.bars_width) / 2.;
    let y = c.y + c.height / 2.;
    Point {
        x: lerp(x, target.x, expanded),
        y: lerp(y, target.y, expanded),
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_island_view_track_rect(
    m: &Metrics,
    f: &Rect,
    desktop: bool,
    track: Track,
    time_width: i32,
) -> Rect {
    let (x, y, right, height) = match track {
        Track::Progress => {
            let padding = f64::from(m.padding);
            let time = f64::from(time_width);
            let (half, height) = if desktop {
                (
                    f64::from(m.desktop_progress_height) / 2.,
                    m.desktop_progress_height,
                )
            } else {
                (f64::from(m.half_track_height), m.track_height)
            };
            (
                f.x + padding + time,
                f.y + f64::from(m.progress_y) - half,
                f.right() - padding - time,
                height,
            )
        }
        Track::Volume => {
            let filter = mokagram_island_view_center(m, f, desktop, Part::Filter);
            (
                f.x + f64::from(m.volume_inset),
                f.y + f64::from(m.volume_y) - f64::from(m.half_track_height),
                filter.x - f64::from(m.volume_trailing),
                m.track_height,
            )
        }
    };
    Rect {
        x,
        y,
        width: (right - x).max(0.),
        height: f64::from(height),
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_island_view_hit(
    m: &Metrics,
    shape: &Rect,
    point: Point,
    inside: bool,
    desktop: bool,
    expanded: f64,
    geometry: HitGeometry,
) -> Part {
    if !inside {
        return Part::None;
    }
    if expanded < 0.6 {
        return Part::Body;
    }
    let full = (geometry.full_frame)(geometry.context);
    let near = |part, hit: i32| {
        let c = mokagram_island_view_center(m, &full, desktop, part);
        (point.x - c.x).abs() <= f64::from(hit) && (point.y - c.y).abs() <= f64::from(hit)
    };
    for part in [Part::Previous, Part::Play, Part::Next] {
        if near(part, m.large_hit) {
            return part;
        }
    }
    if desktop {
        for part in [Part::Heart, Part::Speaker] {
            if near(part, m.small_hit) {
                return part;
            }
        }
    } else {
        for part in [
            Part::Heart,
            Part::Shuffle,
            Part::Repeat,
            Part::Speaker,
            Part::Filter,
            Part::Lyrics,
            Part::Queue,
        ] {
            if near(part, m.small_hit) {
                return part;
            }
        }
    }
    let hit_y = f64::from(m.track_hit_y);
    let time = (geometry.time_width)(geometry.context);
    let mut progress = mokagram_island_view_track_rect(m, &full, desktop, Track::Progress, time);
    progress.y -= hit_y;
    progress.height += 2. * hit_y;
    if progress.contains(point) {
        return Part::Progress;
    }
    if !desktop {
        let mut volume = mokagram_island_view_track_rect(m, &full, desktop, Track::Volume, 0);
        let hit_x = f64::from(m.volume_hit_x);
        volume.x -= hit_x;
        volume.width += 2. * hit_x;
        volume.y -= hit_y;
        volume.height += 2. * hit_y;
        if volume.contains(point) {
            return Part::Volume;
        }
    }
    let info = Rect {
        height: f64::from(m.info_height),
        ..*shape
    };
    if info.contains(point) {
        Part::Cover
    } else {
        Part::Body
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_island_view_ratio(rect: &Rect, x: f64) -> f64 {
    if rect.width > 0. {
        ((x - rect.x) / rect.width).clamp(0., 1.)
    } else {
        0.
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_island_view_paint(
    m: &Metrics,
    alpha: f64,
    width: f64,
    expanded: f64,
    compact_title_enabled: bool,
    sink: PaintSink,
) {
    let emit = |pass, opacity| (sink.emit)(sink.context, pass, opacity);
    if (sink.needs_pass)(sink.context, Damage::Cover) {
        emit(PaintPass::Cover, alpha);
    }
    let details =
        ((width - f64::from(m.compact_height)) / f64::from(m.details_width)).clamp(0., 1.);
    let details_opacity = alpha * details;
    emit(PaintPass::Bars, details_opacity);
    if (sink.needs_pass)(sink.context, Damage::BarsOnly) {
        return;
    }
    if expanded > 0. {
        emit(PaintPass::Heart, details_opacity);
    }
    if compact_title_enabled {
        let compact = 1. - (expanded / 0.2).clamp(0., 1.);
        if compact > 0. {
            emit(PaintPass::CompactTitle, details_opacity * compact);
        }
    }
    let content = ((expanded - 0.2) / 0.6).clamp(0., 1.);
    if content > 0. {
        emit(PaintPass::Expanded, alpha * content);
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_island_view_clickable(part: Part, wants_expanded: bool) -> bool {
    part != Part::None && (part != Part::Body || !wants_expanded)
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_island_view_press(part: Part, has_length: bool) -> Press {
    match part {
        Part::Progress if has_length => Press::Seek,
        Part::Volume => Press::Volume,
        Part::Body | Part::Cover | Part::None => Press::None,
        _ => Press::Highlight,
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_island_view_release(
    pressed: Part,
    dragging: Part,
    hovered: Part,
) -> Release {
    match dragging {
        Part::Progress => Release::Seek,
        Part::Volume => Release::Volume,
        _ if pressed != Part::None && pressed == hovered => Release::Activate,
        _ => Release::None,
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use core::{cell::Cell, ptr};

    fn metrics() -> Metrics {
        Metrics {
            compact_height: 32,
            expanded_height: 160,
            notch_inset: 37,
            notch_top: 1,
            floating_extra: 21,
            padding: 18,
            desktop_cover: 23,
            desktop_cover_inset: 13,
            full_cover: 58,
            bars_width: 23,
            desktop_bars_inset: 15,
            desktop_bars_low: 18,
            desktop_bars_high: 23,
            info_height: 84,
            details_width: 118,
            progress_y: 97,
            desktop_progress_height: 7,
            track_height: 6,
            half_track_height: 3,
            volume_y: 172,
            volume_inset: 48,
            volume_trailing: 55,
            transport_y: 139,
            transport_far: 132,
            transport_near: 66,
            small: 22,
            small_slot: 36,
            desktop_control_inset: 42,
            large_hit: 24,
            small_hit: 16,
            track_hit_y: 10,
            volume_hit_x: 4,
            ..Metrics::default()
        }
    }

    #[test]
    fn notched_frame_rounds_global_x_before_subtracting_the_origin() {
        let m = metrics();
        let frame = mokagram_island_view_frame(&m, -20., -240, 373, 29, false);
        assert_eq!(
            (frame.x, frame.y, frame.width, frame.height),
            (70., 15.5, 299., 144.5)
        );
        let compact = mokagram_island_view_frame(&m, -20., -240, 173, 29, true);
        assert_eq!(
            (compact.x, compact.y, compact.width, compact.height),
            (133., 0., 173., 29.)
        );
    }

    extern "C" fn full_frame(_: *const c_void) -> Rect {
        Rect {
            x: 0.,
            y: 0.,
            width: 228.,
            height: 202.,
        }
    }

    extern "C" fn time_width(_: *const c_void) -> i32 {
        52
    }

    fn hit(x: f64, y: f64, inside: bool, desktop: bool, expanded: f64) -> Part {
        mokagram_island_view_hit(
            &metrics(),
            &full_frame(ptr::null()),
            Point { x, y },
            inside,
            desktop,
            expanded,
            HitGeometry {
                context: ptr::null(),
                full_frame,
                time_width,
            },
        )
    }

    #[test]
    fn hit_obeys_shape_threshold_priority_and_track_edges() {
        // Previous and the desktop heart overlap at x=48. Transport wins.
        assert_eq!(hit(48., 139., false, true, 1.), Part::None);
        assert_eq!(hit(48., 139., true, true, 0.59), Part::Body);
        assert_eq!(hit(48., 139., true, true, 0.6), Part::Previous);
        extern "C" fn wide_frame(_: *const c_void) -> Rect {
            Rect {
                width: 320.,
                ..full_frame(ptr::null())
            }
        }
        assert_eq!(
            mokagram_island_view_hit(
                &metrics(),
                &wide_frame(ptr::null()),
                Point { x: 26., y: 139. },
                true,
                true,
                1.,
                HitGeometry {
                    context: ptr::null(),
                    full_frame: wide_frame,
                    time_width
                },
            ),
            Part::Heart
        );
        assert_eq!(hit(70., 84., true, false, 1.), Part::Progress);
        assert_eq!(hit(69., 84., true, false, 1.), Part::Cover);
        assert_eq!(hit(44., 172., true, false, 1.), Part::Volume);
        assert_eq!(hit(44., 172., true, true, 1.), Part::Body);
    }

    #[test]
    fn zero_width_progress_never_hits_and_drag_limits_are_clamped() {
        extern "C" fn wide_time(_: *const c_void) -> i32 {
            96
        }
        let frame = full_frame(ptr::null());
        let m = metrics();
        assert_eq!(
            mokagram_island_view_hit(
                &m,
                &frame,
                Point { x: 114., y: 97. },
                true,
                true,
                1.,
                HitGeometry {
                    context: ptr::null(),
                    full_frame,
                    time_width: wide_time
                },
            ),
            Part::Body
        );
        let zero = mokagram_island_view_track_rect(&m, &frame, true, Track::Progress, 96);
        assert_eq!(mokagram_island_view_ratio(&zero, 200.), 0.);
        let progress = mokagram_island_view_track_rect(&m, &frame, true, Track::Progress, 52);
        assert_eq!(mokagram_island_view_ratio(&progress, 0.), 0.);
        assert_eq!(mokagram_island_view_ratio(&progress, 114.), 0.5);
        assert_eq!(mokagram_island_view_ratio(&progress, 200.), 1.);
    }

    #[test]
    fn seek_and_volume_releases_beat_hovered_buttons() {
        assert_eq!(
            mokagram_island_view_press(Part::Progress, false),
            Press::Highlight
        );
        assert_eq!(
            mokagram_island_view_press(Part::Progress, true),
            Press::Seek
        );
        assert_eq!(
            mokagram_island_view_press(Part::Volume, false),
            Press::Volume
        );
        assert_eq!(
            mokagram_island_view_release(Part::Progress, Part::Progress, Part::Play),
            Release::Seek
        );
        assert_eq!(
            mokagram_island_view_release(Part::Volume, Part::Volume, Part::None),
            Release::Volume
        );
        assert_eq!(
            mokagram_island_view_release(Part::Play, Part::None, Part::Next),
            Release::None
        );
        assert_eq!(
            mokagram_island_view_release(Part::Body, Part::None, Part::Body),
            Release::Activate
        );
        assert!(mokagram_island_view_clickable(Part::Body, false));
        assert!(!mokagram_island_view_clickable(Part::Body, true));
    }

    type Passes = [Option<(PaintPass, f64)>; 4];
    struct Scene {
        passes: Cell<Passes>,
        bars_only: bool,
    }

    extern "C" fn needs_pass(context: *const c_void, damage: Damage) -> bool {
        // SAFETY: the test passes a live aligned Scene for the duration of paint.
        let scene = unsafe { &*context.cast::<Scene>() };
        match damage {
            Damage::Cover => !scene.bars_only,
            Damage::BarsOnly => scene.bars_only,
        }
    }

    extern "C" fn emit(context: *const c_void, pass: PaintPass, opacity: f64) {
        // SAFETY: the test passes a live aligned Scene for the duration of paint.
        let scene = unsafe { &*context.cast::<Scene>() };
        let mut passes = scene.passes.get();
        if let Some(slot) = passes.iter_mut().find(|slot| slot.is_none()) {
            *slot = Some((pass, opacity));
            scene.passes.set(passes);
        }
    }

    fn passes(expanded: f64, title: bool, bars_only: bool) -> Passes {
        let scene = Scene {
            passes: Cell::new([None; 4]),
            bars_only,
        };
        let sink = PaintSink {
            context: ptr::from_ref(&scene).cast(),
            needs_pass,
            emit,
        };
        mokagram_island_view_paint(&metrics(), 0.5, 150., expanded, title, sink);
        scene.passes.get()
    }

    #[test]
    fn paint_shares_the_original_pass_order_and_damage_gate() {
        use PaintPass::*;
        assert_eq!(
            passes(1., true, true),
            [Some((Bars, 0.5)), None, None, None]
        );
        assert_eq!(
            passes(0., true, false),
            [
                Some((Cover, 0.5)),
                Some((Bars, 0.5)),
                Some((CompactTitle, 0.5)),
                None
            ],
        );
        assert_eq!(
            passes(0., false, false),
            [Some((Cover, 0.5)), Some((Bars, 0.5)), None, None]
        );
        assert_eq!(
            passes(0.2, true, false),
            [
                Some((Cover, 0.5)),
                Some((Bars, 0.5)),
                Some((Heart, 0.5)),
                None
            ],
        );
        assert_eq!(
            passes(1., true, false),
            [
                Some((Cover, 0.5)),
                Some((Bars, 0.5)),
                Some((Heart, 0.5)),
                Some((Expanded, 0.5))
            ],
        );
    }

    #[test]
    fn floating_header_interpolates_artwork_and_bars_in_widget_pixels() {
        let m = metrics();
        let compact = Rect {
            x: 100.,
            y: 0.,
            width: 150.,
            height: 32.,
        };
        let full = Rect {
            x: 0.,
            y: 0.,
            width: 372.,
            height: 160.,
        };
        let cover =
            mokagram_island_view_header_rect(&m, &compact, &full, true, 0.5, HeaderRect::Cover);
        assert_eq!(
            (cover.x, cover.y, cover.width, cover.height),
            (65.5, 11.25, 40.5, 40.5)
        );
        let bars =
            mokagram_island_view_header_rect(&m, &compact, &full, true, 0.5, HeaderRect::Bars);
        assert_eq!(
            (bars.x, bars.y, bars.width, bars.height),
            (271.5, 21.25, 23., 20.5)
        );
    }
}

#[cfg(test)]
#[test]
fn cover_interpolation_keeps_the_same_aligned_left_pixel_as_qt() {
    let metrics = Metrics {
        compact_cover_inset: 14,
        compact_cover: 48,
        padding: 36,
        full_cover: 116,
        ..Metrics::default()
    };
    let compact = Rect {
        x: 61.,
        y: 0.,
        width: 300.,
        height: 64.,
    };
    let expanded = Rect {
        x: -161.,
        y: 0.,
        width: 744.,
        height: 320.,
    };
    let cover = mokagram_island_view_header_rect(
        &metrics,
        &compact,
        &expanded,
        false,
        0.33,
        HeaderRect::Cover,
    );
    assert_eq!(cover.x.floor(), 8.);
}
