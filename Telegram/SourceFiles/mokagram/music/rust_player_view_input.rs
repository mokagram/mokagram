// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.

#[derive(Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum PlayerTab {
    Now,
    Home,
    Search,
    Library,
    Playlists,
    Count,
}

#[repr(C)]
pub struct TabTransition {
    direction: i32,
    reverse_cover: bool,
    cancel_cover: bool,
    change_tab: bool,
    animate: bool,
    sync_library: bool,
    sync_playlists: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_tab_transition(
    from: PlayerTab,
    to: PlayerTab,
    cover_moving: bool,
    motion_enabled: bool,
    out: &mut TabTransition,
) {
    let reverse_cover = cover_moving && to == PlayerTab::Now;
    let change_tab = from != to && !reverse_cover;
    *out = TabTransition {
        direction: if to as u8 > from as u8 { 1 } else { -1 },
        reverse_cover,
        cancel_cover: cover_moving && !reverse_cover,
        change_tab,
        animate: change_tab && from != PlayerTab::Now && to != PlayerTab::Now && motion_enabled,
        sync_library: to == PlayerTab::Library,
        sync_playlists: change_tab && to == PlayerTab::Playlists,
    };
}

#[derive(Clone, Copy)]
#[repr(u8)]
pub enum InputKey {
    Other,
    Space,
    E,
    Q,
    W,
    L,
    H,
    N,
    S,
    P,
    Escape,
    Down,
    Up,
    Enter,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
pub enum KeyAction {
    Pass,
    Consume,
    Play,
    Next,
    Previous,
    Queue,
    Favorite,
    Home,
    Now,
    Search,
    Playlists,
    ClearSearch,
    BlurSearch,
    FocusSearch,
    FocusResult,
    RunSearch,
    ActivateResult,
}

#[repr(C)]
pub struct KeyboardInput {
    result_index: usize,
    result_count: usize,
    key: InputKey,
    searching: bool,
    search_field: bool,
    text_input: bool,
    modified: bool,
    repeat: bool,
    search_text: bool,
    search_pending: bool,
}

#[derive(Debug, PartialEq, Eq)]
#[repr(C)]
pub struct KeyDecision {
    row: usize,
    action: KeyAction,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_key(input: &KeyboardInput, out: &mut KeyDecision) {
    *out = key_decision(input);
}

fn key_decision(i: &KeyboardInput) -> KeyDecision {
    use KeyAction::*;
    let action = |action| KeyDecision { row: 0, action };
    if !i.searching {
        if i.modified || i.text_input {
            return action(Pass);
        }
        let shortcut = match i.key {
            InputKey::Space => Play,
            InputKey::E => Next,
            InputKey::Q => Previous,
            InputKey::W => Queue,
            InputKey::L => Favorite,
            InputKey::H => Home,
            InputKey::N => Now,
            InputKey::S => Search,
            InputKey::P => Playlists,
            _ => return action(Pass),
        };
        return action(if i.repeat { Consume } else { shortcut });
    }

    let has_result = i.result_index < i.result_count;
    match i.key {
        InputKey::Escape if i.search_field => action(if i.search_text {
            ClearSearch
        } else {
            BlurSearch
        }),
        InputKey::Down | InputKey::Up if i.search_field || has_result => {
            if i.result_count == 0 {
                return action(Pass);
            }
            let next = match (i.key, has_result) {
                (InputKey::Down, false) => 0,
                (InputKey::Down, true) => i.result_index + 1,
                (InputKey::Up, true) if i.result_index > 0 => i.result_index - 1,
                _ => return action(FocusSearch),
            };
            if next < i.result_count {
                KeyDecision {
                    row: next,
                    action: FocusResult,
                }
            } else {
                action(Consume)
            }
        }
        InputKey::Space if has_result => action(Consume),
        InputKey::Enter if i.search_field || has_result => {
            if i.search_field && i.search_pending {
                action(RunSearch)
            } else if !i.repeat && i.result_count > 0 {
                KeyDecision {
                    row: if i.search_field { 0 } else { i.result_index },
                    action: ActivateResult,
                }
            } else {
                action(Consume)
            }
        }
        _ => action(Pass),
    }
}

/// # Safety
/// `eligible` must point to `count` initialized bytes for this call.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn mokagram_player_view_focus(
    eligible: *const u8,
    count: usize,
    current: usize,
    forward: bool,
) -> usize {
    if eligible.is_null() || count == 0 || count > isize::MAX as usize {
        return count;
    }
    // SAFETY: the host owns the candidate array and keeps it valid until return.
    let eligible = unsafe { core::slice::from_raw_parts(eligible, count) };
    focus_stop(eligible, current, forward).unwrap_or(count)
}

fn focus_stop(eligible: &[u8], current: usize, forward: bool) -> Option<usize> {
    let current = current.min(eligible.len());
    let mut candidates = eligible
        .iter()
        .enumerate()
        .filter(|(index, value)| *index != current && **value != 0);
    if forward {
        candidates
            .clone()
            .find(|(index, _)| *index > current)
            .or_else(|| candidates.next())
            .map(|(index, _)| index)
    } else {
        candidates
            .clone()
            .rfind(|(index, _)| *index < current)
            .or_else(|| candidates.next_back())
            .map(|(index, _)| index)
    }
}

#[derive(Debug, PartialEq, Eq)]
#[repr(u8)]
pub enum InfoHover {
    None,
    Title,
    Artist,
    Cover,
    BarCover,
    BarTitle,
    BarArtist,
}

#[repr(C)]
#[cfg_attr(test, derive(Default))]
pub struct InfoHit {
    transition: bool,
    bar_cover: bool,
    bar_artist: bool,
    bar_info: bool,
    cover_title: bool,
    cover_artist: bool,
    cover: bool,
    now: bool,
    ultra: bool,
    compact: bool,
    bar_info_has_width: bool,
    bar_cover_wide: bool,
    has_artist: bool,
    has_title: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_info_hit(i: &InfoHit) -> InfoHover {
    use InfoHover::*;
    if i.transition {
        return Cover;
    }
    if !i.ultra {
        if !i.now && i.bar_cover_wide && i.bar_cover {
            return BarCover;
        }
        if !i.compact && i.bar_info_has_width {
            if i.bar_artist && i.has_artist {
                return BarArtist;
            }
            if i.bar_info && i.has_title {
                return BarTitle;
            }
        }
    }
    if i.cover_title {
        Title
    } else if i.cover_artist && i.has_artist {
        Artist
    } else if i.cover {
        Cover
    } else {
        None
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_reveal_row(
    current: i32,
    maximum: i32,
    viewport: i32,
    top: i32,
    height: i32,
) -> i32 {
    let maximum = maximum.max(0);
    let viewport = viewport.max(0);
    let start = top.clamp(0, maximum);
    if start < current {
        return start;
    }
    let end = top.saturating_add(height).max(start);
    current.max(end.saturating_sub(viewport).min(start)).clamp(0, maximum)
}

#[test]
fn scroll_reveals_rows_with_minimal_movement() {
    assert_eq!(mokagram_player_view_reveal_row(100, 400, 80, 120, 40), 100);
    assert_eq!(mokagram_player_view_reveal_row(100, 400, 80, 170, 40), 130);
    assert_eq!(mokagram_player_view_reveal_row(100, 400, 80, 50, 40), 50);
    assert_eq!(mokagram_player_view_reveal_row(100, 400, 80, 120, 200), 120);
    assert_eq!(mokagram_player_view_reveal_row(350, 400, 80, 450, 40), 400);
}

#[cfg(test)]
mod tests {
    use super::*;

    fn keyboard(key: InputKey) -> KeyboardInput {
        KeyboardInput {
            result_index: 0,
            result_count: 0,
            key,
            searching: false,
            search_field: false,
            text_input: false,
            modified: false,
            repeat: false,
            search_text: false,
            search_pending: false,
        }
    }

    #[test]
    fn focus_wraps_and_skips_disabled_and_hidden_widgets() {
        let stops = [0, 1, 0, 1, 0];
        assert_eq!(focus_stop(&stops, 1, true), Some(3));
        assert_eq!(focus_stop(&stops, 3, true), Some(1));
        assert_eq!(focus_stop(&stops, 1, false), Some(3));
        assert_eq!(focus_stop(&stops, 2, false), Some(1));
        assert_eq!(focus_stop(&stops, stops.len(), true), Some(1));
        assert_eq!(focus_stop(&stops, stops.len(), false), Some(3));
        assert_eq!(focus_stop(&[0, 1, 0], 1, true), None);
        assert_eq!(focus_stop(&[], 0, true), None);
    }

    #[test]
    fn playback_shortcuts_respect_focus_modifiers_and_repeat() {
        let mut i = keyboard(InputKey::Space);
        assert_eq!(key_decision(&i).action, KeyAction::Play);
        i.repeat = true;
        assert_eq!(key_decision(&i).action, KeyAction::Consume);
        i.repeat = false;
        i.modified = true;
        assert_eq!(key_decision(&i).action, KeyAction::Pass);
        i.modified = false;
        i.text_input = true;
        assert_eq!(key_decision(&i).action, KeyAction::Pass);
    }

    #[test]
    fn search_arrows_keep_focus_within_the_results_and_field() {
        let mut i = KeyboardInput {
            searching: true,
            search_field: true,
            ..keyboard(InputKey::Down)
        };
        assert_eq!(key_decision(&i).action, KeyAction::Pass);
        i.result_count = 2;
        i.result_index = 2;
        assert_eq!(
            key_decision(&i),
            KeyDecision {
                row: 0,
                action: KeyAction::FocusResult
            }
        );
        i.search_field = false;
        i.result_index = 0;
        assert_eq!(
            key_decision(&i),
            KeyDecision {
                row: 1,
                action: KeyAction::FocusResult
            }
        );
        i.result_index = 1;
        assert_eq!(key_decision(&i).action, KeyAction::Consume);
        i.result_index = 0;
        i.key = InputKey::Up;
        assert_eq!(key_decision(&i).action, KeyAction::FocusSearch);
    }

    #[test]
    fn search_enter_runs_pending_query_before_opening_a_result() {
        let mut i = KeyboardInput {
            searching: true,
            search_field: true,
            search_pending: true,
            result_index: 2,
            result_count: 2,
            ..keyboard(InputKey::Enter)
        };
        assert_eq!(key_decision(&i).action, KeyAction::RunSearch);
        i.search_pending = false;
        assert_eq!(
            key_decision(&i),
            KeyDecision {
                row: 0,
                action: KeyAction::ActivateResult
            }
        );
        i.search_field = false;
        i.result_index = 1;
        assert_eq!(
            key_decision(&i),
            KeyDecision {
                row: 1,
                action: KeyAction::ActivateResult
            }
        );
        i.repeat = true;
        assert_eq!(key_decision(&i).action, KeyAction::Consume);
    }

    #[test]
    fn cover_transition_and_artist_have_priority_over_other_hits() {
        let mut hit = InfoHit {
            transition: true,
            bar_artist: true,
            bar_info: true,
            bar_info_has_width: true,
            has_artist: true,
            has_title: true,
            ..InfoHit::default()
        };
        assert_eq!(mokagram_player_view_info_hit(&hit), InfoHover::Cover);
        hit.transition = false;
        assert_eq!(mokagram_player_view_info_hit(&hit), InfoHover::BarArtist);
        hit.has_artist = false;
        assert_eq!(mokagram_player_view_info_hit(&hit), InfoHover::BarTitle);
        hit.compact = true;
        assert_eq!(mokagram_player_view_info_hit(&hit), InfoHover::None);
    }
}
