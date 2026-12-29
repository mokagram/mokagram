// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.

use core::num::NonZeroUsize;

use crate::rust_player_view_raster::{RasterTarget, lerp, opacity, premultiply, scale};

#[repr(C)]
pub struct TextMask {
    white: *const u32,
    black: *const u32,
    width: usize,
    height: usize,
}

#[repr(C)]
pub struct TextTone {
    left: f64,
    right: f64,
    start: f64,
    end: f64,
}

#[repr(C)]
pub struct TextMotion {
    elapsed_ms: f64,
    distance: f64,
    speed: f64,
    feather: f64,
}

#[repr(C)]
pub struct LyricOpacity {
    sung: f64,
    unsung: f64,
    subtitle: f64,
}

fn pixel_count(width: NonZeroUsize, height: usize) -> Option<usize> {
    width
        .get()
        .checked_mul(height)
        .filter(|&len| len > 0 && len <= isize::MAX as usize / size_of::<u32>())
}

/// # Safety
/// The surface and both glyph masks are tightly packed and initialized for
/// their stated dimensions. The surface is exclusive for the duration of the call.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_player_text_paint(
    target: &RasterTarget,
    mask: &TextMask,
    color: u32,
    tone: &TextTone,
    motion: &TextMotion,
) -> bool {
    let Some(target_width) = NonZeroUsize::new(target.width) else {
        return false;
    };
    let Some(mask_width) = NonZeroUsize::new(mask.width) else {
        return false;
    };
    let Some(target_len) = pixel_count(target_width, target.height) else {
        return false;
    };
    let Some(mask_len) = pixel_count(mask_width, mask.height) else {
        return false;
    };
    if target.height != mask.height
        || target.pixels.is_null()
        || !target.pixels.is_aligned()
        || mask.white.is_null()
        || !mask.white.is_aligned()
        || mask.black.is_null()
        || !mask.black.is_aligned()
    {
        return false;
    }
    // SAFETY: the Qt adapter keeps the separate, initialized images alive for the call.
    let (target, white, black) = unsafe {
        (
            core::slice::from_raw_parts_mut(target.pixels, target_len),
            core::slice::from_raw_parts(mask.white, mask_len),
            core::slice::from_raw_parts(mask.black, mask_len),
        )
    };
    let color = premultiply(color);
    if let Some(offset) = scrolling_offset(motion) {
        marquee(target, white, black, target_width, mask_width, motion, offset, color);
        return true;
    }
    let uniform_alpha = (tone.left == tone.right || tone.end <= tone.start)
        .then(|| opacity(tone.left));
    let tint = |alpha, coverage| scale(scale(color, coverage), alpha);
    const MAX_CACHED_WIDTH: usize = 2048;
    let width = target_width.get().min(mask_width.get());
    if uniform_alpha.is_none() && target.len() >= 4096 && width <= MAX_CACHED_WIDTH {
        // Transparent and intrinsic-color glyph pixels already skip tinting.
        // On the first tintable pixel in a column, cache its highlight weight.
        const NOT_SEEN: u16 = 256;
        let mut weights = [NOT_SEEN; MAX_CACHED_WIDTH];
        paint_still(target, white, black, target_width, mask_width, |x, coverage| {
            let alpha = &mut weights[x];
            if *alpha == NOT_SEEN {
                *alpha = opacity(tone_alpha(tone, x as f64 + 0.5)) as u16;
            }
            tint(u32::from(*alpha), coverage)
        });
        return true;
    }
    if let Some(alpha) = uniform_alpha
        && target.len() >= 4096
    {
        // Keep both premultiplied rounding steps, but do them once for each
        // possible coverage rather than on every glyph pixel.
        let table = core::array::from_fn::<_, 256, _>(|coverage| tint(alpha, coverage as u32));
        paint_still(target, white, black, target_width, mask_width, |_, coverage| {
            table[coverage as usize]
        });
    } else {
        paint_still(target, white, black, target_width, mask_width, |x, coverage| {
            let alpha = uniform_alpha.unwrap_or_else(|| opacity(tone_alpha(tone, x as f64 + 0.5)));
            tint(alpha, coverage)
        });
    }
    true
}

fn paint_still(
    target: &mut [u32],
    white: &[u32],
    black: &[u32],
    target_width: NonZeroUsize,
    mask_width: NonZeroUsize,
    mut tint: impl FnMut(usize, u32) -> u32,
) {
    let rows = white
        .chunks_exact(mask_width.get())
        .zip(black.chunks_exact(mask_width.get()));
    for (out, (white, black)) in target.chunks_exact_mut(target_width.get()).zip(rows) {
        let width = out.len().min(white.len());
        out[width..].fill(0);
        let mask_pixels = white.iter().zip(black);
        for (x, (pixel, (&white, &black))) in out[..width].iter_mut().zip(mask_pixels).enumerate() {
            *pixel = if white == black {
                // This includes transparent pixels and intrinsically colored glyphs.
                white
            } else {
                tint(x, white >> 24)
            };
        }
    }
}

#[derive(Clone, Copy)]
struct MarqueeColumn {
    source: usize,
    fraction: u32,
    alpha: u32,
}

fn marquee(
    target: &mut [u32],
    white: &[u32],
    black: &[u32],
    target_width: NonZeroUsize,
    mask_width: NonZeroUsize,
    motion: &TextMotion,
    offset: f64,
    color: u32,
) {
    // All rows sample the same x coordinates. Tile the columns to keep scratch
    // fixed-size and reuse the remainder, interpolation, and fade across rows.
    const COLUMNS: usize = 64;
    let mut columns = [MarqueeColumn { source: 0, fraction: 0, alpha: 0 }; COLUMNS];
    for start in (0..target_width.get()).step_by(COLUMNS) {
        let count = COLUMNS.min(target_width.get() - start);
        let columns = &mut columns[..count];
        for (x, column) in (start..).zip(columns.iter_mut()) {
            let at = (x as f64 + offset) % motion.distance;
            let source = at as usize;
            *column = MarqueeColumn {
                source,
                fraction: opacity(at - source as f64),
                alpha: opacity(marquee_alpha(x, target_width, motion, offset)),
            };
        }
        let rows = white
            .chunks_exact(mask_width.get())
            .zip(black.chunks_exact(mask_width.get()));
        for (out, (white, black)) in target.chunks_exact_mut(target_width.get()).zip(rows) {
            let sample = |index| {
                let pixel = white.get(index).copied().unwrap_or(0);
                if pixel == black.get(index).copied().unwrap_or(0) {
                    return pixel;
                }
                scale(color, pixel >> 24)
            };
            for (pixel, column) in out[start..start + count].iter_mut().zip(columns.iter()) {
                let value = lerp(
                    sample(column.source),
                    sample(column.source.saturating_add(1)),
                    column.fraction,
                );
                *pixel = scale(value, column.alpha);
            }
        }
    }
}

fn tone_alpha(tone: &TextTone, x: f64) -> f64 {
    if tone.end <= tone.start {
        return tone.left;
    }
    let mix = ((x - tone.start) / (tone.end - tone.start)).clamp(0., 1.);
    tone.left + (tone.right - tone.left) * mix
}

const SCROLL_PAUSE_MS: f64 = 1100.;

fn scrolling_phase(motion: &TextMotion) -> Option<(f64, f64)> {
    if motion.distance <= 0. || motion.speed <= 0. {
        return None;
    }
    let travel = motion.distance / motion.speed + 300.;
    let elapsed = motion.elapsed_ms.max(0.) % (SCROLL_PAUSE_MS + travel);
    Some((elapsed, travel))
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_text_scroll_resume(motion: &TextMotion) -> f64 {
    match scrolling_phase(motion) {
        Some((elapsed, _)) if elapsed < SCROLL_PAUSE_MS => {
            motion.elapsed_ms + (SCROLL_PAUSE_MS - elapsed)
        }
        _ => 0.,
    }
}

fn scrolling_offset(motion: &TextMotion) -> Option<f64> {
    let (elapsed, travel) = scrolling_phase(motion)?;
    let time = (elapsed - SCROLL_PAUSE_MS).max(0.);
    let remaining = travel - time;
    Some(if time < 300. {
        motion.speed * time * time / 600.
    } else if remaining < 300. {
        motion.distance - motion.speed * remaining * remaining / 600.
    } else {
        motion.speed * (time - 150.)
    })
}

fn marquee_alpha(x: usize, width: NonZeroUsize, motion: &TextMotion, offset: f64) -> f64 {
    let feather = motion.feather.min(width.get() as f64 / 2.);
    if feather <= 0. {
        return 1.;
    }
    let edge = (offset.min(motion.distance - offset) / feather).clamp(0., 1.);
    let x = x as f64 + 0.5;
    let left = 1. - edge * (1. - (x / feather).min(1.));
    let right = ((width.get() as f64 - x) / feather).min(1.);
    left.min(right)
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_text_lyric_tone(
    position: f64,
    from: i32,
    to: i32,
    sung: f64,
    unsung: f64,
    rtl: bool,
) -> TextTone {
    let (left, right) = if position < 0. || position >= f64::from(to) {
        (sung, sung)
    } else if position <= f64::from(from) {
        (unsung, unsung)
    } else if rtl {
        (unsung, sung)
    } else {
        (sung, unsung)
    };
    TextTone {
        left,
        right,
        start: 0.,
        end: 0.,
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_text_lyric_opacity(
    synced: bool,
    light: bool,
    past: bool,
    distance: i32,
    weight: f64,
    center: f64,
    height: f64,
) -> LyricOpacity {
    let distance = 0.04 * f64::from(distance);
    let rest = if !synced {
        0.84
    } else if light {
        ((if past { 0.66 } else { 0.72 }) - distance).max(0.44)
    } else {
        ((if past { 0.34 } else { 0.44 }) - distance).max(0.22)
    };
    let smooth = |t: f64| {
        let t = t.clamp(0., 1.);
        t * t * (3. - 2. * t)
    };
    let edge = if height > 0. {
        smooth(center / (height * 0.2)) * smooth((height - center) / (height * 0.28))
    } else {
        0.
    };
    let alpha = |peak| (rest + (peak - rest) * weight) * edge;
    LyricOpacity {
        sung: alpha(1.),
        unsung: alpha(if light { 0.72 } else { 0.45 }),
        subtitle: alpha(0.67),
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_text_lyric_progress(
    at: i64,
    start: i64,
    duration: i64,
    from: i32,
    to: i32,
    length: i32,
) -> f64 {
    if length <= 0 {
        return 0.;
    }
    let progress = (at.saturating_sub(start) as f64 / duration.max(1) as f64).clamp(0., 1.);
    ((f64::from(from) + (f64::from(to) - f64::from(from)) * progress) / f64::from(length))
        .clamp(0., 1.)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn ink_preserves_glyph_coverage_and_intrinsic_colors() {
        let white = [0xffff_ffff, 0x8080_8080, 0xff16_80e0, 0xffff_ffff];
        let black = [0xff00_0000, 0x8000_0000, 0xff16_80e0, 0xffff_ffff];
        let mut pixels = [0; 4];
        let mask = TextMask {
            white: white.as_ptr(),
            black: black.as_ptr(),
            width: 4,
            height: 1,
        };
        let target = RasterTarget {
            pixels: pixels.as_mut_ptr(),
            width: 4,
            height: 1,
        };
        let tone = TextTone {
            start: 0.5,
            end: 1.5,
            left: 1.,
            right: 0.5,
        };
        let motion = TextMotion {
            elapsed_ms: 0.,
            distance: 0.,
            speed: 0.,
            feather: 0.,
        };
        // SAFETY: the test owns three separate, initialized buffers of four pixels.
        assert!(unsafe { mokagram_player_text_paint(&target, &mask, 0xff00_ff00, &tone, &motion) });
        assert_eq!(pixels, [0xff00_ff00, 0x4000_4000, 0xff16_80e0, 0xffff_ffff]);
    }

    #[test]
    fn karaoke_crosses_wrapped_lines_and_reverses_in_rtl() {
        let tone = |rtl, position| mokagram_player_text_lyric_tone(position, 3, 8, 0.9, 0.3, rtl);
        let a = tone(false, 2.);
        let b = tone(false, 4.);
        let c = tone(true, 4.);
        let d = tone(true, 8.);
        assert_eq!((a.left, a.right), (0.3, 0.3));
        assert_eq!((b.left, b.right), (0.9, 0.3));
        assert_eq!((c.left, c.right), (0.3, 0.9));
        assert_eq!((d.left, d.right), (0.9, 0.9));
    }

    #[test]
    fn karaoke_uses_word_boundaries_and_clamps_invalid_input() {
        let progress = |at| mokagram_player_text_lyric_progress(at, 1_000, 500, 2, 6, 10);
        assert_eq!(progress(900), 0.2);
        assert_eq!(progress(1_250), 0.4);
        assert_eq!(progress(1_600), 0.6);
        assert_eq!(
            mokagram_player_text_lyric_progress(500, 500, 0, 0, 0, 0),
            0.
        );
    }

    #[test]
    fn marquee_only_skips_frames_in_the_still_part_of_each_cycle() {
        let resume = |elapsed_ms| mokagram_player_text_scroll_resume(&TextMotion {
            elapsed_ms, distance: 100., speed: 0.1, feather: 10.,
        });
        assert_eq!(resume(0.), 1100.);
        assert_eq!(resume(1060.), 1100.);
        assert_eq!(resume(1100.), 0.);
        assert_eq!(resume(2399.), 0.);
        assert_eq!(resume(2416.), 3500.);
    }

    #[test]
    fn marquee_pauses_accelerates_and_restarts() {
        let mut motion = TextMotion {
            elapsed_ms: 1100.,
            distance: 100.,
            speed: 0.1,
            feather: 10.,
        };
        assert_eq!(scrolling_offset(&motion), Some(0.));
        motion.elapsed_ms = 1250.;
        assert_eq!(scrolling_offset(&motion), Some(3.75));
        motion.elapsed_ms = 2400.;
        assert_eq!(scrolling_offset(&motion), Some(0.));
    }
}
