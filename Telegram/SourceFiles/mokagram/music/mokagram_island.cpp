/*
This file is part of mokaGram, a Telegram Desktop fork.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "mokagram/music/mokagram_island.h"
#ifdef Q_OS_MAC
#include "mokagram/music/mokagram_island_mac.h"
#endif
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
#include "mokagram/music/rust_island_view.h"
#endif
#include "mokagram/effects/mokagram_black_hole.h"

#include "mokagram/music/mokagram_island_glyphs.h"
#include "mokagram/music/mokagram_music_library.h"
#include "mokagram/music/mokagram_music_ui.h"
#include "mokagram/music/mokagram_player_text.h"
#include "mokagram/music/mokagram_soundcloud.h"
#include "mokagram/lang/mokagram_lang.h"
#include "mokagram/settings/mokagram_settings.h"
#include "media/media_common.h"
#include "media/player/media_player_instance.h"
#include "media/audio/media_audio.h"
#include "data/data_document.h"
#include "data/data_document_media.h"
#include "data/data_file_origin.h"
#include "data/data_session.h"
#include "main/main_session.h"
#include "mainwidget.h"
#include "window/window_session_controller.h"
#include "window/window_adaptive.h"
#include "core/application.h"
#include "core/core_settings.h"
#include "core/shortcuts.h"
#include "ui/painter.h"
#include "ui/power_saving.h"
#include "ui/rp_widget.h"
#include "ui/ui_utility.h"
#include "ui/effects/animations.h"
#include "ui/text/format_values.h"
#include "ui/text/format_song_document_name.h"
#include "ui/widgets/popup_menu.h"
#include "base/timer.h"
#include "styles/style_info.h"
#include "styles/style_widgets.h"
#include "styles/style_menu_icons.h"

#include <QtCore/QPointer>
#include <QtGui/QPaintEvent>
#include <QtGui/QPainterPath>
#ifdef Q_OS_MAC
#include <QtGui/QGuiApplication>
#include <QtGui/QScreen>
#endif
#include <QtSvg/QSvgRenderer>
#include <cmath>

namespace Mokagram::Music {
namespace {

constexpr auto kType = AudioMsgId::Type::Song;
constexpr auto kHoverDelay = crl::time(220);
#ifdef Q_OS_MAC
constexpr auto kLeaveDelay = crl::time(1000);
#else
constexpr auto kLeaveDelay = crl::time(450);
#endif
constexpr auto kSwapDuration = crl::time(320);
constexpr auto kPressInDuration = crl::time(90);
constexpr auto kPressOutDuration = crl::time(320);
constexpr auto kSubstep = 1. / 240.;
constexpr auto kWheelStep = 0.05;
constexpr auto kPausedCoverScale = 0.86;

struct Motion {
	double response = 0.5;
	double damping = 0.82;
};

// Пружины 1 в 1 из islandcn, lib/island/motion.ts.
constexpr auto kAppear = Motion{ 0.483, 0.62 };
// Mokagram: manual opening uses islandcn pressExpand, not alert expand.
constexpr auto kExpand = Motion{ 0.387, 0.792 };
constexpr auto kExpandBody = Motion{ 0.388, 0.791 };
constexpr auto kExpandCorner = Motion{ 0.32, 0.831 };
constexpr auto kCollapse = Motion{ 0.479, 0.894 };
constexpr auto kDismiss = Motion{ 0.432, 1.019 };
constexpr auto kResize = Motion{ 0.5, 0.82 };

// Размеры в точках iPhone из lib/island/metrics.ts.
constexpr auto kIdleWidth = 95;
#ifdef Q_OS_MAC
constexpr auto kCompactHeight = 32;
#else
constexpr auto kCompactHeight = 37;
#endif
constexpr auto kCompactMinWidth = 150;
#ifdef Q_OS_MAC
constexpr auto kCompactContentMinWidth = kCompactMinWidth;
#else
constexpr auto kCompactContentMinWidth = 68;
#endif
constexpr auto kCompactMaxWidth = 260;
constexpr auto kCompactPadding = 7;
constexpr auto kCompactCover = 24;
constexpr auto kExpandedWidth = 372;
#ifdef Q_OS_MAC
constexpr auto kExpandedHeight = 160;
#else
constexpr auto kExpandedHeight = 202;
#endif
constexpr auto kExpandedRadius = 46;
constexpr auto kPadding = 18;
#ifdef Q_OS_MAC
constexpr auto kCover = 58;
constexpr auto kProgressY = 97;
constexpr auto kTransportY = 139;
#else
constexpr auto kCover = 52;
constexpr auto kProgressY = 88;
constexpr auto kTransportY = 130;
#endif
constexpr auto kSmall = 22;
constexpr auto kSmallGap = 14;
constexpr auto kVolumeY = 172;
constexpr auto kBars = Media::Player::TrackState::kVisualizerBands;
constexpr auto kBarWidth = 2;
constexpr auto kBarGap = 2;

const auto kLiked = QColor(0xFF, 0x3B, 0x5C);
const auto kMuted = QColor(0x8e, 0x8e, 0x93);

[[nodiscard]] int S(int value) {
	return style::ConvertScale(value);
}

[[nodiscard]] double Lerp(double a, double b, double t) {
	return a + (b - a) * t;
}

#ifndef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
[[nodiscard]] QRectF Lerp(const QRectF &a, const QRectF &b, double t) {
	return QRectF(
		Lerp(a.x(), b.x(), t),
		Lerp(a.y(), b.y(), t),
		Lerp(a.width(), b.width(), t),
		Lerp(a.height(), b.height(), t));
}
#endif

[[nodiscard]] int BarsWidth() {
	return S(kBars * kBarWidth + (kBars - 1) * kBarGap);
}

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
[[nodiscard]] const RustIslandView::Metrics &IslandViewMetrics() {
	static auto scale = 0;
	static auto metrics = RustIslandView::Metrics{};
	const auto currentScale = style::Scale();
	if (scale != currentScale) {
		const auto s = [=](int value) { return style::ConvertScale(value, currentScale); };
		metrics = {
			.compactHeight = s(kCompactHeight),
			.expandedHeight = s(kExpandedHeight),
			.notchInset = s(37),
			.notchTop = s(1),
			.floatingExtra = s(21),
			.padding = s(kPadding),
			.compactCover = s(kCompactCover),
			.compactCoverInset = s(kCompactPadding),
			.desktopCover = s(23),
			.desktopCoverInset = s(13),
			.fullCover = s(kCover),
			.barsWidth = BarsWidth(),
			.compactBarsInset = s(kCompactPadding + 4),
			.desktopBarsInset = s(15),
			.barsHeight = s(16),
			.desktopBarsLow = s(18),
			.desktopBarsHigh = s(23),
			.titleInset = s(kCompactPadding + kCompactCover + 10),
			.titleGap = s(10),
			.infoHeight = s(kPadding + kCover + 8),
			.detailsWidth = s(kCompactContentMinWidth - kCompactHeight),
			.progressY = s(kProgressY),
			.desktopProgressHeight = s(7),
			.trackHeight = s(6),
			.halfTrackHeight = s(3),
			.volumeY = s(kVolumeY),
			.volumeInset = s(kPadding + 20 + 10),
			.volumeTrailing = s(kSmall / 2 + kSmallGap + 20 + 10),
			.transportY = s(kTransportY),
			.transportFar = s(132),
			.transportNear = s(66),
			.small = s(kSmall),
			.smallSlot = s(kSmall + kSmallGap),
			.smallGap = s(kSmallGap),
			.heartTop = s(kPadding + kCover / 2),
			.desktopControlInset = s(kPadding + 24),
			.speakerInset = s(kPadding + 10),
			.largeHit = s(24),
			.smallHit = s(16),
			.trackHitY = s(10),
			.volumeHitX = s(4),
		};
		scale = currentScale;
	}
	return metrics;
}

[[nodiscard]] RustIslandView::Rect IslandViewRect(const QRectF &rect) {
	return { rect.x(), rect.y(), rect.width(), rect.height() };
}

[[nodiscard]] QRectF IslandViewRect(const RustIslandView::Rect &rect) {
	return { rect.x, rect.y, rect.width, rect.height };
}

[[nodiscard]] QPointF IslandViewPoint(RustIslandView::Point point) {
	return { point.x, point.y };
}
#endif

class Spring final {
public:
	void jump(double value) {
		_value = _target = value;
		_velocity = 0.;
	}
	void to(double target, Motion motion) {
		_target = target;
		_stiffness = std::pow(2. * M_PI / motion.response, 2);
		_damping = 4. * M_PI * motion.damping / motion.response;
	}
	[[nodiscard]] double value() const {
		return _value;
	}
	[[nodiscard]] double target() const {
		return _target;
	}
	[[nodiscard]] bool settled() const {
		return (_value == _target) && (_velocity == 0.);
	}
	void step(double dt, double epsilon) {
		if (settled()) {
			return;
		}
		_velocity += (-_stiffness * (_value - _target)
			- _damping * _velocity) * dt;
		_value += _velocity * dt;
		if (std::abs(_value - _target) < epsilon
			&& std::abs(_velocity) < epsilon * 10.) {
			jump(_target);
		}
	}

private:
	double _value = 0.;
	double _velocity = 0.;
	double _target = 0.;
	double _stiffness = std::pow(2. * M_PI / kResize.response, 2);
	double _damping = 4. * M_PI * kResize.damping / kResize.response;

};

enum class Glyph {
	Pause,
	Play,
	Forward,
	Back,
	Output,
	Speaker,
	Repeat,
	RepeatOne,
	Shuffle,
	Lyrics,
	Queue,
	Heart,
	HeartFill,
	Filter,
};

[[nodiscard]] const char *GlyphSvg(Glyph glyph) {
	using namespace IslandGlyphs;
	switch (glyph) {
	case Glyph::Pause: return kGlyphPause;
	case Glyph::Play: return kGlyphPlay;
	case Glyph::Forward: return kGlyphForward;
	case Glyph::Back: return kGlyphBack;
	case Glyph::Output: return kGlyphOutput;
	case Glyph::Speaker: return kGlyphSpeaker;
	case Glyph::Repeat: return kGlyphRepeat;
	case Glyph::RepeatOne: return kGlyphRepeatOne;
	case Glyph::Shuffle: return kGlyphShuffle;
	case Glyph::Lyrics: return kGlyphLyrics;
	case Glyph::Queue: return kGlyphQueue;
	case Glyph::Heart: return kGlyphHeart;
	case Glyph::HeartFill: return kGlyphHeartFill;
	case Glyph::Filter: return kGlyphFilter;
	}
	return kGlyphPlay;
}

// Значок в квадрат size по центру c, растр кэшируется по размеру и цвету.
void PaintGlyph(
		QPainter &p,
		Glyph glyph,
		QPointF c,
		int size,
		QColor color = QColor(Qt::white)) {
	using Key = std::tuple<int, int, QRgb, qreal>;
	static auto cache = base::flat_map<Key, QImage>();
	const auto ratio = p.device()->devicePixelRatioF();
	const auto key = Key(int(glyph), size, color.rgba(), ratio);
	auto i = cache.find(key);
	if (i == end(cache)) {
		auto image = QImage(
			QSize(size, size) * ratio,
			QImage::Format_ARGB32_Premultiplied);
		image.setDevicePixelRatio(ratio);
		image.fill(Qt::transparent);
		auto q = QPainter(&image);
		auto renderer = QSvgRenderer(QByteArray(GlyphSvg(glyph)));
		renderer.render(&q, QRectF(0, 0, size, size));
		q.setCompositionMode(QPainter::CompositionMode_SourceIn);
		q.fillRect(QRectF(0, 0, size, size), color);
		q.end();
		i = cache.emplace(key, std::move(image)).first;
	}
	p.drawImage(QPointF(c.x() - size / 2., c.y() - size / 2.), i->second);
}

void PaintGlyphScaled(
		QPainter &p,
		Glyph glyph,
		QPointF c,
		int size,
		double scale,
		QColor color = QColor(Qt::white)) {
	if (scale == 1.) {
		PaintGlyph(p, glyph, c, size, color);
		return;
	}
	p.save();
	p.translate(c);
	p.scale(scale, scale);
	PaintGlyph(p, glyph, QPointF(), size, color);
	p.restore();
}

#ifndef Q_OS_MAC
struct IslandHeaderSpace {
	QPointer<Ui::RpWidget> header;
	QRect rect;
};

using IslandHeaderSpaces = std::vector<IslandHeaderSpace>;
constexpr auto kIslandHeaderSpaces = "mokaIslandHeaderSpaces";

QRect FindIslandHeaderSpace(QWidget *parent, QRect anchor) {
	const auto spaces = static_cast<IslandHeaderSpaces*>(
		parent->property(kIslandHeaderSpaces).value<void*>());
	if (!spaces) {
		return {};
	}
	auto best = QRect();
	auto distance = std::numeric_limits<int>::max();
	for (const auto &space : *spaces) {
		const auto header = space.header.data();
		if (!header || !header->isVisible()) {
			continue;
		}
		const auto origin = header->mapTo(parent, QPoint());
		if (std::abs(origin.x() - anchor.x()) > S(12)
			|| header->width() < anchor.width() / 2) {
			continue;
		}
		const auto offset = std::abs(origin.y() - anchor.y());
		if (offset <= distance) {
			distance = offset;
			best = space.rect.translated(origin);
		}
	}
	return best;
}
#endif

class Island final : public Ui::RpWidget {
public:
	Island(
		not_null<Ui::RpWidget*> parent,
		not_null<Window::SessionController*> controller,
		not_null<Ui::RpWidget*> anchor);

	void relayout();
	void appear();
	[[nodiscard]] std::optional<IslandShot> shot();

protected:
	void showEvent(QShowEvent *e) override;
	void hideEvent(QHideEvent *e) override;
	void paintEvent(QPaintEvent *e) override;
	void enterEventHook(QEnterEvent *e) override;
	void leaveEventHook(QEvent *e) override;
	void mouseMoveEvent(QMouseEvent *e) override;
	void mousePressEvent(QMouseEvent *e) override;
	void mouseReleaseEvent(QMouseEvent *e) override;
	void wheelEvent(QWheelEvent *e) override;
	void contextMenuEvent(QContextMenuEvent *e) override;

private:
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	using Part = RustIslandView::Part;
#else
	enum class Part {
		None,
		Body,
		Cover,
		Heart,
		Shuffle,
		Previous,
		Play,
		Next,
		Repeat,
		Progress,
		Speaker,
		Volume,
		Filter,
		Lyrics,
		Queue,
	};
#endif

	[[nodiscard]] bool cursorNear() const;
#ifdef Q_OS_MAC
	void updateDesktopHover();
#endif
	void dismiss();
	void expand(bool expanded);
	void refreshTrack();
	void refreshState(const Media::Player::TrackState &state);
	void startFrames();
	bool frame();
	[[nodiscard]] bool geometrySettled() const;
	[[nodiscard]] bool springsSettled() const;
	[[nodiscard]] QRect barsUpdateRect() const;
	void updatePlayback();
	void applyGeometry();
	void setVolume(double volume, bool finished);
	void dragTo(QPoint point);
	void activate(Part part);
	void step(int delta);
	void showFilterMenu();
	void animatePress(Part part, bool down);
	[[nodiscard]] bool owned() const;
	[[nodiscard]] bool previousAvailable() const;
	[[nodiscard]] bool nextAvailable() const;
	[[nodiscard]] bool areaVisible() const;
	[[nodiscard]] int expandedWidth() const;
	[[nodiscard]] int compactWidth() const;
	[[nodiscard]] bool canExpandInPlace() const;
	[[nodiscard]] double expanded() const;
	[[nodiscard]] QRectF shapeRect() const;
	[[nodiscard]] QPainterPath shapePath(const QRectF &rect) const;
#ifndef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	[[nodiscard]] QRectF frameRect(int width) const;
#endif
	[[nodiscard]] QRectF compactFrame() const;
	[[nodiscard]] QRectF fullFrame() const;
	[[nodiscard]] QRectF coverRect() const;
	[[nodiscard]] QRectF barsRect() const;
	[[nodiscard]] int progressTimeWidth() const;
	[[nodiscard]] QRectF progressRect() const;
	[[nodiscard]] QRectF volumeRect() const;
	[[nodiscard]] QPointF center(Part part) const;
	[[nodiscard]] Part partAt(QPoint point) const;
	[[nodiscard]] static double RatioIn(const QRectF &rect, QPoint point);
	void paintCover(QPainter &p);
	void paintBars(QPainter &p);
#ifndef Q_OS_MAC
	void paintCompactTitle(QPainter &p);
#endif
	void paintHeart(QPainter &p);
	void paintExpanded(QPainter &p);
	void paintTrack(QPainter &p, const QRectF &rect, double ratio, Part part);
	void paintPressed(QPainter &p, Part part, int radius);
	void paintToggle(QPainter &p, Part part, Glyph glyph, bool active, bool enabled);
	void paintPlay(QPainter &p);

	const not_null<Window::SessionController*> _controller;
	const not_null<Ui::RpWidget*> _anchor;
	Ui::Animations::Basic _animation;
	Ui::Animations::Simple _swap;
	Ui::Animations::Simple _press;
	base::Timer _hoverTimer;
	base::Timer _leaveTimer;
#ifdef Q_OS_MAC
	base::Timer _barsTimer;
	base::Timer _proximityTimer;
	QRect _desktopArea;
#else
	base::Timer _titleTimer;
	QRect _titleRect;
	QString _scrollingTitle;
	crl::time _titleStarted = 0;
	PlayerText::MovingTitlePath _titlePath;
	QRect _headerSpace;
#endif
	base::unique_qptr<Ui::PopupMenu> _menu;
	std::shared_ptr<Data::DocumentMedia> _media;
	QImage _coverRaster;
	qint64 _coverRasterKey = 0;
	QRectF _coverRasterRect;
	double _coverRasterRadius = 0.;
	qreal _coverRasterDpr = 0.;
	Spring _width;
	Spring _height;
	Spring _radius;
	Spring _expanded;
	Spring _alpha;
	Spring _level;
	std::array<Spring, kBars> _audioLevels;
	rpl::lifetime _songVisualizer;
	Spring _coverScale;
	crl::time _lastFrame = 0;
	crl::time _inkTick = 0;
	double _inkPhase = 0.;
	bool _shown = false;
	bool _wantExpanded = false;
	Part _dragging = Part::None;
	Part _pressed = Part::None;
	Part _highlighted = Part::None;
	double _seekProgress = 0.;
	AudioMsgId _track;
	QString _title;
	QString _artist;
	crl::time _position = 0;
	crl::time _length = 0;
	bool _playing = false;
	bool _playingKnown = false;
	int _shapeTop = 0;
	QSize _notchSize = QSize(0, 0);
	double _centerX = 0.;
	double _shapeLeft = 0.;
	bool _moving = false;
	int _originX = 0;
	Ui::Animations::Simple _heartPop;

};

Island::Island(
	not_null<Ui::RpWidget*> parent,
	not_null<Window::SessionController*> controller,
	not_null<Ui::RpWidget*> anchor)
: RpWidget(
#ifdef Q_OS_MAC
	nullptr
#else
	parent
#endif
)
, _controller(controller)
, _anchor(anchor)
, _animation([=] { return frame(); })
, _hoverTimer([=] { expand(true); })
, _leaveTimer([=] {
	if (_dragging != Part::None || (_menu && !_menu->isHidden())) {
		return;
	}
	// Native window changes may deliver a leave event without cursor movement.
	if (cursorNear()) {
		return;
	}
	expand(false);
}) {
#ifdef Q_OS_MAC
	// The desktop panel has an independent native window, owned by this session.
	QObject::connect(parent, &QObject::destroyed, this, [=] { delete this; });
	setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
	setAttribute(Qt::WA_TranslucentBackground);
	setAttribute(Qt::WA_ShowWithoutActivating);
	setAttribute(Qt::WA_MacAlwaysShowToolWindow);
	InitDesktopIsland(this);
	// Mokagram: display changes are events, not a permanent polling task.
	const auto watchScreen = [=](QScreen *screen) {
		QObject::connect(screen, &QScreen::geometryChanged,
			this, [=] { relayout(); }, Qt::QueuedConnection);
	};
	for (const auto screen : QGuiApplication::screens()) {
		watchScreen(screen);
	}
	QObject::connect(qApp, &QGuiApplication::screenAdded, this,
		[=](QScreen *screen) { watchScreen(screen); relayout(); },
		Qt::QueuedConnection);
	QObject::connect(qApp, &QGuiApplication::screenRemoved, this,
		[=] { relayout(); }, Qt::QueuedConnection);
	QObject::connect(qApp, &QGuiApplication::primaryScreenChanged, this,
		[=] { relayout(); }, Qt::QueuedConnection);
	_barsTimer.setCallback([=] { frame(); });
	_proximityTimer.setCallback([=] { updateDesktopHover(); });
	shownValue() | rpl::on_next([=](bool shown) {
		if (shown) {
			_proximityTimer.callEach(50, Qt::CoarseTimer);
		} else {
			_proximityTimer.cancel();
			_barsTimer.cancel();
		}
	}, lifetime());
	PowerSaving::Changes() | rpl::on_next([=] {
		if (_shown && isVisible()) {
			startFrames();
		}
	}, lifetime());
#else
	_titleTimer.setCallback([this] {
		if (!_shown || !isVisible() || expanded() >= .2) {
			_titleTimer.cancel();
			return;
		}
		update(_titleRect);
	});
	PowerSaving::Changes() | rpl::on_next([this] {
		update(_titleRect);
	}, lifetime());
#endif
	setMouseTracking(true);
	hide();
	_coverScale.jump(1.);

	const auto instance = Media::Player::instance();
	instance->updatedNotifier(
	) | rpl::filter([](const Media::Player::TrackState &state) {
		return state.id.type() == kType;
	}) | rpl::on_next([=](const Media::Player::TrackState &state) {
		refreshState(state);
	}, lifetime());
	instance->trackChanged(
	) | rpl::filter([](AudioMsgId::Type type) {
		return type == kType;
	}) | rpl::on_next([=] {
		refreshTrack();
	}, lifetime());
	instance->stops(kType) | rpl::on_next([=] {
		dismiss();
	}, lifetime());
	QueueChanges() | rpl::on_next([=] {
		refreshTrack();
	}, lifetime());

	auto &settings = Core::App().settings();
	rpl::merge(
		CoversChanged(),
		LikesChanged(),
		LyricsAvailabilityChanges(),
		_controller->session().downloaderTaskFinished(),
		settings.songVolumeChanges() | rpl::to_empty,
		settings.playerRepeatModeValue() | rpl::to_empty,
		settings.playerOrderModeValue() | rpl::to_empty,
		Mokagram::Settings::Changed() | rpl::to_empty
	) | rpl::on_next([=] {
		update();
	}, lifetime());

	rpl::merge(
		_anchor->geometryValue() | rpl::to_empty,
		_anchor->shownValue() | rpl::to_empty,
		_controller->mainSectionShownChanges() | rpl::to_empty,
		_controller->adaptive().value()
	) | rpl::on_next([=] {
		relayout();
	}, lifetime());

	relayout();
	refreshTrack();
	refreshState(instance->getState(kType));
}

bool Island::owned() const {
	return OwnsTrack(_track);
}

bool Island::previousAvailable() const {
	return owned()
		? PreviousAvailable()
		: Media::Player::instance()->previousAvailable(kType);
}

bool Island::nextAvailable() const {
	return owned()
		? NextAvailable()
		: Media::Player::instance()->nextAvailable(kType);
}

void Island::step(int delta) {
	if (owned()) {
		Step(delta);
	} else if (delta > 0) {
		Media::Player::instance()->next(kType);
	} else {
		Media::Player::instance()->previous(kType);
	}
}

bool Island::areaVisible() const {
#ifdef Q_OS_MAC
	return true;
#else
	return !_controller->adaptive().isOneColumn()
		|| _controller->mainSectionShown();
#endif
}

int Island::expandedWidth() const {
#ifdef Q_OS_MAC
	const auto target = _notchSize.isEmpty()
		? S(kExpandedWidth)
		: _notchSize.width() + S(206);
	return std::max(S(kCompactMinWidth), std::min(
		target, _desktopArea.width() - S(24)));
#else
	return std::max(
		std::min(S(kExpandedWidth), _anchor->width() - S(24)),
		S(kCompactMinWidth));
#endif
}

int Island::compactWidth() const {
#ifdef Q_OS_MAC
	return std::max(S(kCompactMinWidth), _notchSize.width() + S(86));
#else
	const auto font = style::font(S(13), style::FontFlag::Bold, 0);
	const auto chrome = S(kCompactPadding + kCompactCover + 10)
		+ S(10) + BarsWidth() + S(kCompactPadding + 4);
	const auto wanted = chrome + font->width(_title);
	return std::min(
		std::clamp(wanted, S(kCompactMinWidth), S(kCompactMaxWidth)),
		_headerSpace.width());
#endif
}

bool Island::canExpandInPlace() const {
#ifdef Q_OS_MAC
	return true;
#else
	return _headerSpace.width() >= expandedWidth();
#endif
}

double Island::expanded() const {
	return std::clamp(_expanded.value(), 0., 1.);
}

void Island::showEvent(QShowEvent *e) {
	if (!_songVisualizer) {
		_songVisualizer = Media::Audio::SubscribeToSongVisualizer();
	}
	RpWidget::showEvent(e);
}

void Island::hideEvent(QHideEvent *e) {
	_songVisualizer.destroy();
	RpWidget::hideEvent(e);
}

void Island::appear() {
	if (_shown) {
		return;
	}
	_shown = true;
	if (isHidden()) {
		_width.jump(S(kIdleWidth));
		_height.jump(S(kCompactHeight));
		_radius.jump(S(kCompactHeight) / 2.);
		_expanded.jump(0.);
		_alpha.jump(0.);
	}
	_width.to(_wantExpanded ? expandedWidth() : compactWidth(), kAppear);
	_alpha.to(1., kAppear);
	Shortcuts::ToggleMediaShortcuts(true);
	relayout();
	startFrames();
}

void Island::dismiss() {
	if (!_shown) {
		return;
	}
	_shown = false;
	_wantExpanded = false;
	_hoverTimer.cancel();
	_leaveTimer.cancel();
	_width.to(S(kIdleWidth), kDismiss);
	_height.to(S(kCompactHeight), kDismiss);
	_radius.to(S(kCompactHeight) / 2., kDismiss);
	_expanded.to(0., kDismiss);
	_alpha.to(0., kDismiss);
	startFrames();
}

void Island::expand(bool expanded) {
	_hoverTimer.cancel();
	if (!_shown || _wantExpanded == expanded
		|| (expanded && !canExpandInPlace())) {
		return;
	}
	_wantExpanded = expanded;
	const auto motion = expanded ? kExpand : kCollapse;
	_width.to(expanded ? expandedWidth() : compactWidth(), motion);
	_height.to(
		S(expanded ? kExpandedHeight : kCompactHeight),
		expanded ? kExpandBody : motion);
	_radius.to(
		expanded ? S(kExpandedRadius) : (S(kCompactHeight) / 2.),
		expanded ? kExpandCorner : motion);
	_expanded.to(expanded ? 1. : 0., expanded ? kExpandBody : motion);
	startFrames();
}

void Island::refreshTrack() {
	_track = Media::Player::instance()->current(kType);
	const auto document = _track.audio();
	if (!document) {
		_media = nullptr;
		_title = _artist = QString();
		update();
		return;
	}
	if (!_media || _media->owner() != document) {
		_media = document->createMediaView();
		_media->thumbnailWanted(Data::FileOrigin(_track.contextId()));
	}
	if (!OwnsTrack(_track) || !CurrentTrackInfo(_title, _artist)) {
		const auto name = Ui::Text::FormatSongNameFor(document).composedName();
		_title = name.title;
		_artist = name.performer;
	}
	if (_title.isEmpty()) {
		_title = document->filename();
	}
	if (_shown && !_wantExpanded && _width.target() != compactWidth()) {
		_width.to(compactWidth(), kResize);
		startFrames();
	}
	update();
}

void Island::refreshState(const Media::Player::TrackState &state) {
	if (state.id != _track) {
		refreshTrack();
	}
	const auto frequency = std::max(state.frequency, 1);
	_position = (state.position * 1000LL) / frequency;
	_length = (state.length * 1000LL) / frequency;
	if (!_length && state.id.audio()) {
		_length = state.id.audio()->duration();
	}
	const auto playing = Media::Player::ShowPauseIcon(state.state);
	const auto playingChanged = !_playingKnown || _playing != playing;
	// Advance only on playback notifications. Seeking never jumps the light.
	const auto animateInk = playing && isVisible()
		&& !anim::Disabled() && !PowerSaving::On(PowerSaving::kAnimations);
	const auto now = crl::now();
	if (animateInk && _inkTick && !playingChanged) {
		_inkPhase += std::min<crl::time>(now - _inkTick, 150) * 0.001;
	}
	_inkTick = animateInk ? now : 0;
	if (playingChanged) {
		const auto animated = _playingKnown && isVisible();
		_playingKnown = true;
		_playing = playing;
		_level.to(playing ? 1. : 0., kResize);
		_coverScale.to(playing ? 1. : kPausedCoverScale, kExpand);
		if (animated) {
			_swap.start([=] { update(); }, 0., 1., kSwapDuration, anim::easeOutCubic);
		} else {
			_coverScale.jump(playing ? 1. : kPausedCoverScale);
		}
		startFrames();
	}
	for (auto i = 0; i != kBars; ++i) {
		_audioLevels[i].to(
			_playing ? state.visualizerLevels[i] : 0.,
			// Mokagram: display smoothing complements the PCM envelope.
			Motion{ 0.085, 0.92 });
	}
	startFrames();
	if (playingChanged) {
		update();
	} else {
		updatePlayback();
	}
}

bool Island::geometrySettled() const {
	return _width.settled()
		&& _height.settled()
		&& _radius.settled()
		&& _expanded.settled()
		&& _alpha.settled();
}

bool Island::springsSettled() const {
	if (!geometrySettled() || !_level.settled() || !_coverScale.settled()) {
		return false;
	}
	for (const auto &level : _audioLevels) {
		if (!level.settled()) {
			return false;
		}
	}
	return true;
}

QRect Island::barsUpdateRect() const {
	return barsRect().toAlignedRect().adjusted(-2, -2, 2, 2);
}

void Island::updatePlayback() {
	if (!geometrySettled() || !_coverScale.settled()) {
		update();
		return;
	}
	auto dirty = QRegion(barsUpdateRect());
	if (expanded() > 0.) {
		const auto f = fullFrame();
		const auto progress = progressRect();
		const auto font = style::font(S(isWindow() ? 10 : 12), 0, 0);
		const auto timeTop = int(progress.center().y()) - font->height / 2;
		const auto top = std::min(progress.top(), double(timeTop));
		const auto bottom = std::max(
			progress.bottom(), double(timeTop + font->height));
		dirty += QRectF(f.x(), top, f.width(), bottom - top)
			.toAlignedRect().adjusted(-2, -2, 2, 2);
		if (_inkTick) {
			dirty += volumeRect().toAlignedRect();
		}
	}
	update(dirty);
}

void Island::startFrames() {
	if (springsSettled()) {
		return;
	}
#ifdef Q_OS_MAC
	_barsTimer.cancel();
#endif
	if (!_moving) {
		_moving = true;
		applyGeometry();
	}
	if (!_animation.animating()) {
		_lastFrame = crl::now();
		_animation.start();
	}
}

bool Island::frame() {
	const auto repaintAll = !geometrySettled() || !_coverScale.settled();
	const auto now = crl::now();
	const auto elapsed = std::min((now - _lastFrame) / 1000., 0.05);
	auto left = elapsed;
	_lastFrame = now;
	while (left > 0.) {
		const auto dt = std::min(left, kSubstep);
		left -= dt;
		_width.step(dt, 0.1);
		_height.step(dt, 0.1);
		_radius.step(dt, 0.1);
		_expanded.step(dt, 0.001);
		_alpha.step(dt, 0.001);
		_level.step(dt, 0.001);
		for (auto &level : _audioLevels) {
			level.step(dt, 0.001);
		}
		_coverScale.step(dt, 0.001);
	}
	_moving = !springsSettled();
	if (!_shown && _alpha.value() <= 0.) {
		hide();
		_media = nullptr;
		Shortcuts::ToggleMediaShortcuts(false);
		return false;
	}
	if (repaintAll || (!isWindow() && !_moving)) {
		applyGeometry();
		update();
	} else {
		update(barsUpdateRect());
	}
	return _moving;
}

void Island::relayout() {
#ifdef Q_OS_MAC
	_desktopArea = DesktopIslandArea();
	_notchSize = DesktopIslandNotchSize();
#endif
	if (!_shown && isHidden()) {
		return;
	}
	if (!areaVisible() || (!isWindow() && _anchor->width() <= 0)) {
		hide();
		return;
	}
#ifdef Q_OS_MAC
	const auto area = _desktopArea;
	if (area.isEmpty()) {
		hide();
		return;
	}
	_shapeTop = area.y() + (_notchSize.isEmpty() ? S(8) : 0);
#else
	const auto area = _anchor->geometry();
	_headerSpace = FindIslandHeaderSpace(parentWidget(), area);
	if (_headerSpace.width() < S(kCompactContentMinWidth)) {
		hide();
		return;
	}
	_shapeTop = _headerSpace.y()
		+ (_headerSpace.height() - S(kCompactHeight)) / 2;
#endif
	_centerX = area.x() + area.width() / 2.;
#ifndef Q_OS_MAC
	if (_wantExpanded && !canExpandInPlace()) {
		expand(false);
	}
	const auto half = (canExpandInPlace() ? expandedWidth() : compactWidth()) / 2.;
	_centerX = std::clamp(
		_centerX,
		_headerSpace.x() + half,
		_headerSpace.x() + _headerSpace.width() - half);
#endif
	const auto target = _wantExpanded ? expandedWidth() : compactWidth();
	if (_shown && _width.target() != target) {
		_width.to(target, kResize);
		startFrames();
	}
	applyGeometry();
	if (_shown || _alpha.value() > 0.) {
		show();
		// Чёрная дыра растёт из островка и лежит над ним, пока идёт.
		if (!isWindow() && !Mokagram::BlackHole::Running()) {
			raise();
		}
	}
}

// WHY: пока форма движется, окно стоит в наибольшем размере, иначе
// сдвиг окна каждый кадр Qt догоняет копией старой картинки и всё дрожит.
// В покое окно обжимается по форме, чтобы не перекрывать чат.
void Island::applyGeometry() {
	// Keep the native tracking area stable while the shape expands or collapses.
	const auto stableCanvas = isWindow() || _moving;
	auto shape = stableCanvas
		? double(expandedWidth() + S(96))
		: _width.value();
#ifndef Q_OS_MAC
	if (_headerSpace.isEmpty()) {
		return;
	}
	const auto available = double(_headerSpace.width());
	const auto limit = 2. * std::min(
		_centerX - _headerSpace.x(),
		_headerSpace.x() + available - _centerX);
	if (_width.value() > limit) {
		_width.jump(std::min(_width.target(), limit));
	}
	shape = std::min(stableCanvas ? shape : _width.value(), available);
#endif
	const auto height = stableCanvas
		? double(S(kExpandedHeight + 24) + _notchSize.height())
		: _height.value();
	auto left = _centerX - shape / 2.;
#ifndef Q_OS_MAC
	left = std::clamp(
		left,
		double(_headerSpace.x()),
		_headerSpace.x() + available - shape);
#endif
	const auto x = int(std::floor(left));
	const auto right = int(std::ceil(left + shape));
	_shapeLeft = _centerX - _width.value() / 2. - x;
	_originX = x;
	const auto rect = QRect(x, _shapeTop, right - x, int(std::ceil(height)));
	if (geometry() != rect) {
		setGeometry(rect);
	}
	// Leave native clipping to the translucent surface. QRegion masks cut off
	// antialiased edge pixels and make the notch's curves visibly jagged.
}

std::optional<IslandShot> Island::shot() {
	// Desktop coordinates must not enter effects painted inside the chat.
	if (isWindow()) {
		return std::nullopt;
	}
	if (isHidden() || _alpha.value() < 0.5) {
		return std::nullopt;
	}
	return IslandShot{
		.shape = shapeRect().translated(pos()),
		.image = Ui::GrabWidgetToImage(this),
		.geometry = geometry(),
	};
}

QRectF Island::shapeRect() const {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	return IslandViewRect(RustIslandView::mokagram_island_view_shape(
		IslandViewMetrics(),
		{ _shapeLeft, 0., _width.value(), _height.value() },
		isWindow(),
		_notchSize.isEmpty() ? 0 : _notchSize.height(),
		expanded()));
#else
	const auto extra = _notchSize.isEmpty() ? (isWindow() ? S(21) * expanded() : 0.)
		: _notchSize.height() - S(kCompactHeight) * (1. - expanded());
	return QRectF(_shapeLeft, 0., _width.value(), _height.value() + extra);
#endif
}

QPainterPath Island::shapePath(const QRectF &rect) const {
	const auto radius = std::clamp(_radius.value(), 0., rect.height() / 2.);
	auto path = QPainterPath();
	if (_notchSize.isEmpty()) {
		path.addRoundedRect(rect, radius, radius);
		return path;
	}
	// Ported geometry from DynamicNotch's NotchShape (GPL-3.0):
	// https://github.com/jackson-storm/DynamicNotch
	// Copyright 2026 Евгений Петрукович. Adapted to QPainterPath and our springs.
	const auto baseRadius = _notchSize.height() / 3.;
	const auto topRadius = Lerp(baseRadius - S(4), S(34), expanded());
	const auto bottomRadius = Lerp(baseRadius, S(44), expanded());
	const auto left = rect.left();
	const auto right = rect.right();
	const auto top = rect.top();
	const auto low = rect.bottom();
	path.moveTo(left, top);
	path.quadTo(left + topRadius, top, left + topRadius, top + topRadius);
	path.lineTo(left + topRadius, low - bottomRadius);
	path.quadTo(left + topRadius, low, left + topRadius + bottomRadius, low);
	path.lineTo(right - topRadius - bottomRadius, low);
	path.quadTo(right - topRadius, low, right - topRadius, low - bottomRadius);
	path.lineTo(right - topRadius, top + topRadius);
	path.quadTo(right - topRadius, top, right, top);
	path.closeSubpath();
	return path;
}

#ifndef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
QRectF Island::frameRect(int width) const {
	const auto left = std::round(_centerX - width / 2.) - _originX;
	return QRectF(left, 0., width, S(kExpandedHeight));
}
#endif

QRectF Island::compactFrame() const {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	return IslandViewRect(RustIslandView::mokagram_island_view_frame(
		IslandViewMetrics(),
		_centerX,
		_originX,
		compactWidth(),
		_notchSize.isEmpty() ? 0 : _notchSize.height(),
		true));
#else
	auto result = frameRect(compactWidth());
	result.setHeight(_notchSize.isEmpty() ? S(kCompactHeight) : _notchSize.height());
	return result;
#endif
}

QRectF Island::fullFrame() const {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	return IslandViewRect(RustIslandView::mokagram_island_view_frame(
		IslandViewMetrics(),
		_centerX,
		_originX,
		expandedWidth(),
		_notchSize.isEmpty() ? 0 : _notchSize.height(),
		false));
#else
	auto result = frameRect(expandedWidth());
	if (!_notchSize.isEmpty()) {
		result.adjust(S(37), _notchSize.height() / 2. + S(1), -S(37), 0);
	}
	return result;
#endif
}

QRectF Island::coverRect() const {
	const auto c = compactFrame();
	const auto f = fullFrame();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	return IslandViewRect(RustIslandView::mokagram_island_view_header_rect(
		IslandViewMetrics(),
		IslandViewRect(c),
		IslandViewRect(f),
		isWindow(),
		expanded(),
		RustIslandView::HeaderRect::Cover));
#else
	const auto small = isWindow() ? S(23) : S(kCompactCover);
	const auto compact = QRectF(
		c.x() + (isWindow() ? S(13) : S(kCompactPadding)),
		c.y() + (c.height() - small) / 2.,
		small,
		small);
	const auto full = QRectF(
		f.x() + S(kPadding),
		f.y() + S(kPadding),
		S(kCover),
		S(kCover));
	return Lerp(compact, full, expanded());
#endif
}

QRectF Island::barsRect() const {
	const auto c = compactFrame();
	const auto f = fullFrame();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	return IslandViewRect(RustIslandView::mokagram_island_view_header_rect(
		IslandViewMetrics(),
		IslandViewRect(c),
		IslandViewRect(f),
		isWindow(),
		expanded(),
		RustIslandView::HeaderRect::Bars));
#else
	const auto width = BarsWidth();
	const auto height = isWindow() ? Lerp(S(18), S(23), expanded()) : S(16);
	const auto compact = QRectF(
		c.x() + c.width() - (isWindow() ? S(15) : S(kCompactPadding + 4)) - width,
		c.y() + (c.height() - height) / 2.,
		width,
		height);
	const auto full = QRectF(
		f.x() + f.width() - S(kPadding) - width,
		f.y() + S(kPadding) + (S(kCover) - height) / 2.,
		width,
		height);
	return Lerp(compact, full, expanded());
#endif
}

int Island::progressTimeWidth() const {
	const auto font = style::font(S(isWindow() ? 10 : 12), 0, 0);
	return font->width(u"-00:00"_q) + S(8);
}

QRectF Island::progressRect() const {
	const auto f = fullFrame();
	const auto time = progressTimeWidth();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	return IslandViewRect(RustIslandView::mokagram_island_view_track_rect(
		IslandViewMetrics(),
		IslandViewRect(f),
		isWindow(),
		RustIslandView::Track::Progress,
		time));
#else
	const auto left = f.x() + S(kPadding) + time;
	const auto right = f.x() + f.width() - S(kPadding) - time;
	return QRectF(
		left,
		f.y() + S(kProgressY) - (isWindow() ? S(7) / 2. : S(3)),
		std::max(right - left, 0.),
		S(isWindow() ? 7 : 6));
#endif
}

QRectF Island::volumeRect() const {
	const auto f = fullFrame();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	return IslandViewRect(RustIslandView::mokagram_island_view_track_rect(
		IslandViewMetrics(),
		IslandViewRect(f),
		isWindow(),
		RustIslandView::Track::Volume,
		0));
#else
	const auto left = f.x() + S(kPadding + 20 + 10);
	const auto right = center(Part::Filter).x()
		- S(kSmall / 2 + kSmallGap + 20 + 10);
	return QRectF(
		left,
		f.y() + S(kVolumeY) - S(3),
		std::max(right - left, 0.),
		S(6));
#endif
}

QPointF Island::center(Part part) const {
	const auto f = fullFrame();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	return IslandViewPoint(RustIslandView::mokagram_island_view_center(
		IslandViewMetrics(),
		IslandViewRect(f),
		isWindow(),
		part));
#else
	const auto middle = f.x() + f.width() / 2.;
	const auto right = f.x() + f.width() - S(kPadding) - S(kSmall) / 2.;
	const auto slot = S(kSmall + kSmallGap);
	const auto transport = f.y() + S(kTransportY);
	const auto volume = f.y() + S(kVolumeY);
	if (isWindow()) {
		if (part == Part::Heart) {
			return { f.x() + S(kPadding + 24), transport };
		} else if (part == Part::Speaker) {
			return { f.right() - S(kPadding + 24), transport };
		}
	}
	switch (part) {
	case Part::Heart: return {
		f.x() + f.width() - S(kPadding) - BarsWidth() - S(kSmallGap) - S(kSmall) / 2.,
		f.y() + S(kPadding + kCover / 2) };
	case Part::Shuffle: return { middle - S(132), transport };
	case Part::Previous: return { middle - S(66), transport };
	case Part::Play: return { middle, transport };
	case Part::Next: return { middle + S(66), transport };
	case Part::Repeat: return { middle + S(132), transport };
	case Part::Speaker: return { f.x() + S(kPadding + 10), volume };
	case Part::Filter: return { right - 2 * slot, volume };
	case Part::Lyrics: return { right - slot, volume };
	case Part::Queue: return { right, volume };
	default: return { middle, transport };
	}
#endif
}

Island::Part Island::partAt(QPoint point) const {
	const auto shape = shapeRect();
	const auto inside = shapePath(shape).contains(QPointF(point));
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	return RustIslandView::mokagram_island_view_hit(
		IslandViewMetrics(),
		IslandViewRect(shape),
		{ double(point.x()), double(point.y()) },
		inside,
		isWindow(),
		expanded(),
		{ this,
			[](const void *context) {
				return IslandViewRect(static_cast<const Island*>(context)->fullFrame());
			},
			[](const void *context) {
				return static_cast<const Island*>(context)->progressTimeWidth();
			} });
#else
	if (!inside) {
		return Part::None;
	} else if (expanded() < 0.6) {
		return Part::Body;
	}
	const auto isNear = [&](Part part, int hit) {
		const auto c = center(part);
		return std::abs(point.x() - c.x()) <= hit
			&& std::abs(point.y() - c.y()) <= hit;
	};
	for (const auto part : { Part::Previous, Part::Play, Part::Next }) {
		if (isNear(part, S(24))) {
			return part;
		}
	}
	for (const auto part : {
			Part::Heart,
			Part::Shuffle,
			Part::Repeat,
			Part::Speaker,
			Part::Filter,
			Part::Lyrics,
			Part::Queue }) {
		if (isWindow() && part != Part::Heart && part != Part::Speaker) {
			continue;
		}
		if (isNear(part, S(16))) {
			return part;
		}
	}
	if (progressRect().adjusted(0, -S(10), 0, S(10)).contains(QPointF(point))) {
		return Part::Progress;
	} else if (!isWindow() && volumeRect().adjusted(-S(4), -S(10), S(4), S(10)).contains(QPointF(point))) {
		return Part::Volume;
	}
	const auto info = QRectF(
		shape.x(),
		shape.y(),
		shape.width(),
		S(kPadding + kCover + 8));
	return info.contains(QPointF(point)) ? Part::Cover : Part::Body;
#endif
}

double Island::RatioIn(const QRectF &rect, QPoint point) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	return RustIslandView::mokagram_island_view_ratio(IslandViewRect(rect), point.x());
#else
	return rect.width() > 0.
		? std::clamp((point.x() - rect.x()) / rect.width(), 0., 1.)
		: 0.;
#endif
}

void Island::setVolume(double volume, bool finished) {
	auto &settings = Core::App().settings();
	volume = std::clamp(volume, 0., 1.);
	if (volume > 0. && finished) {
		settings.setRememberedSongVolume(volume);
	}
	if (volume != settings.songVolume()) {
		Media::Player::mixer()->setSongVolume(volume);
		settings.setSongVolume(volume);
	}
	if (finished) {
		Core::App().saveSettingsDelayed();
	}
}

void Island::animatePress(Part part, bool down) {
	if (down) {
		_highlighted = part;
		_press.start([=] { update(); }, _press.value(0.), 1., kPressInDuration);
	} else if (_highlighted != Part::None) {
		_press.start([=] {
			update();
			if (!_press.animating()) {
				_highlighted = Part::None;
			}
		}, _press.value(1.), 0., kPressOutDuration, anim::easeOutCubic);
	}
}

// Progress and volume fill: the cover accent lifted to a readable
// lightness, white when cover colors are off.
[[nodiscard]] QColor TrackColor() {
	constexpr auto kMinLightness = 0.62;
	const auto accent = CurrentCoverAccent();
	if (!accent.isValid()) {
		return QColor(255, 255, 255);
	}
	auto hsl = accent.toHsl();
	return QColor::fromHslF(
		hsl.hslHueF(),
		hsl.hslSaturationF(),
		std::max(double(hsl.lightnessF()), kMinLightness));
}

void Island::paintEvent(QPaintEvent *e) {
	const auto alpha = std::clamp(_alpha.value(), 0., 1.);
	if (alpha <= 0.) {
		return;
	}
	auto p = QPainter(this);
	auto hq = PainterHighQualityEnabler(p);
	p.setOpacity(alpha);
	const auto shape = shapeRect();
	const auto path = shapePath(shape);
	p.fillPath(path, QColor(0, 0, 0));
	if (isWindow()) {
		p.strokePath(path, QPen(QColor(255, 255, 255, 51), S(1)));
	}
	p.setClipPath(path);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	using namespace RustIslandView;
	struct Scene {
		Island *island;
		QPainter &painter;
		const QPaintEvent *event;
	};
	const auto context = Scene{ this, p, e };
	mokagram_island_view_paint(
		IslandViewMetrics(),
		alpha,
		shape.width(),
		expanded(),
#ifdef Q_OS_MAC
		false,
#else
		true,
#endif
		{ &context, [](const void *opaque, Damage damage) {
			const auto &scene = *static_cast<const Scene*>(opaque);
			const auto island = scene.island;
			if (damage == Damage::Cover) {
				return !island->_coverScale.settled()
					|| scene.event->region().intersects(
						island->coverRect().toAlignedRect().adjusted(-2, -2, 2, 2));
			}
			return island->geometrySettled() && island->_coverScale.settled()
				&& island->barsUpdateRect().contains(scene.event->region().boundingRect());
		}, [](const void *opaque, PaintPass pass, double opacity) {
			const auto &scene = *static_cast<const Scene*>(opaque);
			const auto island = scene.island;
			auto &p = scene.painter;
			switch (pass) {
			case PaintPass::Cover:
				island->paintCover(p);
				break;
			case PaintPass::Bars:
				p.setOpacity(opacity);
				island->paintBars(p);
				break;
			case PaintPass::Heart:
				island->paintHeart(p);
				break;
			case PaintPass::CompactTitle:
#ifndef Q_OS_MAC
				p.setOpacity(opacity);
				island->paintCompactTitle(p);
#endif
				break;
			case PaintPass::Expanded:
				p.setOpacity(opacity);
				island->paintExpanded(p);
				break;
			}
		} });
#else
	if (!_coverScale.settled()
		|| e->region().intersects(coverRect().toAlignedRect().adjusted(-2, -2, 2, 2))) {
		paintCover(p);
	}
	// Mokagram: fade header details as the island shrinks to its cover.
	const auto details = std::clamp(
		(shape.width() - S(kCompactHeight))
		/ double(S(kCompactContentMinWidth - kCompactHeight)),
		0.,
		1.);
	p.setOpacity(alpha * details);
	paintBars(p);
	if (geometrySettled()
		&& _coverScale.settled()
		&& barsUpdateRect().contains(e->region().boundingRect())) {
		return;
	}
	paintHeart(p);
	const auto progress = expanded();
#ifndef Q_OS_MAC
	const auto compact = 1. - std::clamp(progress / 0.2, 0., 1.);
	if (compact > 0.) {
		p.setOpacity(alpha * details * compact);
		paintCompactTitle(p);
	}
#endif
	const auto content = std::clamp((progress - 0.2) / 0.6, 0., 1.);
	if (content > 0.) {
		p.setOpacity(alpha * content);
		paintExpanded(p);
	}
#endif
}

void Island::paintCover(QPainter &p) {
	const auto e = expanded();
	const auto base = coverRect();
	const auto scale = Lerp(1., _coverScale.value(), e);
	const auto rect = QRectF(
		base.center().x() - base.width() * scale / 2.,
		base.center().y() - base.height() * scale / 2.,
		base.width() * scale,
		base.height() * scale);
	const auto radius = Lerp(S(7), S(12), e) * scale;
	auto path = QPainterPath();
	path.addRoundedRect(rect, radius, radius);
	const auto cover = CoverForPlayback(_track);
	if (cover.isNull()) {
		p.fillPath(path, QColor(0x28, 0x28, 0x28));
		return;
	}
	// Keep animated artwork on the original sampling path. Settled artwork is
	// rasterized once at the destination DPR, including its fractional placement
	// and rounded mask, so subsequent paints only copy destination-sized pixels.
	const auto side = std::min(cover.width(), cover.height());
	const auto source = QRect(
		(cover.width() - side) / 2,
		(cover.height() - side) / 2,
		side,
		side);
	if (geometrySettled() && _coverScale.settled()) {
		const auto ratio = devicePixelRatioF();
		const auto physical = QRectF(
			rect.x() * ratio,
			rect.y() * ratio,
			rect.width() * ratio,
			rect.height() * ratio).toAlignedRect().adjusted(-1, -1, 1, 1);
		const auto origin = QPointF(physical.x() / ratio, physical.y() / ratio);
		const auto local = rect.translated(-origin);
		if (_coverRasterKey != cover.cacheKey()
			|| _coverRasterRect != local
			|| _coverRasterRadius != radius
			|| _coverRasterDpr != ratio
			|| _coverRaster.size() != physical.size()) {
			_coverRaster = QImage(
				physical.size(), QImage::Format_ARGB32_Premultiplied);
			_coverRaster.setDevicePixelRatio(ratio);
			_coverRaster.fill(Qt::transparent);
			auto q = QPainter(&_coverRaster);
			q.setRenderHints(p.renderHints());
			q.setClipPath(path.translated(-origin));
			q.drawImage(local, cover, source);
			q.end();
			_coverRasterKey = cover.cacheKey();
			_coverRasterRect = local;
			_coverRasterRadius = radius;
			_coverRasterDpr = ratio;
		}
		p.drawImage(origin, _coverRaster);
		return;
	}
	p.save();
	p.setClipPath(path, Qt::IntersectClip);
	p.drawImage(rect, cover, source);
	p.restore();
}

// Keep the title steady while the playback controls move.
[[nodiscard]] QBrush TitleInk(QRectF rect) {
	const auto accent = CurrentCoverAccent();
	const auto color = accent.isValid() ? accent : QColor(Qt::white);
	const auto white = QColor(Qt::white);
	auto gradient = QLinearGradient(rect.topLeft(), rect.bottomRight());
	gradient.setColorAt(0., anim::color(color, white, .98));
	gradient.setColorAt(.55, anim::color(color, white, .84));
	gradient.setColorAt(1., anim::color(color, white, .67));
	return QBrush(gradient);
}

[[nodiscard]] QBrush PlaybackInk(QRectF rect, QColor base, double phase) {
	// Two independent waves move the highlight and shift the edge tones.
	const auto sweep = std::sin(phase * 1.37);
	const auto drift = std::sin(phase * .81 + .9);
	const auto peak = .5 + .29 * sweep + .07 * drift;
	const auto tone = [&](double shift, double light) {
		const auto hue = base.hslHueF();
		const auto tint = QColor::fromHslF(
			(hue < 0.) ? 0. : std::fmod(1. + hue + shift, 1.),
			base.hslSaturationF(),
			light,
			base.alphaF());
		return tint;
	};
	auto gradient = QLinearGradient(rect.topLeft(), rect.bottomRight());
	gradient.setColorAt(0., tone(-.065, .66 + .09 * drift));
	gradient.setColorAt(peak - .13, tone(-.025, .78));
	gradient.setColorAt(peak, tone(.015, .96));
	gradient.setColorAt(peak + .13, tone(.045, .79));
	gradient.setColorAt(1., tone(.085, .66 - .09 * drift));
	return QBrush(gradient);
}

void Island::paintBars(QPainter &p) {
	const auto rect = barsRect();
	const auto bar = rect.width() * kBarWidth
		/ (kBars * kBarWidth + (kBars - 1) * kBarGap);
	const auto step = (rect.width() - bar) / (kBars - 1);
	p.setPen(Qt::NoPen);
	p.setBrush(PlaybackInk(rect, TrackColor(), _inkPhase + 1.2));
	for (auto i = 0; i != kBars; ++i) {
		const auto level = std::clamp(_audioLevels[i].value(), 0., 1.);
		const auto value = Lerp(0.16, 1., level);
		const auto height = std::max(rect.height() * value, double(bar));
		const auto x = rect.x() + i * step;
		const auto y = rect.y() + (rect.height() - height) / 2.;
		p.drawRoundedRect(QRectF(x, y, bar, height), bar / 2., bar / 2.);
	}
}

void Island::paintHeart(QPainter &p) {
	const auto e = expanded();
#ifndef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	if (e <= 0.) {
		return;
	}
#endif
	const auto c = compactFrame();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	const auto to = center(Part::Heart);
	const auto at = IslandViewPoint(RustIslandView::mokagram_island_view_heart(
		IslandViewMetrics(),
		IslandViewRect(c),
		{ to.x(), to.y() },
		e));
#else
	const auto from = QPointF(
		c.x() + c.width() - S(kCompactPadding + 4) - BarsWidth() / 2.,
		c.y() + c.height() / 2.);
	const auto to = center(Part::Heart);
	const auto at = QPointF(Lerp(from.x(), to.x(), e), Lerp(from.y(), to.y(), e));
#endif
	const auto track = CurrentQueueTrack();
	const auto liked = !track.id.isEmpty() && IsLiked(track.id);
	const auto opacity = p.opacity();
	const auto state = track.id.isEmpty() ? 0.3 : liked ? 1. : 0.6;
	p.setOpacity(opacity * state * std::clamp(e / 0.5, 0., 1.));
	const auto pop = 1. + 0.3 * std::sin(_heartPop.value(1.) * M_PI);
	const auto press = (_highlighted == Part::Heart)
		? _press.value(_pressed == Part::Heart ? 1. : 0.)
		: 0.;
	PaintGlyphScaled(
		p,
		liked ? Glyph::HeartFill : Glyph::Heart,
		at,
		S(kSmall),
		Lerp(0.3, 1., e) * pop * (1. - 0.12 * press),
		liked ? kLiked : QColor(Qt::white));
	p.setOpacity(opacity);
}

#ifndef Q_OS_MAC
void Island::paintCompactTitle(QPainter &p) {
	const auto c = compactFrame();
	const auto font = style::font(S(13), style::FontFlag::Bold, 0);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	const auto frame = IslandViewRect(c);
	const auto rect = IslandViewRect(RustIslandView::mokagram_island_view_header_rect(
		IslandViewMetrics(),
		frame,
		frame,
		false,
		0.,
		RustIslandView::HeaderRect::Title));
	const auto width = int(rect.width());
#else
	const auto left = c.x() + S(kCompactPadding + kCompactCover + 10);
	const auto right = c.x() + c.width()
		- S(kCompactPadding + 4) - BarsWidth() - S(10);
	const auto width = int(std::max(right - left, 0.));
	const auto rect = QRectF(left, c.y(), width, S(kCompactHeight));
#endif
	p.setFont(font);
	if (width > 0
		&& font->width(_title) > width
		&& !anim::Disabled()
		&& !PowerSaving::On(PowerSaving::kAnimations)) {
		// Both scrolling renderers sample pen().color(), which loses a
		// gradient brush and can leave black glyphs on the black island.
		p.setPen(anim::color(TrackColor(), QColor(Qt::white), .65));
		_titleRect = rect.toAlignedRect();
		if (!_titleTimer.isActive() || _scrollingTitle != _title) {
			_scrollingTitle = _title;
			_titleStarted = crl::now();
			_titleTimer.callEach(16, Qt::PreciseTimer);
		}
		const auto elapsed = crl::now() - _titleStarted;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (PlayerText::DrawScrollingLabel(p, _titleRect, _title, elapsed)) {
			return;
		}
#endif
		PlayerText::PaintMovingTitle(
			p, _titleRect, _title, font->f, elapsed, devicePixelRatioF(), _titlePath);
		return;
	}
	_titleTimer.cancel();
	p.setPen(QPen(TitleInk(rect), 1.));
	p.drawText(
		rect,
		Qt::AlignLeft | Qt::AlignVCenter,
		font->elided(_title, width));
}
#endif

void Island::paintTrack(QPainter &p, const QRectF &rect, double ratio, Part part) {
	const auto line = rect.height() / 2.;
	p.setPen(Qt::NoPen);
	const auto color = isWindow() ? QColor(255, 255, 255, 128) : TrackColor();
	auto track = color;
	track.setAlpha(isWindow() ? 38 : 64);
	p.setBrush(track);
	p.drawRoundedRect(rect, line, line);
	const auto width = rect.width() * std::clamp(ratio, 0., 1.);
	if (width <= 0.) {
		return;
	}
	const auto fill = QRectF(rect.x(), rect.y(), width, rect.height());
	const auto phase = (part == Part::Volume) ? 2.4 - _inkPhase : _inkPhase;
	p.setBrush(PlaybackInk(fill, color, phase));
	p.drawRoundedRect(fill, line, line);
}

void Island::paintPressed(QPainter &p, Part part, int radius) {
	if (_highlighted != part) {
		return;
	}
	const auto value = _press.value(_pressed == part ? 1. : 0.);
	if (value <= 0.) {
		return;
	}
	const auto c = center(part);
	const auto r = radius * Lerp(0.8, 1., value);
	p.setPen(Qt::NoPen);
	p.setBrush(QColor(255, 255, 255, int(38 * value)));
	p.drawEllipse(c, r, r);
}

void Island::paintToggle(
		QPainter &p,
		Part part,
		Glyph glyph,
		bool active,
		bool enabled) {
	const auto c = center(part);
	const auto opacity = p.opacity();
	if (active) {
		const auto r = S(15);
		p.setPen(Qt::NoPen);
		p.setBrush(QColor(255, 255, 255, 46));
		p.drawEllipse(c, r, r);
	}
	paintPressed(p, part, S(17));
	p.setOpacity(opacity * (!enabled ? 0.3 : active ? 1. : 0.6));
	const auto press = (_highlighted == part)
		? _press.value(_pressed == part ? 1. : 0.)
		: 0.;
	PaintGlyphScaled(p, glyph, c, S(kSmall), 1. - 0.12 * press);
	p.setOpacity(opacity);
}

void Island::paintPlay(QPainter &p) {
	const auto c = center(Part::Play);
	const auto opacity = p.opacity();
	const auto press = (_highlighted == Part::Play)
		? _press.value(_pressed == Part::Play ? 1. : 0.)
		: 0.;
	const auto base = 1. - 0.12 * press;
	const auto t = _swap.value(1.);
	const auto now = _playing ? Glyph::Pause : Glyph::Play;
	const auto was = _playing ? Glyph::Play : Glyph::Pause;
	if (t < 1.) {
		p.setOpacity(opacity * (1. - t));
		PaintGlyphScaled(p, was, c, S(isWindow() ? 32 : 30), base * Lerp(1., 0.4, t));
	}
	p.setOpacity(opacity * t);
	PaintGlyphScaled(p, now, c, S(isWindow() ? 32 : 30), base * Lerp(0.4, 1., t));
	p.setOpacity(opacity);
}

void Island::paintExpanded(QPainter &p) {
	const auto f = fullFrame();
	const auto heart = center(Part::Heart);
	const auto left = int(f.x() + S(kPadding + kCover + (isWindow() ? 15 : 12)));
	const auto titleRight = isWindow()
		? f.right() - S(kPadding) - BarsWidth() - S(12)
		: heart.x() - S(kSmall) / 2. - S(10);
	const auto width = std::max(
		int(titleRight) - left,
		0);
	const auto titleFont = style::font(S(isWindow() ? 16 : 15), style::FontFlag::Bold, 0);
	const auto artistFont = style::font(S(isWindow() ? 14 : 13), 0, 0);
	const auto timeFont = style::font(S(isWindow() ? 10 : 12), 0, 0);
	const auto top = int(f.y() + S(kPadding) + (S(kCover)
		- titleFont->height - S(2) - artistFont->height) / 2.);
	p.setPen(QPen(TitleInk(QRectF(left, top, width, titleFont->height)), 1.));
	p.setFont(titleFont);
	p.drawText(
		QRect(left, top, width, titleFont->height),
		Qt::AlignLeft | Qt::AlignVCenter,
		titleFont->elided(_title, width));
	p.setPen(kMuted);
	p.setFont(artistFont);
	p.drawText(
		QRect(left, top + titleFont->height + S(2), width, artistFont->height),
		Qt::AlignLeft | Qt::AlignVCenter,
		artistFont->elided(_artist, width));

	const auto opacity = p.opacity();
	const auto progress = progressRect();
	const auto ratio = (_dragging == Part::Progress)
		? _seekProgress
		: (_length > 0)
		? std::clamp(_position / double(_length), 0., 1.)
		: 0.;
	const auto played = crl::time(base::SafeRound(ratio * _length));
	paintTrack(p, progress, ratio, Part::Progress);
	p.setPen(kMuted);
	p.setFont(timeFont);
	const auto timeTop = int(progress.center().y()) - timeFont->height / 2;
	const auto timeWidth = int(progress.x() - f.x()) - S(kPadding) - S(8);
	p.drawText(
		QRect(int(f.x()) + S(kPadding), timeTop, timeWidth, timeFont->height),
		Qt::AlignLeft | Qt::AlignVCenter,
		Ui::FormatDurationText(played / 1000));
	p.drawText(
		QRect(int(progress.x() + progress.width()) + S(8), timeTop, timeWidth, timeFont->height),
		Qt::AlignRight | Qt::AlignVCenter,
		isWindow()
			? Ui::FormatDurationText(_length / 1000)
			: u"-"_q + Ui::FormatDurationText(std::max(_length - played, crl::time(0)) / 1000));

	const auto &settings = Core::App().settings();
	const auto skip = [&](Part part, Glyph glyph, bool enabled) {
		const auto press = (_highlighted == part)
			? _press.value(_pressed == part ? 1. : 0.)
			: 0.;
		p.setOpacity(opacity * (enabled ? 1. : 0.4));
		PaintGlyphScaled(p, glyph, center(part), S(34), 1. - 0.12 * press);
		p.setOpacity(opacity);
	};
	if (isWindow()) {
		skip(Part::Previous, Glyph::Back, previousAvailable());
		paintPlay(p);
		skip(Part::Next, Glyph::Forward, nextAvailable());
		PaintGlyph(p, Glyph::Output, center(Part::Speaker), S(24), kMuted);
		return;
	}
	paintToggle(
		p,
		Part::Shuffle,
		Glyph::Shuffle,
		settings.playerOrderMode() == Media::OrderMode::Shuffle,
		true);
	skip(Part::Previous, Glyph::Back, previousAvailable());
	paintPlay(p);
	skip(Part::Next, Glyph::Forward, nextAvailable());
	const auto repeat = settings.playerRepeatMode();
	paintToggle(
		p,
		Part::Repeat,
		(repeat == Media::RepeatMode::One) ? Glyph::RepeatOne : Glyph::Repeat,
		repeat != Media::RepeatMode::None,
		true);

	const auto volume = volumeRect();
	const auto speaker = center(Part::Speaker);
	paintPressed(p, Part::Speaker, S(15));
	p.setOpacity(opacity * 0.6);
	PaintGlyph(p, Glyph::Speaker, speaker, S(20));
	PaintGlyph(
		p,
		Glyph::Output,
		QPointF(volume.x() + volume.width() + S(10 + 10), speaker.y()),
		S(20));
	p.setOpacity(opacity);
	paintTrack(p, volume, settings.songVolume(), Part::Volume);
	paintToggle(
		p,
		Part::Filter,
		Glyph::Filter,
		Mokagram::Settings::Int(u"player.audio_filter"_q) != 0,
		true);
	const auto lyrics = Mokagram::Settings::Bool(u"lyrics.enabled"_q);
	paintToggle(
		p,
		Part::Lyrics,
		Glyph::Lyrics,
		lyrics,
		lyrics || LyricsAvailable());
	paintToggle(p, Part::Queue, Glyph::Queue, false, true);
}


bool Island::cursorNear() const {
	const auto margin = isWindow() ? S(16) : 0;
	return shapeRect().adjusted(-margin, -margin, margin, margin)
		.contains(mapFromGlobal(QCursor::pos()));
}

#ifdef Q_OS_MAC
void Island::updateDesktopHover() {
	// Transparent native canvas must not cover controls in the main window.
	SetDesktopIslandMouseInput(this, _shown && !isHidden()
		&& (_dragging != Part::None
			|| shapePath(shapeRect()).contains(mapFromGlobal(QCursor::pos()))));
	if (!_shown || isHidden()) {
		return;
	}
	// Observe proximity without extending the native mask or intercepting clicks.
	if (cursorNear()) {
		_leaveTimer.cancel();
		if (!_wantExpanded && !_hoverTimer.isActive()) {
			_hoverTimer.callOnce(kHoverDelay);
		}
	} else {
		_hoverTimer.cancel();
		if (_wantExpanded && !_leaveTimer.isActive()) {
			_leaveTimer.callOnce(kLeaveDelay);
		}
	}
}
#endif

void Island::enterEventHook(QEnterEvent *e) {
#ifdef Q_OS_MAC
	updateDesktopHover();
#else
	if (partAt(mapFromGlobal(QCursor::pos())) != Part::None) {
		_leaveTimer.cancel();
		if (!_wantExpanded) {
			_hoverTimer.callOnce(kHoverDelay);
		}
	}

#endif
	RpWidget::enterEventHook(e);
}

void Island::leaveEventHook(QEvent *e) {
#ifdef Q_OS_MAC
	updateDesktopHover();
#else
	_hoverTimer.cancel();
	if (_wantExpanded) {
		_leaveTimer.callOnce(kLeaveDelay);
	}
	setCursor(style::cur_default);
#endif
	RpWidget::leaveEventHook(e);
}

void Island::dragTo(QPoint point) {
	if (_dragging == Part::Progress) {
		_seekProgress = RatioIn(progressRect(), point);
		Media::Player::instance()->updateSeeking(kType, _seekProgress);
	} else if (_dragging == Part::Volume) {
		setVolume(RatioIn(volumeRect(), point), false);
	}
	update();
}

void Island::mouseMoveEvent(QMouseEvent *e) {
	const auto part = partAt(e->pos());
#ifdef Q_OS_MAC
	updateDesktopHover();
#else
	if (part == Part::None) {
		_hoverTimer.cancel();
		if (_wantExpanded && _dragging == Part::None && !_leaveTimer.isActive()) {
			_leaveTimer.callOnce(kLeaveDelay);
		}
	} else {
		_leaveTimer.cancel();
		if (!_wantExpanded && !_hoverTimer.isActive()) {
			_hoverTimer.callOnce(kHoverDelay);
		}
	}
#endif
	if (_dragging != Part::None) {
		dragTo(e->pos());
	}
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	const auto clickable = RustIslandView::mokagram_island_view_clickable(part, _wantExpanded);
#else
	const auto clickable = (part != Part::None)
		&& (part != Part::Body || !_wantExpanded);
#endif
	setCursor(clickable ? style::cur_pointer : style::cur_default);
}

void Island::mousePressEvent(QMouseEvent *e) {
	if (e->button() != Qt::LeftButton) {
		return;
	}
	_pressed = partAt(e->pos());
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	using namespace RustIslandView;
	const auto route = mokagram_island_view_press(_pressed, _length > 0);
	const auto seek = route == Press::Seek;
	const auto volume = route == Press::Volume;
	const auto highlight = route == Press::Highlight;
#else
	const auto seek = _pressed == Part::Progress && _length > 0;
	const auto volume = _pressed == Part::Volume;
	const auto highlight = _pressed != Part::Body
		&& _pressed != Part::Cover
		&& _pressed != Part::None;
#endif
	if (seek) {
		_dragging = Part::Progress;
		Media::Player::instance()->startSeeking(kType);
		dragTo(e->pos());
	} else if (volume) {
		_dragging = Part::Volume;
		dragTo(e->pos());
	} else if (highlight) {
		animatePress(_pressed, true);
	}
	update();
}

void Island::mouseReleaseEvent(QMouseEvent *e) {
	if (e->button() != Qt::LeftButton) {
		return;
	}
	const auto pressed = std::exchange(_pressed, Part::None);
	const auto dragging = std::exchange(_dragging, Part::None);
	animatePress(pressed, false);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	using namespace RustIslandView;
	const auto hovered = (dragging == Part::None && pressed != Part::None)
		? partAt(e->pos())
		: Part::None;
	const auto route = mokagram_island_view_release(pressed, dragging, hovered);
	const auto seek = route == Release::Seek;
	const auto volume = route == Release::Volume;
	const auto activatePress = route == Release::Activate;
#else
	const auto seek = dragging == Part::Progress;
	const auto volume = dragging == Part::Volume;
	const auto activatePress = !seek && !volume
		&& pressed != Part::None && pressed == partAt(e->pos());
#endif
	if (seek) {
		_seekProgress = RatioIn(progressRect(), e->pos());
		Media::Player::instance()->finishSeeking(kType, _seekProgress);
	} else if (volume) {
		setVolume(RatioIn(volumeRect(), e->pos()), true);
	} else if (activatePress) {
		activate(pressed);
	}
	update();
}

void Island::showFilterMenu() {
	_menu = base::make_unique_q<Ui::PopupMenu>(this, st::popupMenuWithIcons);
	for (const auto &entry : Mokagram::Settings::Entries()) {
		if (entry.key != u"player.audio_filter"_q) {
			continue;
		}
		const auto current = Mokagram::Settings::Int(entry.key);
		const auto icons = std::array{
			&st::menuIconSoundOn,
			&st::menuIconBoosts,
			&st::menuIconStartStream,
			&st::menuIconSettings,
			&st::menuIconSoundSelect,
			&st::menuIconPalette,
			&st::menuIconPhone,
		};
		for (auto i = 0; i != int(entry.choices.size()); ++i) {
			const auto label = entry.choices[i]
				+ (i == current ? u"  ✓"_q : QString());
			_menu->addAction(label, [=] {
				Mokagram::Settings::SetInt(u"player.audio_filter"_q, i);
			}, (i < int(icons.size())) ? icons[i] : nullptr);
		}
		break;
	}
	const auto c = center(Part::Filter);
	_menu->popup(mapToGlobal(QPoint(int(c.x()), int(c.y()) + S(16))));
}

void Island::activate(Part part) {
	const auto instance = Media::Player::instance();
	auto &settings = Core::App().settings();
	switch (part) {
	case Part::Body:
		if (canExpandInPlace()) {
			expand(true);
		} else {
			crl::on_main(this, [=] { ShowPlayerBox(_controller); });
		}
		break;
	case Part::Cover:
		expand(false);
		// Finish the native panel's mouse release before handing input to the app.
		crl::on_main(this, [=] {
			_controller->hideLayer(anim::type::instant);
			ShowFullscreenPlayer(_controller);
		});
		break;
	case Part::Heart:
		if (const auto track = CurrentQueueTrack(); !track.id.isEmpty()) {
			const auto liked = !IsLiked(track.id);
			if (SetLiked(track, liked) && liked) {
				_heartPop.start([=] { update(); }, 0., 1., crl::time(360), anim::easeOutCubic);
			}
		}
		break;
	case Part::Previous:
		step(-1);
		break;
	case Part::Play:
		instance->playPauseCancelClicked(kType);
		break;
	case Part::Next:
		step(1);
		break;
	case Part::Shuffle:
		settings.setPlayerOrderMode(
			(settings.playerOrderMode() == Media::OrderMode::Shuffle)
				? Media::OrderMode::Default
				: Media::OrderMode::Shuffle);
		Core::App().saveSettingsDelayed();
		break;
	case Part::Repeat:
		settings.setPlayerRepeatMode([&] {
			switch (settings.playerRepeatMode()) {
			case Media::RepeatMode::None: return Media::RepeatMode::One;
			case Media::RepeatMode::One: return Media::RepeatMode::All;
			case Media::RepeatMode::All: return Media::RepeatMode::None;
			}
			return Media::RepeatMode::None;
		}());
		Core::App().saveSettingsDelayed();
		break;
	case Part::Speaker:
		setVolume(
			(settings.songVolume() > 0.)
				? 0.
				: settings.rememberedSongVolume(),
			true);
		break;
	case Part::Filter:
		showFilterMenu();
		break;
	case Part::Lyrics:
		if (Mokagram::Settings::Bool(u"lyrics.enabled"_q) || LyricsAvailable()) {
			ToggleLyricsPanel(_controller, this);
		}
		break;
	case Part::Queue:
		expand(false);
		ShowPlayerBox(_controller);
		break;
	default:
		break;
	}
	update();
}

void Island::wheelEvent(QWheelEvent *e) {
	const auto delta = e->angleDelta().y();
	if (!delta || partAt(e->position().toPoint()) == Part::None) {
		e->ignore();
		return;
	}
	const auto volume = Core::App().settings().songVolume();
	setVolume(volume + kWheelStep * (delta / 120.), true);
	e->accept();
}

void Island::contextMenuEvent(QContextMenuEvent *e) {
	if (partAt(e->pos()) == Part::None) {
		return;
	}
	ShowCurrentTrackMenu(_controller, e->globalPos(), this, true);
	e->accept();
}

[[nodiscard]] base::flat_map<QWidget*, QPointer<Island>> &Islands() {
	static auto result = base::flat_map<QWidget*, QPointer<Island>>();
	return result;
}

#ifndef Q_OS_MAC
void RelayoutExistingIsland(QWidget *parent) {
	auto &islands = Islands();
	const auto i = islands.find(parent);
	if (i != end(islands) && i->second) {
		i->second->relayout();
	}
}
#endif

} // namespace

void SetIslandHeaderSpace(not_null<Ui::RpWidget*> header, QRect space) {
#ifndef Q_OS_MAC
	auto parent = header->parentWidget();
	while (parent && !dynamic_cast<MainWidget*>(parent)) {
		parent = parent->parentWidget();
	}
	if (!parent) {
		return;
	}
	const auto main = static_cast<MainWidget*>(parent);
	auto spaces = static_cast<IslandHeaderSpaces*>(
		main->property(kIslandHeaderSpaces).value<void*>());
	if (!spaces) {
		spaces = main->lifetime().make_state<IslandHeaderSpaces>();
		main->setProperty(kIslandHeaderSpaces,
			QVariant::fromValue(static_cast<void*>(spaces)));
	}
	std::erase_if(*spaces, [](const IslandHeaderSpace &entry) {
		return entry.header.isNull();
	});
	const auto i = ranges::find_if(*spaces, [&](const IslandHeaderSpace &entry) {
		return entry.header.data() == header.get();
	});
	if (i == spaces->end()) {
		spaces->push_back({ QPointer<Ui::RpWidget>(header.get()), space });
		header->shownValue() | rpl::on_next([weak = QPointer<MainWidget>(main)] {
			if (weak) {
				RelayoutExistingIsland(weak.data());
			}
		}, header->lifetime());
	} else if (i->rect != space) {
		i->rect = space;
	}
	RelayoutExistingIsland(main);
#else
	(void)header;
	(void)space;
#endif
}

QRect IslandHeaderOverlap(not_null<QWidget*> header) {
#ifndef Q_OS_MAC
	const auto &islands = Islands();
	for (auto parent = header->parentWidget(); parent; parent = parent->parentWidget()) {
		const auto i = islands.find(parent);
		if (i != end(islands) && i->second && i->second->isVisible()) {
			const auto origin = header->mapTo(parent, QPoint());
			return i->second->geometry().translated(-origin).intersected(header->rect());
		}
	}
#endif
	return {};
}

std::optional<IslandShot> GrabIsland(not_null<QWidget*> parent) {
	auto &islands = Islands();
	const auto i = islands.find(parent.get());
	const auto island = (i != end(islands)) ? i->second.data() : nullptr;
	return island ? island->shot() : std::nullopt;
}

void UpdateIsland(
		not_null<Ui::RpWidget*> parent,
		not_null<Window::SessionController*> controller,
		not_null<Ui::RpWidget*> anchor,
		bool create) {
	auto &islands = Islands();
	auto island = islands[parent.get()].data();
	if (Mokagram::Settings::Int(u"player.presentation"_q) != 1) {
		if (island) {
			delete island;
		}
		islands.remove(parent.get());
		return;
	}
	if (!island) {
		if (!create) {
			islands.remove(parent.get());
			return;
		}
		island = Ui::CreateChild<Island>(parent.get(), controller, anchor);
		islands[parent.get()] = island;
	}
	if (create) {
		island->appear();
	}
	island->relayout();
}

} // namespace Mokagram::Music
