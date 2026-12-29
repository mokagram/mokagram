const UNKNOWN: i64 = i64::MIN;

fn fully_received(received: i64, duration: i64) -> bool {
    duration != UNKNOWN && received == duration
}

// Ingest a decoder timestamp without changing the mixer playhead. The caller
// applies the pause decision before publishing any mixer position update.
#[unsafe(no_mangle)]
pub extern "C" fn mokagram_music_receive_timeline(
    received: &mut i64,
    position: i64,
    duration: i64,
    timestamp: i64,
    read_ahead: i64,
) -> bool {
    if timestamp == UNKNOWN {
        return false;
    }
    *received = if duration == UNKNOWN {
        timestamp
    } else {
        (*received).max(timestamp)
    };
    !fully_received(*received, duration)
        && mokagram_music_buffer_ready(position, *received, duration, read_ahead)
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_music_buffer_ready(
    position: i64,
    received: i64,
    duration: i64,
    amount: i64,
) -> bool {
    fully_received(received, duration)
        || (position != UNKNOWN && position.saturating_add(amount.min(duration)) <= received)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn read_ahead_fills_at_five_seconds_and_reopens_as_audio_plays() {
        let mut received = 2_000;
        assert!(!mokagram_music_receive_timeline(
            &mut received, 2_000, 20_000, 6_999, 5_000
        ));
        assert!(mokagram_music_receive_timeline(
            &mut received, 2_000, 20_000, 7_000, 5_000
        ));
        // A mixer update can't move the decoder frontier backwards. After
        // publishing the playhead, the reader no longer has 5s in reserve.
        assert!(mokagram_music_receive_timeline(
            &mut received, 2_000, 20_000, 2_001, 5_000
        ));
        assert_eq!(received, 7_000);
        assert!(!mokagram_music_buffer_ready(2_001, received, 20_000, 5_000));
    }

    #[test]
    fn full_input_can_play_the_tail_without_pausing_the_reader() {
        let mut received = 9_999;
        assert!(!mokagram_music_buffer_ready(9_000, received, 10_000, 3_000));
        assert!(!mokagram_music_receive_timeline(
            &mut received, 9_000, 10_000, 10_000, 5_000
        ));
        assert!(mokagram_music_buffer_ready(9_000, received, 10_000, 3_000));
    }

    #[test]
    fn underrun_clears_at_three_seconds_without_stopping_read_ahead() {
        let mut received = UNKNOWN;
        assert!(!mokagram_music_receive_timeline(
            &mut received, 13_000, 30_000, 15_999, 5_000
        ));
        assert!(!mokagram_music_buffer_ready(13_000, received, 30_000, 3_000));
        assert!(!mokagram_music_receive_timeline(
            &mut received, 13_000, 30_000, 16_000, 5_000
        ));
        assert!(mokagram_music_buffer_ready(13_000, received, 30_000, 3_000));
    }

    #[test]
    fn seek_packets_before_ready_do_not_create_a_playhead() {
        let mut received = UNKNOWN;
        for timestamp in [23_000, 22_000, UNKNOWN] {
            assert!(!mokagram_music_receive_timeline(
                &mut received, UNKNOWN, UNKNOWN, timestamp, 5_000
            ));
        }
        assert_eq!(received, 22_000);
        assert!(!mokagram_music_buffer_ready(UNKNOWN, received, 40_000, 3_000));
        assert!(!mokagram_music_buffer_ready(UNKNOWN, UNKNOWN, UNKNOWN, 3_000));
    }
}
