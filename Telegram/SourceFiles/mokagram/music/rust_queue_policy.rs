// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.

#[repr(C)]
#[derive(Clone, Copy)]
pub struct State {
    count: i32,
    current: i32,
    radio: bool,
    radio_exhausted: bool,
    stream: bool,
    repeat_one: bool,
    repeat_all: bool,
    shuffle: bool,
}

#[repr(i32)]
#[derive(Debug, PartialEq, Eq)]
enum Action {
    None,
    Play,
    PlaySkippingUnavailable,
    Refill,
    StartStream,
}

#[repr(C)]
#[derive(Debug, PartialEq, Eq)]
pub struct Advance {
    action: Action,
    index: i32,
}

impl Advance {
    const NONE: Self = Self::new(Action::None, -1);
    const REFILL: Self = Self::new(Action::Refill, -1);
    const START_STREAM: Self = Self::new(Action::StartStream, -1);

    const fn new(action: Action, index: i32) -> Self {
        Self { action, index }
    }

    const fn play(index: i32) -> Self {
        Self::new(Action::Play, index)
    }

    const fn play_skipping_unavailable(index: i32) -> Self {
        Self::new(Action::PlaySkippingUnavailable, index)
    }
}

#[repr(C)]
pub struct Runtime {
    playback_generation: u64,
    stream_generation: u64,
    radio_generation: u64,
    index: i32,
    custom: bool,
    recorded: bool,
    stream: bool,
    refilling: bool,
    waiting: bool,
}

#[repr(C)]
#[derive(Clone, Copy)]
pub struct StreamRequest {
    generation: u64,
}

#[repr(C)]
#[derive(Clone, Copy)]
pub struct RadioRequest {
    generation: u64,
    playback_generation: u64,
}

#[repr(C)]
#[derive(Default)]
pub struct RadioRuntime {
    exhausted: bool,
    loading: bool,
}

#[repr(i32)]
#[derive(Debug, PartialEq, Eq)]
pub enum RadioRefill {
    Idle,
    Fetch,
    Exhausted,
}

type Setting = extern "C" fn() -> bool;
type RandomIndex = extern "C" fn(i32) -> i32;

#[cfg(test)]
impl Default for Runtime {
    fn default() -> Self {
        Self {
            playback_generation: 0,
            stream_generation: 1,
            radio_generation: 0,
            index: -1,
            custom: false,
            recorded: true,
            stream: false,
            refilling: false,
            waiting: false,
        }
    }
}

impl Runtime {
    fn replace_stream(&mut self, stream: bool) {
        self.stream = stream;
        self.waiting = false;
        mokagram_queue_invalidate_stream(self);
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_reset_session(runtime: &mut Runtime) {
    mokagram_queue_begin_playback_request(runtime);
    mokagram_queue_replace_tracks(runtime, false);
    runtime.index = -1;
    runtime.recorded = true;
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_replace_tracks(runtime: &mut Runtime, stream: bool) {
    mokagram_queue_cancel_radio_request(runtime);
    runtime.replace_stream(stream);
    runtime.custom = false;
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_set_custom(runtime: &mut Runtime, custom: bool) {
    runtime.custom = custom;
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_begin_playback_request(runtime: &mut Runtime) -> u64 {
    runtime.playback_generation = runtime.playback_generation.wrapping_add(1);
    runtime.playback_generation
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_select_track(
    runtime: &mut Runtime,
    index: i32,
    provider_changed: bool,
) -> u64 {
    if provider_changed {
        mokagram_queue_invalidate_stream(runtime);
    }
    runtime.waiting = false;
    runtime.index = index;
    mokagram_queue_begin_playback_request(runtime)
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_playback_started(runtime: &mut Runtime, record_listen: bool) {
    runtime.recorded = !record_listen;
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_record_listen(runtime: &mut Runtime, has_track: bool) -> bool {
    has_track && !core::mem::replace(&mut runtime.recorded, true)
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_begin_radio_request(runtime: &mut Runtime) -> RadioRequest {
    mokagram_queue_cancel_radio_request(runtime);
    RadioRequest {
        generation: runtime.radio_generation,
        playback_generation: runtime.playback_generation,
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_valid_radio_request(
    runtime: &Runtime,
    request: RadioRequest,
) -> bool {
    request.generation == runtime.radio_generation
        && request.playback_generation == runtime.playback_generation
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_cancel_radio_request(runtime: &mut Runtime) {
    runtime.radio_generation = runtime.radio_generation.wrapping_add(1);
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_commit_radio(runtime: &mut Runtime) {
    mokagram_queue_begin_playback_request(runtime);
    mokagram_queue_replace_tracks(runtime, false);
    runtime.index = 0;
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_accept_radio_page(
    radio: &mut RadioRuntime,
    exhausted: bool,
    empty: bool,
    pages_left: i32,
) -> bool {
    radio.exhausted = exhausted;
    empty && !exhausted && pages_left > 1
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_begin_radio_refill(
    runtime: &mut Runtime,
    radio: &mut RadioRuntime,
) -> RadioRefill {
    if radio.loading {
        RadioRefill::Idle
    } else if radio.exhausted {
        if mokagram_queue_take_waiting(runtime) {
            RadioRefill::Exhausted
        } else {
            RadioRefill::Idle
        }
    } else {
        radio.loading = true;
        RadioRefill::Fetch
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_finish_radio_refill(radio: &mut RadioRuntime) {
    radio.loading = false;
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_invalidate_stream(runtime: &mut Runtime) {
    // Zero is reserved for a refill that did not start.
    runtime.stream_generation = runtime.stream_generation.wrapping_add(1).max(1);
    runtime.refilling = false;
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_wait_for_refill(runtime: &mut Runtime, start_stream: bool) {
    runtime.stream |= start_stream;
    runtime.waiting = true;
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_begin_stream_refill(
    runtime: &mut Runtime,
    enabled: Setting,
) -> StreamRequest {
    let generation = if runtime.stream && !runtime.refilling && enabled() {
        runtime.refilling = true;
        runtime.stream_generation
    } else {
        0
    };
    StreamRequest { generation }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_keep_video_refill(
    runtime: &mut Runtime,
    request: StreamRequest,
    enabled: Setting,
) -> bool {
    if request.generation != runtime.stream_generation {
        return false;
    }
    if enabled() {
        return true;
    }
    runtime.refilling = false;
    runtime.waiting = false;
    false
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_finish_stream_refill(
    runtime: &mut Runtime,
    request: StreamRequest,
) -> bool {
    if request.generation != runtime.stream_generation {
        return false;
    }
    runtime.refilling = false;
    true
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_take_waiting(runtime: &mut Runtime) -> bool {
    core::mem::take(&mut runtime.waiting)
}

impl State {
    fn following(self) -> Option<i32> {
        let next = self.current.checked_add(1)?;
        (next < self.count).then_some(next)
    }

    fn shuffled(self, random_index: RandomIndex) -> Advance {
        // Keep the original count and rejection loop so the C++ RNG consumes
        // exactly the same draws, including a draw of the current row.
        loop {
            let index = random_index(self.count);
            if index != self.current {
                return Advance::play(index);
            }
        }
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_next_available(state: State, stream_enabled: Setting) -> bool {
    state.count != 0
        && (state.following().is_some()
            || if state.radio {
                !state.radio_exhausted
            } else {
                (state.stream && stream_enabled()) || state.repeat_all || state.shuffle
            })
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_previous_available(state: State) -> bool {
    state.count != 0 && (state.current > 0 || (!state.radio && state.repeat_all))
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_step(
    state: State,
    delta: i32,
    stream_enabled: Setting,
    random_index: RandomIndex,
) -> Advance {
    if state.count == 0 {
        return Advance::NONE;
    }
    let target = i64::from(state.current) + i64::from(delta);
    let count = i64::from(state.count);
    if delta > 0 && (state.radio || (state.stream && stream_enabled())) {
        if target >= count {
            Advance::REFILL
        } else {
            Advance::play(target as i32)
        }
    } else if delta > 0 && state.shuffle && state.count > 1 {
        state.shuffled(random_index)
    } else if target >= count {
        Advance::play(0)
    } else if target < 0 {
        if state.radio {
            Advance::NONE
        } else {
            Advance::play(state.count - 1)
        }
    } else {
        Advance::play(target as i32)
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_eof(
    state: State,
    autoplay_enabled: Setting,
    stream_enabled: Setting,
    random_index: RandomIndex,
) -> Advance {
    if state.repeat_one {
        Advance::play(state.current)
    } else if !autoplay_enabled() {
        Advance::NONE
    } else if state.radio || state.stream {
        // EOF honors the existing stream even if its setting is now disabled.
        state.following().map_or(Advance::REFILL, Advance::play_skipping_unavailable)
    } else if state.shuffle && state.count > 1 {
        state.shuffled(random_index)
    } else if let Some(index) = state.following() {
        Advance::play_skipping_unavailable(index)
    } else if state.repeat_all && state.count > 0 {
        Advance::play(0)
    } else if stream_enabled() {
        Advance::START_STREAM
    } else {
        Advance::NONE
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_move(
    runtime: &mut Runtime,
    count: i32,
    index: i32,
    delta: i32,
) -> i32 {
    let Some(target) = index.checked_add(delta) else {
        return -1;
    };
    if !(0..count).contains(&index) || !(0..count).contains(&target) {
        return -1;
    }
    let current = runtime.index;
    runtime.index = if current == index {
        target
    } else if index < current && current <= target {
        current - 1
    } else if target <= current && current < index {
        current + 1
    } else {
        current
    };
    runtime.custom = true;
    target
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_queue_remove(runtime: &mut Runtime, count: i32, index: i32) -> i32 {
    if !(0..count).contains(&index) {
        return -1;
    }
    runtime.index = match runtime.index.cmp(&index) {
        core::cmp::Ordering::Greater => runtime.index - 1,
        core::cmp::Ordering::Equal => -1,
        core::cmp::Ordering::Less => runtime.index,
    };
    runtime.custom = true;
    index
}

#[cfg(test)]
mod tests {
    use super::*;
    use core::sync::atomic::{AtomicI32, Ordering};

    const SEQUENTIAL: State = State {
        count: 3,
        current: 0,
        radio: false,
        radio_exhausted: false,
        stream: false,
        repeat_one: false,
        repeat_all: false,
        shuffle: false,
    };

    extern "C" fn enabled() -> bool { true }
    extern "C" fn disabled() -> bool { false }
    extern "C" fn unused_random(_: i32) -> i32 { -1 }

    #[test]
    fn eof_autoplay_and_repeat_are_not_manual_step_rules() {
        assert_eq!(mokagram_queue_eof(SEQUENTIAL, enabled, disabled, unused_random), Advance::play_skipping_unavailable(1));
        assert_eq!(mokagram_queue_eof(SEQUENTIAL, disabled, enabled, unused_random), Advance::NONE);
        let repeat = State { repeat_one: true, ..SEQUENTIAL };
        assert_eq!(mokagram_queue_eof(repeat, disabled, enabled, unused_random), Advance::play(0));
        assert_eq!(mokagram_queue_step(repeat, 1, disabled, unused_random), Advance::play(1));
        let end = State { current: 2, ..SEQUENTIAL };
        assert_eq!(mokagram_queue_eof(end, enabled, enabled, unused_random), Advance::START_STREAM);
        assert_eq!(mokagram_queue_step(end, 1, enabled, unused_random), Advance::play(0));
    }

    #[test]
    fn radio_availability_gates_ui_but_not_refill_decisions() {
        let end = State { current: 2, radio: true, radio_exhausted: true, repeat_all: true, shuffle: true, ..SEQUENTIAL };
        assert!(!mokagram_queue_next_available(end, enabled));
        assert!(mokagram_queue_next_available(State { radio_exhausted: false, ..end }, disabled));
        assert_eq!(mokagram_queue_eof(end, enabled, disabled, unused_random), Advance::REFILL);
        assert_eq!(mokagram_queue_eof(end, disabled, enabled, unused_random), Advance::NONE);
        assert_eq!(mokagram_queue_step(end, 1, disabled, unused_random), Advance::REFILL);
        let start = State { current: 0, ..end };
        assert!(!mokagram_queue_previous_available(start));
        assert!(mokagram_queue_next_available(start, disabled));
        assert_eq!(mokagram_queue_step(start, -1, disabled, unused_random), Advance::NONE);
        assert_eq!(mokagram_queue_step(start, 1, disabled, unused_random), Advance::play(1));
        assert_eq!(mokagram_queue_eof(start, enabled, disabled, unused_random), Advance::play_skipping_unavailable(1));
    }

    #[test]
    fn disabled_stream_wraps_manually_but_eof_requests_refill() {
        let end = State { current: 2, stream: true, ..SEQUENTIAL };
        assert!(!mokagram_queue_next_available(end, disabled));
        assert!(mokagram_queue_next_available(end, enabled));
        assert_eq!(mokagram_queue_step(end, 1, disabled, unused_random), Advance::play(0));
        assert_eq!(mokagram_queue_eof(end, enabled, disabled, unused_random), Advance::REFILL);
    }

    #[test]
    fn shuffle_rejects_current_without_changing_rng_range() {
        static DRAWS: AtomicI32 = AtomicI32::new(0);
        static COUNT_SUM: AtomicI32 = AtomicI32::new(0);
        extern "C" fn draw(count: i32) -> i32 {
            COUNT_SUM.fetch_add(count, Ordering::Relaxed);
            match DRAWS.fetch_add(1, Ordering::Relaxed) {
                0 | 1 => 1,
                _ => 2,
            }
        }
        let state = State { current: 1, shuffle: true, ..SEQUENTIAL };
        assert_eq!(mokagram_queue_eof(state, disabled, enabled, draw), Advance::NONE);
        assert_eq!(mokagram_queue_step(state, -1, enabled, draw), Advance::play(0));
        assert_eq!(DRAWS.load(Ordering::Relaxed), 0);
        assert_eq!(mokagram_queue_eof(state, enabled, disabled, draw), Advance::play(2));
        assert_eq!(DRAWS.load(Ordering::Relaxed), 3);
        assert_eq!(COUNT_SUM.load(Ordering::Relaxed), 9);
    }

    #[test]
    fn edits_follow_the_active_row_or_clear_it_when_removed() {
        let mut runtime = Runtime { index: 2, ..Runtime::default() };
        assert_eq!(mokagram_queue_move(&mut runtime, 4, 0, -1), -1);
        assert_eq!(runtime.index, 2);
        assert!(!runtime.custom);
        assert_eq!(mokagram_queue_move(&mut runtime, 4, 0, 2), 2);
        assert_eq!(runtime.index, 1);
        assert_eq!(mokagram_queue_move(&mut runtime, 4, 3, -2), 1);
        assert_eq!(runtime.index, 2);
        assert_eq!(mokagram_queue_move(&mut runtime, 4, 2, -2), 0);
        assert_eq!(runtime.index, 0);
        assert_eq!(mokagram_queue_remove(&mut runtime, 4, 4), -1);
        assert_eq!(mokagram_queue_remove(&mut runtime, 4, 3), 3);
        assert_eq!(runtime.index, 0);
        mokagram_queue_select_track(&mut runtime, 2, false);
        assert_eq!(mokagram_queue_remove(&mut runtime, 4, 1), 1);
        assert_eq!(runtime.index, 1);
        assert_eq!(mokagram_queue_remove(&mut runtime, 3, 1), 1);
        assert_eq!(runtime.index, -1);
        assert!(runtime.custom);
    }

    #[test]
    fn playback_changes_supersede_pending_radio_but_keep_same_provider_refill() {
        let mut runtime = Runtime::default();
        mokagram_queue_wait_for_refill(&mut runtime, true);
        let refill = mokagram_queue_begin_stream_refill(&mut runtime, enabled);
        let old = mokagram_queue_begin_radio_request(&mut runtime);
        let pending = mokagram_queue_begin_radio_request(&mut runtime);
        assert!(!mokagram_queue_valid_radio_request(&runtime, old));
        assert!(mokagram_queue_valid_radio_request(&runtime, pending));
        let playback = mokagram_queue_begin_playback_request(&mut runtime);
        assert!(!mokagram_queue_valid_radio_request(&runtime, pending));
        let pending = mokagram_queue_begin_radio_request(&mut runtime);
        assert_ne!(mokagram_queue_select_track(&mut runtime, 1, false), playback);
        assert!(!mokagram_queue_valid_radio_request(&runtime, pending));
        assert!(mokagram_queue_finish_stream_refill(&mut runtime, refill));
        assert!(!mokagram_queue_take_waiting(&mut runtime));
    }

    #[test]
    fn stale_and_disabled_video_refills_do_not_disrupt_a_replacement() {
        let mut runtime = Runtime::default();
        mokagram_queue_wait_for_refill(&mut runtime, true);
        let stale = mokagram_queue_begin_stream_refill(&mut runtime, enabled);
        mokagram_queue_select_track(&mut runtime, 1, true);
        mokagram_queue_wait_for_refill(&mut runtime, false);
        let current = mokagram_queue_begin_stream_refill(&mut runtime, enabled);
        assert!(!mokagram_queue_keep_video_refill(&mut runtime, stale, disabled));
        assert!(!mokagram_queue_finish_stream_refill(&mut runtime, stale));
        assert_eq!(mokagram_queue_begin_stream_refill(&mut runtime, enabled).generation, 0);
        assert!(!mokagram_queue_keep_video_refill(&mut runtime, current, disabled));
        assert!(!mokagram_queue_take_waiting(&mut runtime));
        assert_ne!(mokagram_queue_begin_stream_refill(&mut runtime, enabled).generation, 0);
    }

    #[test]
    fn radio_exhaustion_consumes_wait_only_after_loading_finishes() {
        let mut runtime = Runtime::default();
        let mut radio = RadioRuntime::default();
        assert_eq!(mokagram_queue_begin_radio_refill(&mut runtime, &mut radio), RadioRefill::Fetch);
        mokagram_queue_wait_for_refill(&mut runtime, false);
        assert!(!mokagram_queue_accept_radio_page(&mut radio, true, true, 4));
        assert_eq!(mokagram_queue_begin_radio_refill(&mut runtime, &mut radio), RadioRefill::Idle);
        mokagram_queue_finish_radio_refill(&mut radio);
        assert_eq!(mokagram_queue_begin_radio_refill(&mut runtime, &mut radio), RadioRefill::Exhausted);
        assert_eq!(mokagram_queue_begin_radio_refill(&mut runtime, &mut radio), RadioRefill::Idle);
    }

    #[test]
    fn session_reset_discards_queue_control_and_invalidates_in_flight_work() {
        let mut runtime = Runtime::default();
        let playback = mokagram_queue_select_track(&mut runtime, 2, false);
        mokagram_queue_playback_started(&mut runtime, true);
        mokagram_queue_set_custom(&mut runtime, true);
        mokagram_queue_wait_for_refill(&mut runtime, true);
        let pending = mokagram_queue_begin_radio_request(&mut runtime);
        let refill = mokagram_queue_begin_stream_refill(&mut runtime, enabled);
        mokagram_queue_reset_session(&mut runtime);
        assert_ne!(runtime.playback_generation, playback);
        assert_eq!(runtime.index, -1);
        assert!(!runtime.custom);
        assert!(!mokagram_queue_record_listen(&mut runtime, true));
        assert!(!mokagram_queue_take_waiting(&mut runtime));
        assert!(!mokagram_queue_valid_radio_request(&runtime, pending));
        assert!(!mokagram_queue_finish_stream_refill(&mut runtime, refill));
        assert_eq!(mokagram_queue_begin_stream_refill(&mut runtime, enabled).generation, 0);
    }
}
