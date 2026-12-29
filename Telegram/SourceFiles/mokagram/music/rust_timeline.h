// Mokagram: Rust playback policy for local music. The player owns the timeline
// fields and calls these functions on the main thread.
#pragma once

#include <cstdint>

extern "C" {

[[nodiscard]] bool mokagram_music_receive_timeline(
	std::int64_t *received,
	std::int64_t position,
	std::int64_t duration,
	std::int64_t timestamp,
	std::int64_t readAhead);

[[nodiscard]] bool mokagram_music_buffer_ready(
	std::int64_t position,
	std::int64_t received,
	std::int64_t duration,
	std::int64_t amount);

} // extern "C"
