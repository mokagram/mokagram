// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.

use super::rust_player_view_raster::{RasterTarget, premultiply, scale};

#[derive(Clone, Copy)]
#[repr(u8)]
pub enum CompactIcon {
    Close,
    Search,
    More,
    Block,
    Heart,
    HeartFill,
}

#[derive(Clone, Copy)]
struct Point(f64, f64);

fn dot(a: Point, b: Point) -> f64 {
    a.0 * b.0 + a.1 * b.1
}

fn minus(a: Point, b: Point) -> Point {
    Point(a.0 - b.0, a.1 - b.1)
}

fn segment(point: Point, a: Point, b: Point, radius: f64) -> bool {
    let edge = minus(b, a);
    let delta = minus(point, a);
    let t = (dot(delta, edge) / dot(edge, edge)).clamp(0., 1.);
    let distance = minus(delta, Point(edge.0 * t, edge.1 * t));
    dot(distance, distance) <= radius * radius
}

fn ring(point: Point, center: Point, radius: f64, stroke: f64) -> bool {
    let delta = minus(point, center);
    let square = dot(delta, delta);
    square >= (radius - stroke) * (radius - stroke)
        && square <= (radius + stroke) * (radius + stroke)
}

fn cubic(a: Point, b: Point, c: Point, d: Point, t: f64) -> Point {
    let u = 1. - t;
    let weights = [u * u * u, 3. * u * u * t, 3. * u * t * t, t * t * t];
    let mut result = Point(0., 0.);
    for (point, weight) in [a, b, c, d].into_iter().zip(weights) {
        result.0 += point.0 * weight;
        result.1 += point.1 * weight;
    }
    result
}

fn heart() -> [Point; 49] {
    let top = Point(0., -4.);
    let bottom = Point(0., 8.5);
    core::array::from_fn(|i| {
        if i <= 24 {
            cubic(
                bottom,
                Point(-14., -1.),
                Point(-8.5, -11.5),
                top,
                i as f64 / 24.,
            )
        } else {
            cubic(
                top,
                Point(8.5, -11.5),
                Point(14., -1.),
                bottom,
                (i - 24) as f64 / 24.,
            )
        }
    })
}

fn covers(icon: CompactIcon, p: Point, heart: &[Point; 49]) -> bool {
    use CompactIcon::*;
    match icon {
        Close => {
            segment(p, Point(-5.25, -5.25), Point(5.25, 5.25), 0.825)
                || segment(p, Point(5.25, -5.25), Point(-5.25, 5.25), 0.825)
        }
        Search => {
            ring(p, Point(-1.125, -1.125), 5.625, 0.825)
                || segment(p, Point(3., 3.), Point(7.5, 7.5), 0.825)
        }
        More => {
            segment(p, Point(-8., 0.), Point(8., 0.), 1.)
                || segment(p, Point(0., -8.), Point(0., 8.), 1.)
        }
        Block => {
            ring(p, Point(0., 0.), 9., 1.) || segment(p, Point(-6.4, 6.4), Point(6.4, -6.4), 1.)
        }
        Heart => heart
            .windows(2)
            .any(|line| segment(p, line[0], line[1], 1.)),
        HeartFill => {
            let mut inside = false;
            for line in heart.windows(2) {
                let [a, b] = [line[0], line[1]];
                if (a.1 > p.1) != (b.1 > p.1) && p.0 < (b.0 - a.0) * (p.1 - a.1) / (b.1 - a.1) + a.0
                {
                    inside = !inside;
                }
            }
            inside
        }
    }
}

/// # Safety
/// The caller owns a writable, tightly packed ARGB32 buffer for the duration of the call.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_compact_icon(
    target: &RasterTarget,
    icon: CompactIcon,
    ratio: f64,
    color: u32,
) -> bool {
    let Some(count) = target.width.checked_mul(target.height) else {
        return false;
    };
    if count == 0
        || count > isize::MAX as usize / size_of::<u32>()
        || target.pixels.is_null()
        || !target.pixels.is_aligned()
        || !ratio.is_finite()
        || ratio <= 0.
    {
        return false;
    }
    // SAFETY: the host provides the validated buffer as required by the API.
    let pixels = unsafe { core::slice::from_raw_parts_mut(target.pixels, count) };
    let heart = heart();
    let ink = premultiply(color);
    let half_width = target.width as f64 * 0.5;
    let half_height = target.height as f64 * 0.5;
    for (y, row) in pixels.chunks_exact_mut(target.width).enumerate() {
        for (x, pixel) in row.iter_mut().enumerate() {
            let mut covered = 0;
            for sy in [0.125, 0.375, 0.625, 0.875] {
                for sx in [0.125, 0.375, 0.625, 0.875] {
                    let p = Point(
                        (x as f64 + sx - half_width) / ratio,
                        (y as f64 + sy - half_height) / ratio,
                    );
                    covered += u32::from(covers(icon, p, &heart));
                }
            }
            *pixel = scale(ink, (covered * 255 + 8) / 16);
        }
    }
    true
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn icons_preserve_center_strokes_and_transparent_gaps() {
        let path = heart();
        assert!(covers(CompactIcon::Close, Point(4., 4.), &path));
        assert!(!covers(CompactIcon::Close, Point(4., 0.), &path));
        assert!(covers(CompactIcon::Search, Point(6., 6.), &path));
        assert!(!covers(CompactIcon::Search, Point(-1.125, -1.125), &path));
        assert!(covers(CompactIcon::Block, Point(0., 0.), &path));
        assert!(covers(CompactIcon::More, Point(8., 0.), &path));
        assert!(covers(CompactIcon::HeartFill, Point(0., 0.), &path));
        assert!(!covers(CompactIcon::Heart, Point(0., 0.), &path));
    }
}
