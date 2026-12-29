// This file is part of mokaGram, https://github.com/mokagram/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.

use crate::{ffi_get, ffi_get_mut};
use core::{ffi::c_int, mem::MaybeUninit, slice};

#[repr(C)]
pub struct RustLyricToken {
    id: c_int,
    from: c_int,
    to: c_int,
    weight: c_int,
}

#[repr(C)]
pub struct RustHeardLyricToken {
    id: c_int,
    word: c_int,
}

#[repr(u8)]
#[derive(Clone, Copy)]
enum Step {
    Up,
    Left,
    Match,
}

const MAX_TOKENS: i64 = 4096;
const WEIGHT_UNIT: i64 = MAX_TOKENS * MAX_TOKENS * MAX_TOKENS + 1;
const MEMBERSHIP_WORDS: usize = 128;

fn membership_slot(id: c_int) -> (usize, u64) {
    // IDs are normally dense. Collisions can only cause an unnecessary DP row,
    // never a missed match, even for an arbitrary signed ID from the caller.
    let index = id as usize & (MEMBERSHIP_WORDS * u64::BITS as usize - 1);
    (index / u64::BITS as usize, 1 << (index % u64::BITS as usize))
}

/// # Safety
/// Both counts must be 1..=4096. All buffers must be valid and disjoint:
/// `source` and `heard` contain the indicated number of initialized tokens;
/// `path` has `source_count * heard_count` bytes and need not be initialized;
/// `scores` has `heard_count` zeroes; `matches` has `source_count` entries of -1.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_rust_lyrics_find_matches(
    source: *const RustLyricToken,
    source_count: usize,
    heard: *const RustHeardLyricToken,
    heard_count: usize,
    path: *mut u8,
    scores: *mut i64,
    matches: *mut c_int,
) {
    let (n, m) = (source_count, heard_count);
    if n == 0 || m == 0 {
        return;
    }
    // SAFETY: The caller supplies valid disjoint buffers with these lengths.
    // MaybeUninit allows writing the one-byte steps without a zero-fill.
    let (source, heard, path, scores, matches) = unsafe {
        (
            slice::from_raw_parts(source, n),
            slice::from_raw_parts(heard, m),
            slice::from_raw_parts_mut(path.cast::<MaybeUninit<Step>>(), n * m),
            slice::from_raw_parts_mut(scores, m),
            slice::from_raw_parts_mut(matches, n),
        )
    };

    let mut heard_ids = [0_u64; MEMBERSHIP_WORDS];
    for token in heard {
        let (word, mask) = membership_slot(token.id);
        *ffi_get_mut(&mut heard_ids, word) |= mask;
    }

    // Weighted longest common subsequence. The distance penalty prefers
    // similar relative positions so repeated lyrics align to the right verse.
    for (i, (token, steps)) in source.iter().zip(path.chunks_exact_mut(m)).enumerate() {
        let (word, mask) = membership_slot(token.id);
        if *ffi_get(&heard_ids, word) & mask == 0 {
            // No match is possible and the previous row's scores never go
            // down moving right. The original loop chooses Up on every tie.
            steps.fill(MaybeUninit::new(Step::Up));
            continue;
        }
        let mut diagonal = 0;
        let mut left = 0;
        let weighted = i64::from(token.weight) * WEIGHT_UNIT;
        for (j, ((heard_token, score), step)) in heard
            .iter()
            .zip(scores.iter_mut())
            .zip(steps)
            .enumerate()
        {
            let above = *score;
            let (mut best, mut direction) = if above >= left {
                (above, Step::Up)
            } else {
                (left, Step::Left)
            };
            if token.id == heard_token.id {
                let distance = (i * m).abs_diff(j * n) as i64;
                let matched = diagonal + weighted - distance;
                if matched >= best {
                    best = matched;
                    direction = Step::Match;
                }
            }
            *score = best;
            step.write(direction);
            diagonal = above;
            left = best;
        }
    }

    let (mut i, mut j) = (n, m);
    while i != 0 && j != 0 {
        // SAFETY: The loops above write every path cell before traceback.
        match unsafe { ffi_get(path, (i - 1) * m + j - 1).assume_init() } {
            Step::Up => i -= 1,
            Step::Left => j -= 1,
            Step::Match => {
                i -= 1;
                j -= 1;
                *ffi_get_mut(matches, i) = ffi_get(heard, j).word;
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn align<const N: usize, const M: usize>(
        source: [(c_int, c_int); N],
        heard: [(c_int, c_int); M],
    ) -> [c_int; N] {
        assert!((1..=4096).contains(&N) && (1..=4096).contains(&M));
        let source = source.map(|(id, weight)| RustLyricToken {
            id,
            from: 0,
            to: 0,
            weight,
        });
        let heard = heard.map(|(id, word)| RustHeardLyricToken { id, word });
        let mut path = [[MaybeUninit::<u8>::uninit(); M]; N];
        let mut scores = [0; M];
        let mut matches = [-1; N];
        // SAFETY: Counts are checked above, and the buffers have the required
        // lengths and initial contents. Array rows are contiguous.
        unsafe {
            mokagram_rust_lyrics_find_matches(
                source.as_ptr(),
                N,
                heard.as_ptr(),
                heard.len(),
                path.as_mut_ptr().cast(),
                scores.as_mut_ptr(),
                matches.as_mut_ptr(),
            );
        }
        matches
    }

    #[test]
    fn repeated_chorus_prefers_the_later_match_on_equal_distance() {
        assert_eq!(
            align(
                [(2, 1), (1, 3), (2, 1), (1, 3)],
                [(0, 4), (1, 9)],
            ),
            [-1, -1, -1, 9],
        );
    }

    #[test]
    fn repeated_chorus_prefers_the_nearer_match() {
        assert_eq!(
            align(
                [(2, 1), (1, 3), (2, 1), (1, 3)],
                [(0, 4), (1, 7), (0, 9), (0, 10)],
            ),
            [-1, 7, -1, -1],
        );
    }

    #[test]
    fn crossed_recognized_words_prefer_up_on_equal_skip_scores() {
        assert_eq!(align([(1, 1), (2, 1)], [(2, 4), (1, 7)]), [7, -1]);
    }

    #[test]
    fn one_heavy_word_outweighs_two_light_words() {
        assert_eq!(
            align([(1, 1), (2, 1), (3, 3)], [(3, 4), (1, 7), (2, 9)]),
            [-1, -1, 4],
        );
    }

    #[test]
    fn absent_rows_keep_matches_on_either_side() {
        assert_eq!(
            align(
                [(45, 99), (1, 1), (-8, 99), (2, 1), (76, 99)],
                [(1, 4), (2, 7)],
            ),
            [-1, 4, -1, 7, -1],
        );
    }

    #[test]
    fn membership_collision_does_not_count_as_a_match() {
        assert_eq!(
            align([(8193, 99), (1, 1)], [(1, 4)]),
            [-1, 4],
        );
    }
}
