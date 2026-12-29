// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.

#[repr(C)]
pub struct VolumeSlider {
    hovered: bool,
}

#[repr(C)]
pub struct VolumeControl {
    muted: bool,
}

#[repr(C)]
pub struct VolumePaint {
    x: f64,
    fill: bool,
    knob: bool,
}

#[repr(C)]
pub struct VolumeRefresh {
    value: f64,
    remember: bool,
    mute_changed: bool,
    muted: bool,
}

#[repr(C)]
pub struct VolumeToggle {
    value: f64,
    remember: bool,
}

#[repr(C)]
pub struct Segmented {
    index: i32,
}

#[repr(C)]
pub struct SegmentPaint {
    x: f64,
    width: f64,
}

#[repr(C)]
pub struct SegmentLabel {
    x: f64,
    ink_mix: f64,
}

unsafe extern "C" {
    fn fma(a: f64, b: f64, c: f64) -> f64;
}

// The Qt Release build contracts these expressions on Apple Silicon. Keep the
// same interpolation at integer pixel boundaries and at fractional UI scales.
fn position(from: f64, step: f64, progress: f64) -> f64 {
    // SAFETY: libm fma accepts three scalars and has no preconditions.
    unsafe { fma(step, progress, from) }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_volume_hover(
    state: &mut VolumeSlider,
    hovered: bool,
    changing: bool,
    focused: bool,
) -> bool {
    state.hovered = hovered;
    mokagram_volume_highlight(state, changing, focused)
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_volume_highlight(
    state: &VolumeSlider,
    changing: bool,
    focused: bool,
) -> bool {
    state.hovered || changing || focused
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_volume_paint(
    from: f64,
    to: f64,
    value: f64,
    highlight: f64,
) -> VolumePaint {
    VolumePaint {
        x: position(from, to - from, value),
        fill: value > 0.,
        knob: highlight > 0.,
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_volume_refresh(
    state: &mut VolumeControl,
    value: f64,
    changing: bool,
) -> VolumeRefresh {
    let value = value.clamp(0., 1.);
    let muted = value == 0.;
    let mute_changed = state.muted != muted;
    state.muted = muted;
    VolumeRefresh {
        value,
        remember: value > 0. && !changing,
        mute_changed,
        muted,
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_volume_toggle(value: f64, remembered: f64) -> VolumeToggle {
    let remember = value > 0.;
    VolumeToggle {
        value: if remember { 0. } else { remembered },
        remember,
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_segmented_pick(x: i32, width: i32, count: i32) -> i32 {
    if count <= 0 {
        return -1;
    }
    let at = (i64::from(x) * i64::from(count))
        .checked_div(i64::from(width.max(1)))
        .unwrap_or_default();
    at.max(0).min(i64::from(count - 1)) as i32
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_segmented_select(state: &mut Segmented, index: i32) -> i32 {
    core::mem::replace(&mut state.index, index)
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_segmented_paint(
    width: i32,
    inset: i32,
    count: i32,
    at: f64,
) -> SegmentPaint {
    let width = f64::from(width - 2 * inset) / f64::from(count.max(1));
    SegmentPaint {
        x: position(f64::from(inset), width, at),
        width,
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_segmented_label(
    inset: i32,
    width: f64,
    at: f64,
    index: i32,
) -> SegmentLabel {
    let index = f64::from(index);
    SegmentLabel {
        x: position(f64::from(inset), width, index),
        ink_mix: (1. - (at - index).abs()).clamp(0., 1.),
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn dragging_volume_does_not_replace_the_unmute_target() {
        let mut control = VolumeControl { muted: false };
        let dragging = mokagram_volume_refresh(&mut control, 0.4, true);
        assert_eq!(dragging.value, 0.4);
        assert!(!dragging.remember);
        let settled = mokagram_volume_refresh(&mut control, 0.4, false);
        assert!(settled.remember);
        let turn_off = mokagram_volume_toggle(settled.value, 0.75);
        assert!(turn_off.remember);
        let muted = mokagram_volume_refresh(&mut control, turn_off.value, false);
        assert!(muted.muted && muted.mute_changed && !muted.remember);
        let turn_on = mokagram_volume_toggle(muted.value, settled.value);
        assert_eq!(turn_on.value, 0.4);
        assert!(!turn_on.remember);
    }

    #[test]
    fn leaving_the_volume_slider_during_drag_or_focus_preserves_the_knob() {
        let mut slider = VolumeSlider { hovered: true };
        assert!(mokagram_volume_hover(&mut slider, false, true, false));
        assert!(mokagram_volume_highlight(&slider, false, true));
        assert!(!mokagram_volume_highlight(&slider, false, false));
        let silent = mokagram_volume_paint(6., 106., 0., 0.5);
        assert_eq!(silent.x, 6.);
        assert!(silent.knob && !silent.fill);
    }

    #[test]
    fn segment_hit_edges_and_label_blend_follow_the_slide() {
        let mut state = Segmented { index: 1 };
        assert_eq!(mokagram_segmented_pick(-2, 101, 2), 0);
        assert_eq!(mokagram_segmented_pick(50, 101, 2), 0);
        let selected = mokagram_segmented_pick(51, 101, 2);
        assert_eq!(selected, 1);
        assert_eq!(mokagram_segmented_select(&mut state, 0), selected);
        let active = mokagram_segmented_paint(101, 3, 2, 0.25);
        assert_eq!(active.x, 14.875);
        assert_eq!(
            mokagram_segmented_label(3, active.width, 0.25, 0).ink_mix,
            0.75
        );
        assert_eq!(
            mokagram_segmented_label(3, active.width, 0.25, 1).ink_mix,
            0.25
        );
    }
}
