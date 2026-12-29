// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
#pragma once

namespace Mokagram::Music::RustPlayerControls {

struct VolumeSlider {
	bool hovered = false;
};

struct VolumeControl {
	bool muted = false;
};

struct VolumePaint {
	double x;
	bool fill, knob;
};

struct VolumeRefresh {
	double value;
	bool remember, muteChanged, muted;
};

struct VolumeToggle {
	double value;
	bool remember;
};

struct Segmented {
	int index = 0;
};

struct SegmentPaint {
	double x, width;
};

struct SegmentLabel {
	double x, inkMix;
};

extern "C" {

bool mokagram_volume_hover(VolumeSlider &state, bool hovered, bool changing, bool focused);
bool mokagram_volume_highlight(const VolumeSlider &state, bool changing, bool focused);
VolumePaint mokagram_volume_paint(double from, double to, double value, double highlight);
VolumeRefresh mokagram_volume_refresh(VolumeControl &state, double value, bool changing);
VolumeToggle mokagram_volume_toggle(double value, double remembered);

int mokagram_segmented_pick(int x, int width, int count);
int mokagram_segmented_select(Segmented &state, int index);
SegmentPaint mokagram_segmented_paint(int width, int inset, int count, double at);
SegmentLabel mokagram_segmented_label(int inset, double width, double at, int index);

} // extern "C"
} // namespace Mokagram::Music::RustPlayerControls
