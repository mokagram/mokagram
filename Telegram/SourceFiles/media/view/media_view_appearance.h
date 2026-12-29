/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "ui/mokagram_style.h"
#include "styles/style_media_view.h"

namespace Media::View {

[[nodiscard]] inline int ControllerRadius() {
	return Ui::MokagramStyle::UseMaterial3()
		? st::mediaviewControllerRadius
		: style::ConvertScale(9);
}

[[nodiscard]] inline int CaptionRadius() {
	return Ui::MokagramStyle::UseMaterial3()
		? st::mediaviewCaptionRadius
		: style::ConvertScale(6);
}

[[nodiscard]] inline int StoryRadius() {
	return Ui::MokagramStyle::UseMaterial3()
		? st::storiesRadius
		: style::ConvertScale(8);
}

} // namespace Media::View
