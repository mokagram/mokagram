// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.

use crate::{Selection, Size, sqrt};
use core::num::NonZeroUsize;

#[derive(Clone, Copy)]
#[repr(C)]
pub struct RasterPoint {
    x: f64,
    y: f64,
}

#[repr(C)]
pub struct RasterTarget {
    pub(super) pixels: *mut u32,
    pub(super) width: usize,
    pub(super) height: usize,
}

#[repr(C)]
pub struct RasterLayer {
    pixels: *const u32,
    width: usize,
    height: usize,
    stride: usize,
    source: Selection,
    color: u32,
    opacity: f64,
}

#[repr(C)]
pub struct RasterGlow {
    center: RasterPoint,
    radius: f64,
    color: u32,
}

#[repr(C)]
pub struct RasterBackdrop {
    pixels: *mut [u16; 4],
    width: usize,
    height: usize,
    area: Size,
    base: u32,
    shade: u32,
    ambient: RasterGlow,
    cover: RasterGlow,
}

struct Image<'a> {
    pixels: &'a [u32],
    width: usize,
    height: usize,
    stride: usize,
    source: &'a Selection,
}

struct Layer<'a> {
    image: Option<Image<'a>>,
    fill: u32,
    alpha: u32,
}

fn length(stride: usize, height: usize) -> Option<usize> {
    stride
        .checked_mul(height)
        .filter(|&len| len <= isize::MAX as usize / size_of::<u32>())
}

/// # Safety
/// Non-null pixels must be an initialized buffer with `stride * height` pixels.
unsafe fn artwork(layer: &RasterLayer) -> Option<Image<'_>> {
    let len = length(layer.stride, layer.height)?;
    if layer.width == 0
        || layer.height == 0
        || layer.width > layer.stride
        || layer.pixels.is_null()
        || !layer.pixels.is_aligned()
    {
        return None;
    }
    Some(Image {
        // SAFETY: callers keep their read-only source images alive during the call.
        pixels: unsafe { core::slice::from_raw_parts(layer.pixels, len) },
        width: layer.width,
        height: layer.height,
        stride: layer.stride,
        source: &layer.source,
    })
}

/// # Safety
/// The caller supplies a writable buffer with `height` pixels.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_player_view_scroll_mask(
    pixels: *mut u32,
    height: usize,
    depth: usize,
    above: bool,
    below: bool,
) {
    if pixels.is_null() || depth == 0 || depth > height / 2
        || height > isize::MAX as usize / size_of::<u32>()
    {
        return;
    }
    // SAFETY: the caller owns the tightly packed column for the duration of the call.
    let pixels = unsafe { core::slice::from_raw_parts_mut(pixels, height) };
    let Some((top, rest)) = pixels.split_at_mut_checked(depth) else { return };
    let Some((middle, bottom)) = rest.split_at_mut_checked(height - 2 * depth) else { return };
    const OPAQUE: u32 = 0xff00_0000;
    middle.fill(OPAQUE);
    let fade = |edge: &mut [u32]| {
        for (row, pixel) in edge.iter_mut().enumerate() {
            *pixel = opacity((row as f64 + 0.5) / depth as f64) << 24;
        }
    };
    if above {
        fade(top);
    } else {
        top.fill(OPAQUE);
    }
    if below {
        for (row, pixel) in bottom.iter_mut().rev().enumerate() {
            *pixel = opacity(((row + 1) as f64 - 0.5) / depth as f64) << 24;
        }
    } else {
        bottom.fill(OPAQUE);
    }
}

#[test]
fn scroll_mask_fades_only_edges_with_more_content() {
    let mut pixels = [0; 6];
    unsafe { mokagram_player_view_scroll_mask(pixels.as_mut_ptr(), 6, 2, true, false) };
    assert_eq!(pixels, [0x4000_0000, 0xbf00_0000, 0xff00_0000, 0xff00_0000, 0xff00_0000, 0xff00_0000]);
}

#[test]
fn scroll_mask_matches_the_per_pixel_reference() {
    for height in 2_usize..64 {
        for depth in 1..=height / 2 {
            for above in [true, false] {
                for below in [true, false] {
                    let mut pixels = [0; 64];
                    unsafe {
                        mokagram_player_view_scroll_mask(
                            pixels.as_mut_ptr(), height, depth, above, below,
                        );
                    }
                    for (row, &pixel) in pixels[..height].iter().enumerate() {
                        let distance = if above && row < depth {
                            row as f64 + 0.5
                        } else if below && row >= height - depth {
                            (height - row) as f64 - 0.5
                        } else {
                            depth as f64
                        };
                        assert_eq!(pixel, opacity(distance / depth as f64) << 24);
                    }
                }
            }
        }
    }
}

const MAX_OUTLINE_POINTS: usize = 4096;

/// Paint a convex outline with layered artwork, or an even-odd outline with a solid fill.
///
/// # Safety
/// The target must contain `width * height` initialized pixels and have exclusive access.
/// Each non-null layer must contain `stride * height` initialized pixels in a separate allocation.
/// `outline` must contain `outline_count` initialized points. All borrows last only for the call.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_player_view_raster(
    target: &RasterTarget,
    rect: Selection,
    outline: *const RasterPoint,
    outline_count: usize,
    layers: &[RasterLayer; 3],
    shade: f64,
    even_odd: bool,
) -> bool {
    let Some(width) = NonZeroUsize::new(target.width) else {
        return false;
    };
    let Some(len) = length(target.width, target.height) else {
        return false;
    };
    if len == 0
        || target.pixels.is_null()
        || !target.pixels.is_aligned()
        || outline.is_null()
        || !outline.is_aligned()
        || !(3..=MAX_OUTLINE_POINTS).contains(&outline_count)
        || !rect.width.is_finite()
        || rect.width <= 0.
        || !rect.height.is_finite()
        || rect.height <= 0.
    {
        return false;
    }
    // SAFETY: the host supplies a detached, tightly packed QImage and a live outline.
    let (target_pixels, outline) = unsafe {
        (
            core::slice::from_raw_parts_mut(target.pixels, len),
            core::slice::from_raw_parts(outline, outline_count),
        )
    };
    if even_odd {
        paint_even_odd(target_pixels, width.get(), outline, layers[0].color);
        return true;
    }
    let layers = layers.each_ref().map(|layer| {
        let alpha = opacity(layer.opacity);
        // SAFETY: all source buffers follow this function's input contract.
        let image = if alpha > 0 {
            unsafe { artwork(layer) }
        } else {
            None
        };
        Layer {
            image,
            fill: scale(premultiply(layer.color), alpha),
            alpha,
        }
    });
    paint(target_pixels, width, &rect, outline, &layers, shade);
    true
}

/// # Safety
/// The target must be a tightly packed, exclusive RGBA64 buffer with initialized pixels.
/// The read-only artwork follows the same contract as for `mokagram_player_view_raster`.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_player_view_backdrop(
    target: &RasterBackdrop,
    image: &RasterLayer,
) -> bool {
    let Some(width) = NonZeroUsize::new(target.width) else {
        return false;
    };
    let width = width.get();
    let Some(len) = width.checked_mul(target.height) else {
        return false;
    };
    if len == 0
        || len > isize::MAX as usize / size_of::<[u16; 4]>()
        || target.pixels.is_null()
        || !target.pixels.is_aligned()
        || target.area.width <= 0
        || target.area.height <= 0
    {
        return false;
    }
    // SAFETY: the caller owns the distinct source and target QImages throughout the call.
    let (pixels, image) = unsafe {
        (
            core::slice::from_raw_parts_mut(target.pixels, len),
            artwork(image),
        )
    };
    let base = rgb(target.base);
    let shade = rgb(target.shade);
    let opacity = f64::from(target.shade >> 24) / 255.;
    let shaded_base = mix(base, shade, opacity);
    let ambient_glow = PreparedGlow::new(&target.ambient);
    let cover_glow = PreparedGlow::new(&target.cover);
    if image.is_none() && ambient_glow.is_none() && cover_glow.is_none() {
        pixels.fill(rgba64(shaded_base));
        return true;
    }
    let mut columns = [SampleAxis::default(); 512];
    let columns = image.as_ref().and_then(|image| {
        image.columns(&mut columns, width, 0., width as f64)
    });
    for (y, row) in pixels.chunks_exact_mut(width).enumerate() {
        let v = (y as f64 + 0.5) / target.height as f64;
        let samples = image.as_ref().map(|image| image.rows(v));
        let y = v * f64::from(target.area.height);
        let ambient = ambient_glow.as_ref().map(|glow| glow.at_row(y));
        let cover = cover_glow.as_ref().map(|glow| glow.at_row(y));
        for (x, pixel) in row.iter_mut().enumerate() {
            let u = (x as f64 + 0.5) / width as f64;
            let mut color = if let (Some(image), Some(rows)) = (&image, &samples) {
                let column = columns.map_or_else(|| image.column(u), |columns| columns[x]);
                mix(rgb(over(rows.sample(column), target.base | 0xff00_0000)), shade, opacity)
            } else {
                shaded_base
            };
            let x = u * f64::from(target.area.width);
            if let Some(glow) = &ambient {
                color = glow.apply(color, x);
            }
            if let Some(glow) = &cover {
                color = glow.apply(color, x);
            }
            *pixel = rgba64(color);
        }
    }
    true
}

fn rgb(color: u32) -> [f64; 3] {
    [16, 8, 0].map(|shift| f64::from((color >> shift) & 255))
}

fn mix([r, g, b]: [f64; 3], [dr, dg, db]: [f64; 3], alpha: f64) -> [f64; 3] {
    [
        r + (dr - r) * alpha,
        g + (dg - g) * alpha,
        b + (db - b) * alpha,
    ]
}

struct PreparedGlow {
    center: RasterPoint,
    radius: f64,
    radius_squared: f64,
    color: [f64; 3],
    alpha: f64,
}

impl PreparedGlow {
    fn new(glow: &RasterGlow) -> Option<Self> {
        if glow.radius <= 0. || glow.color >> 24 == 0 {
            return None;
        }
        Some(Self {
            center: glow.center,
            radius: glow.radius,
            radius_squared: glow.radius * glow.radius,
            color: rgb(glow.color),
            alpha: f64::from(glow.color >> 24),
        })
    }

    fn at_row(&self, y: f64) -> GlowRow<'_> {
        let dy = y - self.center.y;
        GlowRow { glow: self, dy_squared: dy * dy }
    }
}

struct GlowRow<'a> {
    glow: &'a PreparedGlow,
    dy_squared: f64,
}

impl GlowRow<'_> {
    fn apply(&self, base: [f64; 3], x: f64) -> [f64; 3] {
        let dx = x - self.glow.center.x;
        let distance = dx * dx + self.dy_squared;
        if distance >= self.glow.radius_squared {
            return base;
        }
        // SAFETY: sqrt takes a scalar and does not access memory.
        let strength = 1. - unsafe { sqrt(distance) } / self.glow.radius;
        mix(base, self.glow.color, strength * self.glow.alpha / 255.)
    }
}

fn rgba64([r, g, b]: [f64; 3]) -> [u16; 4] {
    [
        (r * 257. + 0.5) as u16,
        (g * 257. + 0.5) as u16,
        (b * 257. + 0.5) as u16,
        u16::MAX,
    ]
}

fn paint(
    pixels: &mut [u32],
    width: NonZeroUsize,
    rect: &Selection,
    outline: &[RasterPoint],
    layers: &[Layer<'_>; 3],
    shade: f64,
) {
    let width = width.get();
    let solid = layers.iter().all(|layer| layer.image.is_none()).then(|| {
        layers
            .iter()
            .fold(0, |color, layer| over(layer.fill, color))
    });
    let single_image = match layers {
        [
            Layer { image: Some(image), alpha: 255, .. },
            Layer { alpha: 0, .. },
            Layer { alpha: 0, .. },
        ] | [
            Layer { alpha: 0, .. },
            Layer { image: Some(image), alpha: 255, .. },
            Layer { alpha: 0, .. },
        ] => Some(image),
        _ => None,
    };
    // Pre-scaled covers already contain the samples at the target pixel centres.
    // Keep edge coverage and the shade outside the cached artwork.
    let height = pixels.len() / width;
    let aligned = layers.each_ref().map(|layer| {
        layer.image.as_ref().filter(|image| {
            image.width == width && image.height == height
                && image.source.x == rect.x && image.source.y == rect.y
                && image.source.width == rect.width && image.source.height == rect.height
        })
    });
    let mut buffer;
    let columns = if let Some(image) = single_image
        && aligned[0].is_none() && aligned[1].is_none()
    {
        buffer = [SampleAxis::default(); 1536];
        image.columns(&mut buffer, width, rect.x, rect.width)
    } else {
        None
    };
    for (y, row) in pixels.chunks_exact_mut(width).enumerate() {
        let samples = aligned.map(|image| image.map(|image| {
            let start = y * image.stride;
            &image.pixels[start..start + width]
        }));
        let y = y as f64;
        let spans = [0.125, 0.375, 0.625, 0.875].map(|dy| span(outline, y + dy));
        let (left, right) = spans
            .iter()
            .flatten()
            .fold((f64::INFINITY, 0_f64), |(left, right), &(a, b)| {
                (left.min(a), right.max(b))
            });
        let start = (left as usize).min(width);
        let end = ((right as usize).saturating_add(1)).min(width);
        if start >= end {
            continue;
        }
        let v = (y + 0.5 - rect.y) / rect.height;
        let rows = layers.each_ref().map(|layer| {
            layer.image.as_ref().map(|image| (image, image.rows(v)))
        });
        let shade = opacity(cover_shade(v) * shade);
        let solid = solid.map(|color| over(shade << 24, color));
        let color_at = |x: usize| {
            solid.unwrap_or_else(|| {
                let u = (x as f64 + 0.5 - rect.x) / rect.width;
                if let Some(image) = single_image {
                    let color = if let Some(row) = samples[0].or(samples[1]) {
                        row[x]
                    } else {
                        let column = columns.map_or_else(|| image.column(u), |columns| columns[x]);
                        image.rows(v).sample(column)
                    };
                    return if shade == 0 {
                        color
                    } else {
                        over(shade << 24, color)
                    };
                }
                let mut color = 0;
                for (i, layer) in layers.iter().enumerate() {
                    if layer.alpha == 0 {
                        continue;
                    }
                    let foreground = if let Some(row) = samples[i] {
                        scale(row[x], layer.alpha)
                    } else if let Some((image, row)) = &rows[i] {
                        scale(row.sample(image.column(u)), layer.alpha)
                    } else {
                        layer.fill
                    };
                    color = over(foreground, color);
                }
                over(shade << 24, color)
            })
        };
        let raster_edge = |(x, pixel): (usize, &mut u32)| {
            let position = x as f64;
            let coverage = spans
                .iter()
                .flatten()
                .map(|&(a, b)| ((position + 1.).min(b) - position.max(a)).max(0.))
                .sum::<f64>()
                / 4.;
            if coverage > 0. {
                *pixel = scale(color_at(x), opacity(coverage));
            }
        };
        if let [Some(a), Some(b), Some(c), Some(d)] = spans {
            let left = a.0.max(b.0).max(c.0).max(d.0);
            let whole = left as usize;
            let first = whole
                .saturating_add(usize::from(left > whole as f64))
                .min(width);
            let last = ((a.1.min(b.1).min(c.1).min(d.1)) as usize).min(width);
            if first < last
                && let Some(interior) = row.get_mut(first..last)
            {
                // Each of the four samples fully covers these pixels.
                if let Some(color) = solid {
                    interior.fill(color);
                } else if let (Some(columns), Some((_, rows))) =
                    (columns, rows[0].as_ref().or(rows[1].as_ref()))
                {
                    for (pixel, &column) in interior.iter_mut().zip(&columns[first..last]) {
                        *pixel = over(shade << 24, rows.sample(column));
                    }
                } else if let [Some(a), Some(b), _] = samples
                    && layers[2].alpha == 0
                {
                    let pairs = a[first..last].iter().zip(&b[first..last]);
                    for (pixel, (&a, &b)) in interior.iter_mut().zip(pairs) {
                        let mixed = over(scale(b, layers[1].alpha), scale(a, layers[0].alpha));
                        *pixel = over(shade << 24, mixed);
                    }
                } else if let [Some((a, top)), Some((b, bottom)), _] = &rows
                    && layers[2].alpha == 0
                {
                    // A simultaneous resize and fade has no reusable cover samples.
                    for (x, pixel) in (first..last).zip(interior) {
                        let u = (x as f64 + 0.5 - rect.x) / rect.width;
                        let from = scale(top.sample(a.column(u)), layers[0].alpha);
                        let to = scale(bottom.sample(b.column(u)), layers[1].alpha);
                        *pixel = over(shade << 24, over(to, from));
                    }
                } else {
                    for (offset, pixel) in interior.iter_mut().enumerate() {
                        *pixel = color_at(first + offset);
                    }
                }
                row.iter_mut()
                    .enumerate()
                    .take(first)
                    .skip(start)
                    .for_each(raster_edge);
                row.iter_mut()
                    .enumerate()
                    .take(end)
                    .skip(last)
                    .for_each(raster_edge);
                continue;
            }
        }
        row.iter_mut()
            .enumerate()
            .take(end)
            .skip(start)
            .for_each(raster_edge);
    }
}

fn paint_even_odd(pixels: &mut [u32], width: usize, outline: &[RasterPoint], color: u32) {
    if outline.len() >= 64 {
        paint_even_odd_filtered(pixels, width, outline, color);
        return;
    }
    let mut crossings = [0.; MAX_OUTLINE_POINTS];
    let color = premultiply(color);
    for (y, row) in pixels.chunks_exact_mut(width).enumerate() {
        row.fill(0);
        for dy in [0.125, 0.375, 0.625, 0.875] {
            let y = y as f64 + dy;
            let mut count = 0;
            let mut previous = outline[outline.len() - 1];
            for &point in outline {
                if (point.y <= y) != (previous.y <= y) {
                    let fraction = (y - previous.y) / (point.y - previous.y);
                    crossings[count] = previous.x + (point.x - previous.x) * fraction;
                    count += 1;
                }
                previous = point;
            }
            crossings[..count].sort_unstable_by(f64::total_cmp);
            for pair in crossings[..count].chunks_exact(2) {
                let left = pair[0].max(0.);
                let right = pair[1].min(width as f64);
                let start = (left as usize).min(width);
                let end = (right as usize).saturating_add(1).min(width);
                for x in start..end {
                    let coverage = (right.min(x as f64 + 1.) - left.max(x as f64)).max(0.);
                    row[x] += opacity(coverage);
                }
            }
        }
        for pixel in row {
            *pixel = scale(color, ((*pixel + 2) / 4).min(255));
        }
    }
}

fn paint_even_odd_filtered(pixels: &mut [u32], width: usize, outline: &[RasterPoint], color: u32) {
    let mut crossings = [0.; MAX_OUTLINE_POINTS];
    let mut active_edges = [0_u16; MAX_OUTLINE_POINTS];
    let color = premultiply(color);
    for (y, row) in pixels.chunks_exact_mut(width).enumerate() {
        row.fill(0);
        // Long strokes have many edges nowhere near the current pixel row.
        // Select edges that can cross any sub-row sample in a single pass.
        let active = {
            let first = y as f64 + 0.125;
            let last = y as f64 + 0.875;
            let mut selected = 0;
            let mut previous = outline[outline.len() - 1];
            for (index, &point) in outline.iter().enumerate() {
                if (point.y <= last && !(previous.y <= first))
                    || (previous.y <= last && !(point.y <= first))
                {
                    active_edges[selected] = index as u16;
                    selected += 1;
                }
                previous = point;
            }
            &active_edges[..selected]
        };
        for dy in [0.125, 0.375, 0.625, 0.875] {
            let y = y as f64 + dy;
            let mut count = 0;
            let mut cross = |previous: RasterPoint, point: RasterPoint| {
                if (point.y <= y) != (previous.y <= y) {
                    let fraction = (y - previous.y) / (point.y - previous.y);
                    crossings[count] = previous.x + (point.x - previous.x) * fraction;
                    count += 1;
                }
            };
            let last = outline[outline.len() - 1];
            for &index in active {
                let index = usize::from(index);
                let previous = index.checked_sub(1).map_or(last, |i| outline[i]);
                cross(previous, outline[index]);
            }
            crossings[..count].sort_unstable_by(f64::total_cmp);
            for pair in crossings[..count].chunks_exact(2) {
                let left = pair[0].max(0.);
                let right = pair[1].min(width as f64);
                let start = (left as usize).min(width);
                let end = (right as usize).saturating_add(1).min(width);
                for x in start..end {
                    let coverage = (right.min(x as f64 + 1.) - left.max(x as f64)).max(0.);
                    row[x] += opacity(coverage);
                }
            }
        }
        for pixel in row {
            *pixel = scale(color, ((*pixel + 2) / 4).min(255));
        }
    }
}

fn span(points: &[RasterPoint], y: f64) -> Option<(f64, f64)> {
    let mut previous = *points.last()?;
    let mut left = f64::INFINITY;
    let mut right = f64::NEG_INFINITY;
    for &point in points {
        if (point.y <= y) != (previous.y <= y) {
            let fraction = (y - previous.y) / (point.y - previous.y);
            let x = previous.x + (point.x - previous.x) * fraction;
            left = left.min(x);
            right = right.max(x);
        }
        previous = point;
    }
    (left < right).then_some((left, right))
}

#[derive(Clone, Copy, Default)]
struct SampleAxis {
    first: usize,
    next: usize,
    weight: u32,
}

impl SampleAxis {
    fn new(coordinate: f64, extent: usize) -> Self {
        let value = (coordinate - 0.5).clamp(0., (extent - 1) as f64);
        let first = (value as usize).min(extent - 1);
        Self {
            first,
            next: (first + 1).min(extent - 1),
            weight: opacity(value - first as f64),
        }
    }
}

struct SampleRows<'a> {
    top: &'a [u32],
    bottom: &'a [u32],
    weight: u32,
}

impl SampleRows<'_> {
    fn sample(&self, x: SampleAxis) -> u32 {
        let horizontal = |row: &[u32]| lerp(row[x.first], row[x.next], x.weight);
        lerp(horizontal(self.top), horizontal(self.bottom), self.weight)
    }
}

impl Image<'_> {
    fn rows(&self, v: f64) -> SampleRows<'_> {
        let y = SampleAxis::new(self.source.y + v * self.source.height, self.height);
        let row = |index| &self.pixels[index * self.stride..][..self.width];
        SampleRows { top: row(y.first), bottom: row(y.next), weight: y.weight }
    }

    fn column(&self, u: f64) -> SampleAxis {
        SampleAxis::new(self.source.x + u * self.source.width, self.width)
    }

    // The crop and horizontal interpolation weights are shared by all rows.
    // Larger surfaces still work without allocating an unbounded table.
    fn columns<'a>(
        &self,
        buffer: &'a mut [SampleAxis],
        width: usize,
        left: f64,
        span: f64,
    ) -> Option<&'a [SampleAxis]> {
        let columns = buffer.get_mut(..width)?;
        for (x, column) in columns.iter_mut().enumerate() {
            *column = self.column((x as f64 + 0.5 - left) / span);
        }
        Some(columns)
    }

    #[cfg(test)]
    fn sample(&self, u: f64, v: f64) -> u32 {
        self.rows(v).sample(self.column(u))
    }
}

fn cover_shade(y: f64) -> f64 {
    let y = y.clamp(0., 1.);
    let alpha = if y < 0.5 {
        20. * (1. - 2. * y)
    } else if y < 0.72 {
        80. * (y - 0.5) / 0.22
    } else {
        80. + 150. * (y - 0.72) / 0.28
    };
    alpha / 255.
}

pub(super) fn opacity(value: f64) -> u32 {
    (value.clamp(0., 1.) * 255. + 0.5) as u32
}

pub(super) fn scale(pixel: u32, opacity: u32) -> u32 {
    let pair = |channels: u32| {
        let product = channels * opacity + 0x0080_0080;
        ((product + ((product >> 8) & 0x00ff_00ff)) >> 8) & 0x00ff_00ff
    };
    pair(pixel & 0x00ff_00ff) | (pair((pixel >> 8) & 0x00ff_00ff) << 8)
}

pub(super) fn premultiply(color: u32) -> u32 {
    (color & 0xff00_0000) | scale(color & 0x00ff_ffff, color >> 24)
}

pub(super) fn lerp(from: u32, to: u32, alpha: u32) -> u32 {
    scale(from, 255 - alpha) + scale(to, alpha)
}

fn over(source: u32, destination: u32) -> u32 {
    source + scale(destination, 255 - (source >> 24))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn convex_fill_uses_subpixel_coverage_and_keeps_outer_pixels_transparent() {
        let mut pixels = [0; 6];
        let rect = Selection {
            x: 0.5,
            y: 0.,
            width: 1.5,
            height: 2.,
        };
        let outline = [
            RasterPoint { x: 0.5, y: 0. },
            RasterPoint { x: 2., y: 0. },
            RasterPoint { x: 2., y: 2. },
            RasterPoint { x: 0.5, y: 2. },
        ];
        let layers = [
            Layer {
                image: None,
                fill: 0xffff_ffff,
                alpha: 255,
            },
            Layer {
                image: None,
                fill: 0,
                alpha: 0,
            },
            Layer {
                image: None,
                fill: 0,
                alpha: 0,
            },
        ];
        paint(
            &mut pixels,
            NonZeroUsize::new(3).unwrap(),
            &rect,
            &outline,
            &layers,
            0.,
        );
        assert_eq!(
            pixels,
            [0x8080_8080, 0xffff_ffff, 0, 0x8080_8080, 0xffff_ffff, 0]
        );
    }

    #[test]
    fn aligned_cover_blend_matches_sampling_with_alpha_stride_and_clipped_edges() {
        let rect = Selection { x: 0.25, y: 0.125, width: 3.5, height: 1.75 };
        let outline = [(0.25, 0.125), (3.75, 0.125), (3.25, 1.875), (0.75, 1.875)]
            .map(|(x, y)| RasterPoint { x, y });
        let source = Selection { x: 0., y: 0., width: 2., height: 2. };
        let original = Image {
            width: 2, height: 2, stride: 2, source: &source,
            pixels: &[0xffee_8877, 0x8040_2000, 0x0000_0000, 0xff33_5566],
        };
        let mut scaled = [0xdead_beef; 10];
        for y in 0..2 {
            for x in 0..4 {
                scaled[y * 5 + x] = original.sample(
                    (x as f64 + 0.5 - rect.x) / rect.width,
                    (y as f64 + 0.5 - rect.y) / rect.height,
                );
            }
        }
        let render = |cached: bool, alpha: u32| {
            let layer = |alpha| Layer {
                image: Some(if cached {
                    Image { pixels: &scaled, width: 4, height: 2, stride: 5, source: &rect }
                } else {
                    Image { ..original }
                }),
                fill: 0, alpha,
            };
            let mut out = [0; 8];
            paint(&mut out, NonZeroUsize::new(4).unwrap(), &rect, &outline,
                &[layer(255 - alpha), layer(alpha), Layer { image: None, fill: 0, alpha: 0 }], 1.);
            out
        };
        for alpha in [0, 1, 84, 128, 233, 255] {
            assert_eq!(render(true, alpha), render(false, alpha));
        }
    }

    #[test]
    fn prepared_samples_preserve_fractional_crops_and_stride() {
        let image = Image {
            pixels: &[0xffaa_0000, 0x4011_2200, 0, 0x8000_0080, 0x0000_0000, 0],
            width: 2,
            height: 2,
            stride: 3,
            source: &Selection { x: 0.125, y: 0.25, width: 1.75, height: 1.5 },
        };
        let mut buffer = [SampleAxis::default(); 17];
        assert!(image.columns(&mut buffer, 18, 0., 18.).is_none());
        let columns = image.columns(&mut buffer, 17, -0.75, 18.5).unwrap();
        for y in 0..13 {
            let v = (y as f64 + 0.5) / 13.;
            let fy = opacity((0.25 + v * 1.5 - 0.5).clamp(0., 1.));
            let rows = image.rows(v);
            for (x, &column) in columns.iter().enumerate() {
                let u = (x as f64 + 1.25) / 18.5;
                let fx = opacity((0.125 + u * 1.75 - 0.5).clamp(0., 1.));
                let top = lerp(image.pixels[0], image.pixels[1], fx);
                let bottom = lerp(image.pixels[3], image.pixels[4], fx);
                assert_eq!(rows.sample(column), lerp(top, bottom, fy));
            }
        }
    }

    #[test]
    fn image_sampling_uses_premultiplied_channels_and_respects_stride() {
        let image = Image {
            pixels: &[
                0xffff_0000,
                0x0000_0000,
                0xffff_ffff,
                0xff00_00ff,
                0xff00_00ff,
                0xffff_ffff,
            ],
            width: 2,
            height: 2,
            stride: 3,
            source: &Selection {
                x: 0.,
                y: 0.,
                width: 2.,
                height: 2.,
            },
        };
        assert_eq!(image.sample(0.5, 0.25), 0x7f7f_0000);
        assert_eq!(image.sample(2., 1.), 0xff00_00ff);
        assert_eq!(over(0x8000_0000, 0xffff_ffff), 0xff7f_7f7f);
    }

    #[test]
    fn invalid_target_is_rejected_before_dereferencing() {
        let target = RasterTarget {
            pixels: core::ptr::null_mut(),
            width: 10,
            height: 10,
        };
        let layers = core::array::from_fn(|_| RasterLayer {
            pixels: core::ptr::null(),
            width: 0,
            height: 0,
            stride: 0,
            source: Selection::default(),
            color: 0,
            opacity: 0.,
        });
        // SAFETY: null buffers are rejected before forming slices.
        assert!(!unsafe {
            mokagram_player_view_raster(
                &target,
                Selection::default(),
                core::ptr::null(),
                0,
                &layers,
                0.,
                false,
            )
        });
    }

    #[test]
    fn concave_outline_leaves_the_gap_between_wave_peaks_empty() {
        let outline = [
            (0., 0.), (1., 0.), (1., 2.), (3., 2.),
            (3., 0.), (4., 0.), (4., 3.), (0., 3.),
        ].map(|(x, y)| RasterPoint { x, y });
        let mut pixels = [0; 12];
        paint_even_odd(&mut pixels, 4, &outline, 0xff00_0000);
        assert_eq!(&pixels[..4], &[0xff00_0000, 0, 0, 0xff00_0000]);
        assert_eq!(&pixels[8..], &[0xff00_0000; 4]);
    }

    #[test]
    fn backdrop_glow_keeps_the_base_at_the_radius_and_uses_sixteen_bit_color() {
        let base = [0., 0., 0.];
        let red = RasterGlow {
            center: RasterPoint { x: 0., y: 0. },
            radius: 2.,
            color: 0xffff_0000,
        };
        let red = PreparedGlow::new(&red).unwrap();
        assert_eq!(rgba64(red.at_row(0.).apply(base, 1.)), [32768, 0, 0, 65535]);
        assert_eq!(rgba64(red.at_row(0.).apply(base, 2.)), [0, 0, 0, 65535]);
    }
}
