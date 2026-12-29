// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
#include "mokagram/music/mokagram_player_text.h"

#include <QtGui/QPainter>
#include <QtGui/QFontMetricsF>

#include <algorithm>
#include <cmath>

#include "ui/painter.h"
#include "ui/style/style_core.h"

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
#include <QtCore/QCache>
#include <QtGui/QGlyphRun>
#include <QtGui/QRawFont>
#include <QtGui/QTextLayout>

#include <memory>
#endif

namespace Mokagram::Music::PlayerText {

void PaintMovingTitle(
		QPainter &p,
		QRect rect,
		const QString &title,
		const QFont &font,
		double elapsedMs,
		qreal dpr,
		MovingTitlePath &cached) {
	if (rect.isEmpty() || title.isEmpty()) return;
	const auto metrics = QFontMetricsF(font);
	const auto textWidth = metrics.horizontalAdvance(title);
	p.setFont(font);
	if (textWidth <= rect.width()) {
		p.drawText(rect, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine, title);
		return;
	}

	const auto speed = style::ConvertScale(38) / 1000.;
	const auto distance = textWidth + style::ConvertScale(36);
	const auto pause = 1100.;
	const auto ramp = 300.;
	const auto travel = distance / speed + ramp;
	const auto cycle = pause + travel;
	const auto elapsed = std::fmod(double(elapsedMs), cycle);
	const auto time = std::max(elapsed - pause, 0.);
	const auto remaining = travel - time;
	const auto offset = (time < ramp)
		? speed * time * time / (2. * ramp)
		: (remaining < ramp)
		? distance - speed * remaining * remaining / (2. * ramp)
		: speed * (time - ramp / 2.);
	const auto color = p.pen().color();
	auto text = QImage(
		QSize(int(std::ceil(rect.width() * dpr)), int(std::ceil(rect.height() * dpr))),
		QImage::Format_ARGB32_Premultiplied);
	text.setDevicePixelRatio(dpr);
	text.fill(Qt::transparent);
	{
		auto layer = QPainter(&text);
		auto hq = PainterHighQualityEnabler(layer);
		const auto baseline = (rect.height() + metrics.ascent() - metrics.descent()) / 2.;
		if (cached.title != title || cached.font != font || cached.baseline != baseline) {
			cached = { title, font, baseline, QPainterPath() };
			cached.path.addText(QPointF(0., baseline), font, title);
			if (font.underline()) {
				cached.path.addRect(QRectF(
					0., baseline + metrics.underlinePos(), textWidth, metrics.lineWidth()));
			}
		}
		const auto &glyphs = cached.path;
		layer.translate(-offset, 0.);
		layer.fillPath(glyphs, color);
		if (distance - offset < rect.width()) {
			layer.translate(distance, 0.);
			layer.fillPath(glyphs, color);
		}
		layer.resetTransform();
		layer.setCompositionMode(QPainter::CompositionMode_DestinationIn);
		const auto feather = std::min<double>(style::ConvertScale(14), rect.width() / 2.);
		auto mask = QLinearGradient(0., 0., rect.width(), 0.);
		mask.setColorAt(0., QColor(0, 0, 0, qRound(
			255. * (1. - std::clamp(std::min(offset, distance - offset) / feather, 0., 1.)))));
		mask.setColorAt(feather / double(rect.width()), Qt::black);
		mask.setColorAt(1. - feather / double(rect.width()), Qt::black);
		mask.setColorAt(1., Qt::transparent);
		layer.fillRect(QRect(QPoint(), rect.size()), mask);
	}
	p.drawImage(rect.topLeft(), text);
}


#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
namespace {

constexpr auto kMaskCacheBytes = qsizetype(8 * 1024 * 1024);
constexpr auto kMaskPixels = kMaskCacheBytes / (2 * qsizetype(sizeof(std::uint32_t)));
constexpr auto kPlainTone = RustPlayerView::TextTone{ 1., 1., 0., 0. };

template <typename Draw>
[[nodiscard]] GlyphMask MakeMask(QRectF bounds, double ratio, Draw draw) {
	if (bounds.isEmpty() || ratio <= 0. || bounds.width() * ratio > kMaskPixels
		|| bounds.height() * ratio > kMaskPixels) {
		return {};
	}
	const auto pixels = QRectF(bounds.topLeft() * ratio, bounds.size() * ratio).toAlignedRect();
	if (pixels.isEmpty() || std::int64_t(pixels.width()) * pixels.height() > kMaskPixels) {
		return {};
	}
	const auto offset = QPointF(pixels.topLeft()) / ratio;
	const auto extract = [&](QColor ink) {
		auto image = QImage(pixels.size(), QImage::Format_ARGB32_Premultiplied);
		if (image.isNull()) {
			return image;
		}
		image.setDevicePixelRatio(ratio);
		image.fill(Qt::transparent);
		auto painter = QPainter(&image);
		painter.setRenderHint(QPainter::TextAntialiasing);
		painter.setPen(ink);
		draw(painter, offset);
		painter.end();
		return image;
	};
	// Two reference inks let Rust distinguish font coverage from intrinsic glyph color.
	return { extract(Qt::white), extract(Qt::black), offset };
}

struct Label {
	QString text;
	QFont font;
	QSizeF size;
	double ratio;
	int flags;
	Qt::LayoutDirection direction;
	bool scrolling;

	friend bool operator==(const Label &, const Label &) = default;
	friend size_t qHash(const Label &k, size_t seed) {
		return qHashMulti(seed, k.text, k.font, k.size.width(), k.size.height(),
			k.ratio, k.flags, int(k.direction), k.scrolling);
	}
};

[[nodiscard]] const GlyphMask *LabelMask(QPainter &p, const Label &key) {
	static auto cache = QCache<Label, GlyphMask>(kMaskCacheBytes);
	if (const auto mask = cache.object(key)) {
		return mask;
	}
	const auto rect = QRectF(QPointF(), key.size);
	const auto outset = style::ConvertScale(2);
	const auto bounds = key.scrolling ? rect : p.boundingRect(rect, key.flags, key.text)
		.adjusted(-outset, -outset, outset, outset).intersected(rect);
	auto mask = std::make_unique<GlyphMask>(MakeMask(bounds, key.ratio, [&](QPainter &text, QPointF offset) {
		text.setFont(key.font);
		text.setLayoutDirection(key.direction);
		text.drawText(rect.translated(-offset), key.flags, key.text);
	}));
	if (mask->white.isNull() || mask->black.isNull()) {
		return nullptr;
	}
	const auto cost = mask->bytes();
	return cache.insert(key, mask.release(), cost) ? cache.object(key) : nullptr;
}

struct TextRasterKey {
	qint64 white;
	qint64 black;
	QRgb color;
	int opacity;

	friend bool operator==(const TextRasterKey &, const TextRasterKey &) = default;
	friend size_t qHash(const TextRasterKey &key, size_t seed) {
		return qHashMulti(seed, key.white, key.black, key.color, key.opacity);
	}
};

[[nodiscard]] bool Draw(
		QPainter &p,
		const GlyphMask &mask,
		QPointF origin,
		QColor color,
		RustPlayerView::TextTone tone,
		RustPlayerView::TextMotion motion,
		int width) {
	if (mask.white.isNull() || mask.black.isNull() || width <= 0) {
		return false;
	}
	const auto &white = mask.white;
	const auto at = origin + mask.offset;
	const auto ratio = white.devicePixelRatio();
	if (p.hasClipping() && !p.clipBoundingRect().intersects(
			QRectF(at, QSizeF(width / ratio, white.height() / ratio)))) {
		return true;
	}
	// Rust rounds the uniform tone to an 8-bit multiplier before blending.
	const auto cacheable = width == white.width() && motion.distance <= 0.
		&& (tone.left == tone.right || tone.end <= tone.start);
	const auto key = TextRasterKey{
		white.cacheKey(),
		mask.black.cacheKey(),
		color.rgba(),
		cacheable ? qRound(std::clamp(tone.left, 0., 1.) * 255.) : 0,
	};
	static auto cache = QCache<TextRasterKey, QImage>(kMaskCacheBytes);
	if (cacheable) {
		if (const auto image = cache.object(key)) {
			p.drawImage(at, *image);
			return true;
		}
	}
	// Karaoke gradients and scrolling titles change every frame. Reuse the
	// storage separately from the immutable, uniformly tinted text cache.
	static auto scratch = QCache<QSize, QImage>(2 * 1024 * 1024);
	const auto size = QSize(width, white.height());
	auto fresh = QImage();
	auto buffer = cacheable ? nullptr : scratch.object(size);
	if (!buffer) {
		fresh = QImage(size, QImage::Format_ARGB32_Premultiplied);
		if (fresh.isNull()) {
			return false;
		}
		// Rust needs initialized storage and overwrites every pixel on success.
		fresh.fill(Qt::transparent);
		buffer = &fresh;
	}
	buffer->setDevicePixelRatio(ratio);
	const auto target = RustPlayerView::RasterTarget{
		reinterpret_cast<std::uint32_t*>(buffer->bits()),
		std::size_t(width), std::size_t(buffer->height()),
	};
	const auto source = RustPlayerView::TextMask{
		reinterpret_cast<const std::uint32_t*>(white.constBits()),
		reinterpret_cast<const std::uint32_t*>(mask.black.constBits()),
		std::size_t(white.width()), std::size_t(white.height()),
	};
	if (!RustPlayerView::mokagram_player_text_paint(target, source, color.rgba(), tone, motion)) {
		return false;
	}
	p.drawImage(at, *buffer);
	const auto cost = fresh.sizeInBytes();
	if (cacheable) {
		cache.insert(key, new QImage(std::move(fresh)), cost);
	} else if (!fresh.isNull() && cost <= scratch.maxCost()) {
		scratch.insert(size, new QImage(std::move(fresh)), cost);
	}
	return true;
}

} // namespace

qsizetype GlyphMask::bytes() const {
	return white.sizeInBytes() + black.sizeInBytes();
}

GlyphMask MakeLineMask(const QTextLine &line, double ratio) {
	auto bounds = QRectF();
	for (const auto &run : line.glyphRuns()) {
		const auto font = run.rawFont();
		const auto indexes = run.glyphIndexes();
		const auto positions = run.positions();
		for (auto i = 0; i != std::min(indexes.size(), positions.size()); ++i) {
			bounds = bounds.united(font.boundingRect(indexes[i]).translated(positions[i]));
		}
	}
	if (bounds.isEmpty()) {
		bounds = line.naturalTextRect();
	}
	const auto outset = style::ConvertScale(2);
	return MakeMask(bounds.adjusted(-outset, -outset, outset, outset), ratio, [&](QPainter &p, QPointF offset) {
		line.draw(&p, -offset);
	});
}

bool DrawMask(
		QPainter &p,
		const GlyphMask &mask,
		QPointF origin,
		QColor color,
		RustPlayerView::TextTone tone) {
	const auto ratio = p.device()->devicePixelRatioF();
	tone.start = (tone.start - mask.offset.x()) * ratio;
	tone.end = (tone.end - mask.offset.x()) * ratio;
	return Draw(p, mask, origin, color, tone, {}, mask.white.width());
}

bool DrawScrollingLabel(
		QPainter &p,
		QRect rect,
		const QString &text,
		double elapsedMs,
		double *resumeAtMs) {
	if (resumeAtMs) *resumeAtMs = 0.;
	if (rect.isEmpty() || text.isEmpty()) {
		return true;
	}
	constexpr auto flags = Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine;
	const auto advance = QFontMetricsF(p.font()).horizontalAdvance(text);
	if (advance <= rect.width()) {
		DrawLabel(p, rect, flags, text);
		return true;
	}
	const auto ratio = p.device()->devicePixelRatioF();
	const auto key = Label{ text, p.font(), QSizeF(std::ceil(advance) + style::ConvertScale(2), rect.height()),
		ratio, flags, p.layoutDirection(), true };
	const auto mask = LabelMask(p, key);
	if (!mask) {
		return false;
	}
	const auto motion = RustPlayerView::TextMotion{
		.elapsedMs = elapsedMs,
		.distance = (advance + style::ConvertScale(36)) * ratio,
		.speed = style::ConvertScale(38) * ratio / 1000.,
		.feather = style::ConvertScale(14) * ratio,
	};
	if (resumeAtMs) {
		*resumeAtMs = RustPlayerView::mokagram_player_text_scroll_resume(motion);
	}
	return Draw(p, *mask, rect.topLeft(), p.pen().color(), kPlainTone, motion,
		int(std::ceil(rect.width() * ratio)));
}
#endif // MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW

void DrawLabel(QPainter &p, QRectF rect, int flags, const QString &text) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	if (rect.isEmpty() || text.isEmpty()) {
		return;
	}
	const auto key = Label{ text, p.font(), rect.size(), p.device()->devicePixelRatioF(),
		flags, p.layoutDirection(), false };
	if (const auto mask = LabelMask(p, key)) {
		if (DrawMask(p, *mask, rect.topLeft(), p.pen().color(), kPlainTone)) {
			return;
		}
	}
#endif
	p.drawText(rect, flags, text);
}

} // namespace Mokagram::Music::PlayerText
