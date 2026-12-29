// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
#pragma once

#include <cstdint>

namespace Mokagram::Music::QueuePolicy {

struct State {
	std::int32_t count;
	std::int32_t current;
	bool radio;
	bool radioExhausted;
	bool stream;
	bool repeatOne;
	bool repeatAll;
	bool shuffle;
};

enum class Action : std::int32_t {
	None,
	Play,
	PlaySkippingUnavailable,
	Refill,
	StartStream,
};

struct Advance {
	Action action;
	std::int32_t index;
};

// Only queue control lives here. Track rows, live sessions, and radio cursor
// identities stay in the host. In the Rust build the host only reads fields.
struct Runtime {
	std::uint64_t playbackGeneration = 0;
	std::uint64_t streamGeneration = 1;
	std::uint64_t radioGeneration = 0;
	std::int32_t index = -1;
	bool custom = false;
	bool recorded = true;
	bool stream = false;
	bool refilling = false;
	bool waiting = false;
};

struct StreamRequest {
	std::uint64_t generation;

	explicit operator bool() const { return generation != 0; }
};

struct RadioRequest {
	std::uint64_t generation;
	std::uint64_t playbackGeneration;
};

struct RadioRuntime {
	bool exhausted = false;
	bool loading = false;
};

enum class RadioRefill : std::int32_t {
	Idle,
	Fetch,
	Exhausted,
};

extern "C" {

using Setting = bool (*)();
using RandomIndex = std::int32_t (*)(std::int32_t count);

void mokagram_queue_reset_session(Runtime &runtime);
void mokagram_queue_replace_tracks(Runtime &runtime, bool stream);
void mokagram_queue_set_custom(Runtime &runtime, bool custom);
std::uint64_t mokagram_queue_begin_playback_request(Runtime &runtime);
std::uint64_t mokagram_queue_select_track(
	Runtime &runtime,
	std::int32_t index,
	bool providerChanged);
void mokagram_queue_playback_started(Runtime &runtime, bool recordListen);
bool mokagram_queue_record_listen(Runtime &runtime, bool hasTrack);

RadioRequest mokagram_queue_begin_radio_request(Runtime &runtime);
bool mokagram_queue_valid_radio_request(
	const Runtime &runtime,
	RadioRequest request);
void mokagram_queue_cancel_radio_request(Runtime &runtime);
void mokagram_queue_commit_radio(Runtime &runtime);
bool mokagram_queue_accept_radio_page(
	RadioRuntime &radio,
	bool exhausted,
	bool empty,
	std::int32_t pagesLeft);
RadioRefill mokagram_queue_begin_radio_refill(
	Runtime &runtime,
	RadioRuntime &radio);
void mokagram_queue_finish_radio_refill(RadioRuntime &radio);

void mokagram_queue_invalidate_stream(Runtime &runtime);
void mokagram_queue_wait_for_refill(Runtime &runtime, bool startStream);
StreamRequest mokagram_queue_begin_stream_refill(
	Runtime &runtime,
	Setting enabled);
bool mokagram_queue_keep_video_refill(
	Runtime &runtime,
	StreamRequest request,
	Setting enabled);
bool mokagram_queue_finish_stream_refill(
	Runtime &runtime,
	StreamRequest request);
bool mokagram_queue_take_waiting(Runtime &runtime);

bool mokagram_queue_next_available(State state, Setting streamEnabled);
bool mokagram_queue_previous_available(State state);
Advance mokagram_queue_step(
	State state,
	std::int32_t delta,
	Setting streamEnabled,
	RandomIndex randomIndex);
Advance mokagram_queue_eof(
	State state,
	Setting autoplayEnabled,
	Setting streamEnabled,
	RandomIndex randomIndex);
// Destination or removed row, or -1 to reject the edit.
std::int32_t mokagram_queue_move(
	Runtime &runtime,
	std::int32_t count,
	std::int32_t index,
	std::int32_t delta);
std::int32_t mokagram_queue_remove(
	Runtime &runtime,
	std::int32_t count,
	std::int32_t index);

} // extern "C"
} // namespace Mokagram::Music::QueuePolicy
