#pragma once

#include <cstddef>
#include <cstdint>

namespace Mokagram::Music {

struct RustAudioCacheEntry {
	std::int64_t size;
	std::uint8_t isProtected;
	std::uint8_t shouldDelete;
};

// Entries are newest first. Writes deletion flags and returns 1 if the
// protected entries alone exceed either quota, or 0 otherwise.
extern "C" std::uint8_t mokagram_rust_trim_audio_cache(
	RustAudioCacheEntry *entries,
	std::size_t count,
	std::int64_t maxBytes,
	std::size_t maxFiles) noexcept;

} // namespace Mokagram::Music
