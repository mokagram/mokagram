// This file is part of mokaGram, https://github.com/mokagram/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
#pragma once

#include <cstddef>
#include <cstdint>

namespace Mokagram::Music {

struct RustLyricToken {
	int id;
	int from;
	int to;
	int weight;
};

struct RustHeardLyricToken {
	int id;
	int word;
};

// Counts must be 1..4096. Buffers must not overlap. Path takes sourceCount *
// heardCount uninitialized bytes. Scores takes heardCount zeroes, and
// matches takes sourceCount entries initialized to -1. Traceback writes original
// recognized word indices, not heard-token offsets, to the matched entries.
extern "C" void mokagram_rust_lyrics_find_matches(
	const RustLyricToken *source,
	std::size_t sourceCount,
	const RustHeardLyricToken *heard,
	std::size_t heardCount,
	std::uint8_t *path,
	std::int64_t *scores,
	int *matches) noexcept;

} // namespace Mokagram::Music
