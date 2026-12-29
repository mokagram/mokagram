// This file is part of mokaGram, https://github.com/mokagram/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
use core::ffi::c_void;

type EmitStamp = extern "C" fn(*mut c_void, i64, usize, usize);

fn digit(value: u16) -> Option<i64> {
    (u16::from(b'0')..=u16::from(b'9'))
        .contains(&value)
        .then(|| i64::from(value - u16::from(b'0')))
}

fn numbers(line: &[u16], position: &mut usize) -> Option<i64> {
    let start = *position;
    let mut value = Some(0_i64);
    while let Some(d) = line.get(*position).copied().and_then(digit) {
        value = value.and_then(|n| n.checked_mul(10)?.checked_add(d));
        *position += 1;
    }
    // QString::toLongLong returns zero when the captured value does not fit.
    (*position > start).then_some(value.unwrap_or(0))
}

fn stamp(line: &[u16], start: usize) -> Option<(usize, Option<i64>)> {
    let mut position = start + 1;
    let minutes = numbers(line, &mut position)?;
    if line.get(position) != Some(&u16::from(b':')) {
        return None;
    }
    position += 1;
    let seconds = numbers(line, &mut position)?;
    let mut ms = 0;
    if matches!(line.get(position).copied(), Some(b) if b == u16::from(b'.') || b == u16::from(b':')) {
        position += 1;
        let mut place = 100;
        let start = position;
        while let Some(d) = line.get(position).copied().and_then(digit) {
            ms += d * place;
            place /= 10;
            position += 1;
        }
        if position == start {
            return None;
        }
    }
    if line.get(position) != Some(&u16::from(b']')) {
        return None;
    }
    Some((
        position + 1,
        minutes
            .checked_mul(60_000)
            .and_then(|min| min.checked_add(seconds.checked_mul(1_000)?))
            .and_then(|whole| whole.checked_add(ms)),
    ))
}

fn stamps(line: &[u16]) -> impl Iterator<Item = (usize, i64)> + '_ {
    let mut next = 0;
    core::iter::from_fn(move || {
        while let Some(&value) = line.get(next) {
            let start = next;
            next += 1;
            if value != u16::from(b'[') {
                continue;
            }
            if let Some((end, time)) = stamp(line, start) {
                next = end;
                if let Some(time) = time {
                    return Some((end, time));
                }
            }
        }
        None
    })
}

fn scan_lrc(input: &[u16], mut emit: impl FnMut(i64, usize, usize)) -> bool {
    // The fallback's UTF-mode regex must decide how to handle an invalid line.
    // Validate before emitting anything so the host can retry without duplicates.
    if char::decode_utf16(input.iter().copied()).any(|unit| unit.is_err()) {
        return false;
    }
    let mut start = 0;
    for line in input.split(|&unit| unit == u16::from(b'\n')) {
        let mut matches = stamps(line);
        if let Some((first_end, first_time)) = matches.next() {
            if let Some((mut last_end, second_time)) = matches.next() {
                // Repeated verses usually reuse one line at only a few
                // timestamps. Retain the times while finding its text span.
                let mut times = [0; 8];
                times[0] = first_time;
                times[1] = second_time;
                let mut count = 2;
                for (end, time) in matches {
                    if let Some(slot) = times.get_mut(count) {
                        *slot = time;
                    }
                    count += 1;
                    last_end = end;
                }
                let from = start + last_end;
                let to = start + line.len();
                if let Some(cached) = times.get(..count) {
                    for &time in cached {
                        emit(time, from, to);
                    }
                } else {
                    // Large repeated groups still use bounded scratch.
                    for (_, time) in stamps(crate::ffi_get(line, ..last_end)) {
                        emit(time, from, to);
                    }
                }
            } else {
                emit(first_time, start + first_end, start + line.len());
            }
        }
        start += line.len() + 1;
    }
    true
}

/// The nonempty input must be an aligned readable slice for the call's duration.
/// Callback offsets are UTF-16 code-unit offsets, with an exclusive end.
/// The callback must not mutate or release the input or unwind through Rust.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_rust_scan_lrc(
    input: *const u16,
    size: usize,
    context: *mut c_void,
    emit: EmitStamp,
) -> bool {
    if size == 0 {
        return true;
    }
    if input.is_null() || !input.is_aligned() || size > isize::MAX as usize / 2 {
        return false;
    }
    // SAFETY: the C++ caller owns this immutable QString for the synchronous call.
    let input = unsafe { core::slice::from_raw_parts(input, size) };
    scan_lrc(input, |time, from, to| emit(context, time, from, to))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn scan(text: &str) -> Vec<(i64, String)> {
        let input: Vec<_> = text.encode_utf16().collect();
        let mut result = Vec::new();
        assert!(scan_lrc(&input, |ms, from, to| {
            result.push((ms, String::from_utf16(&input[from..to]).unwrap()));
        }));
        result
    }

    #[test]
    fn stamps_and_utf16_spans() {
        assert_eq!(
            scan("📻[1:02.3][00:01:0549]  ё🎵歌\r\n[0:00]\n[1:66.12]  line"),
            vec![
                (62_300, "  ё🎵歌\r".into()),
                (1_054, "  ё🎵歌\r".into()),
                (0, "".into()),
                (126_120, "  line".into()),
            ],
        );
    }

    #[test]
    fn misses_malformed_and_non_ascii_stamps_but_finds_later_stamps() {
        assert_eq!(
            scan("[ar:Artist]\n[１:02] [0:١] [0:03.] [[00:02] x [00:01] x"),
            vec![(2_000, " x".into()), (1_000, " x".into())],
        );
    }

    #[test]
    fn keeps_equal_time_order_and_ignores_metadata_only_lines() {
        assert_eq!(
            scan("[0:01][0:01][ti:Title]\n[ti:Other]\n[0:01] t\n"),
            vec![(1_000, "[ti:Title]".into()), (1_000, "[ti:Title]".into()), (1_000, " t".into())],
        );
    }

    #[test]
    fn checks_timestamp_arithmetic() {
        assert_eq!(
            scan("[9223372036854775807:00] a\n[0:9223372036854775807] b\n[9223372036854775808:01] c\n[0:00.0012] d"),
            vec![(1_000, " c".into()), (1, " d".into())],
        );
    }

    #[test]
    fn large_groups_keep_all_timestamps_in_order() {
        let line = (1..=12).fold(String::new(), |line, second| line + &format!("[0:{second}]")) + " test";
        let result = scan(&line);
        assert_eq!(
            result,
            (1..=12).map(|second| (second * 1_000, " test".into())).collect::<Vec<_>>(),
        );
    }

    #[test]
    fn invalid_utf16_falls_back_without_partial_output() {
        let mut input: Vec<_> = "[0:00] valid first line\n".encode_utf16().collect();
        input.push(0xd800);
        assert!(!scan_lrc(&input, |_, _, _| panic!("should not emit")));
    }
}
