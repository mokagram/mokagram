/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "ui/boxes/collectible_info_box.h"

#include "base/unixtime.h"
#include "core/file_utilities.h"
#include "info/channel_statistics/earn/earn_format.h"
#include "lang/lang_keys.h"
#include "lottie/lottie_icon.h"
#include "settings/settings_common.h"
#include "ui/layers/generic_box.h"
#include "ui/text/format_values.h"
#include "ui/text/text_utilities.h"
#include "ui/toast/toast.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/labels.h"
#include "ui/dynamic_image.h"
#include "ui/painter.h"

#include "styles/style_boxes.h"
#include "styles/style_giveaway.h"
#include "styles/style_chat_helpers.h"
#include "styles/style_collectible_info_box.h"
#include "styles/style_credits.h"
#include "styles/style_layers.h"

#include "ui/abstract_button.h"
#include "ui/wrap/vertical_layout.h"
#include <QtCore/QCryptographicHash>
#include <QtCore/QTimer>
#include <cmath>
#include <QtCore/QCache>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtCore/QtEndian>
#include <QtGui/QFontDatabase>
#include <QtGui/QPainterPath>
#include <QtCore/QRegularExpression>
#include <QtGui/QGuiApplication>

namespace Ui {
namespace {

[[nodiscard]] QString FormatEntity(CollectibleType type, QString entity) {
	switch (type) {
	case CollectibleType::Phone: {
		static const auto kNonDigits = QRegularExpression(u"[^\\d]"_q);
		entity.replace(kNonDigits, QString());
	} return Ui::FormatPhone(entity);
	case CollectibleType::Username:
		return entity.startsWith('@') ? entity : ('@' + entity);
	}
	Unexpected("CollectibleType in FormatEntity.");
}

[[nodiscard]] QString FormatDate(TimeId date) {
	return langDateTime(base::unixtime::parse(date));
}

[[nodiscard]] TextWithEntities FormatPrice(const CollectibleInfo &info) {
	auto minor = Info::ChannelEarn::MinorPart(info.cryptoAmount);
	if (minor.size() == 1 && minor.at(0) == '.') {
		minor += '0';
	}
	auto price = (info.cryptoCurrency == u"TON"_q)
		? Ui::Text::IconEmoji(
			&st::tonIconEmoji
		).append(
			Info::ChannelEarn::MajorPart(info.cryptoAmount)
		).append(minor)
		: TextWithEntities{ ('{'
			+ info.cryptoCurrency + ':' + QString::number(info.cryptoAmount)
			+ '}') };
	const auto fiat = Ui::FillAmountAndCurrency(info.amount, info.currency);
	return Ui::Text::Wrapped(
		price,
		EntityType::Bold
	).append(u" ("_q + fiat + ')');
}

[[nodiscard]] object_ptr<Ui::RpWidget> MakeOwnerCell(
		not_null<QWidget*> parent,
		const CollectibleInfo &info) {
	const auto st = &st::defaultMultiSelectItem;
	const auto size = st->height;
	auto result = object_ptr<Ui::FixedHeightWidget>(parent.get(), size);
	const auto raw = result.data();

	const auto name = info.ownerName;
	const auto userpic = info.ownerUserpic;
	const auto nameWidth = st->style.font->width(name);
	const auto added = size + st->padding.left() + st->padding.right();
	const auto subscribed = std::make_shared<bool>(false);
	raw->paintRequest() | rpl::on_next([=] {
		const auto use = std::min(nameWidth + added, raw->width());
		const auto x = (raw->width() - use) / 2;
		if (const auto available = use - added; available > 0) {
			auto p = QPainter(raw);
			auto hq = PainterHighQualityEnabler(p);
			p.setPen(Qt::NoPen);
			p.setBrush(st->textBg);
			p.drawRoundedRect(x, 0, use, size, size / 2., size / 2.);

			if (!*subscribed) {
				*subscribed = true;
				userpic->subscribeToUpdates([=] { raw->update(); });
			}
			p.drawImage(QRect(x, 0, size, size), userpic->image(size));

			const auto textx = x + size + st->padding.left();
			const auto texty = st->padding.top() + st->style.font->ascent;
			const auto text = (use == nameWidth + added)
				? name
				: st->style.font->elided(name, available);
			p.setPen(st->textFg);
			p.setFont(st->style.font);
			p.drawText(textx, texty, text);
		}
	}, raw->lifetime());

	return result;
}

using Palette = std::array<uint32, 4>;

[[nodiscard]] Palette LegacyPalette(const QString &username) {
	// Fragment uses four rows of five colors. For cells without a native
	// Telegram backdrop, approximate the gradient from the NFT badge color.
	const auto bytes = QCryptographicHash::hash(
		username.mid(1).toLower().toUtf8(), QCryptographicHash::Sha256);
	const auto key = (uchar(bytes[0]) % 4) * 5
		+ qFromBigEndian<quint32>(bytes.constData()) % 5;
	static constexpr auto colors = std::array<Palette, 20>{{
		{ 0x94b256, 0x3f9855, 0x164621, 0xd4eac4 },
		{ 0xa46e58, 0x74443b, 0x3e0a02, 0xe4b6ac },
		{ 0x61ce91, 0x3ba76e, 0x095231, 0xd5ffe5 },
		{ 0xca7872, 0x984d4b, 0x5a1413, 0xffd9d4 },
		{ 0xc2af64, 0x887e45, 0x594c04, 0xf5ebbc },
		{ 0xb58dff, 0x8d66e3, 0x4a179d, 0xe8dfff },
		{ 0x51bba3, 0x288576, 0x004634, 0xcbfff1 },
		{ 0x9b69b6, 0x784c9e, 0x471169, 0xe9c9ff },
		{ 0x54d5de, 0x14acb9, 0x005569, 0xd2fbff },
		{ 0xf49b68, 0xd47650, 0x8a3011, 0xffe6cc },
		{ 0xf98974, 0xe06054, 0x93190d, 0xffe1d9 },
		{ 0x363738, 0x0e0f0f, 0x6c6868, 0x8c8f91 },
		{ 0x8394ff, 0x5863d1, 0x242789, 0xdce3ff },
		{ 0x7596f9, 0x6862e4, 0x2828bc, 0xcfddff },
		{ 0x7bcf65, 0x43a34e, 0x10521e, 0xdeffd7 },
		{ 0xdab345, 0xb1802a, 0x7a3100, 0xffedc7 },
		{ 0xca70c6, 0x9662d4, 0x620fb4, 0xebceff },
		{ 0x9aaaba, 0x6f7d8a, 0x303d4a, 0xe3efff },
		{ 0x63b2bd, 0x377e8a, 0x093d49, 0xd0f6ff },
		{ 0xef628c, 0xc74778, 0x860f41, 0xffd5e5 },
	}};
	return colors[key];
}

int Dp(int value) {
	return style::ConvertScale(value);
}

[[nodiscard]] QFont UsernameFont(int size) {
	static const auto family = QFontDatabase::applicationFontFamilies(
		QFontDatabase::addApplicationFont(u":/collectible/username.ttf"_q)
	).value(0);
	auto font = QFont(family);
	font.setPixelSize(size);
	font.setStretch(100);
	return font;
}

void Spark(QPainter &p, QPointF at, double r) {
	const auto c = r * .084;
	auto path = QPainterPath();
	path.moveTo(0, -r);
	path.quadTo(c, -c, r, 0);
	path.quadTo(c, c, 0, r);
	path.quadTo(-c, c, -r, 0);
	path.quadTo(-c, -c, 0, -r);
	p.drawPath(path.translated(at));
}

// Positions, offsets and sizes follow the Android 7438 username header.
struct Motif { int x, y, size, shape; };
constexpr Motif kMotifs[] = {
	{ 150, 22, 7, 0 },
	{ 210, 22, 7, 0 },
	{ 120, 35, 6, 0 },
	{ 240, 35, 6, 0 },
	{ 181, 42, 20, 1 },
	{ 114, 56, 17, 2 },
	{ 246, 56, 17, 3 },
	{ 15, 59, 15, 3 },
	{ 80, 59, 6, 0 },
	{ 280, 58, 6, 0 },
	{ 339, 60, 15, 4 },
	{ 66, 80, 15, 4 },
	{ 297, 83, 17, 2 },
	{ 62, 118, 17, 3 },
	{ 299, 124, 18, 1 },
	{ 45, 129, 6, 0 },
	{ 316, 130, 6, 0 },
	{ 27, 152, 13, 1 },
	{ 85, 148, 6, 0 },
	{ 276, 148, 6, 0 },
	{ 348, 152, 14, 4 },
	{ 83, 168, 17, 4 },
	{ 277, 170, 15, 2 },
	{ 179, 180, 15, 3 },
};

constexpr auto kCardWidth = 368;
constexpr auto kHeaderHeight = 174;
constexpr auto kRevealDuration = crl::time(760);

struct RowTransition {
	crl::time started = 0;
	bool waiting = true;
	bool loaded = false;

	[[nodiscard]] double progress() const {
		if (waiting) return 0.;
		if (!started || anim::Disabled()) return 1.;
		return std::clamp(double(crl::now() - started) / kRevealDuration, 0., 1.);
	}
};

struct ReceiptTransition : RowTransition {
	Palette palette = {};

	void apply(const CollectibleInfo &info, const QString &name) {
		if (!info.date) return;
		palette = info.backdrop.value_or(LegacyPalette(name));
		waiting = false;
		// A receipt present on the first frame came from the cache.
		started = loaded ? crl::now() : 0;
	}

};

struct FragmentOwner {
	QString address;
	crl::time expires = 0;
	QString domain;
};

[[nodiscard]] FragmentOwner ParseFragmentOwner(const QString &html) {
	// Only the summary table identifies the current owner. History below
	// it may list several unrelated wallets.
	static const auto header = QRegularExpression(
		uR"(<th[^>]*>\s*Owner\s*</th>)"_q);
	const auto match = header.match(html);
	if (!match.hasMatch()) return {};
	const auto start = match.capturedEnd();
	const auto end = html.indexOf(u"</table>"_q, start);
	if (end < 0) return {};
	const auto summary = html.mid(start, end - start);
	static const auto link = QRegularExpression(
		uR"re(<a href="https://(?:gram\.org|tonviewer\.com)/(?:address/)?([A-Za-z0-9_-]{48})"[^>]*class="tm-wallet"[^>]*>(.*?)</a>)re"_q,
		QRegularExpression::DotMatchesEverythingOption);
	const auto wallet = link.match(summary);
	if (!wallet.hasMatch()) return {};
	static const auto domain = QRegularExpression(
		uR"(<span class="short">([a-zA-Z0-9_.-]{1,63}\.ton)</span>)"_q,
		QRegularExpression::CaseInsensitiveOption);
	return { wallet.captured(1), crl::now() + 15 * 60 * 1000,
		domain.match(wallet.captured(2)).captured(1) };
}

void LoadFragmentOwner(QWidget *parent, QString username, Fn<void(FragmentOwner)> done) {
	static auto cache = QCache<QString, FragmentOwner>(128);
	static const auto valid = QRegularExpression(u"^[a-z0-9_]{1,32}$"_q);
	username = username.toLower();
	if (!valid.match(username).hasMatch()) return done({});
	if (const auto cached = cache.object(username); cached && cached->expires > crl::now()) {
		done(*cached);
		return;
	}
	const auto network = new QNetworkAccessManager(parent);
	auto request = QNetworkRequest(QUrl(u"https://fragment.com/username/"_q + username));
	request.setTransferTimeout(8000);
	request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
	const auto reply = network->get(request);
	QObject::connect(reply, &QNetworkReply::finished, parent, [=] {
		network->deleteLater();
		if (reply->error() != QNetworkReply::NoError
			|| reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200) return done({});
		const auto result = ParseFragmentOwner(QString::fromUtf8(reply->read(512 * 1024)));
		if (result.address.isEmpty()) return done({});
		cache.insert(username, new FragmentOwner(result));
		done(result);
	});
}

void UsernameCard(
		not_null<GenericBox*> box,
		std::shared_ptr<UsernameState> state,
		const QString &name,
		Fn<void(bool)> copy) {
	const auto receipt = box->lifetime().make_state<ReceiptTransition>();
	const auto &info = *state->current();
	receipt->apply(info, name);
	receipt->loaded = true;
	const auto cover = box->addRow(
		object_ptr<FixedHeightWidget>(box, Dp(kHeaderHeight)), style::margins());
	auto images = std::array<QImage, 4>();
	for (auto i = 0; i != 4; ++i) {
		auto &image = images[i];
		image = QImage(u":/collectible/%1.svg"_q.arg(i + 1))
			.convertToFormat(QImage::Format_ARGB32_Premultiplied);
	}
	const auto avatar = info.ownerUserpic;
	if (avatar) {
		avatar->subscribeToUpdates([weak = QPointer<FixedHeightWidget>(cover)] {
			if (weak) weak->update();
		});
	}
	const auto assigned = info.ownerName;
	const auto ru = Lang::Id().startsWith(u"ru"_q);
	// Keep the cover, its hit targets and its pattern alive across the RPC.
	const auto timer = new QTimer(cover);
	cover->paintRequest() | rpl::on_next([=] {
		auto p = QPainter(cover);
		auto hq = PainterHighQualityEnabler(p);
		const auto w = cover->width();
		if (!w) return;
		const auto x = w / 2.;
		auto clip = QPainterPath();
		clip.addRoundedRect(QRectF(0, 0, w, cover->height() + Dp(28)), Dp(28), Dp(28));
		p.setClipPath(clip);
		const auto progress = receipt->progress();
		const auto &colors = receipt->palette;
		const auto neutral = st::boxBg->c;
		const auto mix = progress * progress * (3. - 2. * progress);
		const auto pattern = anim::color(st::windowSubTextFg,
			QColor::fromRgb(colors[2]), mix);
		const auto caption = anim::color(st::boxTextFg,
			QColor::fromRgb(colors[3]), mix);
		// Soft radial front. The masks never change size, position or opacity.
		auto gradient = QRadialGradient(0., 0., x);
		const auto steps = (progress > 0. && progress < 1.) ? 32 : 1;
		for (auto i = 0; i <= steps; ++i) {
			const auto t = double(i) / steps;
			const auto front = std::clamp((mix * 1.65 - t) / .65, 0., 1.);
			const auto tone = anim::color(QColor::fromRgb(colors[0]),
				QColor::fromRgb(colors[1]), t);
			gradient.setColorAt(t, anim::color(neutral, tone,
				front * front * (3. - 2. * front)));
		}
		auto brush = QBrush(gradient);
		brush.setTransform(QTransform().translate(x, Dp(88)).scale(1., Dp(150) / double(w)));
		p.fillRect(cover->rect(), brush);
		auto symbols = images;
		for (auto &symbol : symbols) {
			if (symbol.isNull()) continue;
			auto tint = QPainter(&symbol);
			tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
			tint.fillRect(symbol.rect(), pattern);
		}
		p.save();
		auto font = UsernameFont(Dp(48));
		const auto width = QFontMetricsF(font).horizontalAdvance(name);
		if (width > w - Dp(66)) {
			font.setPixelSize(std::max(Dp(12), int(font.pixelSize() * (w - Dp(66)) / width)));
		}
		const auto fm = QFontMetrics(font);
		const auto title = fm.elidedText(name, Qt::ElideMiddle, w - Dp(40));
		const auto bounds = fm.tightBoundingRect(title);

		const auto left = x - bounds.width() / 2.;
		const auto top = Dp(54) - bounds.height() / 2.;
		const auto safe = QRectF(left, top, bounds.width(), bounds.height())
			.marginsAdded(QMarginsF(Dp(4), Dp(4), Dp(4), Dp(4)));
		p.setPen(Qt::NoPen);
		p.setBrush(pattern);
		for (const auto &m : kMotifs) {
			const auto at = QPointF(x + Dp(m.x) - Dp(180), (Dp(m.y) - Dp(40) / 3.) * (kHeaderHeight / 198.));
			const auto r = Dp(m.size) / 2.;
			const auto area = QRectF(at.x() - r, at.y() - r, r*2, r*2);
			if (safe.intersects(area)) continue;
			const auto fade = 1. - .55 * std::clamp(
				(std::abs(m.x - 180) / 180. - .55) / .45, 0., 1.);
			p.setOpacity(fade * (m.shape ? 68. : 51.) / 255.);
			if (!m.shape) {
				Spark(p, at, r);
			} else if (m.shape == 1) {
				const auto target = area.adjusted(-r*.26, -r*.26, r*.26, r*.26);
				p.save();
				auto hole = QPainterPath();
				hole.addRect(target);
				const auto where = target.topLeft() + QPointF(.582, .43) * target.width();
				auto mask = QPainterPath();
				mask.addEllipse(where, target.width()*.1, target.width()*.1);
				p.setClipPath(hole.subtracted(mask), Qt::IntersectClip);
				p.drawImage(target, symbols[0]);
				p.restore();
			} else {
				p.drawImage(area, symbols[m.shape - 1]);
			}
		}
		p.setOpacity(.2);
		Spark(p, QPointF(left + Dp(11), top - Dp(11)), Dp(3));
		Spark(p, QPointF(w - left - Dp(30), top - Dp(11)), Dp(3));
		p.restore();
		const auto fadeTop = cover->height() - Dp(40);
		auto blend = QLinearGradient(0, fadeTop, 0, cover->height());
		for (auto i = 0; i <= 8; ++i) {
			const auto t = i / 8.;
			auto color = neutral;
			color.setAlphaF(t * t * (3. - 2. * t));
			blend.setColorAt(t, color);
		}
		p.fillRect(QRect(0, fadeTop, w, Dp(40)), blend);
		p.setPen(Qt::NoPen);
		p.setBrush(Qt::white);
		for (auto i = 0; i != 3; ++i) {
			const auto time = anim::Disabled() ? 700 : (crl::now() + i * 510) % 1600;
			const auto pulse = std::sin(std::min(time / 1400., 1.) * 3.14159265);
			const auto point = (i == 0)
				? QPointF(left - Dp(12), top + Dp(4))
				: (i == 1)
				? QPointF(w - left + Dp(11), top + bounds.height() - Dp(4))
				: QPointF(x + Dp(10), top - Dp(10));
			p.setOpacity(.9 * pulse);
			Spark(p, point, Dp(3) * (.5 + .5 * pulse));
		}
		p.setOpacity(1.);
		p.setFont(font);
		p.setPen(Qt::white);
		p.drawText(QPointF(left - bounds.left(), top - bounds.top()), title);
		auto text = QFont();
		text.setPixelSize(Dp(14));
		p.setFont(text);
		p.setPen(caption);
		p.drawText(QRect(0, Dp(88), w, Dp(20)), Qt::AlignCenter,
			ru ? u"Коллекционное имя пользователя"_q : u"Collectible username"_q);
		if (assigned.isEmpty()) return;
		text.setPixelSize(Dp(12));
		p.setFont(text);
		const auto metrics = QFontMetrics(text);
		const auto label = metrics.elidedText(
			(ru ? u"Закреплено за "_q : u"Assigned to "_q) + assigned,
			Qt::ElideRight, w - Dp(66));
		const auto pill = metrics.horizontalAdvance(label) + Dp(34);
		const auto start = (w - pill) / 2;
		p.setPen(Qt::NoPen);
		p.setBrush(QColor(0, 0, 0, 68));
		p.drawRoundedRect(start, Dp(114), pill, Dp(22), Dp(11), Dp(11));
		if (avatar) {
			p.drawImage(QRect(start + Dp(2), Dp(116), Dp(18), Dp(18)), avatar->image(Dp(18)));
		}
		p.setPen(Qt::white);
		p.drawText(QRect(start + Dp(24), Dp(114), pill - Dp(24), Dp(22)),
			Qt::AlignVCenter | Qt::AlignLeft, label);
	}, cover->lifetime());

	const auto tap = Ui::CreateChild<AbstractButton>(cover);
	tap->setPointerCursor(true);
	tap->setAccessibleName(name);
	tap->setClickedCallback([=] { copy(false); });
	cover->widthValue() | rpl::on_next([=](int w) {
		const auto width = std::min(w - Dp(32),
			QFontMetrics(UsernameFont(Dp(48))).horizontalAdvance(name) + Dp(14));
		tap->setGeometry((w - width) / 2, Dp(25), width, Dp(56));
	}, cover->lifetime());

	tap->setCursor(Qt::PointingHandCursor);
	tap->show();
	tap->raise();
	const auto rows = 3;
	const auto row = Dp(40);
	const auto mono = st::darkGiftTableAddress.style.font->monospace();
	const auto margins = style::margins(Dp(14), Dp(14), Dp(14), 0);
	const auto table = box->addRow(
		object_ptr<FixedHeightWidget>(box, row * rows), margins);
	const auto divider = Dp(106);
	const auto owner = Ui::CreateChild<AbstractButton>(table);
	owner->events() | rpl::on_next([=](not_null<QEvent*> event) {
		if (event->type() == QEvent::Enter || event->type() == QEvent::Leave
			|| event->type() == QEvent::MouseButtonPress
			|| event->type() == QEvent::MouseButtonRelease) {
			table->update(0, 0, table->width(), row);
		}
	}, owner->lifetime());
	owner->setPointerCursor(true);
	owner->setCursor(Qt::PointingHandCursor);
	const auto address = table->lifetime().make_state<FragmentOwner>();
	owner->setClickedCallback([=] {
		if (address->address.isEmpty()) return;
		QGuiApplication::clipboard()->setText(address->address);
		Ui::Toast::Show(box.get(), {
			.text = { tr::lng_gift_unique_address_copied(tr::now) },
			.iconLottie = u"toast/copy"_q,
			.iconLottieSize = st::toastLottieIconSize,
			.duration = 2000,
		});
	});
	table->widthValue() | rpl::on_next([=](int w) {
		owner->resize(w, row);
	}, owner->lifetime());
	owner->hide();
	const auto ownerReveal = table->lifetime().make_state<RowTransition>();
	LoadFragmentOwner(table, name.mid(1), [=](FragmentOwner result) {
		*address = std::move(result);
		ownerReveal->waiting = false;
		if (ownerReveal->loaded && !anim::Disabled()) {
			ownerReveal->started = crl::now();
			timer->start(16);
		}
		owner->setAccessibleName(address->address);
		owner->setVisible(!address->address.isEmpty());
		table->update();
	});
	ownerReveal->loaded = true;
	QObject::connect(timer, &QTimer::timeout, cover, [=] {
		if (timer->interval() == 16) {
			cover->update();
			table->update();
			if ((receipt->waiting || receipt->progress() >= 1.)
				&& (ownerReveal->waiting || ownerReveal->progress() >= 1.)) {
				if (anim::Disabled()) timer->stop();
				else timer->setInterval(40);
			}
		} else if (anim::Disabled()) {
			timer->stop();
		} else if (cover->isVisible()) {
			cover->update(0, 0, cover->width(), Dp(84));
		}
	});
	if (!anim::Disabled()) timer->start(40);
	state->changes() | rpl::on_next([=](const std::shared_ptr<CollectibleInfo> &next) {
		if (!next) {
			box->closeBox();
			return;
		}
		receipt->apply(*next, name);
		timer->start(16);
		cover->update();
		table->update();
	}, cover->lifetime());
	table->paintRequest() | rpl::on_next([=] {
		const auto data = state->current();
		if (!data) return;
		auto p = QPainter(table);
		auto hq = PainterHighQualityEnabler(p);
		const auto w = table->width();
		const auto h = table->height();
		const auto line = st::lineWidth;
		auto border = st::boxTextFg->c;
		border.setAlpha(14);
		auto frame = QPainterPath();
		frame.addRoundedRect(table->rect().adjusted(line, line, -line, -line), Dp(12), Dp(12));
		p.save();
		p.setClipPath(frame);
		auto tint = st::boxTextFg->c;
		tint.setAlpha(8);
		p.fillRect(0, 0, divider, h, tint);
		p.restore();
		p.setPen(QPen(border, line));
		p.drawPath(frame);
		p.drawLine(divider, 0, divider, h);
		for (auto i = 1; i < rows; ++i) {
			p.drawLine(0, i * row, w, i * row);
		}
		auto labelColor = st::boxTextFg->c;
		labelColor.setAlpha(178);
		p.setPen(labelColor);
		const auto labels = std::array{
			tr::lng_gift_unique_owner(tr::now),
			tr::lng_wallet_details_onchain_purchased(tr::now),
			ru ? u"Куплено за"_q : u"Bought for"_q };
		auto font = QFont();
		font.setPixelSize(Dp(13));
		font.setWeight(QFont::Medium);
		p.setFont(font);
		for (auto i = 0; i < rows; ++i) {
			const auto y = i * row;
			p.drawText(QRect(Dp(12), y, divider-Dp(16), row),
				Qt::AlignVCenter, labels[i+3-rows]);
		}
		font.setWeight(QFont::Normal);
		p.setFont(font);
		const auto value = QRect(divider+Dp(12), 0, w-divider-Dp(24), row);
		const auto showRow = [&](int index) {
			const auto progress = index ? receipt->progress() : ownerReveal->progress();
			const auto t = std::clamp((progress - index * .12) / .66, 0., 1.);
			const auto fade = t * t * (3. - 2. * t);
			p.save();
			const auto y = index * row;
			p.setClipRect(QRect(value.x(), y, value.width(), row), Qt::IntersectClip);
			if (fade < 1.) {
				p.setOpacity(1. - fade);
				p.setPen(Qt::NoPen);
				p.setBrush(border);
				p.drawRoundedRect(value.left(), y + (row - Dp(12)) / 2,
					std::min(value.width(), Dp(132 - 20 * index)), Dp(12), Dp(6), Dp(6));
			}
			p.setOpacity(fade);
			p.setPen(st::boxTextFg);
			p.translate(0., Dp(10) * std::pow(1. - t, 3.));
		};
		showRow(0);
		p.setFont(mono->f);
		if (address->address.isEmpty()) {
			p.setFont(font);
			p.setPen(st::windowSubTextFg);
			p.drawText(QRect(value.x(), 0, value.width(), row), Qt::AlignVCenter,
				ru ? u"Адрес недоступен"_q : u"Address unavailable"_q);
		} else {
			p.setPen(st::boxTextFg);
			p.setOpacity(p.opacity() * (owner->isDown() ? .65 : owner->isOver() ? .85 : 1.));
			if (address->domain.isEmpty()) {
				p.drawText(value, Qt::AlignVCenter | Qt::AlignLeft,
					address->address.left(3) + u"..."_q + address->address.right(3));
			} else {
				p.setFont(font);
				p.drawText(value, Qt::AlignVCenter | Qt::AlignLeft,
					QFontMetrics(font).elidedText(address->domain, Qt::ElideMiddle, value.width()));
			}
		}
		p.restore();
		showRow(1);
		if (data->date) {
			const auto date = QLocale().toString(base::unixtime::parse(data->date).date(),
				u"MMMM d, yyyy"_q);
			p.drawText(value.translated(0, row), Qt::AlignVCenter, date);
		}
		p.restore();
		showRow(2);
		if (receipt->waiting) {
			p.restore();
			return;
		}
		const auto ton = data->cryptoCurrency == u"TON"_q || data->cryptoCurrency == u"GRAM"_q;
		const auto fiat = Ui::FillAmountAndCurrency(data->amount, data->currency);
		auto minor = Info::ChannelEarn::MinorPart(data->cryptoAmount);
		while (minor.endsWith('0')) minor.chop(1);
		if (minor.endsWith('.')) minor.chop(1);
		const auto amount = ton
			? Info::ChannelEarn::MajorPart(data->cryptoAmount) + minor
			: Ui::FillAmountAndCurrency(data->cryptoAmount, data->cryptoCurrency);
		auto price = value.translated(0, h - row);
		if (ton) {
			const auto &icon = st::tonIconEmoji.icon;
			const auto at = QPoint(price.x(), price.y() + (row - icon.height()) / 2);
			icon.paint(p, at, w, QColor(0x33aaf4));
			price.setLeft(price.left() + icon.width() + Dp(5));
		}
		p.drawText(price, Qt::AlignVCenter, amount);
		price.setLeft(price.left() + QFontMetrics(font).horizontalAdvance(amount) + Dp(4));
		if (!fiat.isEmpty() && price.width() > 0) {
			font.setPixelSize(Dp(13));
			p.setFont(font);
			p.setPen(st::windowSubTextFg);
			p.drawText(price, Qt::AlignVCenter, QFontMetrics(font).elidedText(
				u"≈"_q + fiat, Qt::ElideRight, price.width()));
			font.setPixelSize(Dp(14));
			p.setFont(font);
			p.setPen(st::boxTextFg);
		}
		p.restore();
	}, table->lifetime());
	const auto buttonStyle = box->lifetime().make_state<style::RoundButton>(st::defaultActiveButton);
	buttonStyle->style.font = style::font(Dp(14), style::FontFlag::Bold, 0);
	buttonStyle->height = Dp(40);
	buttonStyle->textTop = (buttonStyle->height - buttonStyle->style.font->height) / 2;
	const auto button = box->addRow(object_ptr<RoundButton>(
		box, tr::lng_collectible_username_copy(), *buttonStyle),
		style::margins(Dp(14), Dp(14), Dp(14), Dp(8)));
	button->setFullRadius(true);
	button->setBrushOverride(QBrush(QColor(0x239ce8)));
	button->setTextFgOverride(Qt::white);
	button->setClickedCallback([=] { copy(true); });
	box->widthValue() | rpl::on_next([=](int w) {
		button->setFullWidth(w - Dp(28));
	}, button->lifetime());
}

} // namespace

CollectibleType DetectCollectibleType(const QString &entity) {
	return entity.startsWith('+')
		? CollectibleType::Phone
		: CollectibleType::Username;
}

void LiveUsernameBox(
		not_null<Ui::GenericBox*> box,
		std::shared_ptr<UsernameState> state) {
	box->setNoContentMargin(true);
	box->setStyle(st::peerQrBox);
	box->setWidth(Dp(kCardWidth));
	const auto data = state->current();
	if (!data) {
		box->closeBox();
		return;
	}
	const auto name = FormatEntity(CollectibleType::Username, data->entity);
	const auto copy = [=, url = data->copyText](bool link) {
		QGuiApplication::clipboard()->setText(link ? url : name);
		Ui::Toast::Show(box.get(), {
			.text = { link
				? tr::lng_username_copied(tr::now)
				: tr::lng_username_text_copied(tr::now) },
			.iconLottie = link ? u"toast/voip_invite"_q : u"toast/copy"_q,
			.iconLottieSize = st::toastLottieIconSize,
			.duration = 2000,
		});
	};
	UsernameCard(box, std::move(state), name, copy);
	box->verticalLayout()->resizeToWidth(Dp(kCardWidth));
}

void CollectibleInfoBox(
		not_null<Ui::GenericBox*> box,
		CollectibleInfo info) {
	box->setWidth(st::boxWideWidth);
	box->setStyle(st::collectibleBox);

	const auto type = DetectCollectibleType(info.entity);

	const auto formatted = FormatEntity(type, info.entity);
	const auto copyCallback = [box, type, formatted, text = info.copyText](
			bool copyLink) {
		QGuiApplication::clipboard()->setText((text.isEmpty() || !copyLink)
			? formatted
			: text);
		const auto link = (type != CollectibleType::Phone) && copyLink;
		box->uiShow()->showToast({
			.text = { (type == CollectibleType::Phone)
				? tr::lng_collectible_phone_copied(tr::now)
				: copyLink
				? tr::lng_username_copied(tr::now)
				: tr::lng_username_text_copied(tr::now) },
			.iconLottie = link
				? u"toast/voip_invite"_q
				: u"toast/copy"_q,
			.iconLottieSize = st::toastLottieIconSize,
		});
	};
	if (type == CollectibleType::Username) {
		LiveUsernameBox(box, std::make_shared<UsernameState>(
			std::make_shared<CollectibleInfo>(std::move(info))));
		return;
	}

	const auto icon = box->addRow(
		object_ptr<Ui::FixedHeightWidget>(box, st::collectibleIconDiameter),
		st::collectibleIconPadding);
	icon->paintRequest(
	) | rpl::on_next([=](QRect clip) {
		const auto size = icon->height();
		const auto inner = QRect(
			(icon->width() - size) / 2,
			0,
			size,
			size);
		if (!inner.intersects(clip)) {
			return;
		}
		auto p = QPainter(icon);
		auto hq = PainterHighQualityEnabler(p);
		p.setBrush(st::defaultActiveButton.textBg);
		p.setPen(Qt::NoPen);
		p.drawEllipse(inner);
	}, icon->lifetime());
	const auto lottieSize = st::collectibleIcon;
	auto lottie = Settings::CreateLottieIcon(
		icon,
		{
			.name = (type == CollectibleType::Phone
				? u"collectible_phone"_q
				: u"collectible_username"_q),
			.color = &st::defaultActiveButton.textFg,
			.sizeOverride = { lottieSize, lottieSize },
		},
		QMargins());
	box->showFinishes(
	) | rpl::on_next([animate = std::move(lottie.animate)] {
		animate(anim::repeat::once);
	}, box->lifetime());
	const auto animation = lottie.widget.release();
	icon->sizeValue() | rpl::on_next([=](QSize size) {
		const auto skip = (type == CollectibleType::Phone)
			? style::ConvertScale(2)
			: 0;
		animation->move(
			(size.width() - animation->width()) / 2,
			skip + (size.height() - animation->height()) / 2);
	}, animation->lifetime());

	const auto header = (type == CollectibleType::Phone)
		? tr::lng_collectible_phone_title(
			tr::now,
			lt_phone,
			tr::link(formatted),
			tr::marked)
		: tr::lng_collectible_username_title(
			tr::now,
			lt_username,
			tr::link(formatted),
			tr::marked);

	box->addRow(
		object_ptr<Ui::FlatLabel>(
			box,
			rpl::single(header),
			st::collectibleHeader),
		st::collectibleHeaderPadding,
		style::al_top
	)->setClickHandlerFilter([copyCallback](const auto &...) {
		copyCallback(false);
		return false;
	});

	box->addRow(MakeOwnerCell(box, info), st::collectibleOwnerPadding);

	const auto text = ((type == CollectibleType::Phone)
		? tr::lng_collectible_phone_info
		: tr::lng_collectible_username_info)(
			tr::now,
			lt_date,
			TextWithEntities{ FormatDate(info.date) },
			lt_price,
			FormatPrice(info),
			tr::rich);
	const auto label = box->addRow(
		object_ptr<Ui::FlatLabel>(box, st::collectibleInfo),
		st::collectibleInfoPadding,
		style::al_top);
	label->setAttribute(Qt::WA_TransparentForMouseEvents);
	label->setMarkedText(text);

	const auto more = box->addRow(
		object_ptr<Ui::RoundButton>(
			box,
			tr::lng_collectible_learn_more(),
			st::collectibleMore),
		st::collectibleMorePadding);
	more->setClickedCallback([url = info.url] {
		File::OpenUrl(url);
	});

	const auto phrase = (type == CollectibleType::Phone)
		? tr::lng_collectible_phone_copy
		: tr::lng_collectible_username_copy;
	auto owned = object_ptr<Ui::RoundButton>(
		box,
		phrase(),
		st::collectibleCopy);
	const auto copy = owned.data();
	copy->setClickedCallback([copyCallback] {
		copyCallback(true);
	});
	box->addButton(std::move(owned));

	box->setNoContentMargin(true);
	const auto buttonsParent = box->verticalLayout().get();
	const auto close = Ui::CreateChild<Ui::IconButton>(
		buttonsParent,
		st::boxTitleClose);
	close->setClickedCallback([=] {
		box->closeBox();
	});
	box->widthValue(
	) | rpl::on_next([=](int width) {
		close->moveToRight(0, 0);
	}, box->lifetime());

	box->widthValue() | rpl::on_next([=](int width) {
		more->setFullWidth(width
			- st::collectibleMorePadding.left()
			- st::collectibleMorePadding.right());
		copy->setFullWidth(width
			- st::collectibleBox.buttonPadding.left()
			- st::collectibleBox.buttonPadding.right());
	}, box->lifetime());
}

} // namespace Ui
