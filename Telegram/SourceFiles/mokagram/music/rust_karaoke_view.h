// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
#pragma once

#include "mokagram/music/rust_player_view.h"

namespace Mokagram::Music {

struct LyricWord;

namespace RustKaraokeView {

struct TimedLine {
	std::int64_t start, end;
	std::int32_t index;
};

struct Selection {
	std::int32_t anchor, current;
};

struct Progress {
	std::int64_t start, end, next, position;
	std::int32_t length;
	const LyricWord *words;
	std::size_t count;
};

struct Frame {
	double scroll, fill;
	std::size_t fadingCount;
	std::int32_t current;
	bool scrollReady, changed, layoutChanged, fillChanged;
};

struct Tick {
	double target, elapsed, fill;
	std::int32_t current;
	bool animated, manual;
};

struct Status {
	RustPlayerView::Rect label;
	RustPlayerView::Selection bar;
	double fillWidth;
};

struct CommentRange {
	std::size_t begin, end;
};

struct CommentSlot {
	RustPlayerView::Rect rect;
	int end;
};

struct CommentMetrics {
	RustPlayerView::Size area;
	int step, side, join;
};

extern "C" {

std::int64_t mokagram_karaoke_live_position(
	std::int64_t position,
	std::int64_t elapsed,
	double speed,
	bool playing);
Selection mokagram_karaoke_selection(
	const TimedLine *lines,
	std::size_t count,
	std::int64_t position);
double mokagram_karaoke_progress(const Progress &input);
void mokagram_karaoke_tick(
	Frame &frame,
	const Tick &tick,
	float *weights,
	std::int32_t *fading,
	std::size_t count);
double mokagram_karaoke_scroll(
	double current,
	int pixelDelta,
	int angleDelta,
	bool hasPixels,
	double minimum,
	double maximum);
std::int32_t mokagram_karaoke_line_at(
	const double *tops,
	std::size_t count,
	double offset);
std::int64_t mokagram_karaoke_seek(
	const LyricWord *words,
	std::size_t count,
	std::int32_t cursor,
	std::int64_t rowTime,
	std::int64_t timingOffset);
void mokagram_karaoke_status(
	RustPlayerView::Rect area,
	int maxBarWidth,
	int barHeight,
	int gap,
	int fontHeight,
	double fraction,
	bool recognizing,
	Status &result);
CommentRange mokagram_karaoke_comment_range(
	const TimedLine *comments,
	std::size_t count,
	std::int64_t position);
void mokagram_karaoke_comment_slot(
	const CommentMetrics &metrics,
	int first,
	int count,
	CommentSlot &result);
int mokagram_karaoke_comment_cycle(int selected, int count, bool forward);
void mokagram_karaoke_comment_card(
	RustPlayerView::Rect anchor,
	RustPlayerView::Size area,
	RustPlayerView::Size card,
	int margin,
	int gap,
	RustPlayerView::Point &position);

} // extern "C"
} // namespace RustKaraokeView
} // namespace Mokagram::Music
