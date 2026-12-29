// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
use core::ffi::c_void;

#[repr(u8)]
pub enum DecodeStatus {
    Frame,
    Again,
    End,
    Failed,
}

#[repr(C)]
pub struct Decoded {
    position: i64,
    status: DecodeStatus,
}

#[repr(C)]
pub struct Decoder {
    context: *mut c_void,
    read: extern "C" fn(*mut c_void) -> Decoded,
    save_skipped: extern "C" fn(*mut c_void),
    activate: extern "C" fn(*mut c_void, bool) -> bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_music_decode_first(decoder: Decoder, position: i64, eof: bool) -> bool {
    loop {
        let frame = (decoder.read)(decoder.context);
        match frame.status {
            DecodeStatus::Frame if frame.position >= position => {
                return (decoder.activate)(decoder.context, false);
            }
            DecodeStatus::Frame => (decoder.save_skipped)(decoder.context),
            DecodeStatus::End => return (decoder.activate)(decoder.context, true),
            DecodeStatus::Again => return !eof,
            DecodeStatus::Failed => return false,
        }
    }
}

#[derive(Clone, Copy)]
#[repr(u8)]
pub enum PauseAction {
    None,
    Store,
    Start,
    Apply,
}

#[repr(C)]
pub struct PauseTransition {
    action: PauseAction,
    paused: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_music_pause_transition(
    paused: bool,
    by_user: bool,
    buffering: bool,
    ready: bool,
    started: bool,
) -> PauseTransition {
    let next = by_user || buffering;
    let action = if paused == next {
        PauseAction::None
    } else if !next && ready {
        PauseAction::Start
    } else if started {
        PauseAction::Apply
    } else {
        PauseAction::Store
    };
    PauseTransition {
        action,
        paused: next,
    }
}

#[repr(C)]
pub struct SeekStart {
    position: i64,
    previous_received: i64,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_music_seek_start(
    requested: i64,
    previous_start: i64,
    received: i64,
    same_mode: bool,
    seekable: bool,
) -> SeekStart {
    SeekStart {
        position: if seekable { requested } else { 0 },
        previous_received: if same_mode && requested >= previous_start && requested < received {
            received
        } else {
            i64::MIN
        },
    }
}

#[derive(Clone, Copy)]
#[repr(u8)]
pub enum MixerState {
    Stopped = 0x01,
    StoppedAtEnd = 0x02,
    StoppedAtError = 0x03,
    StoppedAtStart = 0x04,
    Starting = 0x08,
    Playing = 0x10,
    Stopping = 0x18,
    Pausing = 0x20,
    Paused = 0x28,
    PausedAtEnd = 0x30,
    Resuming = 0x38,
}

#[repr(u8)]
pub enum MixerUpdateAction {
    Ignore,
    End,
    Error,
    Position,
}

#[repr(C)]
pub struct MixerUpdate {
    position: i64,
    action: MixerUpdateAction,
    waiting: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_music_mixer_update(
    state: MixerState,
    waiting: bool,
    samples: i64,
    frequency: i32,
    duration: i64,
) -> MixerUpdate {
    use MixerState::*;
    let action = match state {
        Stopped | StoppedAtEnd | PausedAtEnd => MixerUpdateAction::End,
        StoppedAtError | StoppedAtStart => MixerUpdateAction::Error,
        Paused => MixerUpdateAction::Ignore,
        Starting | Playing | Stopping | Pausing | Resuming => {
            let frequency = i64::from(frequency);
            let position = samples
                .saturating_mul(1000)
                .saturating_add(frequency / 2)
                .checked_div(frequency)
                .unwrap_or_default();
            return MixerUpdate {
                position: position.max(0).min(duration - 1),
                action: MixerUpdateAction::Position,
                waiting,
            };
        }
    };
    MixerUpdate {
        position: 0,
        action,
        waiting: false,
    }
}

#[repr(u8)]
pub enum MixerSetup {
    Keep,
    ResetFade,
    Attach,
}

#[repr(C)]
pub struct MixerTransport {
    state: MixerState,
    setup: MixerSetup,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_music_mixer_pause(state: MixerState, fast: bool) -> MixerTransport {
    use MixerState::*;
    let next = if fast { Paused } else { Pausing };
    let (state, setup) = match state {
        Starting | Resuming | Playing => (next, MixerSetup::ResetFade),
        Pausing | Stopping => (next, MixerSetup::Keep),
        _ => (state, MixerSetup::Keep),
    };
    MixerTransport { state, setup }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_music_mixer_resume(state: MixerState, fast: bool) -> MixerTransport {
    use MixerState::*;
    let next = if fast { Playing } else { Resuming };
    let (state, setup) = match state {
        Paused => (next, MixerSetup::ResetFade),
        Pausing | PausedAtEnd => (next, MixerSetup::Attach),
        _ => (state, MixerSetup::Keep),
    };
    MixerTransport { state, setup }
}

#[repr(u8)]
pub enum OutputStep {
    CheckDevice,
    SetGain,
    SetOffset,
    Play,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_music_resume_output(
    stopped: bool,
    context: *const c_void,
    apply: extern "C" fn(*const c_void, OutputStep) -> bool,
) -> bool {
    use OutputStep::*;
    (!stopped || apply(context, CheckDevice))
        && apply(context, SetGain)
        && (!stopped || apply(context, SetOffset))
        && apply(context, Play)
}

#[repr(u8)]
pub enum MixerStop {
    Keep,
    Fade,
    ResetFade,
    StopNow,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_music_mixer_stop(state: MixerState) -> MixerStop {
    use MixerState::*;
    match state {
        Starting | Resuming | Playing => MixerStop::ResetFade,
        Pausing => MixerStop::Fade,
        Paused | PausedAtEnd => MixerStop::StopNow,
        _ => MixerStop::Keep,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    struct Frames {
        packets: std::vec::IntoIter<Decoded>,
        skipped: bool,
        activated: Option<bool>,
    }

    impl Frames {
        fn new(packets: Vec<Decoded>) -> Self {
            Self {
                packets: packets.into_iter(),
                skipped: false,
                activated: None,
            }
        }

        fn decode(&mut self, requested: i64, eof: bool) -> bool {
            extern "C" fn read(context: *mut c_void) -> Decoded {
                // SAFETY: decode below keeps the same exclusive Frames borrow
                // alive while Rust invokes these callbacks synchronously.
                let frames = unsafe { &mut *context.cast::<Frames>() };
                frames.packets.next().unwrap_or(Decoded {
                    position: 0,
                    status: DecodeStatus::Failed,
                })
            }
            extern "C" fn skip(context: *mut c_void) {
                // SAFETY: same synchronous Frames borrow as in read.
                unsafe { &mut *context.cast::<Frames>() }.skipped = true;
            }
            extern "C" fn activate(context: *mut c_void, last: bool) -> bool {
                // SAFETY: same synchronous Frames borrow as in read.
                let frames = unsafe { &mut *context.cast::<Frames>() };
                if last && !frames.skipped {
                    return false;
                }
                frames.activated = Some(last);
                true
            }
            mokagram_music_decode_first(
                Decoder {
                    context: (self as *mut Self).cast(),
                    read,
                    save_skipped: skip,
                    activate,
                },
                requested,
                eof,
            )
        }
    }

    #[test]
    fn seek_skips_earlier_frames_and_uses_the_tail_only_past_eof() {
        let early_frame = || Decoded {
            position: 1_900,
            status: DecodeStatus::Frame,
        };
        let mut exact = Frames::new(vec![
            early_frame(),
            Decoded {
                position: 2_000,
                status: DecodeStatus::Frame,
            },
        ]);
        assert!(exact.decode(2_000, false));
        assert!(exact.skipped);
        assert_eq!(exact.activated, Some(false));

        let eof = || Decoded {
            position: 0,
            status: DecodeStatus::End,
        };
        let mut tail = Frames::new(vec![early_frame(), eof()]);
        assert!(tail.decode(2_000, true));
        assert_eq!(tail.activated, Some(true));
        assert!(!Frames::new(vec![eof()]).decode(2_000, true));
    }

    #[test]
    fn decoder_can_wait_for_more_packets_but_not_after_eof() {
        for eof in [false, true] {
            let mut frames = Frames::new(vec![Decoded {
                position: 0,
                status: DecodeStatus::Again,
            }]);
            assert_eq!(frames.decode(0, eof), !eof);
            assert_eq!(frames.activated, None);
        }
    }

    #[test]
    fn range_refill_does_not_resume_a_user_paused_track() {
        let still_paused = mokagram_music_pause_transition(true, true, false, false, true);
        assert!(matches!(still_paused.action, PauseAction::None));
        let start = mokagram_music_pause_transition(true, false, false, true, false);
        assert!(matches!(start.action, PauseAction::Start) && !start.paused);
        let wait = mokagram_music_pause_transition(false, false, true, false, false);
        assert!(matches!(wait.action, PauseAction::Store) && wait.paused);
    }

    #[test]
    fn resume_does_not_touch_a_disconnected_or_failed_audio_source() {
        struct Output {
            trace: std::cell::RefCell<Vec<u8>>,
            fail: Option<u8>,
        }
        extern "C" fn apply(context: *const c_void, step: OutputStep) -> bool {
            // SAFETY: the test passes a borrowed Output with interior mutability,
            // and resume calls apply only before it returns.
            let output = unsafe { &*context.cast::<Output>() };
            let step = step as u8;
            output.trace.borrow_mut().push(step);
            output.fail != Some(step)
        }
        for (stopped, fail, expected) in [
            (true, None, &[0, 1, 2, 3][..]),
            (false, None, &[1, 3][..]),
            (true, Some(0), &[0][..]),
            (true, Some(2), &[0, 1, 2][..]),
        ] {
            let output = Output {
                trace: std::cell::RefCell::new(Vec::new()),
                fail,
            };
            assert_eq!(
                mokagram_music_resume_output(stopped, (&raw const output).cast(), apply),
                fail.is_none()
            );
            assert_eq!(output.trace.into_inner(), expected);
        }
    }
}
