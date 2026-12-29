/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include <algorithm>
#include <cmath>

#include "ui/effects/animations.h"

namespace Window {

enum class SlideDirection {
	FromRight,
	FromLeft,
	FromBottom,
};

class SlideAnimation {
public:
	void paintContents(QPainter &p) const;

	[[nodiscard]] float64 progress() const;

	void setDirection(SlideDirection direction);
	void setPixmaps(
		const QPixmap &oldContentCache,
		const QPixmap &newContentCache);
	void setTopBarShadow(bool enabled);
	void setTopSkip(int skip);
	void setTopBarMask(const QPixmap &mask);
	void setWithFade(bool withFade);
	void setDuration(crl::time duration);

	using RepaintCallback = Fn<void()>;
	void setRepaintCallback(RepaintCallback &&callback);

	using FinishedCallback = Fn<void()>;
	void setFinishedCallback(FinishedCallback &&callback);

	void start();

	static const anim::transition &transition() {
		// Mokagram: единая кривая для экранов и внутренних окон.
		// Mokagram: critically damped spring, normalized at the last frame.
		static const auto spring = anim::transition([](float64 delta, float64 dt) {
			const auto x = 7. * std::clamp(dt, 0., 1.);
			return delta * (1. - (1. + x) * std::exp(-x)) / (1. - 8. * std::exp(-7.));
		});
		return spring;
	}

private:
	void animationCallback();

	SlideDirection _direction = SlideDirection::FromRight;
	int _topSkip = 0;
	bool _topBarShadowEnabled = false;
	bool _withFade = false;
	crl::time _duration = 0;

	mutable Ui::Animations::Simple _animation;
	QPixmap _cacheUnder, _cacheOver;
	QPixmap _mask;

	RepaintCallback _repaintCallback;
	FinishedCallback _finishedCallback;

};

} // namespace Window
