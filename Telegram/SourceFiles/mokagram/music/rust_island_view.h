// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
#pragma once

#include <cstdint>

namespace Mokagram::Music::RustIslandView {

struct Point {
	double x, y;
};

struct Rect {
	double x, y, width, height;
};

// Composite distances are scaled as a group, just as in the Qt island.
struct Metrics {
	std::int32_t compactHeight, expandedHeight, notchInset, notchTop, floatingExtra;
	std::int32_t padding, compactCover, compactCoverInset, desktopCover, desktopCoverInset;
	std::int32_t fullCover, barsWidth, compactBarsInset, desktopBarsInset;
	std::int32_t barsHeight, desktopBarsLow, desktopBarsHigh;
	std::int32_t titleInset, titleGap, infoHeight, detailsWidth;
	std::int32_t progressY, desktopProgressHeight, trackHeight, halfTrackHeight;
	std::int32_t volumeY, volumeInset, volumeTrailing;
	std::int32_t transportY, transportFar, transportNear, small, smallSlot, smallGap;
	std::int32_t heartTop, desktopControlInset, speakerInset;
	std::int32_t largeHit, smallHit, trackHitY, volumeHitX;
};

enum class Part : std::uint8_t {
	None, Body, Cover, Heart, Shuffle, Previous, Play, Next, Repeat,
	Progress, Speaker, Volume, Filter, Lyrics, Queue,
};

enum class HeaderRect : std::uint8_t { Cover, Bars, Title };
enum class Track : std::uint8_t { Progress, Volume };
enum class PaintPass : std::uint8_t { Cover, Bars, Heart, CompactTitle, Expanded };
enum class Damage : std::uint8_t { Cover, BarsOnly };
enum class Press : std::uint8_t { None, Seek, Volume, Highlight };
enum class Release : std::uint8_t { None, Seek, Volume, Activate };

// The callbacks run synchronously and are queried only when their values matter.
struct HitGeometry {
	const void *context;
	Rect (*fullFrame)(const void *context);
	std::int32_t (*timeWidth)(const void *context);
};

struct PaintSink {
	const void *context;
	bool (*needsPass)(const void *context, Damage damage);
	void (*emit)(const void *context, PaintPass pass, double opacity);
};

extern "C" {

Rect mokagram_island_view_shape(
	const Metrics &metrics, Rect spring, bool desktop, int notchHeight, double expanded);
Rect mokagram_island_view_frame(
	const Metrics &metrics, double center, int origin, int width, int notchHeight, bool compact);
Rect mokagram_island_view_header_rect(
	const Metrics &metrics, const Rect &compact, const Rect &full,
	bool desktop, double expanded, HeaderRect kind);
Point mokagram_island_view_center(const Metrics &metrics, const Rect &full, bool desktop, Part part);
Point mokagram_island_view_heart(
	const Metrics &metrics, const Rect &compact, Point target, double expanded);
Rect mokagram_island_view_track_rect(
	const Metrics &metrics, const Rect &full, bool desktop, Track track, int timeWidth);
Part mokagram_island_view_hit(
	const Metrics &metrics, const Rect &shape, Point point, bool inside,
	bool desktop, double expanded, HitGeometry geometry);
double mokagram_island_view_ratio(const Rect &rect, double x);
void mokagram_island_view_paint(
	const Metrics &metrics, double alpha, double width, double expanded,
	bool compactTitleEnabled, PaintSink sink);
bool mokagram_island_view_clickable(Part part, bool wantsExpanded);
Press mokagram_island_view_press(Part part, bool hasLength);
Release mokagram_island_view_release(Part pressed, Part dragging, Part hovered);

} // extern "C"
} // namespace Mokagram::Music::RustIslandView
