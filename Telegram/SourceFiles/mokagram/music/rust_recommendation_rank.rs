// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.

use crate::{ffi_get, ffi_get_mut};
use core::{mem::MaybeUninit, slice};

const DAY: i64 = 86_400;
const NO_TIMESTAMP: i64 = i64::MIN;
const MIN_DURATION_MS: i32 = 75 * 1000;
const MAX_DURATION_MS: i32 = 11 * 60 * 1000;

#[repr(C)]
pub struct Eligibility {
    finished_at: i64,
    partial_at: i64,
    skipped_at: i64,
    duration_ms: i32,
    excluded: bool,
    blocked: bool,
    avoided_artist: bool,
}

#[repr(C)]
pub struct TransitionTrack {
    genre: usize,
    tag_offset: usize,
    tag_count: usize,
    duration_ms: i32,
    has_id: bool,
}

#[repr(C)]
struct Popularity {
    playback_log: f64,
    playback_count: i64,
    likes_count: i64,
    created_at: i64,
}

#[repr(C)]
pub struct Candidate {
    track: TransitionTrack,
    origin: usize,
    keys: [usize; 3],
    popularity: Popularity,
    shown_at: i64,
    seed_hits: f64,
    artist_affinity: f64,
    artist_tanh: f64,
    genre_tanh: f64,
    tag_affinity: f64,
    session_genre: f64,
    session_tags: f64,
    cyrillic: bool,
}

#[repr(C)]
pub struct SimilarCandidate {
    origin: usize,
    genre: usize,
    popularity: Popularity,
    seed_hits: f64,
    semantic: f64,
    tag_affinity: f64,
    artist_tanh: f64,
    has_artist: bool,
    same_genre: bool,
    same_origin: bool,
}

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Scored {
    index: usize,
    value: f64,
}

#[repr(C)]
#[derive(Clone, Copy)]
pub struct ActiveScore {
    next: usize,
    value: f64,
}

#[repr(C)]
pub struct PickOptions {
    now: i64,
    cyrillic_share: f64,
    wanted: usize,
}

#[repr(C)]
pub struct PickScratch {
    active: *mut ActiveScore,
    selected_keys: *mut u8,
    key_count: usize,
    origin_counts: *mut usize,
    origin_count: usize,
    genre_counts: *mut usize,
    genre_count: usize,
}

type Random01 = extern "C" fn() -> f64;

fn within(now: i64, at: i64, span: i64) -> bool {
    at != NO_TIMESTAMP && now.saturating_sub(at) < span
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_recommendation_eligible(
    eligibility: *const Eligibility,
    now: i64,
    likes_long: bool,
) -> bool {
    // SAFETY: The caller provides one initialized Eligibility for this call.
    let e = unsafe { &*eligibility };
    let bad_duration = e.duration_ms > 0
        && (e.duration_ms < MIN_DURATION_MS || (e.duration_ms > MAX_DURATION_MS && !likes_long));
    !(e.excluded
        || e.blocked
        || e.avoided_artist
        || bad_duration
        || within(now, e.finished_at, 30 * DAY)
        || within(now, e.partial_at, 14 * DAY)
        || within(now, e.skipped_at, 365 * DAY))
}

fn add_popularity(score: &mut f64, popularity: &Popularity, now: i64) {
    *score += 0.25 * (popularity.playback_log / 7.).clamp(0., 1.);
    if popularity.playback_count > 0 {
        *score += 0.2
            * (1_f64).min((popularity.likes_count as f64 / popularity.playback_count as f64) * 25.);
    }
    if popularity.created_at > 0 && within(now, popularity.created_at, 365 * DAY) {
        *score += 0.15;
    }
}

fn personal_score(c: &Candidate, options: &PickOptions) -> f64 {
    let mut score = 1.6 * (1_f64).min(c.seed_hits / 1.5);
    score += 0.3 * c.artist_tanh;
    score += 0.9 * c.genre_tanh;
    score += 0.9 * (1_f64).min(c.tag_affinity / 2.);
    let session = 0.45 * (1_f64).min(c.session_genre) + 0.55 * (1_f64).min(c.session_tags / 2.);
    score += 1.1 * session;
    add_popularity(&mut score, &c.popularity, options.now);
    if c.artist_affinity < -0.8 {
        score -= 2.;
    }
    let share = options.cyrillic_share;
    if share >= 0.6 {
        score += if c.cyrillic { 0.6 } else { -2.5 * share };
    } else if (0.0..=0.2).contains(&share) {
        score += if c.cyrillic { -2.5 * (1. - share) } else { 0.3 };
    }
    if within(options.now, c.shown_at, 5 * DAY) {
        score -= 2.;
    }
    score
}

const TAG_SET_CAPACITY: usize = 128;
const EMPTY_TAG: usize = usize::MAX;

struct TagSet([usize; TAG_SET_CAPACITY]);

impl TagSet {
    fn new(tags: &[usize]) -> Option<Self> {
        // Small lists are faster to scan directly. Bound stack space and
        // keep the table at most half full; very long lists use the exact
        // original scan rather than evicting any tag.
        if !(16..=TAG_SET_CAPACITY / 2).contains(&tags.len()) {
            return None;
        }
        let mut table = Self([EMPTY_TAG; TAG_SET_CAPACITY]);
        for &tag in tags {
            if tag == EMPTY_TAG {
                return None;
            }
            let slot = table.slot(tag);
            table.0[slot] = tag;
        }
        Some(table)
    }

    fn slot(&self, tag: usize) -> usize {
        const MASK: usize = TAG_SET_CAPACITY - 1;
        let mut index = tag & MASK;
        while self.0[index] != EMPTY_TAG && self.0[index] != tag {
            index = (index + 1) & MASK;
        }
        index
    }

    fn contains(&self, tag: usize) -> bool {
        tag != EMPTY_TAG && self.0[self.slot(tag)] == tag
    }
}

fn transition_tags<'a>(track: &TransitionTrack, tags: &'a [usize]) -> &'a [usize] {
    if track.tag_count == 0 {
        &[]
    } else {
        ffi_get(tags, track.tag_offset..track.tag_offset + track.tag_count)
    }
}

fn smoothness(
    a: &TransitionTrack,
    a_tags: &[usize],
    tag_set: Option<&TagSet>,
    b: &TransitionTrack,
    tags: &[usize],
) -> f64 {
    if !a.has_id {
        return 0.;
    }
    let mut value = 0.;
    if a.genre != 0 && a.genre == b.genre {
        value += 0.4;
    }
    if !a_tags.is_empty() && b.tag_count != 0 {
        let b_tags = transition_tags(b, tags);
        let common = if let Some(set) = tag_set {
            b_tags.iter().filter(|&&tag| set.contains(tag)).count()
        } else {
            b_tags.iter().filter(|tag| a_tags.contains(tag)).count()
        };
        let all = a_tags.len() + b_tags.len() - common;
        value += 0.4 * (common as f64 / all as f64);
    }
    if a.duration_ms > 0 && b.duration_ms > 0 {
        let diff = a.duration_ms.abs_diff(b.duration_ms);
        let max = a.duration_ms.max(b.duration_ms);
        value += 0.2 * (1. - (1_f64).min(f64::from(diff) / f64::from(max)));
    }
    value
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_recommendation_pick(
    candidates: *const Candidate,
    candidate_count: usize,
    current: *const TransitionTrack,
    tags: *const usize,
    tag_count: usize,
    options: *const PickOptions,
    scratch: *const PickScratch,
    output: *mut usize,
    random01: Random01,
) -> usize {
    // SAFETY: The caller provides initialized options for this call.
    let options = unsafe { &*options };
    if candidate_count == 0 || options.wanted == 0 {
        return 0;
    }
    // SAFETY: The caller provides the stated input extents and exclusive, disjoint
    // scratch/output. All IDs, tag ranges and output sizes obey the header contract.
    let (candidates, mut previous, tags, work, selected_keys, origin_counts, genre_counts) = unsafe {
        let scratch = &*scratch;
        (
            slice::from_raw_parts(candidates, candidate_count),
            &*current,
            if tag_count == 0 {
                &[]
            } else {
                slice::from_raw_parts(tags, tag_count)
            },
            slice::from_raw_parts_mut(scratch.active.cast::<MaybeUninit<ActiveScore>>(), candidate_count),
            slice::from_raw_parts_mut(scratch.selected_keys, scratch.key_count),
            slice::from_raw_parts_mut(scratch.origin_counts, scratch.origin_count),
            slice::from_raw_parts_mut(scratch.genre_counts, scratch.genre_count),
        )
    };
    for (index, (c, slot)) in candidates.iter().zip(work.iter_mut()).enumerate() {
        slot.write(ActiveScore { next: index + 1, value: personal_score(c, options) });
    }
    // SAFETY: Every slot was initialized above and MaybeUninit has the same layout.
    let work = unsafe { slice::from_raw_parts_mut(work.as_mut_ptr().cast::<ActiveScore>(), work.len()) };

    // round(wanted * 0.2) for a nonnegative C++ int.
    let known_max = 1.max((options.wanted + 2) / 5);
    let mut known_count = 0;
    let mut used = 0;
    let end = candidate_count;
    let mut first = 0;
    let mut recent_origins = [0; 4];
    while used < options.wanted && first != end {
        let current_tags = if previous.has_id { transition_tags(previous, tags) } else { &[] };
        let tag_set = TagSet::new(current_tags);
        let mut pick = end;
        let mut before_pick = end;
        let mut best_value = -1e9;
        let mut before = end;
        let mut index = first;
        while index != end {
            let c = ffi_get(candidates, index);
            let entry = ffi_get(work, index);
            let mut value = entry.value;
            let origins = *ffi_get(origin_counts, c.origin);
            value -= 0.55 * origins as f64;
            if origins >= 2 {
                value -= 3.;
            }
            if used != 0 && *ffi_get(genre_counts, c.track.genre) > used / 2 + 1 {
                value -= 0.3;
            }
            if c.artist_affinity > 0.3 {
                if known_count >= known_max {
                    value -= 0.8;
                }
            } else {
                value += 0.5;
            }
            if recent_origins.iter().take(used).any(|&origin| origin == c.origin) {
                value -= 3.;
            }
            value += 0.7 * smoothness(previous, current_tags, tag_set.as_ref(), &c.track, tags);
            value += (random01() - 0.5) * 0.3;
            if value > best_value {
                best_value = value;
                pick = index;
                before_pick = before;
            }
            before = index;
            index = entry.next;
        }
        if pick == end {
            break;
        }
        // Unlink the winner without changing collection order, including when the
        // winner is discarded as a duplicate after all of the round's random draws.
        let next = ffi_get(work, pick).next;
        if before_pick == end {
            first = next;
        } else {
            ffi_get_mut(work, before_pick).next = next;
        }
        let c = ffi_get(candidates, pick);
        if c.keys.iter().any(|&key| *ffi_get(selected_keys, key) != 0) {
            continue;
        }
        for &key in &c.keys {
            if key != 0 {
                *ffi_get_mut(selected_keys, key) = 1;
            }
        }
        *ffi_get_mut(origin_counts, c.origin) += 1;
        *ffi_get_mut(genre_counts, c.track.genre) += 1;
        known_count += (c.artist_affinity > 0.3) as usize;
        recent_origins[used % 4] = c.origin;
        previous = &c.track;
        // SAFETY: used is below both wanted and candidate_count.
        unsafe { output.add(used).write(pick) };
        used += 1;
    }
    used
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_recommendation_score_similar(
    candidates: *const SimilarCandidate,
    candidate_count: usize,
    now: i64,
    scored: *mut Scored,
    random01: Random01,
) {
    if candidate_count == 0 {
        return;
    }
    // SAFETY: The caller provides candidate_count readable candidates and a
    // disjoint output array with room for the same number of scores.
    let candidates = unsafe { slice::from_raw_parts(candidates, candidate_count) };
    for (index, c) in candidates.iter().enumerate() {
        let mut value = 1.4 * (1_f64).min(c.seed_hits / 1.5);
        value += 1.5 * (1_f64).min(c.semantic / 1.5);
        if c.same_genre {
            value += 0.5;
        }
        value += 0.5 * (1_f64).min(c.tag_affinity / 2.);
        if c.has_artist {
            value += 0.3 * c.artist_tanh;
        }
        add_popularity(&mut value, &c.popularity, now);
        if c.same_origin {
            value -= 6.;
        }
        value += (random01() - 0.5) * 0.2;
        // SAFETY: index is below candidate_count.
        unsafe { scored.add(index).write(Scored { index, value }) };
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_recommendation_pick_similar(
    candidates: *const SimilarCandidate,
    candidate_count: usize,
    sorted: *const Scored,
    wanted: usize,
    origin_counts: *mut usize,
    origin_count: usize,
    genre_counts: *mut usize,
    genre_count: usize,
    output: *mut usize,
) -> usize {
    if candidate_count == 0 || wanted == 0 {
        return 0;
    }
    // SAFETY: The caller supplies candidate_count candidates and their scores,
    // disjoint zeroed counter arrays, and a disjoint output of min(wanted, candidate_count).
    let (candidates, sorted, origin_counts, genre_counts) = unsafe {
        (
            slice::from_raw_parts(candidates, candidate_count),
            slice::from_raw_parts(sorted, candidate_count),
            slice::from_raw_parts_mut(origin_counts, origin_count),
            slice::from_raw_parts_mut(genre_counts, genre_count),
        )
    };
    let per_origin = 1.max(wanted / 4);
    let mut used = 0;
    for entry in sorted {
        if used >= wanted || entry.value < 0.35 {
            break;
        }
        let c = ffi_get(candidates, entry.index);
        if *ffi_get(origin_counts, c.origin) >= per_origin
            || (c.genre != 0 && *ffi_get(genre_counts, c.genre) > used / 2 + 1)
        {
            continue;
        }
        *ffi_get_mut(origin_counts, c.origin) += 1;
        *ffi_get_mut(genre_counts, c.genre) += 1;
        // SAFETY: used is below both wanted and candidate_count.
        unsafe { output.add(used).write(entry.index) };
        used += 1;
    }
    used
}

#[cfg(test)]
mod tests {
    use super::*;
    use core::sync::atomic::{AtomicUsize, Ordering};

    const NOW: i64 = 1_000 * DAY;
    const NEUTRAL: Popularity = Popularity {
        playback_log: 0., playback_count: 0, likes_count: 0, created_at: 0,
    };
    const CURRENT: TransitionTrack = TransitionTrack {
        genre: 0, tag_offset: 0, tag_count: 0, duration_ms: 0, has_id: false,
    };

    extern "C" fn midpoint() -> f64 { 0.5 }

    #[test]
    fn bounded_tag_set_handles_collisions_duplicates_and_its_sentinel() {
        let tags = core::array::from_fn::<_, 32, _>(|index| (index / 2) * 128);
        let set = TagSet::new(&tags).unwrap();
        for tag in 0..2048 {
            assert_eq!(set.contains(tag), tags.contains(&tag));
        }
        assert!(!set.contains(EMPTY_TAG));
        let mut unusual = tags;
        unusual[31] = EMPTY_TAG;
        assert!(TagSet::new(&unusual).is_none());
    }

    #[test]
    fn eligibility_preserves_cooldown_edges_and_duration_exceptions() {
        let mut e = Eligibility {
            finished_at: NOW - 30 * DAY,
            partial_at: NOW - 14 * DAY,
            skipped_at: NOW - 365 * DAY,
            duration_ms: 75_000,
            excluded: false,
            blocked: false,
            avoided_artist: false,
        };
        let eligible = |e: &Eligibility, likes_long| {
            // SAFETY: e is initialized and lives for this call.
            unsafe { mokagram_recommendation_eligible(e, NOW, likes_long) }
        };
        assert!(eligible(&e, false));
        e.finished_at += 1;
        assert!(!eligible(&e, false));
        e.finished_at = NO_TIMESTAMP;
        e.partial_at += 1;
        assert!(!eligible(&e, false));
        e.partial_at = NO_TIMESTAMP;
        e.skipped_at += 1;
        assert!(!eligible(&e, false));
        e.skipped_at = NO_TIMESTAMP;
        e.duration_ms = 74_999;
        assert!(!eligible(&e, true));
        e.duration_ms = 660_001;
        assert!(!eligible(&e, false));
        assert!(eligible(&e, true));
        e.duration_ms = 0;
        e.excluded = true;
        assert!(!eligible(&e, true));
        e.excluded = false;
        e.avoided_artist = true;
        assert!(!eligible(&e, true));
        e.avoided_artist = false;
        e.blocked = true;
        assert!(!eligible(&e, true));
        e.blocked = false;
        assert!(eligible(&e, false));
    }

    fn personal(origin: usize, key: usize) -> Candidate {
        Candidate {
            track: TransitionTrack { has_id: true, ..CURRENT },
            origin, keys: [key, 0, 0], popularity: NEUTRAL, shown_at: NO_TIMESTAMP,
            seed_hits: 1.5, artist_affinity: 0., artist_tanh: 0., genre_tanh: 0.,
            tag_affinity: 0., session_genre: 0., session_tags: 0., cyrillic: false,
        }
    }

    fn pick<const N: usize>(
        candidates: &[Candidate; N],
        current: &TransitionTrack,
        tags: &[usize],
        wanted: usize,
        output: &mut [usize; N],
        random: Random01,
    ) -> usize {
        let mut work = [MaybeUninit::<ActiveScore>::uninit(); N];
        let mut keys = [0; 8];
        let mut origins = [0; 8];
        let mut genres = [0; 8];
        // SAFETY: The input ranges, ID domains, and scratch/output lifetimes match the ABI.
        unsafe {
            mokagram_recommendation_pick(
                candidates.as_ptr(), N, current, tags.as_ptr(), tags.len(),
                &PickOptions { now: NOW, cyrillic_share: -1., wanted },
                &PickScratch {
                    active: work.as_mut_ptr().cast(),
                    selected_keys: keys.as_mut_ptr(), key_count: keys.len(),
                    origin_counts: origins.as_mut_ptr(), origin_count: origins.len(),
                    genre_counts: genres.as_mut_ptr(), genre_count: genres.len(),
                },
                output.as_mut_ptr(), random,
            )
        }
    }

    #[test]
    fn duplicate_winners_consume_a_round_and_recent_origins_move_back() {
        static DRAWS: AtomicUsize = AtomicUsize::new(0);
        extern "C" fn random() -> f64 {
            DRAWS.fetch_add(1, Ordering::Relaxed);
            0.5
        }
        let candidates = [personal(1, 1), personal(2, 1), personal(1, 2), personal(3, 3), personal(4, 4)];
        let mut output = [0; 5];
        let len = pick(&candidates, &CURRENT, &[], 4, &mut output, random);
        assert_eq!(&output[..len], &[0, 3, 4, 2]);
        assert_eq!(DRAWS.load(Ordering::Relaxed), 15);
    }

    #[test]
    fn a_smooth_transition_can_outrank_a_stronger_seed_hit() {
        let current = TransitionTrack { genre: 2, tag_count: 2, duration_ms: 120_000, has_id: true, ..CURRENT };
        let mut candidates = [personal(1, 1), personal(2, 2)];
        candidates[0].seed_hits = 0.6;
        candidates[1].seed_hits = 0.2;
        candidates[1].track = TransitionTrack { tag_offset: 2, ..current };
        let mut output = [0; 2];
        let len = pick(&candidates, &current, &[1, 2, 1, 1], 1, &mut output, midpoint);
        assert_eq!(&output[..len], &[1]);
    }

    #[test]
    fn recently_shown_is_a_penalty_not_an_exclusion() {
        let mut candidates = [personal(1, 1), personal(2, 2)];
        candidates[0].shown_at = NOW - 5 * DAY + 1;
        let mut output = [0; 2];
        let len = pick(&candidates, &CURRENT, &[], 2, &mut output, midpoint);
        assert_eq!(&output[..len], &[1, 0]);
    }

    fn similar(origin: usize, seed_hits: f64, semantic: f64, same_origin: bool) -> SimilarCandidate {
        SimilarCandidate {
            origin, genre: 0, popularity: NEUTRAL, seed_hits, semantic, tag_affinity: 0.,
            artist_tanh: 0., has_artist: false, same_genre: false, same_origin,
        }
    }

    #[test]
    fn similar_prefers_semantics_and_caps_repeated_origins_without_weak_filler() {
        let candidates = [
            similar(0, 1.5, 0., true),
            similar(1, 0., 1.5, false),
            similar(1, 1.5, 1.5, false),
            similar(2, 1.5, 0., false),
            similar(3, 0., 0., false),
        ];
        let mut scored = [Scored { index: 0, value: 0. }; 5];
        let mut origins = [0; 4];
        let mut genres = [0; 1];
        let mut output = [0; 5];
        // SAFETY: All arrays have the required lengths and valid ID domains.
        let len = unsafe {
            mokagram_recommendation_score_similar(candidates.as_ptr(), 5, NOW, scored.as_mut_ptr(), midpoint);
            scored.sort_unstable_by(|a, b| b.value.total_cmp(&a.value));
            mokagram_recommendation_pick_similar(
                candidates.as_ptr(), 5, scored.as_ptr(), 6,
                origins.as_mut_ptr(), origins.len(), genres.as_mut_ptr(), genres.len(), output.as_mut_ptr(),
            )
        };
        assert_eq!(&output[..len], &[2, 3]);
    }
}
