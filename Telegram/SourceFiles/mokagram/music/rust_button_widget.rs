// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.

use core::f64::consts::PI;

#[derive(Clone, Copy, Default)]
#[repr(C)]
pub struct Interaction {
    hovered: bool,
    pressed: bool,
}

#[derive(Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum RoundRole {
    Previous, Next, Play, Add, Shuffle, Repeat, More, Block, Collapse, Queue, Filter,
}

#[derive(Clone, Copy, Default, PartialEq, Eq)]
#[repr(u8)]
pub enum RoundPath {
    #[default]
    Body,
    Overlay,
    Playback,
}

#[repr(u8)]
pub enum RoundAction {
    Playing, Liked, AnimateLike, Playback, Queue, Overlay,
}

#[derive(Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum Edge {
    None, Enter, Leave,
}

#[derive(Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum Repeat {
    Off, All, One,
}

#[derive(Default)]
#[repr(C)]
pub struct RoundState {
    interaction: Interaction,
    path: RoundPath,
    playing: bool,
    liked: bool,
    queue_open: bool,
}

#[derive(Default)]
#[repr(C)]
pub struct RoundChange {
    repaint: bool,
    pop: bool,
    like: bool,
}

#[repr(C)]
pub struct RoundEdges {
    hover: Edge,
    press: Edge,
}

#[derive(Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum Icon {
    None, Previous, Next, Play, Pause, Heart, HeartFill,
    Shuffle, Repeat, RepeatOne, More, Block, Collapse, Queue, Filter,
}

#[derive(PartialEq, Eq)]
#[repr(u8)]
pub enum RoundBackdrop {
    None, BodyPlay, BodyHover, OverlayLight, OverlayDark, PlaybackCircle, PlaybackRounded,
}

#[derive(PartialEq, Eq)]
#[repr(u8)]
pub enum RoundFocus {
    None, Circle, Rounded,
}

#[derive(PartialEq, Eq)]
#[repr(u8)]
pub enum PlaybackInk {
    Surface, Variant, Primary,
}

#[derive(PartialEq, Eq)]
#[repr(u8)]
pub enum LikeEffect {
    None, Scale, Burst,
}

#[repr(C)]
pub struct RoundInput {
    hover: f64,
    press: f64,
    progress: f64,
    width: i32,
    repeat: Repeat,
    shuffle: bool,
    material: bool,
    focused: bool,
}

#[repr(C)]
pub struct RoundPlan {
    scale: f64,
    heart_scale: f64,
    layer: f64,
    alpha: i32,
    icon: Icon,
    backdrop: RoundBackdrop,
    focus: RoundFocus,
    ink: PlaybackInk,
    effect: LikeEffect,
    icon_size: u8,
    selected: bool,
}

impl Default for RoundPlan {
    fn default() -> Self {
        Self {
            scale: 1.,
            heart_scale: 1.,
            layer: 0.,
            alpha: 0,
            icon: Icon::None,
            backdrop: RoundBackdrop::None,
            focus: RoundFocus::None,
            ink: PlaybackInk::Surface,
            effect: LikeEffect::None,
            icon_size: 22,
            selected: false,
        }
    }
}

fn replace(target: &mut bool, value: bool) -> bool {
    let changed = *target != value;
    *target = value;
    changed
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_round_button_action(
    state: &mut RoundState,
    action: RoundAction,
    value: bool,
) -> RoundChange {
    let mut change = RoundChange::default();
    change.repaint = match action {
        RoundAction::Playing => replace(&mut state.playing, value),
        RoundAction::Liked | RoundAction::AnimateLike => {
            let changed = replace(&mut state.liked, value);
            change.pop = changed && value && state.path != RoundPath::Body;
            change.like = matches!(action, RoundAction::AnimateLike);
            changed
        }
        RoundAction::Playback => {
            state.path = RoundPath::Playback;
            true
        }
        RoundAction::Queue => {
            state.queue_open = value;
            true
        }
        RoundAction::Overlay => {
            if state.path != RoundPath::Playback {
                state.path = if value { RoundPath::Overlay } else { RoundPath::Body };
            }
            true
        }
    };
    change
}

fn edge(was: bool, now: bool) -> Edge {
    match (was, now) {
        (false, true) => Edge::Enter,
        (true, false) => Edge::Leave,
        _ => Edge::None,
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_round_button_interaction(
    state: &mut RoundState,
    interaction: Interaction,
) -> RoundEdges {
    let was = state.interaction;
    state.interaction = interaction;
    if state.path == RoundPath::Body {
        RoundEdges { hover: Edge::None, press: Edge::None }
    } else {
        RoundEdges {
            hover: edge(was.hovered, interaction.hovered),
            press: edge(was.pressed, interaction.pressed),
        }
    }
}

unsafe extern "C" {
    fn fma(a: f64, b: f64, c: f64) -> f64;
    fn sin(x: f64) -> f64;
    fn cos(x: f64) -> f64;
    fn exp(x: f64) -> f64;
}

// Match Apple Clang's contraction within the original C++ expressions.
fn fused(a: f64, b: f64, c: f64) -> f64 {
    // SAFETY: libm fma accepts any scalar arguments.
    unsafe { fma(a, b, c) }
}

fn pop_wave(progress: f64) -> f64 {
    // SAFETY: libm sin accepts any scalar argument.
    unsafe { sin(progress * PI) }
}

fn like_scale(progress: f64, liked: bool) -> f64 {
    let from = if liked { 0.4 } else { 0.75 };
    // SAFETY: libm exp and cos accept any scalar arguments.
    let (decay, spring) = unsafe { (exp(-7. * progress), cos(14. * progress)) };
    fused(-((1. - from) * decay), spring, 1.)
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_round_button_plan(
    role: RoundRole,
    state: &RoundState,
    input: &RoundInput,
) -> RoundPlan {
    let mut plan = RoundPlan::default();
    plan.icon = match role {
        RoundRole::Previous => Icon::Previous,
        RoundRole::Next => Icon::Next,
        RoundRole::Play => if state.playing { Icon::Pause } else { Icon::Play },
        RoundRole::Add => if state.liked { Icon::HeartFill } else { Icon::Heart },
        RoundRole::Shuffle => {
            plan.selected = input.shuffle;
            Icon::Shuffle
        }
        RoundRole::Repeat => {
            plan.selected = input.repeat != Repeat::Off;
            if input.repeat == Repeat::One { Icon::RepeatOne } else { Icon::Repeat }
        }
        RoundRole::More => Icon::More,
        RoundRole::Block => Icon::Block,
        RoundRole::Collapse => Icon::Collapse,
        RoundRole::Queue => Icon::Queue,
        RoundRole::Filter => Icon::Filter,
    };
    match state.path {
        RoundPath::Body => {
            if matches!(role, RoundRole::Collapse | RoundRole::Queue | RoundRole::Filter) {
                plan.icon = Icon::Previous;
            }
            match role {
                RoundRole::Add if input.progress < 1. => {
                    plan.effect = if state.liked { LikeEffect::Burst } else { LikeEffect::Scale };
                    plan.scale = like_scale(input.progress, state.liked);
                }
                RoundRole::Play => {
                    plan.backdrop = RoundBackdrop::BodyPlay;
                    plan.alpha = if state.interaction.hovered { 56 } else { 38 };
                }
                RoundRole::Add | RoundRole::More | RoundRole::Block
                | RoundRole::Shuffle | RoundRole::Repeat => (),
                _ if state.interaction.hovered => plan.backdrop = RoundBackdrop::BodyHover,
                _ => (),
            }
        }
        RoundPath::Overlay => {
            plan.scale = fused(-0.08, input.press, 1.);
            plan.backdrop = RoundBackdrop::OverlayLight;
            plan.alpha = match role {
                RoundRole::Play => fused(20., input.hover, 36.) as i32,
                RoundRole::Collapse => {
                    plan.backdrop = RoundBackdrop::OverlayDark;
                    fused(50., input.hover, 80.) as i32
                }
                _ => (40. * input.hover) as i32,
            };
            if role == RoundRole::Add {
                let pop = fused(0.06, input.hover, fused(0.3, pop_wave(input.progress), 1.));
                plan.heart_scale = pop * if input.width >= 44 { 1.05 } else { 0.8 };
            } else if matches!(role, RoundRole::More | RoundRole::Block) {
                plan.icon = Icon::Previous;
            }
        }
        RoundPath::Playback => {
            if matches!(role, RoundRole::More | RoundRole::Block | RoundRole::Collapse | RoundRole::Filter) {
                plan.icon = Icon::None;
                return plan;
            }
            plan.scale = fused(-0.12, input.press, 1.);
            let hover = 0.08 * input.hover;
            let press = 0.12 * input.press;
            // std::max takes the first value on ties.
            let layer = if hover < press { press } else { hover };
            match role {
                RoundRole::Previous | RoundRole::Next => plan.icon_size = 34,
                RoundRole::Play => plan.icon_size = 30,
                RoundRole::Queue => plan.selected = state.queue_open,
                RoundRole::Add => {
                    if !state.liked {
                        plan.ink = PlaybackInk::Variant;
                    }
                    plan.scale *= fused(0.3, pop_wave(input.progress), 1.);
                }
                _ => (),
            }
            if input.material {
                if role != RoundRole::Play && (plan.selected || layer > 0.) {
                    plan.backdrop = RoundBackdrop::PlaybackCircle;
                    plan.layer = if plan.selected { 0.10 + layer } else { layer };
                }
                if role == RoundRole::Queue && input.focused {
                    plan.focus = RoundFocus::Circle;
                }
            } else {
                if plan.selected {
                    plan.ink = PlaybackInk::Primary;
                }
                if layer > 0. {
                    plan.backdrop = RoundBackdrop::PlaybackRounded;
                    plan.layer = layer;
                }
                if input.focused {
                    plan.focus = RoundFocus::Rounded;
                }
            }
        }
    }
    plan
}

#[repr(u8)]
pub enum NavAction {
    Active, Centered,
}

#[derive(PartialEq, Eq)]
#[repr(u8)]
pub enum NavBackdrop {
    Plain, Header, Track,
}

#[derive(Default)]
#[repr(C)]
pub struct NavState {
    interaction: Interaction,
    centered: bool,
    active: bool,
}

#[repr(C)]
pub struct NavPlan {
    fade: f64,
    backdrop: NavBackdrop,
    centered: bool,
    hovered: bool,
    pressed: bool,
    focused: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_nav_button_action(
    state: &mut NavState,
    action: NavAction,
    value: bool,
) -> bool {
    replace(match action {
        NavAction::Active => &mut state.active,
        NavAction::Centered => &mut state.centered,
    }, value)
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_nav_button_plan(
    state: &NavState,
    fade: f64,
    has_header: bool,
    has_colors: bool,
    focused: bool,
) -> NavPlan {
    NavPlan {
        fade,
        backdrop: if has_header { NavBackdrop::Header }
            else if has_colors { NavBackdrop::Track }
            else { NavBackdrop::Plain },
        centered: state.centered || has_header,
        hovered: state.interaction.hovered,
        pressed: state.interaction.pressed,
        focused,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn playback_input() -> RoundInput {
        RoundInput {
            hover: 0.,
            press: 0.,
            progress: 1.,
            width: 44,
            repeat: Repeat::Off,
            shuffle: false,
            material: true,
            focused: true,
        }
    }

    #[test]
    fn body_remembers_input_without_animating_it() {
        let mut state = RoundState::default();
        let down = Interaction { hovered: true, pressed: true };
        let edges = mokagram_round_button_interaction(&mut state, down);
        assert!(edges.hover == Edge::None && edges.press == Edge::None);
        assert!(!mokagram_round_button_action(&mut state, RoundAction::Liked, true).pop);
        mokagram_round_button_action(&mut state, RoundAction::Overlay, true);
        let edges = mokagram_round_button_interaction(&mut state, down);
        assert!(edges.hover == Edge::None && edges.press == Edge::None);
        let edges = mokagram_round_button_interaction(&mut state, Interaction::default());
        assert!(edges.hover == Edge::Leave && edges.press == Edge::Leave);
        let same_like = mokagram_round_button_action(&mut state, RoundAction::AnimateLike, true);
        assert!(same_like.like && !same_like.repaint && !same_like.pop);
    }

    #[test]
    fn playback_overrides_overlay_and_resolves_theme_and_mode() {
        let mut state = RoundState::default();
        mokagram_round_button_action(&mut state, RoundAction::Overlay, true);
        mokagram_round_button_action(&mut state, RoundAction::Playback, true);
        mokagram_round_button_action(&mut state, RoundAction::Overlay, false);
        assert!(state.path == RoundPath::Playback);
        let mut input = playback_input();
        input.repeat = Repeat::One;
        let repeat = mokagram_round_button_plan(RoundRole::Repeat, &state, &input);
        assert!(repeat.icon == Icon::RepeatOne && repeat.selected);
        assert!(repeat.backdrop == RoundBackdrop::PlaybackCircle && repeat.layer == 0.10);
        assert!(repeat.focus == RoundFocus::None && repeat.ink == PlaybackInk::Surface);
        let play = mokagram_round_button_plan(RoundRole::Play, &state, &input);
        assert!(play.icon == Icon::Play && play.backdrop == RoundBackdrop::None);
        let queue = mokagram_round_button_plan(RoundRole::Queue, &state, &input);
        assert!(queue.focus == RoundFocus::Circle);
        input.material = false;
        let repeat = mokagram_round_button_plan(RoundRole::Repeat, &state, &input);
        assert!(repeat.ink == PlaybackInk::Primary && repeat.focus == RoundFocus::Rounded);
        assert!(repeat.backdrop == RoundBackdrop::None);
    }

    #[test]
    fn nav_header_wins_and_centers_without_mutating_selection() {
        let mut state = NavState::default();
        state.interaction.pressed = true;
        assert!(mokagram_nav_button_action(&mut state, NavAction::Active, true));
        assert!(!mokagram_nav_button_action(&mut state, NavAction::Active, true));
        let plan = mokagram_nav_button_plan(&state, 0.4, true, true, true);
        assert!(plan.backdrop == NavBackdrop::Header && plan.centered);
        assert!(plan.pressed && plan.focused && plan.fade == 0.4);
        let plan = mokagram_nav_button_plan(&state, 1., false, true, false);
        assert!(plan.backdrop == NavBackdrop::Track && !plan.centered && !plan.focused);
    }
}
