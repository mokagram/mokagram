// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
#pragma once

#include "mokagram/music/rust_player_view.h"

#include <QtGui/QFont>
#include <QtGui/QImage>
#include <QtGui/QPainterPath>

class QPainter;
class QTextLine;

namespace Mokagram::Music::PlayerText {

void DrawLabel(QPainter &p, QRectF rect, int flags, const QString &text);

struct MovingTitlePath {
	QString title;
	QFont font;
	qreal baseline = 0.;
	QPainterPath path;
};

void PaintMovingTitle(
		QPainter &p,
		QRect rect,
		const QString &title,
		const QFont &font,
		double elapsedMs,
		qreal dpr,
		MovingTitlePath &cached);

struct GlyphMask {
	QImage white, black;
	QPointF offset;

	[[nodiscard]] qsizetype bytes() const;
};

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
[[nodiscard]] GlyphMask MakeLineMask(const QTextLine &line, double ratio);
[[nodiscard]] bool DrawMask(
	QPainter &p,
	const GlyphMask &mask,
	QPointF origin,
	QColor color,
	RustPlayerView::TextTone tone);
[[nodiscard]] bool DrawScrollingLabel(
	QPainter &p,
	QRect rect,
	const QString &text,
	double elapsedMs,
	double *resumeAtMs = nullptr);
#endif

} // namespace Mokagram::Music::PlayerText
