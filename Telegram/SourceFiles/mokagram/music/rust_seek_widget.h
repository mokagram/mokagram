// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
#pragma once

#include <cstddef>
#include <cstdint>

namespace Mokagram::Music::RustSeekWidget {

// Zero-initialized inline storage. After initialization, only Rust mutates it.
struct State {
	double progress = 0.;
	double drag = 0.;
	double wavePhase = 0.;
	double waveAmplitude = 0.;
	std::int64_t duration = 0;
	bool thin = false;
	bool over = false;
	bool dragging = false;
	bool expressive = false;
	bool wavePlaying = false;
};

enum class PointerEvent : std::uint8_t { Enter, Leave, Press, Release };
enum class WaveMode : std::uint8_t { Hidden, Still, Moving };

struct TrackPaint {
	double x, y, width, height;
	double fillWidth, lineRadius, fillRadius;
	double knobX, knobY, knobRadius;
	bool drawFill, drawKnob;
};

struct WaveMetrics {
	std::int32_t length, amplitude, sample, gap, handle, handleHeight;
};

struct WavePaint {
	double centerY, inactiveFrom;
	double handleX, handleY, handleWidth, handleHeight, handleRadius;
};

struct WavePoint {
	double x, y;
};

struct WaveSink {
	void *context;
	// Points are borrowed for this callback only. A curve may span several batches.
	void (*append)(void *context, const WavePoint *points, std::size_t count);
};

struct PreviewMetrics {
	std::int32_t widgetX, widgetY, widgetWidth, parentWidth;
	std::int32_t textWidth, padding, offset, height;
};

struct PreviewGeometry {
	std::int32_t x, y, width, height;
};

extern "C" {

bool mokagram_seek_widget_set_duration(State &state, std::int64_t duration);
bool mokagram_seek_widget_set_expressive(State &state, bool expressive, bool playing);
void mokagram_seek_widget_set_thin(State &state, bool thin);
// True when Qt should repaint for the new progress.
bool mokagram_seek_widget_set_progress(State &state, double value);
// True when Qt should start the grow animation. Release leaves the drag value
// available for the separate move and commit after the animation starts.
bool mokagram_seek_widget_pointer(State &state, PointerEvent event, bool releaseInside = false);
void mokagram_seek_widget_move_drag(State &state, std::int32_t width, std::int32_t x);
void mokagram_seek_widget_commit_drag(State &state);
double mokagram_seek_widget_grow_target(const State &state);
WaveMode mokagram_seek_widget_wave_mode(const State &state);
// True when the paused wave has finished decaying.
bool mokagram_seek_widget_advance_wave(State &state, double elapsed);
TrackPaint mokagram_seek_widget_track(
	const State &state,
	std::int32_t width,
	std::int32_t height,
	double thinBaseHeight,
	double grow);
WavePaint mokagram_seek_widget_wave(
	const State &state,
	std::int32_t width,
	std::int32_t height,
	const WaveMetrics &metrics,
	WaveSink sink);
// A negative result means Qt should hide the preview.
std::int64_t mokagram_seek_widget_preview_seconds(
	const State &state,
	bool visible,
	std::int32_t width,
	std::int32_t x);
PreviewGeometry mokagram_seek_widget_preview_geometry(std::int32_t x, const PreviewMetrics &metrics);

} // extern "C"
} // namespace Mokagram::Music::RustSeekWidget
