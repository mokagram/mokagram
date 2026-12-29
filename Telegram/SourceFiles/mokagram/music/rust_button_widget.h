// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
#pragma once

#include <cstdint>

namespace Mokagram::Music::RustButtonWidget {

struct Interaction {
	bool hovered = false;
	bool pressed = false;
};

enum class RoundRole : std::uint8_t {
	Previous, Next, Play, Add, Shuffle, Repeat, More, Block, Collapse, Queue, Filter,
};
enum class RoundPath : std::uint8_t { Body, Overlay, Playback };
enum class RoundAction : std::uint8_t { Playing, Liked, AnimateLike, Playback, Queue, Overlay };
enum class Edge : std::uint8_t { None, Enter, Leave };
enum class Repeat : std::uint8_t { Off, All, One };

struct RoundState {
	Interaction interaction;
	RoundPath path = RoundPath::Body;
	bool playing = false;
	bool liked = false;
	bool queueOpen = false;
};

struct RoundChange {
	bool repaint, pop, like;
};

struct RoundEdges {
	Edge hover, press;
};

enum class Icon : std::uint8_t {
	None, Previous, Next, Play, Pause, Heart, HeartFill,
	Shuffle, Repeat, RepeatOne, More, Block, Collapse, Queue, Filter,
};
enum class RoundBackdrop : std::uint8_t {
	None, BodyPlay, BodyHover, OverlayLight, OverlayDark, PlaybackCircle, PlaybackRounded,
};
enum class RoundFocus : std::uint8_t { None, Circle, Rounded };
enum class PlaybackInk : std::uint8_t { Surface, Variant, Primary };
enum class LikeEffect : std::uint8_t { None, Scale, Burst };

struct RoundInput {
	double hover = 0.;
	double press = 0.;
	double progress = 1.;
	std::int32_t width = 0;
	Repeat repeat = Repeat::Off;
	bool shuffle = false;
	bool material = false;
	bool focused = false;
};

struct RoundPlan {
	double scale, heartScale, layer;
	std::int32_t alpha;
	Icon icon;
	RoundBackdrop backdrop;
	RoundFocus focus;
	PlaybackInk ink;
	LikeEffect effect;
	std::uint8_t iconSize;
	bool selected;
};

enum class NavAction : std::uint8_t { Active, Centered };
enum class NavBackdrop : std::uint8_t { Plain, Header, Track };

struct NavState {
	Interaction interaction;
	bool centered = false;
	bool active = false;
};

struct NavPlan {
	double fade;
	NavBackdrop backdrop;
	bool centered, hovered, pressed, focused;
};

extern "C" {

RoundChange mokagram_round_button_action(RoundState &state, RoundAction action, bool value);
RoundEdges mokagram_round_button_interaction(RoundState &state, Interaction interaction);
RoundPlan mokagram_round_button_plan(RoundRole role, const RoundState &state, const RoundInput &input);
bool mokagram_nav_button_action(NavState &state, NavAction action, bool value);
NavPlan mokagram_nav_button_plan(
	const NavState &state, double fade, bool hasHeader, bool hasColors, bool focused);

} // extern "C"
} // namespace Mokagram::Music::RustButtonWidget
