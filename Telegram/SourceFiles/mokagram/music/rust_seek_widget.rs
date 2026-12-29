// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.

use core::{ffi::c_void, mem::MaybeUninit};

const REGULAR_PAD: i32 = 8;
const WAVE_STOP_AMPLITUDE: f64 = 0.01;

#[cfg_attr(test, derive(Default))]
#[repr(C)]
pub struct State {
    progress: f64,
    drag: f64,
    wave_phase: f64,
    wave_amplitude: f64,
    duration: i64,
    thin: bool,
    over: bool,
    dragging: bool,
    expressive: bool,
    wave_playing: bool,
}

#[repr(u8)]
pub enum PointerEvent {
    Enter,
    Leave,
    Press,
    Release,
}

#[cfg_attr(test, derive(Debug, PartialEq, Eq))]
#[repr(u8)]
pub enum WaveMode {
    Hidden,
    Still,
    Moving,
}

#[repr(C)]
pub struct TrackPaint {
    x: f64,
    y: f64,
    width: f64,
    height: f64,
    fill_width: f64,
    line_radius: f64,
    fill_radius: f64,
    knob_x: f64,
    knob_y: f64,
    knob_radius: f64,
    draw_fill: bool,
    draw_knob: bool,
}

#[repr(C)]
pub struct WaveMetrics {
    length: i32,
    amplitude: i32,
    sample: i32,
    gap: i32,
    handle: i32,
    handle_height: i32,
}

#[repr(C)]
pub struct WavePaint {
    center_y: f64,
    inactive_from: f64,
    handle_x: f64,
    handle_y: f64,
    handle_width: f64,
    handle_height: f64,
    handle_radius: f64,
}

#[repr(C)]
pub struct WavePoint {
    x: f64,
    y: f64,
}

#[repr(C)]
pub struct WaveSink {
    context: *mut c_void,
    append: extern "C" fn(*mut c_void, *const WavePoint, usize),
}

#[repr(C)]
pub struct PreviewMetrics {
    widget_x: i32,
    widget_y: i32,
    widget_width: i32,
    parent_width: i32,
    text_width: i32,
    padding: i32,
    offset: i32,
    height: i32,
}

#[repr(C)]
pub struct PreviewGeometry {
    x: i32,
    y: i32,
    width: i32,
    height: i32,
}

unsafe extern "C" {
    fn exp(value: f64) -> f64;
    fn fma(a: f64, b: f64, c: f64) -> f64;
    fn sin(value: f64) -> f64;
}

// The original Apple Clang expressions contract within a statement.
fn fused(a: f64, b: f64, c: f64) -> f64 {
    // SAFETY: libm fma takes scalar values and has no preconditions.
    unsafe { fma(a, b, c) }
}

fn clamp(value: f64, low: f64, high: f64) -> f64 {
    if value < low {
        low
    } else if high < value {
        high
    } else {
        value
    }
}

impl State {
    fn interactive(&self) -> bool {
        self.over || self.dragging
    }

    fn progress_at(&self, width: i32, x: i32) -> f64 {
        let pad = if self.thin { 0 } else { REGULAR_PAD };
        let span = (width - 2 * pad).max(1);
        clamp((f64::from(x) - f64::from(pad)) / f64::from(span), 0., 1.)
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_seek_widget_set_duration(state: &mut State, duration: i64) -> bool {
    if state.duration == duration {
        return false;
    }
    state.duration = duration;
    true
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_seek_widget_set_expressive(
    state: &mut State,
    expressive: bool,
    playing: bool,
) -> bool {
    if state.expressive == expressive && state.wave_playing == playing {
        return false;
    }
    state.expressive = expressive;
    state.wave_playing = playing;
    true
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_seek_widget_set_thin(state: &mut State, thin: bool) {
    state.thin = thin;
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_seek_widget_set_progress(state: &mut State, value: f64) -> bool {
    let value = clamp(value, 0., 1.);
    if state.progress == value {
        return false;
    }
    state.progress = value;
    !state.dragging
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_seek_widget_pointer(
    state: &mut State,
    event: PointerEvent,
    release_inside: bool,
) -> bool {
    match event {
        PointerEvent::Enter | PointerEvent::Leave => {
            let over = matches!(event, PointerEvent::Enter);
            if state.over == over {
                return false;
            }
            state.over = over;
        }
        PointerEvent::Press => state.dragging = true,
        PointerEvent::Release => {
            if !state.dragging {
                return false;
            }
            state.dragging = false;
            state.over = release_inside;
        }
    }
    true
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_seek_widget_move_drag(state: &mut State, width: i32, x: i32) {
    state.drag = state.progress_at(width, x);
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_seek_widget_commit_drag(state: &mut State) {
    state.progress = state.drag;
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_seek_widget_grow_target(state: &State) -> f64 {
    if state.interactive() { 1. } else { 0. }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_seek_widget_wave_mode(state: &State) -> WaveMode {
    if !state.thin || !state.expressive || state.interactive() {
        WaveMode::Hidden
    } else if state.wave_playing || state.wave_amplitude > WAVE_STOP_AMPLITUDE {
        WaveMode::Moving
    } else {
        WaveMode::Still
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_seek_widget_advance_wave(state: &mut State, elapsed: f64) -> bool {
    let wanted = if state.wave_playing { 1. } else { 0. };
    state.wave_phase = fused(elapsed * 2., wanted, state.wave_phase);
    // SAFETY: libm exp takes a scalar value and has no preconditions.
    let rise = 1. - unsafe { exp(-elapsed * 8.) };
    state.wave_amplitude = fused(wanted - state.wave_amplitude, rise, state.wave_amplitude);
    if !state.wave_playing && state.wave_amplitude <= WAVE_STOP_AMPLITUDE {
        state.wave_amplitude = 0.;
        return true;
    }
    false
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_seek_widget_track(
    state: &State,
    width: i32,
    height: i32,
    thin_base_height: f64,
    grow: f64,
) -> TrackPaint {
    let progress = if state.dragging { state.drag } else { state.progress };
    let half_height = f64::from(height) / 2.;
    if state.thin {
        let width = f64::from(width);
        let height = fused(2., grow, thin_base_height);
        let radius = height / 2.;
        let y = half_height - radius;
        let fill_width = width * progress;
        let draw_knob = grow > 0.;
        let knob_radius = if draw_knob {
            (5. * grow).min(width / 2.)
        } else {
            0.
        };
        let knob_x = if draw_knob {
            clamp(fill_width, knob_radius, width - knob_radius)
        } else {
            0.
        };
        TrackPaint {
            x: 0.,
            y,
            width,
            height,
            fill_width,
            line_radius: radius,
            fill_radius: radius,
            knob_x,
            knob_y: y + radius,
            knob_radius,
            draw_fill: progress > 0.,
            draw_knob,
        }
    } else {
        let x = f64::from(REGULAR_PAD);
        let width = f64::from(width - 2 * REGULAR_PAD);
        let fill_width = width * progress;
        TrackPaint {
            x,
            y: half_height - 2.,
            width,
            height: 4.,
            fill_width,
            line_radius: 3.,
            fill_radius: 2.,
            knob_x: x + fill_width,
            knob_y: half_height,
            knob_radius: if state.dragging { 8. } else { 6. },
            draw_fill: true,
            draw_knob: true,
        }
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_seek_widget_wave(
    state: &State,
    width: i32,
    height: i32,
    metrics: &WaveMetrics,
    sink: WaveSink,
) -> WavePaint {
    let center_y = f64::from(height) / 2.;
    let width = f64::from(width);
    let end = width * state.progress;
    let phase = state.wave_phase;
    let floor = if state.wave_playing { 0.65 } else { 0. };
    let amplitude = f64::from(metrics.amplitude) * if state.wave_amplitude < floor {
        floor
    } else {
        state.wave_amplitude
    };
    let length = f64::from(metrics.length);
    // Keep every point and its original x coordinate. A paused, fully
    // settled wave has a constant y and needs no per-point trigonometry.
    let flat = amplitude == 0. && length > 0. && phase.is_finite() && end.is_finite();
    let step = f64::from(metrics.sample.max(1));
    let mut x = 0.;
    let mut points = [const { MaybeUninit::<WavePoint>::uninit() }; 64];
    while x <= end {
        let mut count = 0;
        for point in &mut points {
            let y = if flat {
                center_y
            } else {
                let remaining = end - x;
                let envelope = if length > 0. && remaining >= length {
                    1.
                } else {
                    clamp(remaining / length, 0., 1.)
                };
                // SAFETY: libm sin takes a scalar value and has no preconditions.
                let sine = unsafe { sin(x * 2. * core::f64::consts::PI / length - phase) };
                fused(amplitude * envelope, sine, center_y)
            };
            point.write(WavePoint { x, y });
            count += 1;
            x += step;
            if x > end {
                break;
            }
        }
        // Only the initialized prefix is borrowed by the synchronous Qt callback.
        (sink.append)(sink.context, points.as_ptr().cast(), count);
    }
    let inactive_from = end + f64::from(metrics.gap);
    let handle_width = f64::from(metrics.handle);
    let handle_height = f64::from(metrics.handle_height);
    let handle_radius = handle_width / 2.;
    WavePaint {
        center_y,
        inactive_from: if width < inactive_from {
            width
        } else {
            inactive_from
        },
        handle_x: end - handle_radius,
        handle_y: center_y - handle_height / 2.,
        handle_width,
        handle_height,
        handle_radius,
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_seek_widget_preview_seconds(
    state: &State,
    visible: bool,
    width: i32,
    x: i32,
) -> i64 {
    if !visible || !state.interactive() || state.duration <= 0 {
        return -1;
    }
    (state.duration as f64 * state.progress_at(width, x) / 1000.) as i64
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_seek_widget_preview_geometry(
    x: i32,
    m: &PreviewMetrics,
) -> PreviewGeometry {
    let width = m.text_width + m.padding;
    let left = m.widget_x + x.max(0).min(m.widget_width) - width / 2;
    PreviewGeometry {
        x: left.max(0).min((m.parent_width - width).max(0)),
        y: m.widget_y - m.offset,
        width,
        height: m.height,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn external_updates_do_not_repaint_or_move_a_dragged_thumb() {
        let mut state = State::default();
        assert!(mokagram_seek_widget_set_progress(&mut state, 0.25));
        assert!(mokagram_seek_widget_pointer(&mut state, PointerEvent::Press, false));
        mokagram_seek_widget_move_drag(&mut state, 96, 48);
        assert!(!mokagram_seek_widget_set_progress(&mut state, 0.75));
        let track = mokagram_seek_widget_track(&state, 96, 29, 0., 0.);
        assert_eq!((track.fill_width, track.knob_x, track.knob_radius), (40., 48., 8.));

        assert!(mokagram_seek_widget_pointer(&mut state, PointerEvent::Release, false));
        assert_eq!(mokagram_seek_widget_grow_target(&state), 0.);
        let track = mokagram_seek_widget_track(&state, 96, 29, 0., 0.);
        assert_eq!((track.fill_width, track.knob_x, track.knob_radius), (60., 68., 6.));
        mokagram_seek_widget_move_drag(&mut state, 96, -10);
        mokagram_seek_widget_commit_drag(&mut state);
        assert_eq!(mokagram_seek_widget_track(&state, 96, 29, 0., 0.).knob_x, 8.);
        assert!(!mokagram_seek_widget_pointer(&mut state, PointerEvent::Release, true));
    }

    #[test]
    fn preview_and_track_preserve_narrow_widget_and_outside_pointer_behavior() {
        let mut state = State::default();
        assert!(mokagram_seek_widget_set_duration(&mut state, 121_999));
        assert_eq!(mokagram_seek_widget_preview_seconds(&state, true, 8, 50), -1);
        assert!(mokagram_seek_widget_pointer(&mut state, PointerEvent::Enter, false));
        assert_eq!(mokagram_seek_widget_preview_seconds(&state, false, 8, 50), -1);
        assert_eq!(mokagram_seek_widget_preview_seconds(&state, true, 8, -50), 0);
        assert_eq!(mokagram_seek_widget_preview_seconds(&state, true, 8, 50), 121);
        assert!(mokagram_seek_widget_set_progress(&mut state, 1.));
        let track = mokagram_seek_widget_track(&state, 8, 29, 0., 0.);
        assert_eq!((track.width, track.knob_x), (-8., 0.));
        mokagram_seek_widget_set_thin(&mut state, true);
        let track = mokagram_seek_widget_track(&state, 8, 29, 4., 1.);
        assert_eq!((track.height, track.knob_x, track.knob_y, track.knob_radius), (6., 4., 14.5, 4.));

        let geometry = mokagram_seek_widget_preview_geometry(50, &PreviewMetrics {
            widget_x: 96, widget_y: 29, widget_width: 8, parent_width: 110,
            text_width: 13, padding: 16, offset: 21, height: 22,
        });
        assert_eq!((geometry.x, geometry.y, geometry.width, geometry.height), (81, 8, 29, 22));
    }

    #[test]
    fn waveform_pauses_on_interaction_and_decays_to_still() {
        let mut state = State::default();
        mokagram_seek_widget_set_thin(&mut state, true);
        assert!(mokagram_seek_widget_set_expressive(&mut state, true, true));
        assert_eq!(mokagram_seek_widget_wave_mode(&state), WaveMode::Moving);
        assert!(!mokagram_seek_widget_advance_wave(&mut state, 0.1));
        assert!(mokagram_seek_widget_pointer(&mut state, PointerEvent::Press, false));
        assert_eq!(mokagram_seek_widget_wave_mode(&state), WaveMode::Hidden);
        assert!(mokagram_seek_widget_pointer(&mut state, PointerEvent::Release, false));
        assert!(mokagram_seek_widget_set_expressive(&mut state, true, false));
        assert_eq!(mokagram_seek_widget_wave_mode(&state), WaveMode::Moving);
        assert!(mokagram_seek_widget_advance_wave(&mut state, 1.));
        assert_eq!(mokagram_seek_widget_wave_mode(&state), WaveMode::Still);
    }

    #[test]
    fn waveform_batches_points_and_fades_at_the_handle() {
        #[derive(Default)]
        struct Samples {
            batches: usize,
            count: usize,
            crest_y: f64,
            last_sample: (f64, f64),
        }
        extern "C" fn append(context: *mut c_void, points: *const WavePoint, count: usize) {
            // SAFETY: the test passes a live Samples and the emitter supplies initialized points.
            let (samples, points) = unsafe {
                (
                    &mut *context.cast::<Samples>(),
                    core::slice::from_raw_parts(points, count),
                )
            };
            samples.batches += 1;
            samples.count += points.len();
            if let Some(crest) = points.iter().find(|point| point.x == 6.) {
                samples.crest_y = crest.y;
            }
            if let Some(last) = points.last() {
                samples.last_sample = (last.x, last.y);
            }
        }
        let mut state = State::default();
        assert!(mokagram_seek_widget_set_progress(&mut state, 1.));
        assert!(mokagram_seek_widget_set_expressive(&mut state, true, true));
        let mut samples = Samples::default();
        let paint = mokagram_seek_widget_wave(
            &state,
            256,
            29,
            &WaveMetrics {
                length: 24,
                amplitude: 3,
                sample: 2,
                gap: 6,
                handle: 4,
                handle_height: 18,
            },
            WaveSink {
                context: (&mut samples as *mut Samples).cast(),
                append,
            },
        );
        assert_eq!(samples.batches, 3);
        assert_eq!(samples.count, 129);
        assert_eq!(samples.last_sample, (256., 14.5));
        assert!((samples.crest_y - 16.45).abs() < 1e-12);
        assert_eq!((paint.inactive_from, paint.handle_x, paint.handle_y), (256., 254., 5.5));
    }
}
