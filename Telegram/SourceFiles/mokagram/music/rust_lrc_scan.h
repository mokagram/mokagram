// This file is part of mokaGram, https://github.com/mokagram/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
#pragma once

#include <cstddef>
#include <cstdint>

namespace Mokagram::Music {

extern "C" bool mokagram_rust_scan_lrc(
	const std::uint16_t *input,
	std::size_t size,
	void *context,
	void (*emitStamp)(void *, std::int64_t, std::size_t, std::size_t));

} // namespace Mokagram::Music
