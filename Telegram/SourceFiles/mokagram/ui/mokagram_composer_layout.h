#pragma once

#include "styles/style_widgets.h"
#include "ui/widgets/fields/input_field.h"

#include <QtGui/QFontMetrics>

#include <algorithm>

namespace Mokagram {

inline void CenterComposerText(style::InputField &field) {
	const auto lineHeight = std::max(
		field.style.lineHeight,
		field.style.font->height);
	const auto verticalSpace = std::max(field.heightMin - lineHeight, 0);
	const auto horizontal = style::ConvertScale(16);
	// Mokagram: align the visible lowercase text with the circular buttons.
	const auto metrics = QFontMetricsF(field.style.font->f);
	const auto drawAscent = lineHeight * .8 - std::max(0., metrics.leading());
	const auto optical = (lineHeight + metrics.xHeight()) / 2. - drawAscent;
	const auto top = std::clamp(
		qRound(verticalSpace / 2. + optical), 0, verticalSpace);
	field.textMargins = QMargins(
		horizontal,
		top,
		horizontal,
		verticalSpace - top);
	field.placeholderFont = field.style.font;
	field.placeholderMargins = QMargins();
}

inline void FitComposerField(
		not_null<Ui::InputField*> field,
		const style::InputField &st) {
	const auto extra = field->fullTextMargins() - st.textMargins;
	field->setDocumentMargin(0.);
	field->setAdditionalMargins(QMargins(extra.left(), 0, extra.right(), 0));
	field->setMinHeight(st.heightMin);
}

} // namespace Mokagram
