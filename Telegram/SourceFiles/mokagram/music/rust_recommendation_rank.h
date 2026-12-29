// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

namespace Mokagram::Music::RustRecommendation {

inline constexpr auto kNoTimestamp = std::numeric_limits<std::int64_t>::min();

struct Eligibility {
	std::int64_t finishedAt = kNoTimestamp;
	std::int64_t partialAt = kNoTimestamp;
	std::int64_t skippedAt = kNoTimestamp;
	std::int32_t durationMs = 0;
	bool excluded = false;
	bool blocked = false;
	bool avoidedArtist = false;
};

struct TransitionTrack {
	std::size_t genre;
	std::size_t tagOffset;
	std::size_t tagCount;
	std::int32_t durationMs;
	bool hasId;
};

struct Popularity {
	double playbackLog;
	std::int64_t playbackCount;
	std::int64_t likesCount;
	std::int64_t createdAt;
};

struct Candidate {
	TransitionTrack track;
	std::size_t origin;
	std::size_t keys[3]; // zero is not a key
	Popularity popularity;
	std::int64_t shownAt;
	double seedHits;
	double artistAffinity;
	double artistTanh;
	double genreTanh;
	double tagAffinity;
	double sessionGenre;
	double sessionTags;
	bool cyrillic;
};

struct SimilarCandidate {
	std::size_t origin;
	std::size_t genre;
	Popularity popularity;
	double seedHits;
	double semantic;
	double tagAffinity;
	double artistTanh;
	bool hasArtist;
	bool sameGenre;
	bool sameOrigin;
};

struct Scored {
	std::size_t index;
	double value;
};

struct ActiveScore {
	std::size_t next;
	double value;
};

struct PickOptions {
	std::int64_t now;
	double cyrillicShare;
	std::size_t wanted;
};

struct PickScratch {
	ActiveScore *active; // candidateCount entries, no initialization required
	std::uint8_t *selectedKeys;
	std::size_t keyCount;
	std::size_t *originCounts;
	std::size_t originCount;
	std::size_t *genreCounts;
	std::size_t genreCount;
};

using Random01 = double (*)();

extern "C" {

bool mokagram_recommendation_eligible(
	const Eligibility *eligibility,
	std::int64_t now,
	bool likesLong);

// Counts and selectedKeys start at zero. Output has room for min(wanted, candidateCount)
// indices. Artist and genre ids index the respective counters (genre 0 means empty).
std::size_t mokagram_recommendation_pick(
	const Candidate *candidates,
	std::size_t candidateCount,
	const TransitionTrack *current,
	const std::size_t *tags,
	std::size_t tagCount,
	const PickOptions *options,
	const PickScratch *scratch,
	std::size_t *output,
	Random01 random01);

// Score in collection order (one draw per candidate), then let the caller apply the
// existing C++ std::sort before handing the scores back for diversity selection.
void mokagram_recommendation_score_similar(
	const SimilarCandidate *candidates,
	std::size_t candidateCount,
	std::int64_t now,
	Scored *scored,
	Random01 random01);

std::size_t mokagram_recommendation_pick_similar(
	const SimilarCandidate *candidates,
	std::size_t candidateCount,
	const Scored *sorted,
	std::size_t wanted,
	std::size_t *originCounts,
	std::size_t originCount,
	std::size_t *genreCounts,
	std::size_t genreCount,
	std::size_t *output);

} // extern "C"
} // namespace Mokagram::Music::RustRecommendation
