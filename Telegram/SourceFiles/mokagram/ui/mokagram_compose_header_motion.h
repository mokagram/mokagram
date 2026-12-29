#pragma once

#include "ui/effects/animations.h"
#include "ui/painter.h"
#include "ui/power_saving.h"
#include "ui/widgets/buttons.h"

#include <QtCore/QtMath>
#include <QtWidgets/QGraphicsOpacityEffect>

namespace Mokagram {

class ComposeHeaderMotion final {
public:
	[[nodiscard]] static bool Enabled() {
		return !anim::Disabled() && !PowerSaving::On(PowerSaving::kAnimations);
	}

	template <typename Update>
	bool setShown(bool shown, bool animate, Update &&update) {
		if ((!animate || !Enabled()) && _animation.animating()) {
			_animation.stop();
			_shown = shown;
			_frame = {};
			return true;
		} else if (shown == _shown) {
			return false;
		}
		const auto from = progress();
		_shown = shown;
		if (animate && Enabled() && from != float64(shown)
			&& (shown || !_frame.isNull())) {
			_animation.start(
				[this, update = std::forward<Update>(update)](float64 value) {
					// Reading progress on the last frame can release the callback.
					const auto repaint = update;
					if (value == 0. && !_shown) {
						_frame = {};
					}
					repaint();
				},
				from,
				float64(shown),
				shown ? crl::time(180) : crl::time(200),
				anim::sineInOut);
		} else {
			_animation.stop();
			_frame = {};
		}
		return true;
	}

	void reset() {
		_animation.stop();
		_shown = false;
		_frame = {};
	}

	[[nodiscard]] bool occupiesSpace() const {
		return _shown || _animation.animating();
	}

	[[nodiscard]] bool shown() const {
		return _shown;
	}

	[[nodiscard]] float64 progress() const {
		return _animation.value(_shown ? 1. : 0.);
	}

	[[nodiscard]] int offset() const {
		return occupiesSpace()
			? anim::interpolate(style::ConvertScale(8), 0, progress())
			: 0;
	}

	void updateCloseButton(not_null<Ui::IconButton*> button) const {
		const auto opacity = progress();
		auto effect = static_cast<QGraphicsOpacityEffect*>(button->graphicsEffect());
		if (!effect && opacity < 1. && _shown) {
			effect = new QGraphicsOpacityEffect(button);
			button->setGraphicsEffect(effect);
		}
		if (effect) {
			effect->setOpacity(opacity);
			effect->setEnabled(_shown && opacity < 1.);
		}
	}

	[[nodiscard]] QImage *prepareFrame(QSize size, int maxWidth, qreal ratio) {
		if (!Enabled() || size.isEmpty()) {
			_frame = {};
			return nullptr;
		}
		// Reserve the expanded width once, rather than reallocating as Send merges.
		const auto pixels = QSize(
			qCeil(std::max(size.width(), maxWidth) * ratio),
			qCeil(size.height() * ratio));
		if (_frame.size() != pixels || _frame.devicePixelRatio() != ratio) {
			_frame = QImage(pixels, QImage::Format_ARGB32_Premultiplied);
			_frame.setDevicePixelRatio(ratio);
		}
		if (_frame.isNull()) {
			return nullptr;
		}
		_frameSize = size;
		_frame.fill(Qt::transparent);
		return &_frame;
	}

	// Reuse the last painted frame on exit: the draft and its hit targets
	// change immediately, even if the old panel is still fading out.
	void paintFrame(QPainter &p, QRect area, const style::IconButton &close) {
		if (_frame.isNull()) {
			return;
		}
		const auto opacity = progress();
		if (opacity == 0. && !_shown) {
			_frame = {};
			return;
		}
		p.save();
		p.setOpacity(opacity);
		const auto width = _frameSize.width();
		const auto x = rtl() ? area.right() + 1 - width : area.x();
		const auto size = QSizeF(_frameSize);
		p.drawImage(
			QRectF(QPointF(x, area.y()), size),
			_frame,
			QRectF(QPointF(), size * _frame.devicePixelRatio()));
		if (!_shown) {
			const auto left = rtl() ? x : x + width - close.width;
			const auto top = area.y() + (area.height() - close.height) / 2;
			const auto iconX = (close.iconPosition.x() < 0)
				? (close.width - close.icon.width()) / 2
				: close.iconPosition.x();
			const auto iconY = (close.iconPosition.y() < 0)
				? (close.height - close.icon.height()) / 2
				: close.iconPosition.y();
			p.translate(left, top);
			close.icon.paint(p, QPoint(iconX, iconY), close.width);
		}
		p.restore();
	}

private:
	Ui::Animations::Simple _animation;
	QImage _frame;
	QSize _frameSize;
	bool _shown = false;
};

} // namespace Mokagram
