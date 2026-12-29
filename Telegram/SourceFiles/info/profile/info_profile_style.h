/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "ui/mokagram_style.h"
#include "styles/style_info.h"

namespace Info::Profile {

[[nodiscard]] inline const style::SettingsButton &ProfileRowStyle() {
	if (Ui::MokagramStyle::UseMaterial3()) {
		return st::infoSharedMediaButton;
	}
	static const auto classic = [] {
		auto result = st::infoSharedMediaButton;
		result.padding.setLeft(style::ConvertScale(79));
		result.padding.setTop(style::ConvertScale(10));
		result.padding.setBottom(style::ConvertScale(8));
		result.iconLeft = style::ConvertScale(22);
		return result;
	}();
	return classic;
}

[[nodiscard]] inline QPoint ProfileRowIconPosition() {
	return Ui::MokagramStyle::UseMaterial3()
		? st::infoSharedMediaButtonIconPosition
		: QPoint(st::infoSharedMediaButtonIconPosition.x(), style::ConvertScale(3));
}

} // namespace Info::Profile
