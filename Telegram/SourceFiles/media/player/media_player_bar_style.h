/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "ui/mokagram_style.h"
#include "styles/style_media_player.h"

namespace Media::Player {

[[nodiscard]] inline int PlayerBarHeight() {
	return Ui::MokagramStyle::UseMaterial3()
		? st::mediaPlayerHeight
		: st::mediaPlayerHeightClassic;
}

[[nodiscard]] inline int PlayerBarNameTop() {
	return Ui::MokagramStyle::UseMaterial3()
		? st::mediaPlayerNameTop
		: st::mediaPlayerNameTopClassic;
}

[[nodiscard]] inline int PlayerBarPlayLeft() {
	return Ui::MokagramStyle::UseMaterial3()
		? st::mediaPlayerPlayLeft
		: st::mediaPlayerPlayLeftClassic;
}

[[nodiscard]] inline int PlayerBarPlayTop() {
	return Ui::MokagramStyle::UseMaterial3()
		? st::mediaPlayerPlayTop
		: st::mediaPlayerPlayTopClassic;
}

[[nodiscard]] inline const style::FilledSlider &PlayerBarPlaybackStyle() {
	return Ui::MokagramStyle::UseMaterial3()
		? st::mediaPlayerPlayback
		: st::mediaPlayerPlaybackClassic;
}

[[nodiscard]] inline const style::IconButton &PlayerBarVolumeStyle() {
	return Ui::MokagramStyle::UseMaterial3()
		? st::mediaPlayerVolumeToggle
		: st::mediaPlayerVolumeToggleClassic;
}

} // namespace Media::Player
