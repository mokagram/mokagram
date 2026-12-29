// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
// mokagram-id: 7b8dec14
#include "mokagram/music/mokagram_music_ui.h"
#include "mokagram/music/rust_queue_policy.h"
#include "mokagram/music/rust_player_view.h"
#include "mokagram/music/rust_button_widget.h"
#include "mokagram/music/rust_player_controls.h"
#include "mokagram/music/rust_seek_widget.h"
#include "media/audio/media_audio_ffmpeg_loader.h"
#include "mokagram/music/mokagram_tyanka_hikka.h"
#include "mokagram/music/mokagram_music_presence.h"
#include "mokagram/appearance/mokagram_appearance.h"
#include "mokagram/ui/mokagram_box_parts.h"
#include "mokagram/lang/mokagram_lang.h"
#include "lang/lang_keys.h"
#include "ui/widgets/rp_window.h"
#include "ui/boxes/confirm_box.h"
#include "mokagram/misc/mokagram_misc.h"

#include "mokagram/music/mokagram_soundcloud.h"
#include "mokagram/music/mokagram_soundcloud_login.h"
#include "mokagram/music/mokagram_youtube_music.h"
#include "mokagram/music/mokagram_music_canvas.h"
#include "mokagram/music/mokagram_music_library.h"
#include "mokagram/music/mokagram_lyrics.h"
#include "mokagram/music/mokagram_lyrics_ui.h"
#include "mokagram/music/mokagram_player_style.h"
#include "mokagram/music/mokagram_player_text.h"
#include "mokagram/music/mokagram_motion.h"
#include "mokagram/perf/mokagram_perf.h"
#include "media/clip/media_clip_reader.h"
#include "media/streaming/media_streaming_instance.h"
#include "styles/style_mokagram_motion.h"
#include "styles/style_info.h"
#include "styles/style_media_view.h"
#include "mokagram/settings/mokagram_settings.h"
#include <QtGui/QClipboard>
#include <QtGui/QDesktopServices>
#include <QtGui/QScreen>
#include <QtCore/QUrl>
#include <QtNetwork/QLocalServer>
#include <QtNetwork/QLocalSocket>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QTimer>

#include "mokagram/settings/mokagram_settings_box.h"

#include "base/event_filter.h"
#include "base/invoke_queued.h"
#include "base/timer.h"
#include "base/unixtime.h"
#include "base/options.h"
#include "mainwindow.h"
#include "base/random.h"
#include <set>
#include "core/application.h"
#include "core/core_settings.h"
#include "window/window_controller.h"
#include "api/api_common.h"
#include "apiwrap.h"
#include "mtproto/facade.h"
#include "data/data_media_types.h"
#include "data/data_saved_music.h"
#include "data/data_search_controller.h"
#include "data/data_peer_values.h"
#include "data/data_thread.h"
#include "data/data_user.h"
#include "history/history.h"
#include "history/history_item.h"
#include "history/view/history_view_element.h"
#include "lang/lang_tag.h"
#include "mokagram/plugins/mokagram_plugin_install.h"
#include "storage/storage_media_prepare.h"
#include "ui/chat/attach/attach_prepare.h"
#include "ui/widgets/continuous_sliders.h"
#include "ui/widgets/popup_menu.h"
#include "ui/widgets/menu/menu_action.h"
#include "window/window_peer_menu.h"
#include "boxes/peer_list_controllers.h"
#include "styles/style_menu_icons.h"
#include "storage/localimageloader.h"
#include "storage/serialize_document.h"
#include "chat_helpers/stickers_lottie.h"
#include "chat_helpers/tabbed_panel.h"
#include "chat_helpers/tabbed_selector.h"
#include "core/version.h"
#include "history/view/media/history_view_media_common.h"
#include "history/view/media/history_view_sticker_player.h"
#include "lottie/lottie_single_player.h"
#include "styles/style_chat_helpers.h"

#include "core/file_location.h"
#include "data/data_document.h"
#include "data/data_document_media.h"
#include "data/data_session.h"
#include "media/media_video_encode.h"
#include "core/file_utilities.h"
#include <crl/crl_async.h>
#include <QtCore/QTemporaryFile>
#include <QtCore/QTemporaryDir>
#include <QtCore/QSaveFile>
#include <atomic>
#include "main/main_session.h"
#include "media/audio/media_audio.h"
#include "media/player/media_player_instance.h"
#include "ui/effects/animations.h"
#include "ui/effects/radial_animation.h"
#include <QtCore/QCache>
#include <QtCore/QCollator>
#include <QtCore/QDate>
#include <QtCore/QDateTime>
#include <QtGui/QPainterPathStroker>
#include <QtWidgets/QApplication>
#include <QtWidgets/QGraphicsEffect>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMenu>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QStyleOptionToolButton>
#include <QtWidgets/QStylePainter>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QToolButton>
#include <array>
#include <span>
#include "ui/image/image.h"
#include "ui/image/image_prepare.h"
#include "ui/layers/generic_box.h"
#include "ui/color_contrast.h"
#include "ui/painter.h"
#include "ui/ui_utility.h"
#include "ui/power_saving.h"
#include "ui/text/format_song_document_name.h"
#include "ui/text/format_values.h"
#include "ui/toast/toast.h"
#include "ui/vertical_list.h"
#include "styles/style_chat.h"
#include "styles/style_window.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/padding_wrap.h"
#include "ui/wrap/slide_wrap.h"
#include "ui/wrap/vertical_layout.h"
#include "ui/wrap/vertical_layout_reorder.h"
#include "ui/widgets/scroll_area.h"
#include "media/player/media_player_volume_controller.h"
#include "window/section_memento.h"
#include "window/section_widget.h"
#include "window/window_session_controller.h"
#include "mainwidget.h"
#include "window/window_peer_menu.h"
#include "boxes/peer_list_controllers.h"
#include "styles/style_boxes.h"
#include "styles/style_layers.h"
#include "styles/style_media_player.h"
#include "styles/style_widgets.h"

#include <map>
#include <QtSvg/QSvgRenderer>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QLocale>
#include <QtCore/QStandardPaths>
#include <QtCore/QElapsedTimer>
#include <QtCore/QSignalBlocker>
#include <QtCore/QVariantAnimation>
#include <QtCore/QTimer>
#include <QtGui/QClipboard>
#include <QtGui/QContextMenuEvent>
#include <QtGui/QWheelEvent>
#include <QtGui/QLinearGradient>
#include <QtGui/QGuiApplication>
#include "ui/chat/message_bubble.h"
#include "mokagram/music/mokagram_island_glyphs.h"
#include <QtSvg/QSvgRenderer>
#include <QtCore/QPointer>
#include <array>
#include <cmath>
#include <numbers>
#include <tuple>

namespace Mokagram::Music {
namespace {

using details::CoverBackground;
using details::CoverBackgroundForPlayback;
using details::kSwitchDuration;
using details::LyricsView;
using details::PlayingTrack;
using details::ResolveCommentsTrack;

class MusicSourceController final : public ChatsListBoxController {
public:
	MusicSourceController(
		not_null<Main::Session*> session,
		Fn<void(not_null<Data::Thread*>)> chosen)
	: ChatsListBoxController(session)
	, _session(session)
	, _chosen(std::move(chosen))
	, _key(u"music.pinned_sources.%1"_q.arg(session->uniqueId())) {
		Settings::Register({
			.key = _key,
			.kind = Settings::Kind::String,
			.defaultValue = QString(),
			.hidden = true,
		});
		_pins = Settings::String(_key).split(u',', Qt::SkipEmptyParts);
	}

	Main::Session &session() const override { return *_session; }

	void rowClicked(not_null<PeerListRow*> row) override {
		_chosen(_session->data().history(row->peer()));
	}

	base::unique_qptr<Ui::PopupMenu> rowContextMenu(
			QWidget *parent,
			not_null<PeerListRow*> row) override {
		auto menu = base::make_unique_q<Ui::PopupMenu>(parent, st::popupMenuWithIcons);
		const auto id = QString::number(row->peer()->id.value);
		const auto pinned = _pins.contains(id);
		menu->addAction(QString::fromUtf8(Lang::Tr(pinned
			? "Открепить источник" : "Закрепить источник")), [=] {
			if (pinned) {
				_pins.removeAll(id);
			} else {
				_pins.prepend(id);
				if (!delegate()->peerListFindRow(row->id())) {
					delegate()->peerListPrependRow(createRow(
						_session->data().history(row->peer())));
				}
			}
			Settings::SetString(_key, _pins.join(u','));
			_sortPinsQueued.call();
		});
		return menu;
	}

protected:
	void prepareViewHook() override {
		delegate()->peerListSetTitle(rpl::single(
			QString::fromUtf8(Lang::Tr("Источник музыки"))));
		for (const auto &id : _pins) {
			if (const auto peer = _session->data().peerLoaded(PeerId(id.toULongLong()))) {
				if (auto row = createRow(_session->data().history(peer))) {
					delegate()->peerListAppendRow(std::move(row));
				}
			}
		}
	}

	std::unique_ptr<Row> createRow(not_null<History*> history) override {
		const auto peer = history->peer;
		if (peer->isRepliesChat() || peer->isVerifyCodes()) return nullptr;
		if (!_pins.isEmpty()) {
			_sortPinsQueued.call();
		}
		return std::make_unique<Row>(history);
	}

private:
	void sortPins() {
		if (!_pins.isEmpty()) {
			auto ranks = base::flat_map<uint64, qsizetype>();
			for (auto i = qsizetype(0); i != _pins.size(); ++i) {
				ranks.try_emplace(_pins[i].toULongLong(), i);
			}
			const auto rank = [&](const PeerListRow &row) {
				const auto i = ranks.find(row.peer()->id.value);
				return i == ranks.end() ? _pins.size() : i->second;
			};
			delegate()->peerListSortRows([&](const PeerListRow &a, const PeerListRow &b) {
				return rank(a) < rank(b);
			});
		}
		delegate()->peerListRefreshRows();
	}

	const not_null<Main::Session*> _session;
	Fn<void(not_null<Data::Thread*>)> _chosen;
	const QString _key;
	QStringList _pins;
	SingleQueuedInvokation _sortPinsQueued{ [this] { sortPins(); } };
};

void ShowMusicSourceBox(
		not_null<Window::SessionController*> controller,
		Fn<bool(not_null<Data::Thread*>)> chosen) {
	const auto weak = std::make_shared<base::weak_qptr<Ui::BoxContent>>();
	*weak = controller->show(Box<PeerListBox>(
		std::make_unique<MusicSourceController>(&controller->session(),
			[=](not_null<Data::Thread*> thread) {
				if (chosen(thread) && *weak) (*weak)->closeBox();
			}),
		[](not_null<PeerListBox*> box) {
			box->addButton(rpl::single(QString::fromUtf8(Lang::Tr("Отмена"))),
				[=] { box->closeBox(); });
		}));
}

constexpr auto kRowHeight = 76;
constexpr auto kGroupedTrackHeight = 56;
constexpr auto kGroupedTrackLeadWidth = 40;
constexpr auto kGroupedTrackLeadingInset = 16;
constexpr auto kGroupedTrackTextGap = 12;
constexpr auto kGroupedTrackDurationInset = 24;
constexpr auto kGroupedTrackDurationColumn = 44;
constexpr auto kGroupedTrackActionSize = 40;
constexpr auto kCoverFadeDuration = crl::time(320);
constexpr auto kTypingDelay = crl::time(400);
constexpr auto kArtSize = 56;
constexpr auto kGroupedTrackMenuInset = 56;
constexpr auto kMusicListMaxWidth = 1000;
constexpr auto kMusicListGap = 8;
constexpr auto kFeaturedArtistHeight = 96;
constexpr auto kFeaturedArtistArtSize = 64;
constexpr auto kFeaturedArtistButtonWidth = 112;
constexpr auto kArtistInitialVisibleTracks = 5;

struct Radio : QueuePolicy::RadioRuntime {
	Track seed;
	QString sourceId;
	std::set<QString> seen;
	std::set<QString> cursors;
	QString next;

	[[nodiscard]] bool acceptPage(bool lastPage, bool empty, int pagesLeft) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		return QueuePolicy::mokagram_queue_accept_radio_page(
			*this, lastPage, empty, pagesLeft);
#else
		exhausted = lastPage;
		return empty && !exhausted && pagesLeft > 1;
#endif
	}

	void finishRefill() {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		QueuePolicy::mokagram_queue_finish_radio_refill(*this);
#else
		loading = false;
#endif
	}
};

struct QueueAlbum {
	std::shared_ptr<const Album> release;
	std::vector<QString> trackIds;
};

bool StreamEnabled();

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
extern "C" {
static bool QueuePolicyStreamEnabled();
} // extern "C"
#endif

enum class WaveMode { Mix, Chill, Energy, Fresh };

class QueueControl : private QueuePolicy::Runtime {
public:
	// The fullscreen view already reads the selected row directly.
	using QueuePolicy::Runtime::index;

	[[nodiscard]] bool isCustom() const { return custom; }
	[[nodiscard]] bool isStream() const { return stream; }
	[[nodiscard]] auto playbackToken() const { return playbackGeneration; }

	std::optional<WaveMode> wave;
	WaveMode waveChoice = WaveMode::Mix;
	std::shared_ptr<Radio> pendingWave;
	QString waveError;

	void resetSession() {
		wave.reset();
		waveChoice = WaveMode::Mix;
		pendingWave.reset();
		waveError.clear();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		QueuePolicy::mokagram_queue_reset_session(*this);
#else
		beginPlaybackRequest();
		replaceTracks(false);
		index = -1;
		recorded = true;
#endif
	}

	void replaceTracks(bool useStream) {
		wave.reset();
		pendingWave.reset();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		QueuePolicy::mokagram_queue_replace_tracks(*this, useStream);
#else
		cancelPendingRadio();
		stream = useStream;
		waiting = false;
		invalidateStream();
		custom = false;
#endif
	}

	void setCustom(bool value) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		QueuePolicy::mokagram_queue_set_custom(*this, value);
#else
		custom = value;
#endif
	}

	std::uint64_t beginPlaybackRequest() {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		return QueuePolicy::mokagram_queue_begin_playback_request(*this);
#else
		return ++playbackGeneration;
#endif
	}

	[[nodiscard]] auto selectTrack(int row, bool providerChanged) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		return QueuePolicy::mokagram_queue_select_track(*this, row, providerChanged);
#else
		if (providerChanged) {
			invalidateStream();
		}
		waiting = false;
		const auto token = beginPlaybackRequest();
		index = row;
		return token;
#endif
	}

	void playbackStarted(bool recordListen) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		QueuePolicy::mokagram_queue_playback_started(*this, recordListen);
#else
		recorded = !recordListen;
#endif
	}

	[[nodiscard]] bool recordListen(bool hasTrack) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		return QueuePolicy::mokagram_queue_record_listen(*this, hasTrack);
#else
		return hasTrack && !std::exchange(recorded, true);
#endif
	}

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
	using PendingRadioToken = QueuePolicy::RadioRequest;
#else
	using PendingRadioToken = std::uint64_t;
#endif

	[[nodiscard]] PendingRadioToken beginPendingRadio(
			[[maybe_unused]] const std::shared_ptr<Radio> &radio) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		return QueuePolicy::mokagram_queue_begin_radio_request(*this);
#else
		_pendingRadio = radio;
		return playbackGeneration;
#endif
	}

	[[nodiscard]] bool isPendingRadio(
			[[maybe_unused]] const std::shared_ptr<Radio> &radio,
			PendingRadioToken token) const {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		return QueuePolicy::mokagram_queue_valid_radio_request(*this, token);
#else
		return _pendingRadio == radio && token == playbackGeneration;
#endif
	}

	void cancelPendingRadio() {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		QueuePolicy::mokagram_queue_cancel_radio_request(*this);
#else
		_pendingRadio.reset();
#endif
	}

	void commitRadio() {
		wave.reset();
		pendingWave.reset();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		QueuePolicy::mokagram_queue_commit_radio(*this);
#else
		beginPlaybackRequest();
		replaceTracks(false);
		index = 0;
#endif
	}

	[[nodiscard]] QueuePolicy::RadioRefill beginRadioRefill(Radio &radio) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		return QueuePolicy::mokagram_queue_begin_radio_refill(*this, radio);
#else
		using Result = QueuePolicy::RadioRefill;
		if (radio.loading) {
			return Result::Idle;
		} else if (radio.exhausted) {
			return takeWaiting() ? Result::Exhausted : Result::Idle;
		}
		radio.loading = true;
		return Result::Fetch;
#endif
	}

	void invalidateStream() {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		QueuePolicy::mokagram_queue_invalidate_stream(*this);
#else
		if (++streamGeneration == 0) {
			++streamGeneration;
		}
		refilling = false;
#endif
	}

	void waitForRefill(bool startStream) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		QueuePolicy::mokagram_queue_wait_for_refill(*this, startStream);
#else
		stream |= startStream;
		waiting = true;
#endif
	}

	[[nodiscard]] QueuePolicy::StreamRequest beginStreamRefill() {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		return QueuePolicy::mokagram_queue_begin_stream_refill(
			*this, QueuePolicyStreamEnabled);
#else
		if (!stream || refilling || !StreamEnabled()) {
			return {};
		}
		refilling = true;
		return { streamGeneration };
#endif
	}

	[[nodiscard]] bool keepVideoRefill(QueuePolicy::StreamRequest request) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		return QueuePolicy::mokagram_queue_keep_video_refill(
			*this, request, QueuePolicyStreamEnabled);
#else
		if (request.generation != streamGeneration) {
			return false;
		}
		if (StreamEnabled()) {
			return true;
		}
		refilling = false;
		waiting = false;
		return false;
#endif
	}

	[[nodiscard]] bool finishStreamRefill(QueuePolicy::StreamRequest request) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		return QueuePolicy::mokagram_queue_finish_stream_refill(*this, request);
#else
		if (request.generation != streamGeneration) {
			return false;
		}
		refilling = false;
		return true;
#endif
	}

	[[nodiscard]] bool takeWaiting() {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
		return QueuePolicy::mokagram_queue_take_waiting(*this);
#else
		return base::take(waiting);
#endif
	}

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
	[[nodiscard]] int moveRow(int count, int row, int delta) {
		return QueuePolicy::mokagram_queue_move(*this, count, row, delta);
	}

	[[nodiscard]] int removeRow(int count, int row) {
		return QueuePolicy::mokagram_queue_remove(*this, count, row);
	}
#else
private:
	std::shared_ptr<Radio> _pendingRadio;
#endif
};

struct Queue : QueueControl {
	std::shared_ptr<Radio> radio;
	base::flat_map<QString, FullMsgId> messages;
	base::weak_ptr<Main::Session> session;
	std::vector<Track> tracks;       // очередь воспроизведения
	QueueAlbum album;
	std::vector<Track> results;      // то, что сейчас показано в списке
	std::vector<Track> searchResults;
	std::vector<Track> forYou;
	QString forYouNote;
	int tab = 0;                     // 0 поиск, 1 лайкнутые, 2 для вас
	Track current;                   // играющий трек (с разобранными ссылками)
	std::shared_ptr<const Album> currentAlbum;
	QString lastQuery;
	QStringList recentQueries;
	QString currentId;
	rpl::lifetime lifetime;
	rpl::event_stream<> changes;
	base::weak_ptr<Window::SessionController> controller;
	bool subscribed = false;
	bool telegramSearch = false;
	PeerId selectedChat;
	// Умный поток: очередь сама пополняется, пока играет.
	std::set<QString> autoIds;       // добавлено подборщиком, не вручную
};

Queue &QueueState() {
	static auto queue = Queue();
	return queue;
}

[[nodiscard]] bool QueueAlbumContains(const Queue &queue, const QString &id) {
	return std::ranges::binary_search(queue.album.trackIds, id);
}

[[nodiscard]] const Album *CurrentAlbum(const Queue &queue) {
	const auto album = queue.currentAlbum.get();
	return (album && album->releaseKind == ReleaseKind::Album && !album->title.isEmpty())
		? album
		: nullptr;
}

[[nodiscard]] bool IsTelegramTrack(const Track &track) {
	return track.id.startsWith(u"telegram:"_q);
}

[[nodiscard]] bool CanPlayTrack(const Track &track) {
	return !track.unavailable || HasYouTubeMusicMetadata(track);
}

[[nodiscard]] HistoryItem *TrackMessage(const Track &track) {
	const auto &queue = QueueState();
	const auto session = queue.session.get();
	const auto i = queue.messages.find(track.id);
	return (session && i != queue.messages.end())
		? session->data().message(i->second)
		: nullptr;
}

[[nodiscard]] bool CanForwardTrack(const Track &track) {
	if (!IsTelegramTrack(track)) {
		return true;
	}
	const auto item = TrackMessage(track);
	return item && item->allowsForward();
}

void BindController(not_null<Window::SessionController*> controller) {
	auto &queue = QueueState();
	if (queue.session.get() != &controller->session()) {
		queue.resetSession();
		queue.radio.reset();
		queue.messages.clear();
		queue.selectedChat = {};
		queue.tracks.clear();
		queue.album = {};
		queue.results.clear();
		queue.searchResults.clear();
		queue.current = {};
		queue.currentAlbum.reset();
		queue.currentId.clear();
		queue.lastQuery.clear();
		queue.recentQueries.clear();
		queue.autoIds.clear();
		queue.session = base::make_weak(&controller->session());
	}
	queue.controller = base::make_weak(controller);
}

[[nodiscard]] Track TrackFromMessage(not_null<HistoryItem*> item) {
	const auto document = item->media() ? item->media()->document() : nullptr;
	if (!document || !document->isSong()) {
		return {};
	}
	const auto name = Ui::Text::FormatSongNameFor(document).composedName();
	auto track = Track();
	const auto id = item->fullId();
	track.id = u"telegram:%1:%2"_q.arg(id.peer.value).arg(id.msg.bare);
	track.title = name.title;
	track.artist = name.performer;
	track.durationMs = document->duration();
	QueueState().messages.emplace(track.id, id);
	return track;
}

class ChatMusicSearch final {
public:
	ChatMusicSearch(
		not_null<Main::Session*> session,
		Fn<void(std::vector<Track>, QString)> done,
		PeerId peerId = {});
	~ChatMusicSearch();
	void search(const QString &query);
	void searchMore();
	void cancel();
	[[nodiscard]] bool hasMore() const;

private:
	base::weak_ptr<Main::Session> _session;
	Fn<void(std::vector<Track>, QString)> _done;
	PeerId _peerId;
	QString _query;
	std::vector<Track> _tracks;
	Data::MessagePosition _offset;
	mtpRequestId _requestId = 0;
	int _rate = 0;
	int _loaded = 0;
	int _generation = 0;
	bool _more = false;

};

ChatMusicSearch::ChatMusicSearch(
	not_null<Main::Session*> session,
		Fn<void(std::vector<Track>, QString)> done,
		PeerId peerId)
: _session(base::make_weak(session))
, _done(std::move(done))
, _peerId(peerId) {
}

ChatMusicSearch::~ChatMusicSearch() {
	cancel();
}

void ChatMusicSearch::cancel() {
	++_generation;
	if (const auto session = _session.get()) {
		session->api().request(base::take(_requestId)).cancel();
	}
	_more = false;
}

void ChatMusicSearch::search(const QString &query) {
	cancel();
	_query = query;
	_tracks.clear();
	_offset = {};
	_rate = 0;
	_loaded = 0;
	_more = true;
	searchMore();
}

bool ChatMusicSearch::hasMore() const {
	return _more && !_requestId;
}

void ChatMusicSearch::searchMore() {
	const auto session = _session.get();
	if (!session || _requestId || !_more) {
		return;
	}
	const auto generation = _generation;
	const auto received = [=](const MTPmessages_Messages &result) {
		if (generation != _generation
			|| QueueState().session.get() != session) {
			return;
		}
		_requestId = 0;
		if (result.type() == mtpc_messages_messagesNotModified) {
			_more = false;
			_done(_tracks, QString());
			return;
		}
		const auto parsed = Api::ParseGlobalMediaResult(session, result, false);
		_loaded += int(parsed.messageIds.size());
		_more = !parsed.messageIds.empty()
			&& _loaded < parsed.fullCount
			&& (parsed.offsetPosition != _offset || parsed.offsetRate != _rate);
		_offset = parsed.offsetPosition;
		_rate = parsed.offsetRate;
		for (const auto &position : parsed.messageIds) {
			if (const auto item = session->data().message(position.fullId)) {
				auto track = TrackFromMessage(item);
				if (!track.id.isEmpty()
					&& !ranges::contains(_tracks, track.id, &Track::id)) {
					_tracks.push_back(std::move(track));
				}
			}
		}
		_done(_tracks, QString());
	};
	const auto failed = [=](const MTP::Error &error) {
		if (generation != _generation
			|| QueueState().session.get() != session) {
			return;
		}
		_requestId = 0;
		_done(_tracks, MTP::IgnoreError(error) ? QString() : error.type());
	};
	if (_peerId) {
		_requestId = session->api().request(MTPmessages_Search(
			MTP_flags(0),
			session->data().peer(_peerId)->input(),
			MTP_string(_query),
			MTP_inputPeerEmpty(),
			MTP_inputPeerEmpty(),
			MTP_vector<MTPReaction>(),
			MTP_int(0),
			MTP_inputMessagesFilterMusic(),
			MTP_int(0),
			MTP_int(0),
			MTP_int(_offset.fullId.msg),
			MTP_int(0),
			MTP_int(50),
			MTP_int(0),
			MTP_int(0),
			MTP_long(0)
		)).done(received).fail(failed).send();
	} else {
		_requestId = session->api().request(MTPmessages_SearchGlobal(
			MTP_flags(0),
			MTP_int(0),
			MTPInputChannel(),
			MTP_string(_query),
			MTP_inputMessagesFilterMusic(),
			MTP_int(0),
			MTP_int(0),
			MTP_int(_rate),
			(_offset.fullId.peer
				? session->data().peer(_offset.fullId.peer)->input()
				: MTP_inputPeerEmpty()),
			MTP_int(_offset.fullId.msg),
			MTP_int(50)
		)).done(received).fail(failed).send();
	}
}

[[nodiscard]] QString FormatDuration(int ms) {
	const auto seconds = ms / 1000;
	return u"%1:%2"_q.arg(seconds / 60).arg(seconds % 60, 2, 10, QChar('0'));
}

[[nodiscard]] QString ArtUrl(const QString &url, const QString &size) {
	auto result = url;
	result.replace(u"-large."_q, u"-"_q + size + u"."_q);
	return result;
}

void LoadQueuePlaybackCover(uint64 documentId, const Track &track) {
	const auto updateCover = [=](QImage image) {
		if (image.isNull()) {
			return;
		}
		const auto previous = CoverForDocument(documentId);
		if (std::min(image.width(), image.height())
			<= std::min(previous.width(), previous.height())) {
			return;
		}
		SetCover(documentId, std::move(image));
		QueueState().changes.fire({});
	};
	const auto preview = ArtUrl(track.artworkUrl, u"t500x500"_q);
	LoadPlaybackImage(preview, updateCover);

	auto url = QUrl(preview);
	if (!url.host().endsWith(u".googleusercontent.com"_q)) {
		return;
	}
	static const auto dimensions = QRegularExpression(
		u"=(?:w[0-9]+-h[0-9]+|s[0-9]+)(?=-|$)"_q);
	auto path = url.path();
	if (!path.contains(dimensions)) {
		return;
	}
	path.replace(dimensions, u"=s1024"_q);
	url.setPath(path);
	const auto large = url.toString(QUrl::FullyEncoded);
	if (large != preview) {
		LoadPlaybackImage(large, updateCover);
	}
}

// Mokagram: один поиск SoundCloud-двойника локальной песни, без точного совпадения пустой Track.
void ResolveLocalSoundCloud(const Track &track, Fn<void(Track)> done) {
	using Key = std::pair<QString, QString>;
	static auto found = std::map<Key, Track>();
	static auto pending = std::map<Key, std::vector<Fn<void(Track)>>>();
	const auto key = Key(track.title.trimmed(), track.artist.trimmed());
	if (key.first.isEmpty()) {
		done(Track());
		return;
	}
	if (const auto i = found.find(key); i != found.end()) {
		done(i->second);
		return;
	}
	const auto active = pending.contains(key);
	pending[key].push_back(std::move(done));
	if (active) {
		return;
	}
	Search(key.first, 0, [=](SearchResult result) {
		LOG(("[moka-dbg] sc search '%1' error '%2' n %3").arg(key.first).arg(result.error).arg(result.tracks.size()));
		for (auto i = 0; i < std::min(8, int(result.tracks.size())); ++i) LOG(("[moka-dbg]   cand '%1' / '%2' id %3").arg(result.tracks[i].title).arg(result.tracks[i].artist).arg(result.tracks[i].id));
		auto matches = std::vector<Track>();
		for (const auto &candidate : result.tracks) {
			if (candidate.title.trimmed() == key.first
				&& candidate.id.toULongLong()) {
				matches.push_back(candidate);
			}
		}
		if (matches.size() > 1) {
			std::erase_if(matches, [&](const Track &candidate) {
				return key.second.isEmpty()
					|| candidate.artist.trimmed() != key.second;
			});
		}
		const auto match = result.error.isEmpty() && matches.size() == 1
			? matches.front()
			: Track();
		if (result.error.isEmpty()) {
			if (found.size() >= 256) found.erase(found.begin());
			found[key] = match;
		}
		auto callbacks = std::move(pending[key]);
		pending.erase(key);
		for (auto &callback : callbacks) {
			callback(match);
		}
	});
}

void LoadLocalArtwork(const Track &track, Fn<void(QImage)> done, bool playback = false) {
	ResolveLocalSoundCloud(track, [done = std::move(done), playback](Track match) mutable {
		const auto url = match.id.isEmpty()
			? QString()
			: ArtUrl(match.artworkUrl, playback ? u"t500x500"_q : u"t200x200"_q);
		(playback ? LoadPlaybackImage : LoadImage)(url, std::move(done));
	});
}

[[nodiscard]] not_null<DocumentData*> MakeDocument(
		not_null<Main::Session*> session,
		const Track &track,
		const QString &path) {
	const auto file = QFileInfo(path);
	const auto extension = file.suffix();
	auto attributes = QVector<MTPDocumentAttribute>();
	attributes.push_back(MTP_documentAttributeAudio(
		MTP_flags(MTPDdocumentAttributeAudio::Flag::f_title
			| MTPDdocumentAttributeAudio::Flag::f_performer),
		MTP_int(track.durationMs / 1000),
		MTP_string(track.title),
		MTP_string(track.artist),
		MTPstring()));
	attributes.push_back(MTP_documentAttributeFilename(
		MTP_string(track.title + '.' + extension)));
	// Тот же маппинг, что и в DocumentIdForTrack: слишком длинный id не переполнит префикс.
	const auto id = DocumentId(DocumentIdForTrack(track.id));
	const auto document = session->data().document(
		id,
		0,
		QByteArray(),
		base::unixtime::now(),
		attributes,
		extension == u"mp3"_q
			? u"audio/mpeg"_q
			: (extension == u"webm"_q ? u"audio/webm"_q : u"audio/mp4"_q),
		InlineImageLocation(),
		ImageWithLocation(),
		ImageWithLocation(),
		false,
		0,
		file.size());
	document->setLocation(Core::FileLocation(path));
	return document;
}

void PlayIndex(int index, bool skipUnavailable = false);
void RefillStream();
void Subscribe();
void PrefetchUpcoming();

void ResolveThen(const Track &track, Fn<void(Track, QString)> done) {
	if (!track.transcodingUrl.isEmpty()) {
		done(track, QString());
		return;
	}
	Resolve(track, std::move(done));
}

// Записывает в историю то, что успели послушать, до перехода на другой трек.
// Возвращает true, если трек пропущен в первые секунды.
bool RecordCurrentListen(bool finished) {
	auto &queue = QueueState();
	if (!queue.recordListen(!queue.current.id.isEmpty())) {
		return false;
	}
	auto listened = queue.current.durationMs;
	if (!finished) {
		const auto state = Media::Player::instance()->getState(AudioMsgId::Type::Song);
		const auto frequency = std::max<int64>(state.frequency, 1);
		listened = int(state.position * 1000 / frequency);
	}
	RecordListen(queue.current, listened, finished);
	return !finished && listened < 30 * 1000;
}

bool StreamEnabled() {
	return QueueState().wave.has_value() || Mokagram::Settings::Bool(u"music.smart_stream"_q);
}

// Убирает из хвоста очереди то, что добавил подборщик (после позиции from).
void DropUpcoming(Fn<bool(const Track &)> predicate, int from, bool onlyAuto) {
	auto &queue = QueueState();
	for (auto i = int(queue.tracks.size()) - 1; i > from; --i) {
		const auto &t = queue.tracks[i];
		if ((!onlyAuto || queue.autoIds.contains(t.id)) && predicate(t)) {
			queue.autoIds.erase(t.id);
			queue.tracks.erase(queue.tracks.begin() + i);
		}
	}
	queue.changes.fire({});
	PrefetchUpcoming();
}

void RememberRadioTrack(Radio &radio, const Track &track) {
	for (const auto &key : TrackIdentityKeys(track)) {
		radio.seen.insert(key);
	}
}

[[nodiscard]] bool RadioAccepts(const Radio &radio, const Track &track) {
	if (!track.id.toULongLong() || IsArtistBlocked(track)) {
		return false;
	}
	for (const auto &key : TrackIdentityKeys(track)) {
		if (radio.seen.contains(key)) {
			return false;
		}
	}
	return true;
}

void FetchRadioBatch(
		std::shared_ptr<Radio> radio,
		Fn<bool()> valid,
		Fn<void(std::vector<Track>, QString)> done,
		int pagesLeft = 4) {
	const auto cursor = radio->next;
	LoadRelatedPage(radio->sourceId, cursor, [=](RelatedPage page) {
		if (!valid()) {
			return;
		}
		if (!page.error.isEmpty()) {
			done({}, QString::fromUtf8(Mokagram::Lang::Tr(
				"Не удалось загрузить радио. Попробуйте ещё раз.")));
			return;
		}
		radio->cursors.insert(cursor);
		radio->next = page.next;
		const auto exhausted = page.next.isEmpty()
			|| radio->cursors.contains(page.next);
		auto tracks = std::vector<Track>();
		for (auto &track : page.tracks) {
			if (RadioAccepts(*radio, track)) {
				RememberRadioTrack(*radio, track);
				tracks.push_back(std::move(track));
			}
		}
		if (radio->acceptPage(exhausted, tracks.empty(), pagesLeft)) {
			FetchRadioBatch(radio, valid, done, pagesLeft - 1);
		} else {
			done(std::move(tracks), QString());
		}
	});
}

void RefillRadio() {
	auto &queue = QueueState();
	const auto radio = queue.radio;
	if (!radio) {
		return;
	}
	switch (queue.beginRadioRefill(*radio)) {
	case QueuePolicy::RadioRefill::Idle:
		return;
	case QueuePolicy::RadioRefill::Exhausted:
		if (const auto controller = queue.controller.get()) {
			controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr(
				"Радио закончилось. Запустите радио от другого трека.")));
		}
		return;
	case QueuePolicy::RadioRefill::Fetch:
		break;
	}
	for (const auto &track : queue.tracks) {
		RememberRadioTrack(*radio, track);
	}
	const auto session = queue.session;
	const auto valid = [=] {
		return session && QueueState().session.get() == session.get()
			&& QueueState().radio == radio;
	};
	FetchRadioBatch(radio, valid, [=](std::vector<Track> tracks, QString error) {
		auto &queue = QueueState();
		radio->finishRefill();
		auto queued = Radio();
		for (const auto &track : queue.tracks) {
			RememberRadioTrack(queued, track);
		}
		for (auto &track : tracks) {
			if (RadioAccepts(queued, track)) {
				RememberRadioTrack(queued, track);
				queue.tracks.push_back(std::move(track));
			}
		}
		const auto waiting = queue.takeWaiting();
		queue.changes.fire({});
		PrefetchUpcoming();
		if (waiting && queue.index + 1 < int(queue.tracks.size())) {
			PlayIndex(queue.index + 1);
		} else if (waiting || !error.isEmpty()) {
			if (const auto controller = queue.controller.get()) {
				controller->showToast(error.isEmpty()
					? QString::fromUtf8(Mokagram::Lang::Tr(
						"Нет новых подходящих треков для радио."))
					: error);
			}
		}
	});
}

void CommitRadio(
		std::shared_ptr<Radio> radio,
		std::vector<Track> tracks,
		const Track &seed,
		const QString &path) {
	auto &queue = QueueState();
	const auto controller = queue.controller.get();
	queue.cancelPendingRadio();
	if (!controller) {
		return;
	}
	if (IsArtistBlocked(seed)) {
		controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr(
			"Радио недоступно: автор скрыт")));
		return;
	}
	tracks.erase(std::remove_if(tracks.begin(), tracks.end(), [](const Track &track) {
		return IsArtistBlocked(track);
	}), tracks.end());
	if (tracks.empty()) {
		controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr(
			"Нет новых подходящих треков для радио.")));
		return;
	}
	const auto keepPlaying = PlayingTrack().id == seed.id;
	if (!keepPlaying) {
		RecordCurrentListen(false);
	}
	queue.commitRadio();
	queue.radio = radio;
	queue.autoIds.clear();
	queue.tracks = { seed };
	queue.album = {};
	queue.currentAlbum.reset();
	queue.tracks.insert(queue.tracks.end(), tracks.begin(), tracks.end());
	queue.currentId = seed.id;
	if (!keepPlaying && IsTelegramTrack(seed)) {
		PlayIndex(0);
	} else if (!keepPlaying) {
		queue.current = seed;
		queue.playbackStarted(true);
		const auto document = MakeDocument(&controller->session(), seed, path);
		LoadQueuePlaybackCover(document->id, seed);
		Media::Player::instance()->play(
			AudioMsgId(document, FullMsgId()),
			std::nullopt);
		RecordRecentTrack(seed);
	}
	Subscribe();
	queue.changes.fire({});
	PrefetchUpcoming();
	controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr(
		"Радио по треку: ")) + seed.title);
	if (queue.tracks.size() <= 4 && !radio->exhausted) {
		RefillRadio();
	}
}

void FailRadio() {
	QueueState().cancelPendingRadio();
	if (const auto controller = QueueState().controller.get()) {
		controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr(
			"Не удалось загрузить радио. Попробуйте ещё раз.")));
	}
}

void PrepareRadioSeed(
		std::shared_ptr<Radio> radio,
		std::vector<Track> tracks,
		Fn<bool()> valid) {
	const auto seed = radio->seed;
	if (IsTelegramTrack(seed)
		&& PlayingTrack().id != seed.id
		&& !TrackMessage(seed)) {
		FailRadio();
		return;
	}
	if (PlayingTrack().id == seed.id || IsTelegramTrack(seed)) {
		CommitRadio(radio, tracks, seed, {});
		return;
	}
	Resolve(seed, [=](Track resolved, QString error) {
		if (!valid()) {
			return;
		}
		if (!error.isEmpty()) {
			FailRadio();
			return;
		}
		Download(resolved, [=](const QString &path, const QString &error) {
			if (!valid()) {
				return;
			}
			if (!error.isEmpty()) {
				FailRadio();
				return;
			}
			CommitRadio(radio, tracks, resolved, path);
		});
	});
}

void StartRadio(
		not_null<Window::SessionController*> controller,
		Track seed) {
	BindController(controller);
	if ((!IsTelegramTrack(seed) && !seed.id.toULongLong())
		|| IsArtistBlocked(seed)) {
		return;
	}
	auto &queue = QueueState();
	const auto radio = std::make_shared<Radio>();
	radio->seed = seed;
	radio->sourceId = IsTelegramTrack(seed) ? QString() : seed.id;
	RememberRadioTrack(*radio, seed);
	const auto token = queue.beginPendingRadio(radio);
	const auto session = queue.session;
	const auto playback = Media::Player::instance()->current(AudioMsgId::Type::Song);
	const auto valid = [=] {
		return session && QueueState().session.get() == session.get()
			&& QueueState().isPendingRadio(radio, token)
			&& Media::Player::instance()->current(AudioMsgId::Type::Song) == playback;
	};
	controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr(
		"Загружаю радио по треку: ")) + seed.title);
	const auto fetch = [=] {
		FetchRadioBatch(radio, valid, [=](std::vector<Track> tracks, QString error) {
			const auto controller = QueueState().controller.get();
			if (!controller) {
				return;
			}
			if (!error.isEmpty() || tracks.empty()) {
				QueueState().cancelPendingRadio();
				controller->showToast(error.isEmpty()
					? QString::fromUtf8(Mokagram::Lang::Tr(
						"Нет новых подходящих треков для радио."))
					: error);
				return;
			}
			PrepareRadioSeed(radio, std::move(tracks), valid);
		});
	};
	if (!IsTelegramTrack(seed)) {
		fetch();
		return;
	}
	const auto metadata = MotionProtocol::Metadata(seed.title, seed.artist, false);
	Search(metadata.artist + u" "_q + metadata.title, 0, [=](SearchResult result) {
		if (!valid()) {
			return;
		}
		for (const auto &candidate : result.tracks) {
			const auto match = MotionProtocol::Metadata(
				candidate.title, candidate.artist, true);
			const auto hasDuration = seed.durationMs > 0 && candidate.durationMs > 0;
			if (candidate.id.toULongLong() && !IsArtistBlocked(candidate)
				&& MotionProtocol::MatchesTrack(
					metadata.title, metadata.artist, hasDuration ? seed.durationMs : 1,
					match.title, match.artist, hasDuration ? candidate.durationMs : 1)) {
				radio->sourceId = candidate.id;
				RememberRadioTrack(*radio, candidate);
				fetch();
				return;
			}
		}
		QueueState().cancelPendingRadio();
		if (const auto controller = QueueState().controller.get()) {
			controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr(
				result.error.isEmpty()
					? Mokagram::Lang::Tr("Не найден подходящий трек для радио.")
					: Mokagram::Lang::Tr("Не удалось загрузить радио. Попробуйте ещё раз."))));
		}
	});
}

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
not_null<Ui::Menu::ItemBase*> AddCompactPopupAction(
	not_null<Ui::PopupMenu*> popup, const QString &text, Fn<void()> callback,
	const style::icon *icon);
not_null<Ui::PopupMenu*> AddCompactPopupSubmenu(
	not_null<Ui::PopupMenu*> popup, const QString &text, const style::icon *icon);
#endif

not_null<Ui::Menu::ItemBase*> AddMusicPopupAction(
		not_null<Ui::PopupMenu*> menu, const QString &text, Fn<void()> callback,
		const style::icon *icon, bool compact) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	if (compact) {
		return AddCompactPopupAction(menu, text, std::move(callback), icon);
	}
#endif
	return menu->addAction(text, std::move(callback), icon);
}

void AddRadioAction(
		not_null<Ui::PopupMenu*> menu,
		not_null<Window::SessionController*> controller,
		const Track &track,
		bool compact = false) {
	const auto supported = IsTelegramTrack(track)
		? (!track.title.trimmed().isEmpty() && !track.artist.trimmed().isEmpty())
		: (track.id.toULongLong() != 0);
	const auto text = !supported
		? Mokagram::Lang::Tr("Радио недоступно для треков Telegram")
		: IsArtistBlocked(track)
		? Mokagram::Lang::Tr("Радио недоступно: автор скрыт")
		: Mokagram::Lang::Tr("Радио по треку");
	const auto weak = base::make_weak(controller);
	AddMusicPopupAction(menu, QString::fromUtf8(text), [=] {
		if (const auto controller = weak.get()) {
			StartRadio(controller, track);
		}
	}, &st::menuIconSoundOn, compact)->setEnabled(supported && !IsArtistBlocked(track));
}

// Keep the personalized order within each mood, including untagged fallbacks.
void RankWave(std::vector<Track> &tracks, WaveMode mode) {
	if (mode == WaveMode::Fresh) {
		std::stable_sort(tracks.begin(), tracks.end(), [](const Track &a, const Track &b) {
			return a.createdAt > b.createdAt;
		});
	} else if (mode != WaveMode::Mix) {
		static const auto chill = QRegularExpression(
			u"chill|ambient|lo.?fi|relax|acoustic|slowed|dream pop|спокой|акустик"_q,
			QRegularExpression::CaseInsensitiveOption);
		static const auto energy = QRegularExpression(
			u"dance|edm|phonk|techno|house|drum.?and.?bass|dnb|punk|metal|hardstyle|sped up|фонк|панк"_q,
			QRegularExpression::CaseInsensitiveOption);
		const auto &pattern = mode == WaveMode::Chill ? chill : energy;
		std::stable_partition(tracks.begin(), tracks.end(), [&](const Track &track) {
			return track.genre.contains(pattern) || std::ranges::any_of(track.tags, [&](const QString &tag) { return tag.contains(pattern); })
				|| track.title.contains(pattern);
		});
	}
	if (tracks.size() > 12) {
		tracks.resize(12);
	}
}

// Дозагрузка очереди с учётом того, что играет сейчас и что недавно было.
void RefillStream() {
	auto &queue = QueueState();
	if (queue.radio) {
		RefillRadio();
		return;
	}
	const auto request = queue.beginStreamRefill();
	if (!request) {
		return;
	}
	const auto videoId = queue.current.videoId;
	const auto finish = [=](std::vector<Track> tracks, QString note) {
		auto &queue = QueueState();
		if (!queue.finishStreamRefill(request)) {
			return;
		}
		if (queue.wave) {
			RankWave(tracks, *queue.wave);
		}
		for (auto &t : tracks) {
			queue.autoIds.insert(t.id);
			queue.tracks.push_back(std::move(t));
		}
		queue.changes.fire({});
		PrefetchUpcoming();
		if (queue.takeWaiting()
			&& (videoId.isEmpty() || UsesQueue(Media::Player::instance()->current(
				AudioMsgId::Type::Song)))) {
			if (queue.index + 1 < int(queue.tracks.size())) {
				PlayIndex(queue.index + 1, !videoId.isEmpty());
			} else if (const auto controller = queue.controller.get(); controller && !note.isEmpty()) {
				controller->showToast(note);
			}
		}
	};
	if (!videoId.isEmpty()) {
		LoadYouTubeMusicRecommendations(videoId, [=](std::vector<Track> tracks) {
			auto &queue = QueueState();
			if (!queue.keepVideoRefill(request)) {
				return;
			}
			auto seen = std::set<QString>();
			for (const auto &track : queue.tracks) {
				const auto keys = TrackIdentityKeys(track);
				seen.insert(keys.begin(), keys.end());
			}
			auto picked = std::vector<Track>();
			for (auto &track : tracks) {
				const auto keys = TrackIdentityKeys(track);
				if (track.videoId == videoId || IsArtistBlocked(track)
					|| std::ranges::any_of(keys, [&](const QString &key) {
						return seen.contains(key);
					})) {
					continue;
				}
				seen.insert(keys.begin(), keys.end());
				picked.push_back(std::move(track));
				if (picked.size() == 12) {
					break;
				}
			}
			finish(std::move(picked), QString::fromUtf8(Mokagram::Lang::Tr(
				"Не нашлось подходящих треков. Попробуйте позже.")));
		});
		return;
	}
	auto context = StreamContext();
	context.current = queue.current;
	const auto from = std::max(0, queue.index - 4);
	for (auto i = from; i < int(queue.tracks.size()); ++i) {
		if (i != queue.index) {
			context.avoid.push_back(queue.tracks[i]);
		}
	}
	BuildStream(std::move(context), queue.wave ? 24 : 12, finish);
}

[[nodiscard]] const Track *UpcomingAudioPrefetchTrack() {
	const auto &queue = QueueState();
	const auto &settings = Core::App().settings();
	const auto repeat = settings.playerRepeatMode();
	const auto sequential = queue.radio || queue.isStream();
	if (queue.index < 0 || queue.index >= int(queue.tracks.size())
		|| repeat == Media::RepeatMode::One
		|| (!sequential && settings.playerOrderMode() == Media::OrderMode::Shuffle)) {
		return nullptr;
	}
	const auto begin = queue.tracks.begin();
	const auto end = queue.tracks.end();
	const auto next = std::find_if(begin + queue.index + 1, end, CanPlayTrack);
	if (next != end) {
		return &*next;
	}
	if (!sequential && repeat == Media::RepeatMode::All) {
		const auto current = begin + queue.index;
		const auto wrapped = std::find_if(begin, current, CanPlayTrack);
		if (wrapped != current) {
			return &*wrapped;
		}
	}
	return nullptr;
}

void PrefetchUpcoming() {
	const auto track = UpcomingAudioPrefetchTrack();
	if (!track || IsTelegramTrack(*track)) {
		return;
	}
	if (track->unavailable) {
		DownloadYouTubeMusic(*track, [](const QString &, const QString &) {});
	} else if (track->id.toULongLong()) {
		const auto token = QueueState().playbackToken();
		const auto id = track->id;
		ResolveThen(*track, [=](Track next, QString error) {
			const auto upcoming = UpcomingAudioPrefetchTrack();
			if (error.isEmpty() && token == QueueState().playbackToken()
				&& upcoming && upcoming->id == id) {
				Download(next, [](const QString &, const QString &) {});
			}
		});
	}
}

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
QueuePolicy::State QueuePolicyState(const Queue &queue) {
	const auto &settings = Core::App().settings();
	const auto repeat = settings.playerRepeatMode();
	return {
		.count = int(queue.tracks.size()),
		.current = queue.index,
		.radio = bool(queue.radio),
		.radioExhausted = queue.radio && queue.radio->exhausted,
		.stream = queue.isStream(),
		.repeatOne = repeat == Media::RepeatMode::One,
		.repeatAll = repeat == Media::RepeatMode::All,
		.shuffle = settings.playerOrderMode() == Media::OrderMode::Shuffle,
	};
}

extern "C" {

static bool QueuePolicyAutoplayEnabled() {
	return !base::options::value<bool>(Media::Player::kOptionDisableAutoplayNext)
		&& Mokagram::Settings::Bool(u"player.autoplay_next"_q);
}

static bool QueuePolicyStreamEnabled() {
	return StreamEnabled();
}

static std::int32_t QueuePolicyRandomIndex(std::int32_t count) {
	return base::RandomIndex(count);
}

} // extern "C"

void ApplyQueueAdvance(Queue &queue, QueuePolicy::Advance advance) {
	switch (advance.action) {
	case QueuePolicy::Action::None: return;
	case QueuePolicy::Action::Play: PlayIndex(advance.index); return;
	case QueuePolicy::Action::PlaySkippingUnavailable:
		PlayIndex(advance.index, true);
		return;
	case QueuePolicy::Action::StartStream:
	case QueuePolicy::Action::Refill:
		queue.waitForRefill(advance.action == QueuePolicy::Action::StartStream);
		RefillStream();
		return;
	}
}
#endif

void Subscribe() {
	auto &queue = QueueState();
	if (queue.subscribed) {
		return;
	}
	queue.subscribed = true;
	Presence::Publish([] {
		const auto &queue = QueueState();
		const auto state = Media::Player::instance()->getState(
			AudioMsgId::Type::Song);
		if (state.state != Media::Player::State::Playing
			|| queue.current.id != queue.currentId
			|| !UsesQueue(state.id)
			|| !CanForwardTrack(queue.current)) {
			return Presence::Playback();
		}
		const auto album = CurrentAlbum(queue);
		return Presence::Playback{
			.session = queue.session.get(),
			.title = queue.current.title,
			.artist = queue.current.artist,
			.soundcloudId = queue.current.id.toULongLong(),
			.albumTitle = album ? album->title : QString(),
		};
	}, queue.lifetime);
	Media::Player::instance()->updatedNotifier(
	) | rpl::on_next([=](const Media::Player::TrackState &state) {
		auto &queue = QueueState();
		if (queue.currentId.isEmpty() || !UsesQueue(state.id)) {
			return;
		}
		if (Media::Player::IsStoppedAtEnd(state.state)) {
			RecordCurrentListen(true);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
			ApplyQueueAdvance(queue, QueuePolicy::mokagram_queue_eof(
				QueuePolicyState(queue),
				QueuePolicyAutoplayEnabled,
				QueuePolicyStreamEnabled,
				QueuePolicyRandomIndex));
#else
			const auto count = int(queue.tracks.size());
			const auto &settings = Core::App().settings();
			if (settings.playerRepeatMode() == Media::RepeatMode::One) {
				PlayIndex(queue.index);
			} else if (base::options::value<bool>(
					Media::Player::kOptionDisableAutoplayNext)
				|| !Mokagram::Settings::Bool(u"player.autoplay_next"_q)) {
				return;
			} else if (queue.radio || queue.isStream()) {
				if (queue.index + 1 < count) {
					PlayIndex(queue.index + 1, true);
				} else {
					queue.waitForRefill(false);
					RefillStream();
				}
			} else if (settings.playerOrderMode() == Media::OrderMode::Shuffle
				&& count > 1) {
				auto next = queue.index;
				while (next == queue.index) {
					next = base::RandomIndex(count);
				}
				PlayIndex(next);
			} else if (queue.index + 1 < count) {
				PlayIndex(queue.index + 1, true);
			} else if (settings.playerRepeatMode() == Media::RepeatMode::All
				&& count > 0) {
				PlayIndex(0);
			} else if (StreamEnabled()) {
				// Вечная очередь продолжает даже один трек из EP или локальный трек.
				queue.waitForRefill(true);
				RefillStream();
			}
#endif
		}
	}, queue.lifetime);
}

void PlayIndex(int index, bool skipUnavailable) {
	auto &queue = QueueState();
	const auto controller = queue.controller.get();
	if (!controller || index < 0 || index >= int(queue.tracks.size())) {
		return;
	}
	Subscribe();
	const auto previousArtist = queue.current.artistId;
	const auto skippedEarly = RecordCurrentListen(false);
	if (skippedEarly && queue.isStream() && !previousArtist.isEmpty()) {
		// Пропуск в первые секунды: убираем автора из предстоящих авто-треков.
		DropUpcoming([=](const Track &t) {
			return t.artistId == previousArtist;
		}, std::max(queue.index, index), true);
	}
	const auto track = queue.tracks[index];
	const auto token = queue.selectTrack(
		index, track.videoId.isEmpty() != queue.current.videoId.isEmpty());
	queue.currentId = track.id;
	queue.changes.fire({});
	if (IsTelegramTrack(track)) {
		const auto item = TrackMessage(track);
		const auto document = item && item->media()
			? item->media()->document()
			: nullptr;
		if (!document) {
			controller->showToast(QString::fromUtf8(
				Mokagram::Lang::Tr("Трек больше недоступен")));
			return;
		}
		queue.current = track;
		queue.currentAlbum.reset();
		queue.playbackStarted(false);
		Media::Player::instance()->play(
			AudioMsgId(document, item->fullId()),
			std::nullopt);
		PrefetchUpcoming();
		return;
	}
	const auto playDocument = [](not_null<DocumentData*> document, const Track &resolved) {
		auto &queue = QueueState();
		LoadQueuePlaybackCover(document->id, resolved);
		queue.current = resolved;
		queue.currentAlbum = QueueAlbumContains(queue, queue.currentId)
			? queue.album.release
			: nullptr;
		queue.playbackStarted(true);
		Media::Player::instance()->play(AudioMsgId(document, FullMsgId()), std::nullopt);
		RecordRecentTrack(resolved);
		if ((queue.radio || queue.isStream())
			&& int(queue.tracks.size()) - queue.index - 1 <= 3) {
			RefillStream();
		}
		PrefetchUpcoming();
	};
	if (track.unavailable) {
		const auto playback = Media::Player::instance()->current(AudioMsgId::Type::Song);
		const auto valid = [=] {
			const auto &queue = QueueState();
			return queue.controller && queue.session && token == queue.playbackToken()
				&& queue.index >= 0 && queue.index < int(queue.tracks.size())
				&& queue.tracks[queue.index].id == track.id
				&& Media::Player::instance()->current(AudioMsgId::Type::Song) == playback;
		};
		DownloadYouTubeMusic(track, [=](const QString &path, const QString &error) {
			if (!valid()) return;
			auto &queue = QueueState();
			const auto controller = queue.controller.get();
			if (!path.isEmpty()) {
				playDocument(MakeDocument(&controller->session(), track, path), track);
			} else if (skipUnavailable && queue.index + 1 < int(queue.tracks.size())) {
				crl::on_main(controller, [=] {
					if (valid()) PlayIndex(QueueState().index + 1, true);
				});
			} else {
				controller->showToast(error);
			}
		});
		return;
	}
	ResolveThen(track, [=](Track resolved, QString error) {
		auto &queue = QueueState();
		const auto controller = queue.controller.get();
		if (!controller || token != queue.playbackToken()
			|| (queue.radio && IsArtistBlocked(track))) {
			return;
		}
		if (!error.isEmpty()) {
			controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr("Не удалось загрузить: ")) + error);
			return;
		}
		if (index < int(queue.tracks.size()) && queue.tracks[index].id == resolved.id) {
			queue.tracks[index] = resolved;
		}
		Download(resolved, [=](const QString &path, const QString &error) {
			auto &queue = QueueState();
			const auto controller = queue.controller.get();
			if (!controller || token != queue.playbackToken()
				|| (queue.radio && IsArtistBlocked(resolved))) {
				return;
			}
			if (!error.isEmpty()) {
				controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr("Не удалось загрузить: ")) + error);
				return;
			}
			playDocument(MakeDocument(&controller->session(), resolved, path), resolved);
		});
	});
}


[[nodiscard]] QString SafeName(const Track &track) {
	auto name = track.artist + u" - "_q + track.title;
	name.replace(QRegularExpression(u"[\\\\/:*?\"<>|]"_q), u"_"_q);
	return name.left(120).trimmed();
}

// Копия трека с понятным именем: оно уйдёт в Telegram как название файла.
[[nodiscard]] QString NamedCopy(const Track &track, const QString &path) {
	const auto dir = CacheDir() + u"/send"_q;
	QDir().mkpath(dir);
	const auto named = dir + '/' + SafeName(track) + '.' + track.extension;
	QFile::remove(named);
	QFile::copy(path, named);
	return named;
}

void EnsureFile(
		const Track &track,
		Fn<void(const QString &, const Track &)> done) {
	const auto controller = QueueState().controller.get();
	ResolveThen(track, [=](Track resolved, QString error) {
		if (!error.isEmpty()) {
			if (const auto controller = QueueState().controller.get()) {
				controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr("Не удалось загрузить: ")) + error);
			}
			return;
		}
		Download(resolved, [=](const QString &path, const QString &error) {
			if (!error.isEmpty()) {
				if (const auto controller = QueueState().controller.get()) {
					controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr("Не удалось загрузить: ")) + error);
				}
				return;
			}
			auto saved = resolved;
			saved.extension = QFileInfo(path).suffix();
			done(path, saved);
		});
	});
	if (controller) {
		controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr("Загружаю: ")) + track.title);
	}
}

void UploadTrack(
		not_null<Data::Thread*> thread,
		const Track &track,
		const QString &path,
		const QImage &cover) {
	const auto session = &thread->owningHistory()->session();
	auto list = Storage::PrepareMediaList(
		QStringList{ NamedCopy(track, path) },
		st::sendMediaPreviewSize,
		session->user()->isPremium());
	if (list.error != Ui::PreparedList::Error::None || list.files.empty()) {
		return;
	}
	auto &file = list.files.front();
	auto &information = *file.information;
	auto song = std::get_if<Ui::PreparedFileInformation::Song>(
		&information.media);
	if (!song) {
		information.media = Ui::PreparedFileInformation::Song();
		song = std::get_if<Ui::PreparedFileInformation::Song>(
			&information.media);
	}
	if (song->duration <= 0) {
		song->duration = track.durationMs;
	}
	if (!track.title.isEmpty()) {
		song->title = track.title;
	}
	if (!track.artist.isEmpty()) {
		song->performer = track.artist;
	}
	if (!cover.isNull()) {
		song->cover = cover;
	}
	file.type = Ui::PreparedFile::Type::Music;
	auto action = Api::SendAction(thread);
	action.clearDraft = false;
	session->api().sendFiles(
		std::move(list),
		SendMediaType::File,
		nullptr,
		std::move(action));
}

void SendTrack(
		not_null<Data::Thread*> thread,
		const Track &track,
		const QString &path) {
	const auto cover = CoverForDocument(DocumentIdForTrack(track.id));
	if (!cover.isNull() || track.artworkUrl.isEmpty()) {
		UploadTrack(thread, track, path, cover);
		return;
	}
	const auto weak = base::make_weak(thread);
	LoadImage(ArtUrl(track.artworkUrl, u"t500x500"_q), [=](QImage image) {
		if (const auto thread = weak.get()) {
			UploadTrack(thread, track, path, image);
		}
	});
}

void SaveToDisk(const Track &track) {
	EnsureFile(track, [=](const QString &path, const Track &track) {
		auto dir = QStandardPaths::writableLocation(QStandardPaths::MusicLocation);
		if (dir.isEmpty()) {
			dir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
		}
		QDir().mkpath(dir);
		const auto target = dir + '/' + SafeName(track) + '.' + track.extension;
		QFile::remove(target);
		const auto controller = QueueState().controller.get();
		if (QFile::copy(path, target)) {
			if (controller) {
				controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr("Сохранено: ")) + target, 4000);
			}
		} else if (controller) {
			controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr("Не удалось сохранить файл")));
		}
	});
}

void ForwardTrack(
		not_null<Window::SessionController*> controller,
		const Track &track) {
	if (IsTelegramTrack(track)) {
		const auto item = TrackMessage(track);
		if (item && item->allowsForward()) {
			Window::ShowForwardMessagesBox(
				controller,
				MessageIdsList{ item->fullId() });
		}
		return;
	}
	Window::ShowChooseRecipientBox(
		controller,
		[=](not_null<Data::Thread*> thread) {
			const auto weak = base::make_weak(thread);
			EnsureFile(track, [=](const QString &path, const Track &track) {
				if (const auto thread = weak.get()) {
					SendTrack(thread, track, path);
				}
			});
			return true;
		},
		rpl::single(QString::fromUtf8(Mokagram::Lang::Tr("Переслать трек"))));
}

// Профильная музыка Telegram хранится в документах: заливаем файл в «Избранное»
// и, когда он загрузился, сохраняем в профиль.
void AddToProfile(
		not_null<Window::SessionController*> controller,
		const Track &track) {
	const auto session = &controller->session();
	const auto weak = base::make_weak(session);
	EnsureFile(track, [=](const QString &path, const Track &track) {
		const auto strong = weak.get();
		if (!strong) {
			return;
		}
		const auto history = strong->data().history(strong->user());
		SendTrack(history, track, path);
		const auto name = SafeName(track) + '.' + track.extension;
		const auto timer = new QTimer();
		const auto tries = std::make_shared<int>(0);
		timer->setInterval(1500);
		QObject::connect(timer, &QTimer::timeout, [=] {
			const auto session = weak.get();
			const auto finish = [&] {
				timer->stop();
				timer->deleteLater();
			};
			if (!session || ++*tries > 80) {
				finish();
				return;
			}
			const auto history = session->data().history(session->user());
			for (const auto &block : history->blocks) {
				for (const auto &view : block->messages) {
					const auto item = view->data();
					const auto document = item->media()
						? item->media()->document()
						: nullptr;
					if (!document
						|| item->isSending()
						|| item->hasFailed()
						|| document->filename() != name) {
						continue;
					}
					session->data().savedMusic().save(
						document,
						Data::FileOrigin(item->fullId()));
					if (const auto controller = QueueState().controller.get()) {
						controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr("Добавлено в профиль: ")) + track.title);
					}
					finish();
					return;
				}
			}
		});
		timer->start();
	});
}


// Клик по треку из результатов поиска.
[[nodiscard]] std::vector<Track> &ContextTracks() {
	static auto result = std::vector<Track>();
	return result;
}

void PlayFromResults(int resultIndex);

// Трек из списка чата, откуда играет Telegram: запускаем его уже внутри очереди плеера.
void PlayContext(int index) {
	auto &queue = QueueState();
	if (index < 0 || index >= int(ContextTracks().size())) {
		return;
	}
	queue.results = ContextTracks();
	PlayFromResults(index);
}

void PlayFromResults(int resultIndex) {
	auto &queue = QueueState();
	if (resultIndex < 0 || resultIndex >= int(queue.results.size())) {
		return;
	}
	const auto track = queue.results[resultIndex];
	queue.album = {};
	if (!queue.isCustom()) {
		queue.radio.reset();
		queue.tracks = queue.results;
		queue.replaceTracks(Mokagram::Settings::Bool(u"music.smart_stream"_q));
		queue.autoIds.clear();
		if (queue.isStream()) {
			for (const auto &t : queue.tracks) {
				queue.autoIds.insert(t.id);
			}
		}
		PlayIndex(resultIndex);
		return;
	}
	for (auto i = 0; i != int(queue.tracks.size()); ++i) {
		if (queue.tracks[i].id == track.id) {
			PlayIndex(i);
			return;
		}
	}
	const auto at = std::min<int>(queue.index + 1, queue.tracks.size());
	queue.tracks.insert(queue.tracks.begin() + at, track);
	PlayIndex(at);
}

void EnqueueNext(const Track &track) {
	auto &queue = QueueState();
	queue.setCustom(true);
	const auto at = std::min<int>(queue.index + 1, queue.tracks.size());
	queue.tracks.insert(queue.tracks.begin() + at, track);
	queue.changes.fire({});
}

void EnqueueLast(const Track &track) {
	auto &queue = QueueState();
	queue.setCustom(true);
	queue.tracks.push_back(track);
	queue.changes.fire({});
}

void QueueMove(int index, int delta) {
	auto &queue = QueueState();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
	const auto target = queue.moveRow(int(queue.tracks.size()), index, delta);
	if (target < 0) {
		return;
	}
	base::reorder(queue.tracks, index, target);
#else
	const auto target = index + delta;
	if (index < 0 || index >= int(queue.tracks.size())
		|| target < 0 || target >= int(queue.tracks.size())) {
		return;
	}
	base::reorder(queue.tracks, index, target);
	if (queue.index == index) {
		queue.index = target;
	} else if (index < queue.index && queue.index <= target) {
		--queue.index;
	} else if (target <= queue.index && queue.index < index) {
		++queue.index;
	}
	queue.setCustom(true);
#endif
	queue.changes.fire({});
}

void QueueRemove(int index) {
	auto &queue = QueueState();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
	const auto removed = queue.removeRow(int(queue.tracks.size()), index);
	if (removed < 0) {
		return;
	}
	queue.tracks.erase(queue.tracks.begin() + removed);
#else
	if (index < 0 || index >= int(queue.tracks.size())) {
		return;
	}
	queue.tracks.erase(queue.tracks.begin() + index);
	if (queue.index > index) {
		--queue.index;
	} else if (queue.index == index) {
		queue.index = -1;
	}
	queue.setCustom(true);
#endif
	queue.changes.fire({});
}

// Сердце из Ionicons (MIT): ion:heart и ion:heart-outline, viewBox 512x512.
void DrawHeart(QPainter &p, const QRectF &r, bool filled, const QColor &color) {
	static auto cache = std::map<std::pair<bool, QRgb>, std::unique_ptr<QSvgRenderer>>();
	auto &renderer = cache[{ filled, color.rgba() }];
	if (!renderer) {
		const auto paint = color.name(QColor::HexRgb).toLatin1();
		const auto opacity = QByteArray::number(color.alphaF(), 'f', 3);
		const auto shape = filled
			? QByteArray("<path fill=\"") + paint + "\" fill-opacity=\"" + opacity
				+ "\" d=\"M256 448a32 32 0 0 1-18-5.57c-78.59-53.35-112.62-89.93-131.39-112.8c-40-48.75-59.15-98.8-58.61-153C48.63 114.52 98.46 64 159.08 64c44.08 0 74.61 24.83 92.39 45.51a6 6 0 0 0 9.06 0C278.31 88.81 308.84 64 352.92 64c60.62 0 110.45 50.52 111.08 112.64c.54 54.21-18.63 104.26-58.61 153c-18.77 22.87-52.8 59.45-131.39 112.8a32 32 0 0 1-18 5.56\"/>"
			: QByteArray("<path fill=\"none\" stroke=\"") + paint + "\" stroke-opacity=\"" + opacity
				+ "\" stroke-linecap=\"round\" stroke-linejoin=\"round\" stroke-width=\"32\" d=\"M352.92 80C288 80 256 144 256 144s-32-64-96.92-64c-52.76 0-94.54 44.14-95.08 96.81c-1.1 109.33 86.73 187.08 183 252.42a16 16 0 0 0 18 0c96.26-65.34 184.09-143.09 183-252.42c-.54-52.67-42.32-96.81-95.08-96.81\"/>";
		renderer = std::make_unique<QSvgRenderer>(
			QByteArray("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 512 512\">")
			+ shape + "</svg>");
	}
	const auto side = std::min(r.width(), r.height());
	renderer->render(&p, QRectF(
		r.center().x() - side / 2,
		r.center().y() - side / 2,
		side,
		side));
}

[[nodiscard]] const QColor &HeartColor() {
	static const auto color = QColor(255, 77, 109);
	return color;
}

constexpr auto kLikeDuration = crl::time(650);

[[nodiscard]] bool LikeAnimationsEnabled() {
	return !PowerSaving::On(PowerSaving::kAnimations);
}

// Масштаб сердца по ходу анимации лайка: затухающая пружина к 1.
[[nodiscard]] float64 LikeScale(float64 progress, bool liked) {
	const auto from = liked ? 0.4 : 0.75;
	return 1.
		- (1. - from) * std::exp(-7. * progress) * std::cos(14. * progress);
}

// Вспышка вокруг сердца при лайке: расходящееся кольцо и искры.
void DrawLikeBurst(
		QPainter &p,
		QPointF center,
		float64 radius,
		float64 progress,
		const QColor &color) {
	const auto easeOut = [](float64 t) {
		return 1. - std::pow(1. - t, 3);
	};
	p.save();
	if (progress < 0.45) {
		const auto t = progress / 0.45;
		auto ring = color;
		ring.setAlphaF(0.9 * (1. - t));
		const auto width = std::max(radius * 0.3 * (1. - t), 0.5);
		const auto r = radius * (0.35 + 0.6 * easeOut(t)) - width / 2.;
		p.setPen(QPen(ring, width));
		p.setBrush(Qt::NoBrush);
		p.drawEllipse(center, r, r);
	}
	const auto t = std::clamp((progress - 0.12) / 0.6, 0., 1.);
	if (t > 0. && t < 1.) {
		static const auto spark = QColor(255, 179, 71);
		const auto distance = radius * (0.55 + 0.35 * easeOut(t));
		const auto size = radius * 0.12 * (1. - t);
		constexpr auto kCount = 7;
		p.setPen(Qt::NoPen);
		for (auto i = 0; i != kCount; ++i) {
			const auto angle = -M_PI / 2. + i * 2. * M_PI / kCount;
			const auto big = center
				+ QPointF(std::cos(angle), std::sin(angle)) * distance;
			const auto side = angle + 0.35;
			const auto small = center
				+ QPointF(std::cos(side), std::sin(side)) * distance * 0.8;
			p.setBrush(color);
			p.drawEllipse(big, size, size);
			p.setBrush(spark);
			p.drawEllipse(small, size * 0.7, size * 0.7);
		}
	}
	p.restore();
}

[[nodiscard]] double MusicControlRadius(double materialRadius) {
	return Appearance::UseMaterial3()
		? materialRadius
		: std::min(materialRadius, double(style::ConvertScale(4)));
}

void PaintMusicTabTrack(QPainter &p, QRectF rect, QColor materialColor, double radius) {
	p.setPen(Qt::NoPen);
	if (Appearance::UseMaterial3()) {
		p.setBrush(materialColor);
		p.drawRoundedRect(rect, radius, radius);
	} else {
		p.fillRect(rect, st::windowBg);
		const auto line = st::lineWidth;
		p.fillRect(QRectF(rect.left(), rect.bottom() - line, rect.width(), line),
			st::shadowFg);
	}
}

void PaintMusicTabSelection(QPainter &p, QRectF rect, QColor materialColor) {
	if (Appearance::UseMaterial3()) {
		p.setBrush(materialColor);
		p.drawRoundedRect(rect, rect.height() / 2., rect.height() / 2.);
	} else {
		const auto line = style::ConvertScale(2);
		p.fillRect(QRectF(rect.left(), rect.bottom() - line, rect.width(), line),
			st::windowActiveTextFg);
	}
}

[[nodiscard]] QColor MusicTabActiveInk(QColor materialColor) {
	return Appearance::UseMaterial3() ? materialColor : st::windowActiveTextFg->c;
}

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
constexpr auto kRustPlayerViewProperty = "mokagramRustPlayerView";

constexpr auto kRustCompactPlayerViewProperty = "mokagramRustCompactPlayerView";

[[nodiscard]] bool HasPlayerViewProperty(const QWidget *widget, const char *property) {
	for (; widget; widget = widget->parentWidget()) {
		if (widget->property(property).toBool()) {
			return true;
		}
	}
	return false;
}
[[nodiscard]] bool UsesRustPlayerView(const QWidget *widget) {
	return HasPlayerViewProperty(widget, kRustPlayerViewProperty);
}

[[nodiscard]] bool UsesRustCompactPlayerView(const QWidget *widget) {
	return HasPlayerViewProperty(widget, kRustCompactPlayerViewProperty);
}
#endif

void DrawMusicLabel(
		const QWidget *widget,
		QPainter &p,
		QRectF rect,
		int flags,
		const QString &text) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	if (UsesRustPlayerView(widget)) {
		PlayerText::DrawLabel(p, rect, flags, text);
		return;
	}
#else
	(void)widget;
#endif
	p.drawText(rect, flags, text);
}

class TabPill final : public Ui::AbstractButton {
public:
	TabPill(QWidget *parent, const QString &text)
	: AbstractButton(parent)
	, _text(text) {
		resize(width(), 40);
		setPointerCursor(true);
		paintRequest(
		) | rpl::on_next([=](QRect) {
			// The parent paints and animates the shared selection indicator.
			auto p = QPainter(this);
			const auto progress = _fade.value(_active ? 1. : 0.);
			p.setFont(st::semiboldFont);
			p.setPen(anim::color(
				isOver() ? st::windowFg->c : st::windowSubTextFg->c,
				MusicTabActiveInk(st::windowFg->c),
				progress));
			DrawMusicLabel(this, p, rect(), Qt::AlignCenter, _text);
		}, lifetime());
	}
	void setActive(bool active) {
		if (_active != active) {
			_active = active;
			_fade.start(
				[=] { update(); },
				_active ? 0. : 1.,
				_active ? 1. : 0.,
				kSwitchDuration,
				anim::easeOutCubic);
		}
	}

protected:
	void onStateChanged(State was, StateChangeSource source) override {
		AbstractButton::onStateChanged(was, source);
		update();
	}

private:
	QString _text;
	Ui::Animations::Simple _fade;
	bool _active = false;

};

class SourceSwitch final : public Ui::AbstractButton {
public:
	SourceSwitch(QWidget *parent, QString first, QString second)
	: AbstractButton(parent)
	, _labels{ std::move(first), std::move(second) } {
	resize(width(), 40);
	setPointerCursor(true);
	setClickedCallback([=] {
		const auto chats = mapFromGlobal(QCursor::pos()).x() >= width() / 2;
		if (_chats != chats && _changed) {
			_changed(chats);
		}
	});
	paintRequest(
	) | rpl::on_next([=](QRect) {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		PaintMusicTabTrack(p, rect(), st::windowBgOver->c, height() / 2.);
		const auto margin = 4;
		const auto half = (width() - 2 * margin) / 2;
		const auto progress = _animation.value(_chats ? 1. : 0.);
		// Плашка едет к выбранной половине и слегка вытягивается на ходу.
		const auto stretch = int(base::SafeRound(
			half * 0.18 * (1. - std::abs(2. * progress - 1.))));
		const auto left = margin + int(base::SafeRound(half * progress));
		const auto selected = QRect(
			left - stretch / 2,
			margin,
			half + stretch,
			height() - 2 * margin);
		PaintMusicTabSelection(p, selected, st::windowActiveTextFg->c);
		p.setFont(st::semiboldFont);
		for (auto i = 0; i != 2; ++i) {
			const auto active = (i == 1) ? progress : (1. - progress);
			p.setPen(anim::color(st::windowSubTextFg,
				MusicTabActiveInk(st::windowFg->c), active));
			DrawMusicLabel(this, p, QRect(i * width() / 2, 0, width() / 2, height()), Qt::AlignCenter, _labels[i]);
		}
	}, lifetime());
	}
	void setChats(bool chats) {
		if (_chats != chats) {
			_chats = chats;
			_animation.start(
				[=] { update(); },
				_chats ? 0. : 1.,
				_chats ? 1. : 0.,
				kSwitchDuration,
				anim::easeOutCubic);
		}
	}
	void setChangedCallback(Fn<void(bool)> callback) {
		_changed = std::move(callback);
	}
	void finishAnimating() {
		_animation.stop();
		update();
	}

private:
	const std::array<QString, 2> _labels;
	Ui::Animations::Simple _animation;
	Fn<void(bool)> _changed;
	bool _chats = false;

};

class PicksBar final : public Ui::AbstractButton {
public:
	PicksBar(QWidget *parent, Fn<void()> play, Fn<void()> refresh)
	: AbstractButton(parent) {
		resize(width(), 36);
		setPointerCursor(true);
		setClickedCallback([=] {
			if (refreshRect().contains(mapFromGlobal(QCursor::pos()))) {
				refresh();
			} else {
				play();
			}
		});
		paintRequest(
		) | rpl::on_next([=](QRect) {
			auto p = QPainter(this);
			// Только текст, без значков и плашек.
			const auto onRefresh = refreshRect().contains(
				mapFromGlobal(QCursor::pos()));
			p.setFont(st::semiboldFont);
			p.setPen(onRefresh || !isOver()
				? st::windowActiveTextFg
				: st::windowFg);
			DrawMusicLabel(this, p,
				QRect(8, 0, width() - 8 - 110, height()),
				Qt::AlignVCenter | Qt::AlignLeft,
				QString::fromUtf8(Mokagram::Lang::Tr("Слушать подборку")));
			p.setFont(st::normalFont);
			p.setPen(onRefresh ? st::windowFg : st::windowSubTextFg);
			DrawMusicLabel(this, p,
				refreshRect(),
				Qt::AlignVCenter | Qt::AlignRight,
				QString::fromUtf8(Mokagram::Lang::Tr("Обновить")));
		}, lifetime());
	}

private:
	[[nodiscard]] QRect refreshRect() const {
		return QRect(width() - 110, 0, 110 - 8, height());
	}

};

[[nodiscard]] bool IsLightMusicTheme() {
	return Ui::IsLightBackground(st::boxBg->c);
}

[[nodiscard]] QColor MusicSecondaryColor() {
	return IsLightMusicTheme()
		? anim::color(st::windowSubTextFg->c, st::windowFg->c, .45)
		: st::windowSubTextFg->c;
}

[[nodiscard]] QColor MusicSelectionColor() {
	return anim::color(st::windowBgOver->c, st::windowBgActive->c, .30);
}

[[nodiscard]] QColor MusicCardColor() {
	if (!Appearance::UseMaterial3()) {
		return st::windowBg->c;
	}
	return IsLightMusicTheme()
		? anim::color(st::windowBg->c, st::windowBgOver->c, .65)
		: st::windowBg->c;
}

// Карточка SoundCloud: вход и обновление лайков или плейлистов.
class SoundCloudAccountBar final : public Ui::AbstractButton {
public:
	SoundCloudAccountBar(
			QWidget *parent,
			Fn<void()> login,
			Fn<void()> logout,
			bool playlists = false)
	: AbstractButton(parent)
	, _login(std::move(login))
	, _logout(std::move(logout))
	, _playlists(playlists) {
		// Высоту задаёт раскладка: resize() в конструкторе дал бы нулевую
		// высоту и кнопка не ловила бы клики.
		setPointerCursor(true);
		setFocusPolicy(Qt::TabFocus);
		_refreshButton = Ui::CreateChild<Ui::RoundButton>(
			this,
			rpl::single(QString::fromUtf8(Mokagram::Lang::Tr("Обновить"))),
			actionStyle());
		_disconnectButton = Ui::CreateChild<Ui::RoundButton>(
			this,
			rpl::single(QString::fromUtf8(Mokagram::Lang::Tr("Отключить"))),
			actionStyle());
		_disconnectButton->setClickedCallback(_logout);
		_refreshButton->setClickedCallback([=] {
			if (_syncing || !Mokagram::Music::Account::IsLoggedIn()) {
				return;
			}
			_syncing = true;
			_syncNote = QString::fromUtf8(Mokagram::Lang::Tr("Обновляем…"));
			_refreshButton->setDisabled(true);
			refresh();
			const auto finish = crl::guard(this, [=](int, int, QString error) {
					_syncing = false;
					_syncNote = std::move(error);
					_refreshButton->setDisabled(false);
					refresh();
				});
			if (_playlists) {
				Mokagram::Music::Account::SyncPlaylists(finish);
			} else {
				Mokagram::Music::Account::SyncLikes(finish);
			}
		});
		refresh();
		setClickedCallback([=] {
			if (!Mokagram::Music::Account::IsLoggedIn()) {
				_login();
			}
		});
		Mokagram::Music::Account::Changes() | rpl::on_next([=] {
			refresh();
		}, lifetime());
		if (_playlists) {
			PlaylistsChanged() | rpl::on_next([=] {
				refresh();
			}, lifetime());
		} else {
			LikesChanged() | rpl::on_next([=] {
				refresh();
			}, lifetime());
		}
	}

protected:
	int resizeGetHeight(int newWidth) override {
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto buttonWidth = (newWidth - s(36)) / 2;
		_refreshButton->setFullWidth(buttonWidth);
		_disconnectButton->setFullWidth(buttonWidth);
		_refreshButton->move(s(14), s(68));
		_disconnectButton->move(newWidth - s(14) - buttonWidth, s(68));
		return s(_logged ? 122 : 72);
	}

	void paintEvent(QPaintEvent *e) override {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto r = rect();
		p.setPen(Qt::NoPen);
		p.setBrush(_logged || !isOver() ? MusicCardColor() : st::windowBgOver->c);
		const auto radius = BoxParts::CardRadius();
		p.drawRoundedRect(r, radius, radius);
		// Mokagram: show the focus outline only for keyboard navigation.
		if (hasFocus() && testAttribute(Qt::WA_KeyboardFocusChange)) {
			p.setPen(QPen(st::windowActiveTextFg->c, s(2)));
			p.setBrush(Qt::NoBrush);
			const auto corner = Appearance::UseMaterial3() ? s(20) : std::max(radius - s(2), 0);
			p.drawRoundedRect(r.adjusted(s(2), s(2), -s(2), -s(2)), corner, corner);
		}
		const auto badge = QRect(
			s(14),
			s(14),
			s(44),
			s(44));
		if (_avatar.isNull()) {
			Mokagram::Music::PaintSoundCloudBadge(p, badge);
		} else {
			// Аватарка профиля кругом, фирменный значок маленьким в углу.
			p.save();
			auto clip = QPainterPath();
			clip.addEllipse(badge);
			p.setClipPath(clip);
			p.drawImage(badge, _avatar);
			p.restore();
			const auto mark = s(20);
			const auto markRect = QRect(
				badge.right() - mark + s(4),
				badge.bottom() - mark + s(4),
				mark,
				mark);
			p.setPen(Qt::NoPen);
			p.setBrush(MusicCardColor());
			p.drawEllipse(markRect.adjusted(-s(2), -s(2), s(2), s(2)));
			Mokagram::Music::PaintSoundCloudBadge(p, markRect);
		}

		auto titleFont = st::semiboldFont->f;
		titleFont.setPixelSize(s(15));
		p.setFont(titleFont);
		p.setPen(st::windowFg);
		const auto textLeft = badge.right() + s(14);
		const auto textRight = width() - s(16);
		DrawMusicLabel(this, p,
			QRect(textLeft, s(15), textRight - textLeft, s(20)),
			Qt::AlignVCenter | Qt::AlignLeft,
			_logged
				? QString::fromUtf8(Mokagram::Lang::Tr("SoundCloud"))
				: QString::fromUtf8(Mokagram::Lang::Tr("Подключить SoundCloud")));
		p.setFont(st::normalFont);
		p.setPen(MusicSecondaryColor());
		const auto noteFont = QFontMetrics(st::normalFont->f);
		DrawMusicLabel(this, p,
			QRect(textLeft, s(37), textRight - textLeft, s(18)),
			Qt::AlignVCenter | Qt::AlignLeft,
			noteFont.elidedText(
				_note,
				Qt::ElideRight,
				textRight - textLeft));
	}

private:
	static const style::RoundButton &actionStyle() {
		if (!Appearance::UseMaterial3()) {
			return st::defaultLightButton;
		}
		static const auto result = [] {
			auto result = Mokagram::BoxParts::PillLight();
			result.textBg = st::windowBgOver;
			result.textBgOver = st::windowBgRipple;
			result.textFg = st::windowFg;
			result.textFgOver = st::windowFg;
			return result;
		}();
		return result;
	}

	void refresh() {
		_logged = Mokagram::Music::Account::IsLoggedIn();
		const auto info = Mokagram::Music::Account::User();
		const auto playlists = Playlists();
		const auto count = _playlists
			? int(std::count_if(playlists.begin(), playlists.end(), [](const Playlist &p) {
				return p.remote;
			}))
			: int(LikedTracks().size());
		if (!_logged) {
			_note = QString::fromUtf8(Mokagram::Lang::Tr(
				_playlists
					? "Плейлисты из аккаунта SoundCloud"
					: "Лайки и рекомендации из аккаунта"));
		} else {
			const auto who = info.username.isEmpty()
				? QString::fromUtf8(Mokagram::Lang::Tr("Аккаунт подключён"))
				: (u"@"_q + info.username);
			const auto countText = _playlists
				? QString::fromUtf8(Mokagram::Lang::Tr("плейлистов: %1"))
				: QString::fromUtf8(Mokagram::Lang::Tr("лайков: %1"));
			_note = (count > 0)
				? (who + u" · "_q + countText.arg(count))
				: who;
		}
		if (_logged
			&& info.avatarUrl.contains(u"sndcdn.com"_q)
			&& info.avatarUrl != _avatarUrl) {
			_avatarUrl = info.avatarUrl;
			LoadImage(ArtUrl(_avatarUrl, u"t200x200"_q), crl::guard(this, [=](QImage image) {
				_avatar = std::move(image);
				update();
			}));
		} else if (!_logged) {
			_avatarUrl = QString();
			_avatar = QImage();
		}
		if (!_syncNote.isEmpty() && _logged) {
			_note = _syncNote;
		}
		_refreshButton->setVisible(_logged);
		_disconnectButton->setVisible(_logged);
		resizeToWidth(width());
		update();
	}

	Ui::RoundButton *_refreshButton = nullptr;
	Ui::RoundButton *_disconnectButton = nullptr;
	QString _syncNote;
	bool _syncing = false;
	Fn<void()> _login;
	Fn<void()> _logout;
	bool _playlists = false;
	QString _note;
	QImage _avatar;
	QString _avatarUrl;
	bool _logged = false;

};

void PlayAll(
		std::vector<Track> tracks,
		bool skipUnavailable = false,
		std::shared_ptr<const Album> release = nullptr,
		int startIndex = 0,
		std::optional<WaveMode> wave = std::nullopt) {
	auto &queue = QueueState();
	if (tracks.empty()) {
		return;
	}
	queue.radio.reset();
	queue.tracks = std::move(tracks);
	queue.album = { .release = std::move(release) };
	if (queue.album.release) {
		auto &ids = queue.album.trackIds;
		ids.reserve(queue.tracks.size());
		for (const auto &track : queue.tracks) {
			ids.push_back(track.id);
		}
		std::ranges::sort(ids);
	}
	queue.replaceTracks(wave.has_value() || Mokagram::Settings::Bool(u"music.smart_stream"_q));
	queue.wave = wave;
	queue.autoIds.clear();
	if (queue.isStream() && !queue.album.release) {
		for (const auto &t : queue.tracks) {
			queue.autoIds.insert(t.id);
		}
	}
	PlayIndex(startIndex, skipUnavailable);
}

void StartWave(not_null<Window::SessionController*> controller) {
	BindController(controller);
	auto &queue = QueueState();
	const auto mode = queue.waveChoice;
	const auto request = std::make_shared<Radio>();
	const auto token = queue.beginPendingRadio(request);
	const auto playback = Media::Player::instance()->current(AudioMsgId::Type::Song);
	queue.pendingWave = request;
	queue.waveError.clear();
	auto context = StreamContext();
	context.current = queue.current;
	queue.changes.fire({});
	BuildStream(std::move(context), 24, [=](std::vector<Track> tracks, QString note) {
		auto &queue = QueueState();
		if (queue.pendingWave != request) {
			return;
		}
		queue.pendingWave.reset();
		if (!queue.controller || !queue.isPendingRadio(request, token)
			|| Media::Player::instance()->current(AudioMsgId::Type::Song) != playback) {
			queue.changes.fire({});
			return;
		}
		queue.cancelPendingRadio();
		if (tracks.empty()) {
			queue.waveError = note.isEmpty()
				? QString::fromUtf8(Mokagram::Lang::Tr("Не нашлось подходящих треков. Попробуйте позже."))
				: note;
			queue.changes.fire({});
			return;
		}
		RankWave(tracks, mode);
		PlayAll(std::move(tracks), true, nullptr, 0, mode);
	});
}

struct HomeTrackPlaybackState {
	bool current = false;
	bool playing = false;

	bool operator==(const HomeTrackPlaybackState &) const = default;
};

[[nodiscard]] HomeTrackPlaybackState HomePlaybackState(
		Media::Player::State state) {
	return {
		!Media::Player::IsStoppedOrStopping(state),
		state == Media::Player::State::Playing
			|| state == Media::Player::State::Starting
			|| state == Media::Player::State::Resuming,
	};
}

[[nodiscard]] HomeTrackPlaybackState HomeTrackPlayback(const QString &id) {
	if (PlayingTrack().id != id) {
		return {};
	}
	return HomePlaybackState(
		Media::Player::instance()->getState(AudioMsgId::Type::Song).state);
}

[[nodiscard]] HomeTrackPlaybackState HomeAlbumPlayback(const QString &id) {
	const auto &queue = QueueState();
	const auto &release = queue.album.release;
	if (id.isEmpty() || !release || release->id != id
		|| !QueueAlbumContains(queue, queue.currentId)) {
		return {};
	}
	const auto state = Media::Player::instance()->getState(AudioMsgId::Type::Song);
	return UsesQueue(state.id) ? HomePlaybackState(state.state) : HomeTrackPlaybackState();
}

[[nodiscard]] auto SongPlaybackChanges() {
	return Media::Player::instance()->updatedNotifier(
	) | rpl::filter([](const Media::Player::TrackState &state) {
		return state.id.type() == AudioMsgId::Type::Song;
	}) | rpl::map([](const Media::Player::TrackState &state) {
		return std::pair(state.id, state.state);
	}) | rpl::distinct_until_changed();
}

void PlayHomeAlbum(
		not_null<Window::SessionController*> controller,
		const Album &album,
		Fn<void()> done = nullptr) {
	BindController(controller);
	if (HomeAlbumPlayback(album.id).current) {
		Media::Player::instance()->playPause(AudioMsgId::Type::Song);
		if (done) {
			done();
		}
		return;
	}
	const auto token = QueueState().beginPlaybackRequest();
	AlbumTracks(album.id, crl::guard(controller, [=](std::vector<Track> tracks, QString error) {
		if (done) {
			done();
		}
		if (token != QueueState().playbackToken()) {
			return;
		}
		if (!error.isEmpty()) {
			controller->showToast(error);
			return;
		}
		std::erase_if(tracks, [](const Track &track) { return !CanPlayTrack(track); });
		if (tracks.empty()) {
			controller->showToast(QString::fromUtf8(Lang::Tr("В альбоме нет доступных треков")));
			return;
		}
		for (auto &track : tracks) {
			if (track.artworkUrl.isEmpty()) {
				track.artworkUrl = album.artworkUrl;
			}
		}
		RecordRecentAlbum(album);
		PlayAll(std::move(tracks), true, std::make_shared<Album>(album));
	}));
}

bool ToggleTrackLike(
	Track track,
	not_null<Window::SessionController*> controller,
	QWidget *source = nullptr);

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
void PaintViewSolid(QPainter &p, QRectF rect, QColor color, double radius, bool cacheSurface);
void PaintViewBitmap(QPainter &p, QRectF rect, const QImage &image, double radius);
void PaintViewStroke(QPainter &p, const QPainterPath &path, const QPen &pen);

void PaintCompactHeart(QPainter &p, QRectF rect, bool filled, QColor color) {
	struct CacheEntry {
		QImage image;
		QColor color;
	};
	static auto cache = std::array<CacheEntry, 2>();
	auto &entry = cache[filled ? 1 : 0];
	const auto ratio = p.device()->devicePixelRatioF();
	const auto pixels = (rect.size() * ratio).toSize();
	if (entry.image.size() != pixels || entry.image.devicePixelRatio() != ratio
		|| entry.color != color) {
		entry.image = QImage(pixels, QImage::Format_ARGB32_Premultiplied);
		if (entry.image.isNull()) {
			return;
		}
		entry.image.setDevicePixelRatio(ratio);
		entry.image.fill(Qt::transparent);
		entry.color = color;
		auto mask = QPainter(&entry.image);
		auto hq = PainterHighQualityEnabler(mask);
		DrawHeart(mask, QRectF(QPointF(), rect.size()), filled, color);
	}
	PaintViewBitmap(p, rect, entry.image, 0.);
}

void PaintCompactIcon(
		QPainter &p,
		QRect rect,
		RustPlayerView::CompactIcon icon,
		QColor color) {
	struct CacheEntry {
		QImage image;
		QColor color;
	};
	static auto cache = std::array<CacheEntry, 6>();
	auto &entry = cache[std::size_t(icon)];
	const auto ratio = p.device()->devicePixelRatioF();
	const auto pixels = rect.size() * ratio;
	if (pixels.isEmpty()) {
		return;
	}
	if (entry.image.size() != pixels || entry.image.devicePixelRatio() != ratio
		|| entry.color != color) {
		auto image = QImage(pixels, QImage::Format_ARGB32_Premultiplied);
		if (image.isNull()) {
			return;
		}
		image.setDevicePixelRatio(ratio);
		image.fill(Qt::transparent);
		if (!RustPlayerView::mokagram_compact_icon({
			reinterpret_cast<std::uint32_t*>(image.bits()),
			std::size_t(image.width()), std::size_t(image.height()),
		}, icon, ratio, color.rgba())) {
			return;
		}
		entry.image = std::move(image);
		entry.color = color;
	}
	p.drawImage(rect, entry.image);
}

void PaintCompactStyleIcon(QPainter &p, QRect rect, const style::icon &icon, QColor color = {}) {
	const auto ratio = p.device()->devicePixelRatioF();
	auto image = QImage(rect.size() * ratio, QImage::Format_ARGB32_Premultiplied);
	if (image.isNull()) {
		return;
	}
	image.setDevicePixelRatio(ratio);
	image.fill(Qt::transparent);
	{
		auto mask = QPainter(&image);
		const auto bounds = QRect(QPoint(), rect.size());
		if (color.isValid()) {
			icon.paintInCenter(mask, bounds, color);
		} else {
			icon.paintInCenter(mask, bounds);
		}
	}
	PaintViewBitmap(p, rect, image, 0.);
}
#endif

class TrackLikeButton final : public Ui::AbstractButton {
public:
	TrackLikeButton(
		QWidget *parent,
		not_null<Window::SessionController*> controller,
		Track track,
		bool roomy = false)
	: AbstractButton(parent)
	, _track(std::move(track))
	, _roomy(roomy) {
		setPointerCursor(true);
		setFocusPolicy(Qt::TabFocus);
		const auto refresh = [=] {
			const auto text = IsLiked(_track.id)
				? "Убрать из избранного"
				: "В избранное";
			setAccessibleName(QString::fromUtf8(Mokagram::Lang::Tr(text)) + u": "_q + _track.title);
			update();
		};
		refresh();
		LikesChanged() | rpl::on_next(refresh, lifetime());
		setClickedCallback([=] {
			if (ToggleTrackLike(_track, controller, this) && LikeAnimationsEnabled()) {
				_likeAnimation.start([=] { update(); }, 0., 1., kLikeDuration);
			}
		});
		paintRequest() | rpl::on_next([=](QRect) {
			auto p = QPainter(this);
			auto hq = PainterHighQualityEnabler(p);
			const auto liked = IsLiked(_track.id);
			auto icon = QRectF(rect()).adjusted(5, 6, -5, -5);
			if (_roomy) {
				const auto side = style::ConvertScale(22);
				icon = QRectF(QPointF(), QSizeF(side, side));
				icon.moveCenter(QRectF(rect()).center());
				if (isOver() || isDown()) {
					const auto inset = style::ConvertScale(3);
					p.setPen(Qt::NoPen);
					p.setBrush(isDown() ? st::windowBgRipple : st::windowBgOver);
					const auto bounds = rect().adjusted(inset, inset, -inset, -inset);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
					if (UsesRustCompactPlayerView(this)) {
						PaintViewSolid(p, bounds, p.brush().color(), bounds.height() / 2., true);
					} else
#endif
					{
						p.drawEllipse(bounds);
					}
				}
			}
			const auto color = !liked
				? MusicSecondaryColor()
				: IsLightMusicTheme()
				? anim::color(HeartColor(), st::windowFg->c, .24)
				: HeartColor();
			// Mokagram: give immediate feedback when the favourite state changes.
			p.save();
			if (_likeAnimation.animating()) {
				const auto center = icon.center();
				const auto scale = LikeScale(_likeAnimation.value(1.), liked);
				p.translate(center);
				p.scale(scale, scale);
				p.translate(-center);
			}
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (UsesRustCompactPlayerView(this)) {
				PaintCompactHeart(p, icon, liked, color);
			} else
#endif
			{
				DrawHeart(p, icon, liked, color);
			}
			p.restore();
			if (hasFocus()) {
				const auto line = _roomy ? style::ConvertScale(2) : 2;
				p.setPen(QPen(st::windowActiveTextFg->c, line));
				p.setBrush(Qt::NoBrush);
				if (_roomy) {
					const auto bounds = rect().adjusted(line, line, -line, -line);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
					if (UsesRustCompactPlayerView(this)) {
						auto outline = QPainterPath();
						outline.addEllipse(bounds);
						PaintViewStroke(p, outline, p.pen());
					} else
#endif
					{
						p.drawEllipse(bounds);
					}
				} else {
					p.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 5, 5);
				}
			}
		}, lifetime());
	}

protected:
	void onStateChanged(State, StateChangeSource) override {
		if (_roomy) {
			update();
		}
	}

private:
	Track _track;
	const bool _roomy;
	Ui::Animations::Simple _likeAnimation;

};

// Плавное наведение с разворотом от текущего кадра.
struct HoverFade {
	Ui::Animations::Simple animation;
	bool on = false;

	void set(bool now, Fn<void()> repaint) {
		if (on == now) {
			return;
		}
		const auto from = value();
		on = now;
		if (!enabled()) {
			animation.stop();
			repaint();
			return;
		}
		animation.start(
			std::move(repaint),
			from,
			now ? 1. : 0.,
			now ? 160 : 120,
			anim::easeOutCubic);
	}
	[[nodiscard]] double value() const {
		const auto target = on ? 1. : 0.;
		return enabled() ? animation.value(target) : target;
	}

private:
	[[nodiscard]] static bool enabled() {
		return !anim::Disabled() && !PowerSaving::On(PowerSaving::kAnimations);
	}
};

constexpr auto kHomeCardInset = 10;
constexpr auto kHomeCardGap = 8;
constexpr auto kHomeCardDetailsHeight = 56;

[[nodiscard]] int HomeShelfCardWidth(int width) {
	return std::clamp(
		width - 2 * style::ConvertScale(BoxParts::kOuterSide),
		1,
		style::ConvertScale(200));
}

[[nodiscard]] QRect HomeCardArtRect(int width) {
	const auto inset = style::ConvertScale(kHomeCardInset);
	const auto side = std::max(width - 2 * inset, 0);
	return QRect(inset, inset, side, side);
}

[[nodiscard]] double HomeCoverRadius() {
	return MusicControlRadius(style::ConvertScale(BoxParts::kCardRadius - kHomeCardInset));
}

[[nodiscard]] QColor HomeSurfaceColor(
		double hover,
		bool pressed,
		bool selected,
		QColor selectedTint = st::windowBgActive->c) {
	if (!Appearance::UseMaterial3()) {
		const auto base = selected ? st::windowBgOver->c : st::windowBg->c;
		const auto over = selected ? st::windowBgRipple->c : st::windowBgOver->c;
		return pressed ? st::windowBgRipple->c : anim::color(base, over, hover);
	}
	const auto surface = MusicCardColor();
	const auto base = selected
		? anim::color(surface, selectedTint, .16)
		: surface;
	return anim::color(base, st::windowFg->c, pressed ? .12 : .08 * hover);
}

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
void PaintViewSolid(
	QPainter &p,
	QRectF rect,
	QColor color,
	double radius = 0.,
	bool cacheSurface = false);
void PaintViewBitmap(QPainter &p, QRectF rect, const QImage &image, double radius = 0.);
void PaintViewCover(QPainter &p, QRectF rect, const QImage &image, double radius);
void PaintViewStroke(QPainter &p, const QPainterPath &path, const QPen &pen);
#endif

void PaintMusicRoundedRect(
		const QWidget *widget,
		QPainter &p,
		QRectF rect,
		double radius) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	if (UsesRustPlayerView(widget)) {
		if (p.pen().style() == Qt::NoPen && p.brush().style() == Qt::SolidPattern) {
			PaintViewSolid(p, rect, p.brush().color(), radius);
			return;
		}
		if (p.brush().style() == Qt::NoBrush && p.pen().style() == Qt::SolidLine
			&& !p.pen().isCosmetic()) {
			auto path = QPainterPath();
			path.addRoundedRect(rect, radius, radius);
			PaintViewStroke(p, path, p.pen());
			return;
		}
	}
#else
	(void)widget;
#endif
	p.drawRoundedRect(rect, radius, radius);
}

void PaintHomeSurface(
		const QWidget *widget,
		QPainter &p,
		QRect rect,
		double hover,
		bool pressed,
		bool focused,
		bool selected = false,
		QColor selectedTint = st::windowFg->c) {
	const auto radius = std::min(
		BoxParts::CardRadius(),
		std::min(rect.width(), rect.height()) / 2);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	if (UsesRustPlayerView(widget)) {
		PaintViewSolid(p, rect, HomeSurfaceColor(hover, pressed, selected, selectedTint),
			radius, hover == 0. && !pressed);
		if (focused) {
			const auto inset = style::ConvertScale(1);
			const auto innerRadius = std::max(radius - inset, 0);
			auto path = QPainterPath();
			path.addRoundedRect(rect.adjusted(inset, inset, -inset, -inset), innerRadius, innerRadius);
			PaintViewStroke(p, path, QPen(st::windowActiveTextFg->c, style::ConvertScale(2)));
		}
		return;
	}
#else
	(void)widget;
#endif
	p.setPen(Qt::NoPen);
	p.setBrush(HomeSurfaceColor(hover, pressed, selected, selectedTint));
	p.drawRoundedRect(rect, radius, radius);
	if (focused) {
		const auto inset = style::ConvertScale(1);
		p.setPen(QPen(st::windowActiveTextFg->c, style::ConvertScale(2)));
		p.setBrush(Qt::NoBrush);
		const auto innerRadius = std::max(radius - inset, 0);
		p.drawRoundedRect(rect.adjusted(inset, inset, -inset, -inset),
			innerRadius, innerRadius);
		p.setPen(Qt::NoPen);
	}
}

void PaintMusicCard(const QWidget *widget, QPainter &p, QRect rect) {
	auto hq = PainterHighQualityEnabler(p);
	PaintHomeSurface(widget, p, rect, 0., false, false);
}

constexpr auto kArtworkViewportMargin = 96;

class TrackArtworkList : public Ui::VerticalLayout {
public:
	using VerticalLayout::VerticalLayout;

protected:
	void visibleTopBottomUpdated(int top, int bottom) override {
		if (top >= bottom) {
			return;
		}
		auto first = 0;
		auto last = count();
		while (first < last) {
			const auto middle = first + (last - first) / 2;
			const auto row = widgetAt(middle);
			if (row->y() + row->height() <= top) {
				first = middle + 1;
			} else {
				last = middle;
			}
		}
		for (auto i = first; i != count(); ++i) {
			const auto row = widgetAt(i);
			if (row->y() >= bottom) {
				break;
			}
			row->setVisibleTopBottom(top - row->y(), bottom - row->y());
		}
	}
};

class MusicTrackList final : public TrackArtworkList {
public:
	explicit MusicTrackList(QWidget *parent) : TrackArtworkList(parent) {
		paintOn([this](QPainter &p) { PaintMusicCard(this, p, rect()); });
	}
};

[[nodiscard]] MusicTrackList *AddMusicTrackList(Ui::VerticalLayout *parent, int top = 0) {
	const auto side = style::ConvertScale(BoxParts::kOuterSide);
	return parent->add(object_ptr<MusicTrackList>(parent), QMargins(side, top, side, 0));
}

class CompactQueueList final : public TrackArtworkList {
public:
	using TrackArtworkList::TrackArtworkList;
};

void PaintTrackListState(QPainter &p, const Ui::AbstractButton &row, bool selected) {
	const auto over = row.isOver();
	const auto down = row.isDown();
	const auto focused = row.hasFocus();
	if (row.isDisabled() || !(selected || over || down || focused)) {
		return;
	}
	const auto panelHeight = row.parentWidget()->height();
	const auto first = (row.y() == 0);
	const auto last = (row.y() + row.height() == panelHeight);
	const auto radius = std::min(BoxParts::CardRadius(), panelHeight / 2);
	if (selected || over || down) {
		const auto fill = HomeSurfaceColor(over ? 1. : 0., down, selected);
		const auto rounded = first || last;
		// The row clips the extended ends, leaving only the panel corners rounded.
		const auto surface = rounded
			? row.rect().adjusted(0, first ? 0 : -radius, 0, last ? 0 : radius)
			: row.rect();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustPlayerView(&row)) {
			PaintViewSolid(p, surface, fill, rounded ? radius : 0);
		} else
#endif
		if (rounded) {
			p.setPen(Qt::NoPen);
			p.setBrush(fill);
			p.drawRoundedRect(surface, radius, radius);
		} else {
			p.fillRect(surface, fill);
		}
	}
	if (focused) {
		const auto inset = style::ConvertScale(4);
		const auto corner = (first || last)
			? std::max(radius - inset, 0)
			: MusicControlRadius(style::ConvertScale(8));
		const auto bounds = row.rect().adjusted(inset, inset, -inset, -inset);
		const auto pen = QPen(st::windowActiveTextFg->c, style::ConvertScale(2));
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustPlayerView(&row)) {
			auto path = QPainterPath();
			path.addRoundedRect(bounds, corner, corner);
			PaintViewStroke(p, path, pen);
			return;
		}
#endif
		p.setPen(pen);
		p.setBrush(Qt::NoBrush);
		p.drawRoundedRect(bounds, corner, corner);
	}
}

void PaintMusicCover(
		const QWidget *widget,
		QPainter &p,
		QRectF rect,
		const QImage &art,
		double radius,
		QColor placeholder) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	if (UsesRustPlayerView(widget)) {
		if (art.isNull()) {
			PaintViewSolid(p, rect, placeholder, radius);
		} else {
			PaintViewCover(p, rect, art, radius);
		}
		return;
	}
#else
	(void)widget;
#endif
	auto clip = QPainterPath();
	clip.addRoundedRect(rect, radius, radius);
	p.save();
	p.setClipPath(clip);
	if (art.isNull()) {
		p.fillRect(rect, placeholder);
	} else {
		p.drawImage(rect, art);
	}
	p.restore();
}

void PaintHomeCover(const QWidget *widget, QPainter &p, const QRect &rect, const QImage &art) {
	PaintMusicCover(widget, p, rect, art, HomeCoverRadius(), st::windowBgOver->c);
}

[[nodiscard]] QRect HomeActionRect(const QRect &art) {
	const auto s = [](int v) { return style::ConvertScale(v); };
	const auto size = std::min(s(38), std::max(art.width() - s(16), 0));
	return QRect(art.right() - s(8) - size + 1,
		art.bottom() - s(8) - size + 1, size, size);
}

struct HomeCardRects {
	QRect artwork, play, title, subtitle, heart;
};

[[nodiscard]] QRect ViewRect(RustPlayerView::Rect rect);

[[nodiscard]] HomeCardRects HomeCardLayout(
		[[maybe_unused]] const QWidget *widget,
		int width,
		int height,
		bool recent = false,
		bool hasHeart = false) {
	const auto s = [](int v) { return style::ConvertScale(v); };
	const auto inset = s(kHomeCardInset);
	const auto gap = s(8);
	const auto actionInset = s(16);
	const auto actionSize = s(38);
	const auto recentCover = s(44);
	const auto recentTextGap = s(12);
	const auto textHeight = s(22);
	const auto subtitleOffset = s(30);
	const auto heartSize = s(28);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	if (UsesRustPlayerView(widget)) {
		auto scene = RustPlayerView::HomeCardScene{};
		RustPlayerView::mokagram_home_card_scene({ width, height }, {
			inset, gap, actionInset, actionSize, recentCover,
			recentTextGap, textHeight, subtitleOffset, heartSize, subtitleOffset,
		}, recent, hasHeart, scene);
		return { ViewRect(scene.artwork), ViewRect(scene.play), ViewRect(scene.title),
			ViewRect(scene.subtitle), ViewRect(scene.heart) };
	}
#endif
	if (recent) {
		const auto side = std::clamp(width - 2 * inset, 0, recentCover);
		const auto art = QRect(inset, (height - side) / 2, side, side);
		const auto play = QRect(width - actionInset - actionSize,
			(height - actionSize) / 2, actionSize, actionSize);
		const auto left = art.left() + art.width() + recentTextGap;
		const auto available = std::max(play.left() - gap - left, 0);
		const auto top = height / 2 - textHeight;
		return { art, play, QRect(left, top, available, textHeight),
			QRect(left, top + textHeight, available, textHeight), {} };
	}
	const auto art = HomeCardArtRect(width);
	const auto subtitleWidth = std::max(art.width() - (hasHeart ? subtitleOffset : 0), 0);
	return { art, HomeActionRect(art),
		QRect(art.left(), art.bottom() + gap, art.width(), textHeight),
		QRect(art.left(), art.bottom() + subtitleOffset, subtitleWidth, textHeight),
		QRect(width - gap - heartSize, height - gap - heartSize, heartSize, heartSize) };
}

void PaintIslandGlyph(QPainter &p, const char *svg, QPointF center, int size, QColor color);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
[[nodiscard]] QImage IslandGlyphImage(const char *svg, int size, QColor color);
#endif
[[nodiscard]] QColor ContrastingForeground(const QColor &background);

[[nodiscard]] QColor PlaybackSurfaceColor() {
	const auto material = Appearance::UseMaterial3();
	auto base = material ? st::windowBg->c : st::mediaPlayerBg->c;
	base.setAlpha(255);
	if (!material) {
		return base;
	}
	auto ink = st::windowFg->c;
	ink.setAlpha(255);
	return anim::color(base, ink, .04);
}

void PaintHomeCardAction(
		[[maybe_unused]] const QWidget *widget,
		QPainter &p,
		const QRect &button,
		double shown = 1.,
		bool playing = false) {
	const auto s = [](int v) { return style::ConvertScale(v); };
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	const auto rustView = UsesRustPlayerView(widget);
	const auto opacity = rustView
		? RustPlayerView::mokagram_home_action_opacity(button.width(), s(24), shown, playing)
		: button.width() < s(24) ? 0. : std::max(shown, playing ? 1. : 0.);
#else
	const auto opacity = button.width() < s(24) ? 0. : std::max(shown, playing ? 1. : 0.);
#endif
	if (opacity <= 0.) {
		return;
	}
	using namespace Mokagram::Music::IslandGlyphs;
	const auto surface = PlaybackSurfaceColor();
	const auto material = Appearance::UseMaterial3();
	const auto ink = st::windowFg->c;
	const auto glyph = Ui::CountContrast(surface, ink) >= 4.5 ? ink : ContrastingForeground(surface);
	const auto svg = playing ? kGlyphPause : kGlyphPlay;
	const auto center = QRectF(button).center();
	const auto glyphSize = s(16);
	p.save();
	p.setOpacity(p.opacity() * opacity);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	if (rustView) {
		const auto radius = material ? button.height() / 2. : MusicControlRadius(button.height() / 2.);
		PaintViewSolid(p, button, surface, radius, true);
		const auto bounds = QRectF(QPointF(), QSizeF(glyphSize, glyphSize));
		PaintViewBitmap(p, bounds.translated(center - bounds.center()),
			IslandGlyphImage(svg, glyphSize, glyph));
		p.restore();
		return;
	}
#endif
	p.setPen(Qt::NoPen);
	p.setBrush(surface);
	if (material) {
		p.drawEllipse(button);
	} else {
		const auto radius = MusicControlRadius(button.height() / 2.);
		p.drawRoundedRect(button, radius, radius);
	}
	PaintIslandGlyph(p, svg, center, glyphSize, glyph);
	p.restore();
}

class TrackMenuButton final : public QToolButton {
public:
	explicit TrackMenuButton(QWidget *parent) : QToolButton(parent) {
		setCursor(Qt::PointingHandCursor);
		setAutoRaise(true);
	}

protected:
	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		p.setRenderHint(QPainter::Antialiasing);
		if (hasFocus()) {
			p.setPen(QPen(st::windowActiveTextFg->c, 1.5));
			p.setBrush(Qt::NoBrush);
			PaintMusicRoundedRect(this, p, rect().adjusted(2, 2, -2, -2), 7);
		}
		p.setPen(Qt::NoPen);
		p.setBrush((underMouse() || hasFocus()) ? st::windowFg->c : MusicSecondaryColor());
		const auto center = QPointF(width() / 2., height() / 2.);
		for (auto i = -1; i <= 1; ++i) {
			const auto dot = center + QPointF(i * 4.5, 0);
			PaintMusicRoundedRect(this, p, QRectF(dot - QPointF(1.5, 1.5), QSizeF(3., 3.)), 1.5);
		}
	}
};

[[nodiscard]] QString PlaylistText(const char *text) {
	return QString::fromUtf8(Mokagram::Lang::Tr(text));
}

[[nodiscard]] bool TrackMatchesTerms(const Track &track, const QStringList &terms) {
	// The callers split the query into non-empty, space-delimited terms.
	// A term cannot span the separator between title and artist.
	return std::ranges::all_of(terms, [&](const QString &term) {
		return track.title.contains(term, Qt::CaseInsensitive)
			|| track.artist.contains(term, Qt::CaseInsensitive);
	});
}

class LibrarySoundCloudButton final : public QToolButton {
public:
	using QToolButton::QToolButton;

	[[nodiscard]] int labeledWidth() const {
		return 2 * style::ConvertScale(12) + contentWidth(true);
	}

protected:
	void paintEvent(QPaintEvent *) override {
		auto option = QStyleOptionToolButton();
		initStyleOption(&option);
		option.text.clear();
		auto p = QStylePainter(this);
		p.drawComplexControl(QStyle::CC_ToolButton, option);

		const auto labeled = toolButtonStyle() == Qt::ToolButtonTextBesideIcon;
		const auto group = contentWidth(labeled);
		const auto side = iconSize().width();
		const auto left = (width() - group) / 2;
		const auto badge = QRect(left, (height() - side) / 2, side, side);
		PaintSoundCloudBadge(p, QStyle::visualRect(layoutDirection(), rect(), badge));
		if (labeled) {
			const auto textWidth = fontMetrics().horizontalAdvance(text());
			const auto label = QRect(left + group - textWidth, 0, textWidth, height());
			p.setFont(font());
			p.setPen(st::windowFg);
			p.drawText(QStyle::visualRect(layoutDirection(), rect(), label), Qt::AlignCenter, text());
		}
	}

private:
	[[nodiscard]] int contentWidth(bool labeled) const {
		return iconSize().width() + (labeled
			? style::ConvertScale(8) + fontMetrics().horizontalAdvance(text())
			: 0);
	}
};

class LibraryToolbar final : public Ui::RpWidget {
public:
	LibraryToolbar(QWidget *parent, Fn<void()> changed)
	: RpWidget(parent)
	, _field(Ui::CreateChild<QLineEdit>(this))
	, _sort(Ui::CreateChild<QToolButton>(this))
	, _account(Ui::CreateChild<LibrarySoundCloudButton>(this)) {
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto search = PlaylistText("Поиск по медиатеке");
		_field->setAccessibleName(search);
		_field->setPlaceholderText(search);
		_field->setFont(st::normalFont->f);
		_field->setClearButtonEnabled(true);
		connect(_field, &QLineEdit::textChanged, this, [=] { changed(); });
		for (const auto button : std::array<QToolButton*, 2>{ _sort, _account }) {
			button->setFont(st::semiboldFont->f);
			button->setCursor(Qt::PointingHandCursor);
			button->setFocusPolicy(Qt::StrongFocus);
		}
		const auto sortLabel = PlaylistText("Сортировка");
		_sort->setText(sortLabel);
		_sort->setToolTip(sortLabel);
		connect(_sort, &QToolButton::clicked, this, [=] {
			_menu = base::make_unique_q<Ui::PopupMenu>(this);
			const auto add = [&](Order order, const char *label) {
				auto text = PlaylistText(label);
				if (_order == order) text += u"  ✓"_q;
				_menu->addAction(text, [=] {
					if (_order != order) {
						_order = order;
						changed();
					}
				});
			};
			add(Order::Newest, "Сначала новые");
			add(Order::Title, "По названию");
			add(Order::Artist, "По исполнителю");
			_menu->popup(_sort->mapToGlobal(QPoint(0, _sort->height())));
		});
		_account->setIconSize(QSize(s(24), s(24)));
		connect(_account, &QToolButton::clicked, this, [=] {
			if (Account::IsLoggedIn()) {
				_accountExpanded = !_accountExpanded;
				changed();
			} else {
				ShowSoundCloudLogin(nullptr);
			}
		});
		const auto updateAccount = [=] {
			const auto logged = Account::IsLoggedIn();
			if (!logged) _accountExpanded = false;
			const auto label = PlaylistText(logged ? "SoundCloud" : "Подключить SoundCloud");
			_account->setText(label);
			_account->setToolTip(label);
			_account->setAccessibleName(label);
			resizeToWidth(width());
		};
		updateAccount();
		Account::Changes() | rpl::on_next([=] {
			updateAccount();
			changed();
		}, lifetime());
		const auto applyColors = [=] {
			setStyleSheet(u"QLineEdit, QToolButton {background: %1; color: %2; border: %3px solid transparent; border-radius: %4px; padding: 0 %5px;} QToolButton:hover, QToolButton:pressed {background: %6;} QLineEdit:focus, QToolButton:focus {border-color: %7;}"_q
				.arg(MusicCardColor().name(), st::windowFg->c.name())
				.arg(s(1)).arg(MusicControlRadius(s(20))).arg(s(8))
				.arg(st::windowBgOver->c.name(), st::windowActiveTextFg->c.name()));
		};
		applyColors();
		style::PaletteChanged() | rpl::on_next(applyColors, lifetime());
	}

	[[nodiscard]] bool accountExpanded() const {
		return _accountExpanded && Account::IsLoggedIn();
	}

	void applyTo(std::vector<Track> &tracks) const {
		const auto terms = _field->text().simplified().split(' ', Qt::SkipEmptyParts);
		std::erase_if(tracks, [&](const Track &track) { return !TrackMatchesTerms(track, terms); });
		if (_order == Order::Newest) return;
		auto collator = QCollator();
		collator.setCaseSensitivity(Qt::CaseInsensitive);
		collator.setNumericMode(true);
		const auto key = (_order == Order::Artist) ? &Track::artist : &Track::title;
		std::stable_sort(tracks.begin(), tracks.end(), [&](const Track &a, const Track &b) {
			return collator.compare(a.*key, b.*key) < 0;
		});
	}

protected:
	int resizeGetHeight(int width) override {
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto gap = s(8);
		const auto height = s(40);
		const auto sortWidth = _sort->sizeHint().width();
		const auto accountWidth = _account->labeledWidth();
		const auto compact = width < accountWidth + sortWidth + 2 * gap + s(160);
		_account->setToolButtonStyle(compact ? Qt::ToolButtonIconOnly : Qt::ToolButtonTextBesideIcon);
		const auto accountLeft = std::max(width - (compact ? height : accountWidth), 0);
		const auto sortLeft = std::max(accountLeft - gap - sortWidth, 0);
		_field->setGeometry(0, 0, std::max(sortLeft - gap, 0), height);
		_sort->setGeometry(sortLeft, 0, std::max(accountLeft - gap - sortLeft, 0), height);
		_account->setGeometry(accountLeft, 0, width - accountLeft, height);
		return height;
	}

private:
	enum class Order { Newest, Title, Artist };
	QLineEdit *_field;
	QToolButton *_sort;
	LibrarySoundCloudButton *_account;
	base::unique_qptr<Ui::PopupMenu> _menu;
	Order _order = Order::Newest;
	bool _accountExpanded = false;
};

void PlaylistNameBox(
		not_null<Window::SessionController*> controller,
		const QString &title,
		const QString &initial,
		Fn<void(QString)> done) {
	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		Mokagram::Plugins::RoundedKeepButtons(box, st::defaultBox);
		box->setTitle(rpl::single(title));
		const auto input = box->addRow(object_ptr<Ui::InputField>(
			box,
			st::defaultInputField,
			rpl::single(PlaylistText("Название плейлиста"))));
		input->setText(initial);
		box->setFocusCallback([=] { input->setFocusFast(); });
		const auto submit = [=] {
			const auto name = input->getLastText().trimmed();
			if (name.isEmpty()) {
				input->showError();
				return;
			}
			done(name);
			box->closeBox();
		};
		input->submits() | rpl::on_next(submit, input->lifetime());
		box->addButton(rpl::single(PlaylistText("Сохранить")), submit);
		box->addButton(rpl::single(PlaylistText("Отмена")), [=] { box->closeBox(); });
	}));
}

void AddPlaylistDestinationMenu(
		not_null<Ui::PopupMenu*> menu,
		not_null<Window::SessionController*> controller,
		Fn<void(QString)> add,
		bool compact = false) {
	const auto title = PlaylistText("Добавить в плейлист");
	auto owned = std::unique_ptr<Ui::PopupMenu>();
	const auto submenu = [&]() -> not_null<Ui::PopupMenu*> {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (compact) {
			return AddCompactPopupSubmenu(menu, title, &st::menuIconAdd);
		}
#endif
		owned = std::make_unique<Ui::PopupMenu>(menu.get(), st::popupMenuWithIcons);
		return owned.get();
	}();
	AddMusicPopupAction(submenu, PlaylistText("Создать плейлист…"), [=] {
		PlaylistNameBox(controller, PlaylistText("Создать плейлист"), {}, [=](QString name) {
			const auto id = CreatePlaylist(name);
			if (!id.isEmpty()) add(id);
		});
	}, &st::menuIconAdd, compact);
	const auto playlists = Playlists();
	if (!playlists.empty()) submenu->addSeparator();
	for (const auto &playlist : playlists) {
		const auto id = playlist.id;
		// User-defined names can include shortcut separators in the native menu.
		if (playlist.name.contains(QChar('\t'))) {
			submenu->addAction(playlist.name, [=] { add(id); }, nullptr);
		} else {
			AddMusicPopupAction(submenu, playlist.name, [=] { add(id); }, nullptr, compact);
		}
	}
	if (owned) {
		menu->addAction(title, std::move(owned), &st::menuIconAdd);
	}
}

void AddToPlaylistMenu(
		not_null<Ui::PopupMenu*> menu,
		not_null<Window::SessionController*> controller,
		const Track &track,
		bool compact = false) {
	if (track.id.isEmpty() || IsTelegramTrack(track)) return;
	AddPlaylistDestinationMenu(menu, controller, [=](QString id) {
		AddPlaylistTrack(id, track);
	}, compact);
}

void AddAlbumToPlaylistMenu(
		not_null<Ui::PopupMenu*> menu,
		not_null<Window::SessionController*> controller,
		const Album &album,
		bool rustMenu = false) {
	if (album.id.isEmpty()) return;
	AddPlaylistDestinationMenu(menu, controller, [=](QString id) {
		AlbumTracks(album.id, crl::guard(controller, [=](std::vector<Track> tracks, QString error) {
			if (!error.isEmpty()) {
				controller->showToast(error);
				return;
			}
			std::erase_if(tracks, [](const Track &track) { return !CanPlayTrack(track) || track.id.isEmpty() || IsTelegramTrack(track); });
			if (tracks.empty()) {
				controller->showToast(PlaylistText("В альбоме нет доступных треков"));
				return;
			}
			for (auto &track : tracks) {
				if (track.artworkUrl.isEmpty()) track.artworkUrl = album.artworkUrl;
			}
			AddPlaylistTracks(id, tracks);
			controller->showToast(PlaylistText("Альбом добавлен в плейлист"));
		}));
	}, rustMenu);
}

void InstallMusicContextMenu(
		not_null<Ui::RpWidget*> widget,
		Fn<void(not_null<Ui::PopupMenu*>)> populate) {
	const auto menu = widget->lifetime().make_state<base::unique_qptr<Ui::PopupMenu>>();
	widget->events() | rpl::filter([](not_null<QEvent*> event) {
		if (event->type() == QEvent::ContextMenu) return true;
		if (event->type() != QEvent::KeyPress) return false;
		const auto key = static_cast<QKeyEvent*>(event.get());
		return key->key() == Qt::Key_Menu
			|| (key->key() == Qt::Key_F10 && key->modifiers() == Qt::ShiftModifier);
	}) | rpl::on_next([=](not_null<QEvent*> event) {
		event->accept();
		*menu = base::make_unique_q<Ui::PopupMenu>(widget, st::popupMenuWithIcons);
		populate(menu->get());
		const auto position = event->type() == QEvent::ContextMenu
			&& static_cast<QContextMenuEvent*>(event.get())->reason() != QContextMenuEvent::Keyboard
			? static_cast<QContextMenuEvent*>(event.get())->globalPos()
			: widget->mapToGlobal(widget->rect().center());
		(*menu)->popup(position);
	}, widget->lifetime());
}

void InstallAlbumContextMenu(
		not_null<Ui::RpWidget*> widget,
		not_null<Window::SessionController*> controller,
		Album album) {
	InstallMusicContextMenu(widget, [=](not_null<Ui::PopupMenu*> menu) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		AddAlbumToPlaylistMenu(menu, controller, album, UsesRustPlayerView(widget));
#else
		AddAlbumToPlaylistMenu(menu, controller, album);
#endif
	});
}


class HomeCardPlayButton final : public QToolButton {
public:
	HomeCardPlayButton(QWidget *parent, QString title)
	: QToolButton(parent)
	, _title(std::move(title)) {
		setCursor(Qt::PointingHandCursor);
		setFocusPolicy(Qt::TabFocus);
		setAttribute(Qt::WA_NoMousePropagation);
		refreshLabel();
	}

	void layoutOnCover(int cardWidth) {
		const auto action = HomeCardLayout(this, cardWidth, 0).play;
		setGeometry(action);
		setVisible(action.width() >= style::ConvertScale(24));
	}

	void setPresentation(HomeTrackPlaybackState playback, double shown) {
		applyPresentation({ shown, playback.current, playback.playing, _presentation.loading });
	}

	[[nodiscard]] bool loading() const {
		return _presentation.loading;
	}

	void setLoading(bool loading) {
		if (_presentation.loading != loading) {
			auto next = _presentation;
			next.loading = loading;
			applyPresentation(next);
		}
	}

protected:
	void paintEvent(QPaintEvent *) override {
		const auto focused = hasFocus();
		const auto paint = [&] {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (UsesRustPlayerView(this)) {
				auto result = RustPlayerView::HomeCardPlayPaint{};
				RustPlayerView::mokagram_home_card_play_paint(
					_presentation, focused, isDown(), result);
				return result;
			}
#endif
			const auto shown = (focused || isDown() || _presentation.loading)
				? 1. : _presentation.shown;
			return RustPlayerView::HomeCardPlayPaint{
				_presentation.loading ? shown * .65 : shown,
				!(shown <= 0. && !_presentation.playing),
			};
		}();
		if (!paint.draw) {
			return;
		}
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		PaintHomeCardAction(this, p, rect(), paint.opacity, _presentation.playing);
		if (focused) {
			const auto focus = style::ConvertScale(2);
			const auto inset = focus / 2.;
			p.setPen(QPen(st::windowActiveTextFg->c, focus));
			p.setBrush(Qt::NoBrush);
			p.drawEllipse(QRectF(rect()).adjusted(inset, inset, -inset, -inset));
		}
	}

private:
	void applyPresentation(RustPlayerView::HomeCardPlayState next) {
		using Update = RustPlayerView::HomeCardPlayUpdate;
		const auto change = [&] {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (UsesRustPlayerView(this)) {
				return RustPlayerView::mokagram_home_card_play_update(_presentation, next);
			}
#endif
			return (_presentation.playing != next.playing || _presentation.loading != next.loading)
				? Update::Relabel
				: (_presentation.current != next.current || _presentation.shown != next.shown)
				? Update::Repaint
				: Update::Keep;
		}();
		if (change == Update::Keep) {
			return;
		}
		_presentation = next;
		if (change == Update::Relabel) {
			refreshLabel();
		}
		update();
	}

	void refreshLabel() {
		using Label = RustPlayerView::HomeCardPlayLabel;
		const auto role = [&] {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (UsesRustPlayerView(this)) {
				return RustPlayerView::mokagram_home_card_play_label(_presentation);
			}
#endif
			return _presentation.loading ? Label::Loading
				: _presentation.playing ? Label::Pause : Label::Play;
		}();
		const auto label = PlaylistText(role == Label::Loading
			? "Загружаю альбом…" : role == Label::Pause ? "Пауза" : "Воспроизвести");
		setAccessibleName(label + u": "_q + _title);
		setToolTip(label);
	}

	const QString _title;
	RustPlayerView::HomeCardPlayState _presentation{};
};

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
const Ui::ScrollArea::Behavior &CompactScrollBehavior() {
	using namespace RustPlayerView;
	static const auto result = Ui::ScrollArea::Behavior{
		.thumb = [](int track, int viewport, int content, int maximum, int position, int minimum, bool hidden) {
			auto thumb = CompactScrollThumb{};
			mokagram_compact_scroll_thumb(track, viewport, content, maximum, position, minimum, hidden, thumb);
			return Ui::ScrollArea::Thumb{ thumb.offset, thumb.length, thumb.visible };
		},
		.reveal = mokagram_compact_scroll_reveal,
		.drag = mokagram_compact_scroll_drag,
		.paint = [](QPainter &p, QRectF track, QRectF thumb, QColor bg, QColor fg, double radius) {
			PaintViewSolid(p, track, bg, radius, false);
			PaintViewSolid(p, thumb, fg, radius, false);
		},
	};
	return result;
}

const Ui::PopupMenu::Behavior &CompactPopupBehavior() {
	using namespace RustPlayerView;
	using Popup = Ui::PopupMenu;
	static const auto result = Popup::Behavior{
		.place = [](const Popup::Placement &input) {
			const auto margins = [](QMargins value) {
				return CompactMargins{ value.left(), value.top(), value.right(), value.bottom() };
			};
			const auto r = input.screen;
			auto output = CompactPopupPosition{};
			mokagram_compact_popup_position({
				{ input.anchor.x(), input.anchor.y() }, { r.x(), r.y(), r.width(), r.height() },
				{ input.window.width(), input.window.height() }, margins(input.margins),
				margins(input.extraPadding), margins(input.shadow), input.topOffset, input.parentWidth,
				input.submenu, input.rtl, input.forceLeft, input.forceTop, input.forceRight, input.forceBottom,
			}, output);
			using Origin = Ui::PanelAnimation::Origin;
			const auto origin = output.bottomOrigin
				? (output.rightOrigin ? Origin::BottomRight : Origin::BottomLeft)
				: (output.rightOrigin ? Origin::TopRight : Origin::TopLeft);
			return Popup::Positioned{ { output.point.x, output.point.y }, origin };
		},
		.key = [](Popup::Key key, bool submenu, bool selectedHasChild) {
			return static_cast<Popup::KeyAction>(mokagram_compact_popup_key(
				static_cast<CompactPopupKey>(key), submenu, selectedHasChild));
		},
		.navigate = [](const std::vector<std::uint8_t> &eligible, int current, bool next) {
			const auto size = eligible.size();
			const auto target = mokagram_player_view_focus(
				eligible.data(), size, current < 0 ? size : std::size_t(current), next);
			return target < size ? int(target) : -1;
		},
		.submenuAim = [](QPoint pointer, QPoint apex, QPoint from, QPoint till) {
			const auto point = [](QPoint value) { return Point{ value.x(), value.y() }; };
			return mokagram_compact_submenu_aim(point(pointer), point(apex), point(from), point(till));
		},
		.scroll = &CompactScrollBehavior(),
	};
	return result;
}

RustPlayerView::CompactContextAction CompactContextActionFor(QEvent *event) {
	using namespace RustPlayerView;
	if (event->type() == QEvent::ContextMenu) {
		const auto keyboard = static_cast<QContextMenuEvent*>(event)->reason() == QContextMenuEvent::Keyboard;
		return mokagram_compact_context_action(!keyboard, keyboard, false, false, false);
	}
	if (event->type() == QEvent::KeyPress) {
		const auto key = static_cast<QKeyEvent*>(event);
		return mokagram_compact_context_action(false, false,
			key->key() == Qt::Key_Menu, key->key() == Qt::Key_F10,
			key->modifiers() == Qt::ShiftModifier);
	}
	return CompactContextAction::Pass;
}

class CompactPopupAction final : public Ui::Menu::Action {
public:
	CompactPopupAction(
		not_null<Ui::Menu::Menu*> parent,
		const style::Menu &st,
		const QString &label,
		Fn<void()> callback,
		const style::icon *icon)
	: Ui::Menu::Action(parent, st, label, std::move(callback), nullptr, nullptr)
	, _icon(icon) {
	}

protected:
	void paintEvent(QPaintEvent *) override {
		const auto &menuStyle = st();
		const auto selected = isSelected();
		const auto enabled = isEnabled();
		const auto hover = menuStyle.itemBgOver->c;
		const auto ink = (selected ? menuStyle.itemFgOver
			: enabled ? menuStyle.itemFg : menuStyle.itemFgDisabled)->c;
		const auto iconPosition = menuStyle.itemIconPosition;
		auto layout = RustPlayerView::CompactMenuItemPaint{};
		RustPlayerView::mokagram_compact_menu_item_paint(
			{ width(), contentHeight() },
			{ style::ConvertScale(8), style::ConvertScale(2) }, style::ConvertScale(16),
			{ iconPosition.x(), iconPosition.y() }, _icon ? _icon->height() : 0,
			_icon && iconPosition == st::menuWithIcons.itemIconPosition
				&& menuStyle.itemPadding.left() == st::menuWithIcons.itemPadding.left(),
			Ui::MokagramStyle::UseMaterial3(), selected, hover.alpha() < 255, layout);

		auto p = QPainter(this);
		if (layout.showBase) {
			PaintViewSolid(p, QRect(0, 0, width(), contentHeight()), menuStyle.itemBg->c, 0., false);
		}
		if (layout.showSelection) {
			PaintViewSolid(p, QRect(layout.selection.x, layout.selection.y,
				layout.selection.width, layout.selection.height), hover, layout.radius, true);
		}
		if (enabled) {
			paintRipple(p, 0, 0);
		}

		const auto ratio = devicePixelRatioF();
		const auto pixels = size() * ratio;
		const auto palette = style::PaletteVersion();
		const auto text = this->text();
		if (_glyphs.size() != pixels || _glyphs.devicePixelRatio() != ratio
			|| _ink != ink || _palette != palette || _text != text) {
			_glyphs = QImage(pixels, QImage::Format_ARGB32_Premultiplied);
			if (_glyphs.isNull()) {
				return;
			}
			_glyphs.setDevicePixelRatio(ratio);
			_glyphs.fill(Qt::transparent);
			_ink = ink;
			_palette = palette;
			_text = text;
			auto glyphs = QPainter(&_glyphs);
			if (_icon) {
				_icon->paint(glyphs, layout.icon.x, layout.icon.y, width());
			}
			glyphs.setPen(ink);
			paintText(glyphs);
			if (hasSubmenu()) {
				const auto &arrow = menuStyle.arrow;
				const auto x = width() - menuStyle.itemRightSkip - arrow.width();
				const auto y = (contentHeight() - arrow.height()) / 2;
				if (enabled) {
					arrow.paint(glyphs, x, y, width());
				} else {
					arrow.paint(glyphs, x, y, width(), menuStyle.itemFgDisabled->c);
				}
			}
		}
		PaintViewCover(p, rect(), _glyphs, 0.);
	}

private:
	const style::icon *_icon;
	QImage _glyphs;
	QColor _ink;
	QString _text;
	int _palette = -1;
};

not_null<Ui::Menu::ItemBase*> AddCompactPopupAction(
		not_null<Ui::PopupMenu*> popup,
		const QString &text,
		Fn<void()> callback,
		const style::icon *icon) {
	const auto parent = popup->menu();
	return popup->addAction(base::make_unique_q<CompactPopupAction>(
		parent, parent->st(), text, std::move(callback), icon));
}

not_null<Ui::PopupMenu*> AddCompactPopupSubmenu(
		not_null<Ui::PopupMenu*> popup,
		const QString &text,
		const style::icon *icon) {
	const auto parent = popup->menu();
	const auto action = AddCompactPopupAction(popup, text, nullptr, icon);
	return popup->ensureSubmenu(action, st::popupMenuWithIcons);
}

using CompactMenuItem = RustPlayerView::CompactMenuItem;

template <typename Append>
void AppendCompactMenu(bool row, RustPlayerView::CompactMenuState state, const Append &append) {
	RustPlayerView::mokagram_compact_menu(row, state, {
		&append,
		[](const void *context, CompactMenuItem item) {
			(*static_cast<const Append*>(context))(item);
		},
	});
}

bool AppendCompactTrackMenuItem(
		Ui::PopupMenu *menu,
		not_null<Window::SessionController*> controller,
		const Track &track,
		QWidget *parent,
		CompactMenuItem item) {
	const auto add = [&](const char *label, Fn<void()> callback, const style::icon &icon) {
		AddCompactPopupAction(menu, PlaylistText(label), std::move(callback), &icon);
	};
	switch (item) {
	case CompactMenuItem::Radio:
		AddRadioAction(menu, controller, track, true);
		break;
	case CompactMenuItem::Playlist:
		AddToPlaylistMenu(menu, controller, track, true);
		break;
	case CompactMenuItem::Favorite:
		add(IsLiked(track.id) ? "Убрать из избранного" : "В избранное", [=] {
			ToggleTrackLike(track, controller, parent);
		}, st::menuIconFave);
		break;
	case CompactMenuItem::Download:
		add("Скачать", [=] { SaveToDisk(track); }, st::menuIconDownload);
		break;
	case CompactMenuItem::Forward:
		add("Переслать", [=] { ForwardTrack(controller, track); }, st::menuIconForward);
		break;
	case CompactMenuItem::Chat:
		add("Показать в чате", [=] {
			if (const auto message = TrackMessage(track)) {
				controller->showPeerHistory(message->history(), {}, message->id);
			}
		}, st::menuIconChats);
		break;
	case CompactMenuItem::Profile:
		add("Добавить в профиль", [=] { AddToProfile(controller, track); }, st::menuIconProfile);
		break;
	case CompactMenuItem::CopyLink:
		add("Копировать ссылку", [=] {
			QGuiApplication::clipboard()->setText(track.permalink);
			controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr("Ссылка скопирована")));
		}, st::menuIconLink);
		break;
	default:
		return false;
	}
	return true;
}
#endif

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
using HomeMenuItem = RustPlayerView::HomeMenuItem;

template <typename Append>
void AppendHomeMenu(const RustPlayerView::HomeMenuState &state, const Append &append) {
	RustPlayerView::mokagram_home_menu(state, &append, [](const void *context, HomeMenuItem item) {
		(*static_cast<const Append*>(context))(item);
	});
}

void AppendHomeTrackAction(
		not_null<Ui::PopupMenu*> menu,
		not_null<Window::SessionController*> controller,
		QWidget *anchor,
		const Track &track,
		HomeMenuItem item) {
	const auto common = [&](CompactMenuItem action) {
		AppendCompactTrackMenuItem(menu, controller, track, anchor, action);
	};
	switch (item) {
	case HomeMenuItem::Radio: common(CompactMenuItem::Radio); break;
	case HomeMenuItem::Favorite: common(CompactMenuItem::Favorite); break;
	case HomeMenuItem::Playlist: common(CompactMenuItem::Playlist); break;
	case HomeMenuItem::Forward: common(CompactMenuItem::Forward); break;
	case HomeMenuItem::Chat: common(CompactMenuItem::Chat); break;
	case HomeMenuItem::Download: common(CompactMenuItem::Download); break;
	case HomeMenuItem::Profile: common(CompactMenuItem::Profile); break;
	case HomeMenuItem::CopyLink: common(CompactMenuItem::CopyLink); break;
	case HomeMenuItem::PlayNext:
		AddCompactPopupAction(menu, PlaylistText("Играть следующим"), [=] {
			EnqueueNext(track);
			controller->showToast(PlaylistText("Добавлено в очередь"));
		}, &st::menuIconAbove);
		break;
	case HomeMenuItem::Enqueue:
		AddCompactPopupAction(menu, PlaylistText("В конец очереди"), [=] {
			EnqueueLast(track);
			controller->showToast(PlaylistText("Добавлено в очередь"));
		}, &st::menuIconBelow);
		break;
	default: break;
	}
}
#endif

enum class RowMode {
	Results, Queue, Context, Home, DetailTrack, AlbumTrack,
	QueueCurrent, QueueUpcoming, QueueHistory,
};

[[nodiscard]] bool IsDetailTrackRow(RowMode mode) {
	return mode == RowMode::DetailTrack || mode == RowMode::AlbumTrack;
}

using PlayerText::MovingTitlePath;
using PlayerText::PaintMovingTitle;

[[nodiscard]] QRect ViewRect(RustPlayerView::Rect rect) {
	return { rect.x, rect.y, rect.width, rect.height };
}

class Row final : public Ui::AbstractButton {
public:
	void onStateChanged(State, StateChangeSource) override {
		if (hasScrollingTitle()) {
			updateResultTitleScroll();
		}
		if (_mode == RowMode::Home || hasScrollingTitle()) {
			_hoverFade.set(!isDisabled() && (isOver() || isDown()), [=] { update(); });
		}
		if (_mode == RowMode::Home || _grouped || _compactQueue) {
			update();
		}
	}

	Row(
		QWidget *parent,
		not_null<Window::SessionController*> controller,
		const Track &track,
		int index,
		RowMode mode = RowMode::Results,
		std::shared_ptr<std::vector<Track>> results = nullptr,
		int resultIndex = -1,
		Fn<void(Track)> open = nullptr,
		QString playlistId = {},
		bool homePlaybackControls = true,
		std::shared_ptr<const Album> album = nullptr)
	: AbstractButton(parent)
	, _track(track)
	, _duration(FormatDuration(track.durationMs))
	, _mode(mode)
	, _grouped(dynamic_cast<MusicTrackList*>(parent) != nullptr)
	, _compactQueue(dynamic_cast<CompactQueueList*>(parent) != nullptr)
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	, _fullscreenText(UsesRustPlayerView(parent))
#endif
	, _titleFont(_grouped
		? style::font(
			style::ConvertScale(16),
			st::semiboldFont->flags(),
			st::semiboldFont->family())
		: st::semiboldFont)
	, _trackNumber(mode == RowMode::AlbumTrack ? QString::number(index + 1) : QString())
	, _queueIndex(index)
	, _results(std::move(results))
	, _album(std::move(album))
	, _homePlaybackControls(homePlaybackControls)
	, _playlistId(std::move(playlistId)) {
		resize(width(), listMetric((_grouped || _compactQueue) ? kGroupedTrackHeight : kRowHeight));
		setPointerCursor(true);
		setFocusPolicy(Qt::TabFocus);
		if (mode == RowMode::Results) {
			_menuButton = new TrackMenuButton(this);
			_menuButton->setAccessibleName(QString::fromUtf8(Mokagram::Lang::Tr("Действия с треком")));
			_menuButton->setToolTip(QString::fromUtf8(Mokagram::Lang::Tr("Действия с треком")));
			connect(_menuButton, &QToolButton::clicked, this, [=] {
				auto event = QContextMenuEvent(QContextMenuEvent::Mouse, rect().center(), _menuButton->mapToGlobal(_menuButton->rect().bottomLeft()));
				showMenu(controller, resultIndex >= 0 ? resultIndex : index, &event);
			});
		}
		const auto unavailable = !CanPlayTrack(_track);
		const auto unavailableText = QString::fromUtf8(Mokagram::Lang::Tr("Недоступен для воспроизведения"));
		if (_mode != RowMode::Home && !IsDetailTrackRow(mode)
			&& _mode != RowMode::QueueCurrent && _mode != RowMode::QueueUpcoming
			&& _mode != RowMode::QueueHistory
			&& !_track.videoId.isEmpty() && _track.playbackCount > 0) {
			_playsText = QString::fromUtf8(Mokagram::Lang::Tr("%1 просл."))
				.arg(::Lang::FormatCountToShort(_track.playbackCount).string);
		}
		setAccessibleName((_trackNumber.isEmpty() ? QString() : _trackNumber + u". "_q)
			+ _track.title + u" - "_q + _track.artist
			+ (_playsText.isEmpty() ? QString() : u" · "_q + _playsText)
			+ (unavailable ? u" · "_q + unavailableText : QString()));
		if (unavailable) {
			setDisabled(true);
			setToolTip(unavailableText);
		} else if (!IsTelegramTrack(_track)) {
			_likeButton = Ui::CreateChild<TrackLikeButton>(
				this, controller, _track, _grouped || _compactQueue);
		}
		if (_compactQueue && !unavailable) {
			setToolTip(_track.title);
		}
		if (_mode != RowMode::Home) {
			_equalizerTimer.setInterval(33);
			connect(&_equalizerTimer, &QTimer::timeout, this, [=] {
				_equalizerPhase += _equalizerClock.restart() / 1000.;
				const auto layout = resultRowLayout();
				update(layout ? ViewRect(layout->art) : listLeadingRect());
			});
			SongPlaybackChanges(
			) | rpl::on_next([=] { updateAnimation(); }, lifetime());
			const auto updateMotion = [this] {
				updateAnimation();
				if (_resultTitleTimer || (hasScrollingTitle() && isOver())) {
					updateResultTitleScroll();
				}
			};
			PowerSaving::Changes(
			) | rpl::on_next(updateMotion, lifetime());
			connect(qApp, &QGuiApplication::applicationStateChanged, this, updateMotion);
		} else if (_homePlaybackControls && !unavailable) {
			SongPlaybackChanges() | rpl::on_next([=] { update(); }, lifetime());
		}
		if (_mode != RowMode::QueueUpcoming && _mode != RowMode::QueueHistory) {
			_queueSelected = showsCurrentTrack();
			QueueState().changes.events(
			) | rpl::on_next([this] {
				if (shouldRepaintOnQueueChange()) {
					updateAnimation();
					update();
				}
			}, lifetime());
		}
		LikesChanged(
		) | rpl::on_next([=] {
			update();
		}, lifetime());
		const auto playIndex = (resultIndex >= 0) ? resultIndex : index;
		const auto opensTrack = (_mode == RowMode::Home && bool(open));
		const auto play = [=] {
			if (_queueDragging) {
				return;
			}
			if (opensTrack && _homePlaybackControls
				&& HomeTrackPlayback(_track.id).current) {
				Media::Player::instance()->playPause(AudioMsgId::Type::Song);
				return;
			}
			if (_mode == RowMode::QueueCurrent) {
				Media::Player::instance()->playPause(AudioMsgId::Type::Song);
			} else if (_mode == RowMode::Queue || _mode == RowMode::QueueUpcoming) {
				PlayIndex(_queueIndex);
			} else if (_mode == RowMode::Context) {
				PlayContext(_queueIndex);
			} else if (_mode == RowMode::QueueHistory) {
				playRecent();
			} else {
				if (_mode == RowMode::Home) {
					QueueState().setCustom(false);
				}
				playResult(controller, playIndex);
			}
		};
		if (_mode == RowMode::Home && !unavailable) {
			_playButton = Ui::CreateChild<HomeCardPlayButton>(this, _track.title);
			connect(_playButton, &QToolButton::clicked, this, play);
		}
		if (opensTrack) {
			setClickedCallback([=] { open(_track); });
		} else {
			setClickedCallback(play);
		}
		paintRequest(
		) | rpl::on_next([=](QRect area) {
			paint(area);
		}, lifetime());
		events(
		) | rpl::filter([](not_null<QEvent*> e) {
			return e->type() == QEvent::ContextMenu;
		}) | rpl::on_next([=](not_null<QEvent*> e) {
			e->accept();
			if (CanPlayTrack(_track)) {
				if (_mode == RowMode::QueueCurrent) {
					const auto event = static_cast<QContextMenuEvent*>(e.get());
					ShowCurrentTrackMenu(controller,
						event->reason() == QContextMenuEvent::Keyboard
							? mapToGlobal(rect().center())
							: event->globalPos(), this);
					return;
				}
				showMenu(controller,
					resultIndex >= 0 ? resultIndex : _queueIndex,
					static_cast<QContextMenuEvent*>(e.get()));
			}
		}, lifetime());
	}

	[[nodiscard]] bool isQueueTrack(const QString &id, int index) const {
		return _track.id == id && _queueIndex == index;
	}

	[[nodiscard]] const QString &queueTrackId() const {
		return _track.id;
	}

	[[nodiscard]] QWidget *lastQueueFocusWidget() {
		return _likeButton ? static_cast<QWidget*>(_likeButton) : this;
	}

	void setQueueIndex(int index) {
		if (_queueIndex != index) {
			// Menu actions capture the position at which the menu was opened.
			_menu.reset();
			_queueIndex = index;
		}
	}

	[[nodiscard]] bool matchesQueueTrack(const Track &track, RowMode mode) const {
		const auto fields = [](const Track &t) {
			return std::tie(
				t.id, t.title, t.artist, t.videoId, t.artworkUrl, t.permalink,
				t.transcodingUrl, t.authorization, t.extension, t.durationMs,
				t.hls, t.unavailable, t.artistId, t.artistArtworkUrl, t.genre,
				t.tags, t.playbackCount, t.likesCount, t.createdAt, t.uploaderName);
		};
		return _mode == mode && fields(_track) == fields(track);
	}

	void setQueueDragging(bool dragging) {
		_queueDragging = dragging;
	}

	void setTextLinks(
			Fn<void(Track)> title,
			Fn<void(const Track&, const QString&)> artist,
			QStringView hiddenArtist = {}) {
		if (!CanPlayTrack(_track)) return;
		_titleLink = makeTextLink(_track.title, [=] { title(_track); });
		_artistNames = TrackArtistNames(_track);
		if (!hiddenArtist.isEmpty()) {
			_artistNames.removeIf([&](const QString &name) {
				return hiddenArtist.compare(name, Qt::CaseInsensitive) == 0;
			});
		}
		for (const auto &name : _artistNames) {
			_artistLinks.push_back(makeTextLink(name, [=] { artist(_track, name); }));
		}
		if (_artistLinks.size() > 1) {
			_moreArtists = makeTextLink(PlaylistText("Все исполнители"), [=] {
				_artistsMenu = base::make_unique_q<Ui::PopupMenu>(this, st::popupMenuWithIcons);
				for (const auto &name : _artistNames) {
					_artistsMenu->addAction(name, [=] { artist(_track, name); }, nullptr);
				}
				_artistsMenu->popup(_moreArtists->mapToGlobal(_moreArtists->rect().bottomLeft()));
			});
			_moreArtists->setToolTip(PlaylistText("Все исполнители"));
		}
		layoutTextLinks();
	}


private:
	void playResult(
			not_null<Window::SessionController*> controller,
			int index) const {
		if (_album) {
			BindController(controller);
			PlayAll(*_results, true, _album, index);
			return;
		}
		if (_results) {
			QueueState().results = *_results;
		}
		PlayFromResults(index);
	}

	void playRecent() const {
		auto &queue = QueueState();
		queue.album = {};
		const auto at = std::min<int>(queue.index + 1, queue.tracks.size());
		const auto next = queue.tracks.begin() + at;
		const auto existing = std::find_if(next, queue.tracks.end(),
			[&](const Track &track) { return track.id == _track.id; });
		if (existing == queue.tracks.end()) {
			queue.tracks.insert(next, _track);
		} else if (existing != next) {
			std::rotate(next, existing, existing + 1);
		}
		PlayIndex(at);
	}

	[[nodiscard]] bool shouldRepaintOnQueueChange() {
		// Home cards also derive their playback state from the active document.
		if (_mode == RowMode::Home) {
			return true;
		}
		const auto selected = showsCurrentTrack();
		return std::exchange(_queueSelected, selected) || selected;
	}

	[[nodiscard]] bool showsCurrentTrack() const {
		return _mode == RowMode::QueueCurrent
			|| (_mode != RowMode::QueueUpcoming && _mode != RowMode::QueueHistory
				&& QueueState().currentId == _track.id);
	}

protected:
	void visibleTopBottomUpdated(int top, int bottom) override {
		if (top < bottom) {
			scheduleArtworkLoad();
		}
	}
	void showEvent(QShowEvent *e) override;
	void hideEvent(QHideEvent *e) override;
	void keyPressEvent(QKeyEvent *e) override;
	void resizeEvent(QResizeEvent *e) override {
		AbstractButton::resizeEvent(e);
		if (hasScrollingTitle()) {
			updateResultTitleScroll();
		}
		layoutTextLinks();
		if (const auto layout = resultRowLayout()) {
			_menuButton->setGeometry(ViewRect(layout->menu));
			if (_likeButton) {
				_likeButton->setGeometry(ViewRect(layout->heart));
			}
		} else {
			if (_menuButton) {
				const auto side = listMetric(32);
				_menuButton->setGeometry(width() - listMetric(48), (height() - side) / 2, side, side);
			}
			if (_likeButton) {
				_likeButton->setGeometry(heartRect());
			}
		}
		if (_playButton) {
			_playButton->layoutOnCover(width());
		}
	}

private:
	[[nodiscard]] std::optional<RustPlayerView::ResultRowLayout> resultRowLayout() const {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (_mode == RowMode::Results && !_grouped && !_compactQueue && _menuButton) {
			auto layout = RustPlayerView::ResultRowLayout();
			RustPlayerView::mokagram_player_view_result_row(
				{ width(), height() },
				kArtSize,
				st::normalFont->width(_duration),
				IsTelegramTrack(_track),
				layout);
			return layout;
		}
#endif
		return std::nullopt;
	}

	[[nodiscard]] Ui::AbstractButton *makeTextLink(const QString &text, Fn<void()> action) {
		const auto button = Ui::CreateChild<Ui::AbstractButton>(this);
		button->setPointerCursor(true);
		button->setFocusPolicy(Qt::TabFocus);
		button->setAccessibleName(text);
		button->setClickedCallback(std::move(action));
		button->paintRequest() | rpl::on_next([=](QRect) {
			if (button->isOver() || button->hasFocus()) {
				auto p = QPainter(button);
				p.setPen(st::windowActiveTextFg);
				const auto y = button->height() - style::ConvertScale(2);
				p.drawLine(0, y, button->width(), y);
			}
		}, button->lifetime());
		return button;
	}

	[[nodiscard]] int listMetric(int value) const {
		return (_grouped || _compactQueue)
			? style::ConvertScale(value)
			: value;
	}

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	[[nodiscard]] RustPlayerView::CompactRow compactRowLayout() const {
		const auto subtitleHeight = (isDisabled() || !_artistNames.empty()
			|| (!IsDetailTrackRow(_mode) && !_track.artist.isEmpty()))
			? st::normalFont->height
			: 0;
		auto result = RustPlayerView::CompactRow{};
		RustPlayerView::mokagram_compact_row({ width(), height() }, {
			listMetric(36), listMetric(8), listMetric(12), st::normalFont->width(_duration),
			listMetric(32), listMetric(6), listMetric(8), listMetric(4),
			_titleFont->height, subtitleHeight,
		}, result);
		return result;
	}
#endif

	[[nodiscard]] QRect listLeadingRect() const {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (_compactQueue) {
			return ViewRect(compactRowLayout().art);
		}
#endif
		if (_compactQueue) {
			const auto side = listMetric(36);
			return QRect(listMetric(8), (height() - side) / 2, side, side);
		}
		if (_grouped) {
			const auto side = listMetric(kGroupedTrackLeadWidth);
			return QRect(listMetric(kGroupedTrackLeadingInset), (height() - side) / 2, side, side);
		}
		const auto side = listMetric(kArtSize);
		return QRect(listMetric(20), (height() - side) / 2, side, side);
	}

	[[nodiscard]] int durationRight() const {
		const auto inset = _compactQueue ? 12 : _grouped
			? (_menuButton ? kGroupedTrackMenuInset : kGroupedTrackDurationInset)
			: (_menuButton ? 72 : 24);
		return width() - listMetric(inset);
	}

	[[nodiscard]] QRect listTextRect(bool title) const {
		if (const auto layout = resultRowLayout()) {
			return ViewRect(title ? layout->title : layout->subtitle);
		}
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (_compactQueue) {
			const auto layout = compactRowLayout();
			return ViewRect(title ? layout.title : layout.subtitle);
		}
#endif
		if (_grouped || _compactQueue) {
			const auto art = listLeadingRect();
			const auto left = art.x() + art.width() + listMetric(_compactQueue ? 8 : kGroupedTrackTextGap);
			const auto right = heartRect().x() - listMetric(_compactQueue ? 4 : 8);
			const auto titleHeight = _titleFont->height;
			const auto subtitleHeight = (isDisabled() || !_artistNames.empty()
				|| (!IsDetailTrackRow(_mode) && !_track.artist.isEmpty()))
				? st::normalFont->height
				: 0;
			const auto top = (height() - titleHeight - subtitleHeight) / 2;
			return QRect(left, title ? top : top + titleHeight,
				std::max(right - left, 0), title ? titleHeight : subtitleHeight);
		}
		const auto left = listLeadingRect().right() + listMetric(16);
		const auto right = IsTelegramTrack(_track)
			? durationRight() - st::normalFont->width(_duration) - listMetric(14)
			: heartRect().left() - listMetric(12);
		return QRect(
			left,
			height() / 2 + listMetric(title ? -24 : 2),
			std::max(right - left, 0),
			listMetric(title ? 22 : 20));
	}

	void layoutTextLinks() {
		if (!_titleLink) {
			return;
		}
		auto title = listTextRect(true);
		title.setWidth(std::min(_titleFont->width(_track.title), title.width()));
		_titleLink->setGeometry(title);
		_titleLink->setVisible(!title.isEmpty());
		if (_artistLinks.empty()) {
			return;
		}
		const auto subtitle = listTextRect(false);
		const auto font = st::normalFont;
		const auto separator = font->width(u", "_q);
		auto total = -separator;
		for (const auto &name : _artistNames) {
			total += font->width(name) + separator;
		}
		const auto overflow = _moreArtists && total > subtitle.width();
		const auto moreWidth = std::min(subtitle.width(), style::ConvertScale(18));
		const auto limit = subtitle.x() + subtitle.width() - (overflow ? moreWidth + separator : 0);
		auto x = subtitle.x();
		_visibleArtistLinks = 0;
		for (auto i = 0; i != int(_artistLinks.size()); ++i) {
			const auto button = _artistLinks[i];
			const auto nameWidth = font->width(_artistNames[i]);
			const auto start = x + (i ? separator : 0);
			const auto remaining = std::max(limit - start, 0);
			const auto visible = (i == _visibleArtistLinks) && remaining > 0
				&& (i == 0 || nameWidth <= remaining);
			button->setVisible(visible);
			if (visible) {
				const auto width = std::min(nameWidth, remaining);
				button->setGeometry(start, subtitle.y(), width, subtitle.height());
				x = start + width;
				++_visibleArtistLinks;
			}
		}
		if (_moreArtists) {
			_moreArtists->setGeometry(
				x + (_visibleArtistLinks ? separator : 0),
				subtitle.y(), moreWidth, subtitle.height());
			_moreArtists->setVisible(overflow && moreWidth > 0);
		}
	}

	void drawLabel(QPainter &p, QRect rect, int flags, const QString &text) const {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (_fullscreenText) {
			PlayerText::DrawLabel(p, rect, flags, text);
			return;
		}
#endif
		p.drawText(rect, flags, text);
	}

	void paintArtistLinks(QPainter &p, const QRect &subtitle) const {
		const auto font = st::normalFont;
		const auto separator = u", "_q;
		const auto separatorWidth = font->width(separator);
		const auto more = _moreArtists && !_moreArtists->isHidden();
		for (auto i = 0; i != _visibleArtistLinks; ++i) {
			const auto rect = _artistLinks[i]->geometry();
			drawLabel(p, rect, Qt::AlignVCenter | Qt::AlignLeft,
				font->elided(_artistNames[i], rect.width()));
			if (i + 1 < _visibleArtistLinks || more) {
				drawLabel(p, QRect(rect.right() + 1, subtitle.y(), separatorWidth, subtitle.height()),
					Qt::AlignVCenter | Qt::AlignLeft, separator);
			}
		}
		if (more) {
			drawLabel(p, _moreArtists->geometry(), Qt::AlignCenter, u"…"_q);
		}
	}

	Ui::AbstractButton *_titleLink = nullptr;
	QStringList _artistNames;
	std::vector<Ui::AbstractButton*> _artistLinks;
	Ui::AbstractButton *_moreArtists = nullptr;
	int _visibleArtistLinks = 0;
	base::unique_qptr<Ui::PopupMenu> _artistsMenu;
	void updateAnimation();
	QToolButton *_menuButton = nullptr;

	[[nodiscard]] QRect heartRect() const {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (_compactQueue) {
			return ViewRect(compactRowLayout().heart);
		}
#endif
		if (_mode == RowMode::Home) {
			return HomeCardLayout(this, width(), height()).heart;
		}
		if (_grouped || _compactQueue) {
			const auto side = listMetric(_compactQueue ? 32 : kGroupedTrackActionSize);
			const auto durationColumn = _compactQueue
				? st::normalFont->width(_duration) + listMetric(6)
				: listMetric(kGroupedTrackDurationColumn);
			return QRect(durationRight() - durationColumn - side,
				(height() - side) / 2, side, side);
		}
		const auto durationWidth = st::normalFont->width(_duration);
		const auto side = listMetric(28);
		return QRect(
			durationRight() - durationWidth - listMetric(14) - side,
			(height() - side) / 2,
			side,
			side);
	}

	void showMenu(
			not_null<Window::SessionController*> controller,
			int index,
			QContextMenuEvent *event) {
		_menu = base::make_unique_q<Ui::PopupMenu>(
			this,
			st::popupMenuWithIcons);
		const auto track = _track;
		const auto add = [&](const QString &text, Fn<void()> callback, const style::icon *icon) {
			_menu->addAction(text, std::move(callback), icon);
		};
		const auto popup = [&] {
			_menu->popup(event->reason() == QContextMenuEvent::Keyboard
				? mapToGlobal(rect().center())
				: event->globalPos());
		};
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (_mode == RowMode::Home && UsesRustPlayerView(this)) {
			AppendHomeMenu({
				.kind = RustPlayerView::HomeMenuKind::TrackCard,
				.unavailable = track.unavailable,
				.playable = CanPlayTrack(track),
				.inPlaylist = !_playlistId.isEmpty(),
				.forward = !track.unavailable && CanForwardTrack(track),
				.telegram = IsTelegramTrack(track),
			}, [&](HomeMenuItem item) {
				switch (item) {
				case HomeMenuItem::Play:
					AddCompactPopupAction(_menu.get(), PlaylistText("Воспроизвести"), [=] {
						playResult(controller, index);
					}, &st::menuIconSoundOn);
					break;
				case HomeMenuItem::RemoveFromPlaylist:
					AddCompactPopupAction(_menu.get(), PlaylistText("Убрать из плейлиста"), [=] {
						RemovePlaylistTrack(_playlistId, track.id);
					}, &st::menuIconDelete);
					break;
				default:
					AppendHomeTrackAction(_menu.get(), controller, this, track, item);
					break;
				}
			});
			popup();
			return;
		}
		if (_compactQueue && _mode == RowMode::Queue && UsesRustCompactPlayerView(this)) {
			_menu->setBehavior(&CompactPopupBehavior());
			const auto addItem = [&](const char *label, Fn<void()> callback, const style::icon &icon) {
				AddCompactPopupAction(_menu.get(), PlaylistText(label), std::move(callback), &icon);
			};
			AppendCompactMenu(true, {
				.unavailable = track.unavailable,
				.telegram = IsTelegramTrack(track),
				.forward = !track.unavailable && CanForwardTrack(track),
			}, [&](CompactMenuItem item) {
				if (AppendCompactTrackMenuItem(_menu.get(), controller, track, this, item)) {
					return;
				}
				switch (item) {
				case CompactMenuItem::Play:
					addItem("Воспроизвести", [=] { PlayIndex(index); }, st::menuIconSoundOn);
					break;
				case CompactMenuItem::MoveUp:
					addItem("Выше", [=] { QueueMove(index, -1); }, st::menuIconAbove);
					break;
				case CompactMenuItem::MoveDown:
					addItem("Ниже", [=] { QueueMove(index, 1); }, st::menuIconBelow);
					break;
				case CompactMenuItem::Remove:
					addItem("Убрать из очереди", [=] { QueueRemove(index); }, st::menuIconDelete);
					break;
				default: break;
				}
			});
			popup();
			return;
		}
#endif
		if (!track.unavailable) AddRadioAction(_menu.get(), controller, track);
		add(QString::fromUtf8(Mokagram::Lang::Tr("Воспроизвести")), [=] {
			if (_mode == RowMode::Queue || _mode == RowMode::QueueUpcoming) {
				PlayIndex(index);
			} else if (_mode == RowMode::Context) {
				PlayContext(index);
			} else if (_mode == RowMode::QueueHistory) {
				playRecent();
			} else {
				playResult(controller, index);
			}
		}, &st::menuIconSoundOn);
		if (CanPlayTrack(track)) {
			add(IsLiked(track.id)
				? QString::fromUtf8(Mokagram::Lang::Tr("Убрать из избранного"))
				: QString::fromUtf8(Mokagram::Lang::Tr("В избранное")), [=] {
				ToggleTrackLike(track, controller, this);
			}, &st::menuIconFave);
			AddToPlaylistMenu(_menu.get(), controller, track);
		}
		if (!_playlistId.isEmpty()) {
			add(PlaylistText("Убрать из плейлиста"), [=] {
				RemovePlaylistTrack(_playlistId, track.id);
			}, &st::menuIconDelete);
		}
		if (_mode != RowMode::Queue && _mode != RowMode::QueueUpcoming) {
			add(QString::fromUtf8(Mokagram::Lang::Tr("Играть следующим")), [=] { EnqueueNext(track); controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr("Добавлено в очередь"))); }, &st::menuIconAbove);
			add(QString::fromUtf8(Mokagram::Lang::Tr("В конец очереди")), [=] { EnqueueLast(track); controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr("Добавлено в очередь"))); }, &st::menuIconBelow);
		} else {
			if (_mode != RowMode::QueueUpcoming || index > QueueState().index + 1) {
				add(QString::fromUtf8(Mokagram::Lang::Tr("Выше")), [=] { QueueMove(index, -1); }, &st::menuIconAbove);
			}
			add(QString::fromUtf8(Mokagram::Lang::Tr("Ниже")), [=] { QueueMove(index, 1); }, &st::menuIconBelow);
			add(QString::fromUtf8(Mokagram::Lang::Tr("Убрать из очереди")), [=] { QueueRemove(index); }, &st::menuIconDelete);
		}
		if (track.unavailable) {
			popup();
			return;
		}
		if (CanForwardTrack(track)) {
			add(QString::fromUtf8(Mokagram::Lang::Tr("Переслать")), [=] {
				ForwardTrack(controller, track);
			}, &st::menuIconForward);
		}
		if (IsTelegramTrack(track)) {
			add(QString::fromUtf8(Mokagram::Lang::Tr("Открыть сообщение")), [=] {
				if (const auto item = TrackMessage(track)) {
					controller->showPeerHistory(item->history(), {}, item->id);
				}
			}, &st::menuIconChats);
		} else {
			add(QString::fromUtf8(Mokagram::Lang::Tr("Скачать")), [=] { SaveToDisk(track); }, &st::menuIconDownload);
			add(QString::fromUtf8(Mokagram::Lang::Tr("Добавить в профиль")), [=] { AddToProfile(controller, track); }, &st::menuIconProfile);
			add(QString::fromUtf8(Mokagram::Lang::Tr("Копировать ссылку")), [=] {
				QGuiApplication::clipboard()->setText(track.permalink);
				controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr("Ссылка скопирована")));
			}, &st::menuIconLink);
		}
		popup();
	}


	bool hasScrollingTitle() const {
		return _mode == RowMode::Results || _mode == RowMode::Queue;
	}

	void updateResultTitleScroll() {
		const auto titleRect = listTextRect(true);
		const auto scroll = isVisible() && isOver() && !isDisabled()
			&& QGuiApplication::applicationState() == Qt::ApplicationActive
			&& !PowerSaving::On(PowerSaving::kAnimations)
			&& !anim::Disabled() && !titleRect.isEmpty()
			&& _titleFont->width(_track.title) > titleRect.width();
		if (scroll) {
			if (!_resultTitleTimer) {
				_resultTitleTimer = new QTimer(this);
				_resultTitleTimer->setTimerType(Qt::PreciseTimer);
				_resultTitleTimer->setInterval(8);
				connect(_resultTitleTimer, &QTimer::timeout, this, [this] {
					if (!isVisible() || visibleRegion().isEmpty()) {
						_resultTitleTimer->stop();
					} else {
						update(listTextRect(true));
					}
				});
			}
			if (!_resultTitleTimer->isActive()) {
				_resultTitleAt = crl::now()
					- (_hoverFade.value() > 0. ? _resultTitleElapsed : 0);
				_resultTitleElapsed = 0;
				_resultTitleTimer->start();
				update(titleRect);
			}
		} else if (_resultTitleTimer && _resultTitleTimer->isActive()) {
			_resultTitleElapsed = crl::now() - _resultTitleAt;
			_resultTitleTimer->stop();
			update(titleRect);
		}
	}

	void scheduleArtworkLoad() {
		if (_artworkScheduled || _artworkStarted || _mode == RowMode::AlbumTrack) {
			return;
		}
		_artworkScheduled = true;
		Ui::PostponeCall(this, [=] {
			_artworkScheduled = false;
			if (!isVisible()) {
				return;
			}
			for (auto parent = parentWidget(); parent; parent = parent->parentWidget()) {
				if (const auto scroll = qobject_cast<QScrollArea*>(parent->parentWidget());
					scroll && scroll->viewport() == parent) {
					const auto top = mapTo(parent, QPoint()).y();
					const auto margin = style::ConvertScale(kArtworkViewportMargin);
					if (top + height() <= -margin || top >= parent->height() + margin) {
						return;
					}
					break;
				}
			}
			_artworkStarted = true;
			loadArtwork();
		});
	}

	void loadArtwork() {
		if (const auto item = TrackMessage(_track)) {
			const auto document = item->media()->document();
			_media = document->createMediaView();
			if (!_media->thumbnail()) {
				document->session().downloaderTaskFinished(
				) | rpl::filter([=] {
					return _media && _media->thumbnail();
				}) | rpl::take(1) | rpl::on_next([=] { update(); }, lifetime());
				_media->thumbnailWanted(item->fullId());
			}
			update();
			LoadLocalArtwork(_track, crl::guard(this, [=](QImage image) {
				if (!image.isNull()) {
					_media = nullptr;
					_art = std::move(image);
					update();
				}
			}));
		} else if (!IsTelegramTrack(_track)) {
			LoadImage(ArtUrl(_track.artworkUrl, u"t200x200"_q), crl::guard(this, [=](QImage image) {
				_art = std::move(image);
				update();
			}));
		}
	}

	void paint(QRect area) {
		scheduleArtworkLoad();
		auto p = QPainter(this);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		p.setClipRect(area);
#endif
		auto hq = PainterHighQualityEnabler(p);
		const auto selected = showsCurrentTrack();
		if (_mode == RowMode::Home) {
			paintHome(
				p,
				selected,
				_homePlaybackControls
					? HomeTrackPlayback(_track.id)
					: HomeTrackPlaybackState());
			return;
		}
		const auto playing = selected;
		const auto over = isOver() || isDown();
		const auto grouped = _grouped || _compactQueue;
		const auto album = (_mode == RowMode::AlbumTrack);
		if (_compactQueue) {
			if (!isDisabled() && (playing || over || hasFocus())) {
				const auto gap = listMetric(2);
				PaintHomeSurface(this, p, rect().adjusted(0, gap, 0, -gap), isOver() ? 1. : 0., isDown(), hasFocus(),
					playing, st::windowBgActive->c);
			}
		} else if (_grouped) {
			PaintTrackListState(p, *this, playing);
		} else {
			const auto inset = listMetric(8);
			const auto verticalInset = listMetric(4);
			const auto bounds = rect().marginsRemoved({
				inset, verticalInset, inset, verticalInset });
			const auto highlight = playing ? 1. : hasScrollingTitle()
				? _hoverFade.value()
				: over ? 1. : 0.;
			if (!isDisabled() && highlight > 0.) {
				p.setPen(Qt::NoPen);
				auto color = (!Appearance::UseMaterial3() && isDown())
					? st::windowBgRipple->c
					: st::windowBgOver->c;
				color.setAlphaF(color.alphaF() * highlight);
				p.setBrush(color);
				const auto radius = MusicControlRadius(listMetric(12));
				PaintMusicRoundedRect(this, p, bounds, radius);
			}
			if (hasFocus()) {
				p.setPen(QPen(st::windowActiveTextFg->c, listMetric(2)));
				p.setBrush(Qt::NoBrush);
				const auto radius = MusicControlRadius(listMetric(8));
				PaintMusicRoundedRect(this, p, bounds, radius);
			}
		}
		const auto layout = resultRowLayout();
		const auto art = layout ? ViewRect(layout->art) : listLeadingRect();
		if (_media) {
			if (const auto image = _media->thumbnail()) {
				_art = image->original();
			} else if (const auto image = _media->thumbnailInline()) {
				_art = image->original();
			}
		}
		auto path = QPainterPath();
		if (!album) {
			const auto radius = MusicControlRadius(listMetric(8));
			path.addRoundedRect(art, radius, radius);
		}
		if (album) {
			if (!playing) {
				p.setFont(st::normalFont);
				p.setPen(MusicSecondaryColor());
				DrawMusicLabel(this, p, art, Qt::AlignCenter, _trackNumber);
			}
		} else if (!_art.isNull()) {
			p.save();
			p.setClipPath(path, Qt::IntersectClip);
			const auto ratio = devicePixelRatioF();
			const auto pixels = art.size() * ratio;
			if (_scaledArtKey != _art.cacheKey()
				|| _scaledArt.size() != pixels
				|| _scaledArt.devicePixelRatio() != ratio) {
				_scaledArt = _art.scaled(
					pixels, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
				_scaledArt.setDevicePixelRatio(ratio);
				_scaledArtKey = _art.cacheKey();
			}
			PaintMusicCover(this, p, art, _scaledArt, MusicControlRadius(listMetric(8)), Qt::transparent);
			if (playing) {
				p.fillRect(art, QColor(0, 0, 0, 120));
			}
			p.restore();
		} else {
			p.setPen(Qt::NoPen);
			p.setBrush(grouped ? st::boxBg : st::windowBgOver);
			if (_compactQueue) {
				PaintMusicRoundedRect(this, p, art, MusicControlRadius(listMetric(8)));
			} else {
				p.drawPath(path);
			}
		}
		if (playing) {
			// Три столбика «играет».
			p.setPen(Qt::NoPen);
			p.setBrush(album ? st::windowActiveTextFg->c : QColor(Qt::white));
			const auto scale = [&](int value) { return grouped ? listMetric(value) : value; };
			const auto base = art.center().y() + scale(9);
			const auto left = art.center().x() - scale(10);
			const auto step = scale(8);
			const auto barWidth = scale(4);
			const auto radius = scale(2);
			double heights[3] = {};
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (_compactQueue) {
				RustPlayerView::mokagram_compact_equalizer(_equalizerPhase, barWidth, heights);
			} else
#endif
			{
				const auto heightScale = barWidth / 4.;
				for (auto i = 0; i != 3; ++i) {
					const auto wave = std::sin(_equalizerPhase * (5. + i) + i * 2.1);
					heights[i] = (6. + 7. * (wave + 1.)) * heightScale;
				}
			}
			for (auto i = 0; i != 3; ++i) {
				const auto barHeight = heights[i];
				PaintMusicRoundedRect(this, p, QRectF(
					left + i * step, base - barHeight, barWidth, barHeight), radius);
			}
		}
		if (art.contains(area)) {
			return;
		}
		const auto durationWidth = layout
			? layout->duration.width
			: st::normalFont->width(_duration);
		p.setFont(st::normalFont);
		const auto secondary = MusicSecondaryColor();
		p.setPen(secondary);
		const auto durationRect = layout ? ViewRect(layout->duration)
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			: _compactQueue ? ViewRect(compactRowLayout().duration)
#endif
			: QRect(durationRight() - durationWidth, 0, durationWidth, height());
		drawLabel(p, durationRect, Qt::AlignVCenter | Qt::AlignRight, _duration);
		const auto titleRect = layout ? ViewRect(layout->title) : listTextRect(true);
		auto subtitleRect = layout ? ViewRect(layout->subtitle) : listTextRect(false);
		p.setFont(_titleFont);
		p.setPen((grouped && isDisabled()) ? secondary
			: (playing && (!Appearance::UseMaterial3()
				|| (!grouped && _mode != RowMode::QueueCurrent && !IsLightMusicTheme())))
			? st::windowActiveTextFg->c
			: st::windowFg->c);
		const auto moving = _resultTitleTimer && _resultTitleTimer->isActive();
		const auto titleBlend = (moving || _resultTitleElapsed > 0)
			? _hoverFade.value()
			: 0.;
		if (titleBlend > 0.) {
			p.save();
			p.setOpacity(p.opacity() * titleBlend);
			const auto elapsed = moving ? crl::now() - _resultTitleAt : _resultTitleElapsed;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (!_fullscreenText || !PlayerText::DrawScrollingLabel(p, titleRect, _track.title, elapsed))
#endif
			{
				PaintMovingTitle(p, titleRect, _track.title, p.font(), elapsed,
					devicePixelRatioF(), _resultTitlePath);
			}
			p.restore();
		}
		if (titleBlend < 1.) {
			p.save();
			p.setOpacity(p.opacity() * (1. - titleBlend));
			drawLabel(p, titleRect, Qt::AlignVCenter | Qt::AlignLeft,
				_titleFont->elided(_track.title, titleRect.width()));
			p.restore();
		}
		p.setFont(st::normalFont);
		p.setPen(secondary);
		if ((IsDetailTrackRow(_mode) && !isDisabled()) || (_moreArtists && CanPlayTrack(_track))) {
			if (!subtitleRect.isEmpty()) {
				paintArtistLinks(p, subtitleRect);
			}
			return;
		}
		const auto item = TrackMessage(_track);
		const auto subtitle = !CanPlayTrack(_track)
			? (IsDetailTrackRow(_mode) ? QString() : _track.artist + u" · "_q)
				+ QString::fromUtf8(Mokagram::Lang::Tr("Недоступен для воспроизведения"))
			: item
			? _track.artist + u" · "_q + item->history()->peer->name()
			: _artistNames.value(0, _track.artist);
		if (!_playsText.isEmpty()) {
			const auto countWidth = st::normalFont->width(_playsText);
			if (countWidth <= subtitleRect.width()) {
				drawLabel(p, subtitleRect, Qt::AlignVCenter | Qt::AlignRight, _playsText);
				subtitleRect.setWidth(std::max(0, subtitleRect.width() - countWidth - style::ConvertScale(8)));
			}
		}
		drawLabel(p,
			subtitleRect,
			Qt::AlignVCenter | Qt::AlignLeft,
			st::normalFont->elided(subtitle, subtitleRect.width()));
	}

	void paintHome(
			QPainter &p,
			bool selected,
			HomeTrackPlaybackState playback) {
		const auto layout = HomeCardLayout(this, width(), height(), false, _likeButton != nullptr);
		const auto current = selected || playback.current;
		const auto disabled = isDisabled();
		PaintHomeSurface(this, p, rect(), disabled ? 0. : _hoverFade.value(),
			!disabled && isDown(), !disabled && hasFocus(), current);
		if (disabled) {
			p.setOpacity(.38);
		}
		if (_media) {
			if (const auto image = _media->thumbnail()) {
				_art = image->original();
			} else if (const auto image = _media->thumbnailInline()) {
				_art = image->original();
			}
		}
		PaintHomeCover(this, p, layout.artwork, _art);
		if (_playButton) {
			_playButton->setPresentation(
				{ current, _homePlaybackControls && playback.playing },
				(hasFocus() || playback.current) ? 1. : _hoverFade.value());
		}
		p.setFont(st::semiboldFont);
		p.setPen(st::windowFg);
		drawLabel(p, layout.title,
			Qt::AlignVCenter | Qt::AlignLeft,
			st::semiboldFont->elided(_track.title, layout.title.width()));
		p.setFont(st::normalFont);
		p.setPen(MusicSecondaryColor());
		drawLabel(p, layout.subtitle,
			Qt::AlignVCenter | Qt::AlignLeft,
			st::normalFont->elided(_track.artist, layout.subtitle.width()));

	}

	QTimer *_resultTitleTimer = nullptr;
	crl::time _resultTitleAt = 0;
	crl::time _resultTitleElapsed = 0;
	MovingTitlePath _resultTitlePath;
	QTimer _equalizerTimer;
	QElapsedTimer _equalizerClock;
	double _equalizerPhase = 0.;
	Track _track;
	const QString _duration;
	QString _playsText;
	RowMode _mode;
	const bool _grouped;
	const bool _compactQueue;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	const bool _fullscreenText;
#endif
	style::font _titleFont;
	QString _trackNumber;
	int _queueIndex;
	bool _queueSelected = false;
	bool _queueDragging = false;
	std::shared_ptr<std::vector<Track>> _results;
	std::shared_ptr<const Album> _album;
	bool _homePlaybackControls = true;
	TrackLikeButton *_likeButton = nullptr;
	HomeCardPlayButton *_playButton = nullptr;
	QImage _art;
	QImage _scaledArt;
	qint64 _scaledArtKey = 0;
	bool _artworkScheduled = false;
	bool _artworkStarted = false;
	std::shared_ptr<Data::DocumentMedia> _media;
	base::unique_qptr<Ui::PopupMenu> _menu;
	QString _playlistId;
	Ui::Animations::Simple _likeAnimation;

	HoverFade _hoverFade;

};

class HomeSectionHeader final : public Ui::AbstractButton {
public:
	HomeSectionHeader(
		QWidget *parent,
		QString title,
		Fn<void()> action,
		bool create = false)
	: AbstractButton(parent)
	, _title(std::move(title))
	, _create(create) {
		resize(width(), style::ConvertScale(56));
		setPointerCursor(true);
		setFocusPolicy(Qt::TabFocus);
		setAccessibleName(_create ? _title
			: PlaylistText("Назад") + u": "_q + _title);
		setClickedCallback(std::move(action));
		paintRequest() | rpl::on_next([=](QRect) {
			auto p = QPainter(this);
			const auto s = [](int v) { return style::ConvertScale(v); };
			auto font = st::semiboldFont->f;
			font.setPixelSize(s(20));
			p.setFont(font);
			auto label = QRect();
			auto focus = QRect();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (UsesRustPlayerView(this)) {
				auto layout = RustPlayerView::HomeSectionHeaderLayout{};
				RustPlayerView::mokagram_home_section_header_layout(
					{ width(), height() }, s(12), s(140), s(2), layout);
				label = ViewRect(layout.label);
				focus = ViewRect(layout.focus);
			} else
#endif
			{
				label = QRect(s(12), 0, std::max(width() - s(140), 0), height());
				focus = rect().adjusted(s(2), s(2), -s(2), -s(2));
			}
			if (hasFocus()) {
				p.setPen(QPen(st::windowActiveTextFg->c, s(2)));
				p.setBrush(Qt::NoBrush);
				PaintMusicRoundedRect(this, p, focus, s(6));
			}
			p.setPen(st::windowFg);
			const auto title = (_create ? u"+  "_q : u"‹  "_q) + _title;
			p.save();
			const auto scale = 1. - 0.03 * _press.value(_pressed ? 1. : 0.);
			p.translate(label.x(), height() / 2.);
			p.scale(scale, scale);
			p.translate(-label.x(), -height() / 2.);
			DrawMusicLabel(this, p, label,
				Qt::AlignVCenter | Qt::AlignLeft,
				QFontMetrics(font).elidedText(title, Qt::ElideRight, label.width()));
			p.restore();
		}, lifetime());
	}

protected:
	void mousePressEvent(QMouseEvent *event) override {
		_pointerPress = true;
		AbstractButton::mousePressEvent(event);
	}
	void mouseReleaseEvent(QMouseEvent *event) override {
		_pointerPress = false;
		AbstractButton::mouseReleaseEvent(event);
	}
	void onStateChanged(State was, StateChangeSource source) override {
		AbstractButton::onStateChanged(was, source);
		const auto downChanged = bool((was ^ state()) & StateFlag::Down);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustPlayerView(this)) {
			using Press = RustPlayerView::HomeSectionPress;
			const auto next = RustPlayerView::mokagram_home_section_press(
				downChanged, isDown(), _pointerPress, _pressed);
			if (next != Press::Keep) {
				animatePress(next == Press::Press);
			}
			return;
		}
#endif
		const auto pressed = isDown() && _pointerPress;
		if (downChanged && pressed != _pressed) {
			animatePress(pressed);
		}
	}

private:
	void animatePress(bool pressed) {
		const auto from = _press.value(_pressed ? 1. : 0.);
		_pressed = pressed;
		if (anim::Disabled() || PowerSaving::On(PowerSaving::kAnimations)) {
			_press.stop();
			update();
		} else {
			_press.start([=] { update(); }, from, pressed ? 1. : 0., 140, anim::easeOutQuint);
		}
	}

	QString _title;
	bool _create = false;
	bool _pointerPress = false;
	bool _pressed = false;
	Ui::Animations::Simple _press;

};

class HomeTonalControl : public Ui::AbstractButton {
public:
	explicit HomeTonalControl(QWidget *parent) : AbstractButton(parent) {
		setPointerCursor(true);
		setFocusPolicy(Qt::TabFocus);
	}

protected:
	void onStateChanged(State, StateChangeSource) override {
		update();
	}
};

constexpr auto kHomeShelfActionInset = 16;

class HomeShelfAction final : public HomeTonalControl {
public:
	HomeShelfAction(
		QWidget *parent,
		QString label,
		const QString &section,
		Fn<void()> callback)
	: HomeTonalControl(parent)
	, _label(std::move(label)) {
		setAccessibleName(_label + u": "_q + section);
		setClickedCallback(std::move(callback));
		setNaturalWidth(st::semiboldFont->width(_label)
			+ 2 * style::ConvertScale(kHomeShelfActionInset));
		resize(naturalWidth(), style::ConvertScale(40));
	}

protected:
	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		const auto material = Appearance::UseMaterial3();
		const auto stroke = style::ConvertScale(2);
		const auto labelInset = style::ConvertScale(kHomeShelfActionInset);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustPlayerView(this)) {
			using Fill = RustPlayerView::HomeChipFill;
			auto paint = RustPlayerView::HomeShelfActionPaint{};
			RustPlayerView::mokagram_home_shelf_action_paint(
				{ width(), height() }, labelInset, stroke, material,
				isOver(), isDown(), hasFocus(), paint);
			if (paint.legacyFill != Fill::Surface || paint.focusRing) {
				auto color = paint.legacyFill == Fill::Ripple
					? st::windowBgRipple->c
					: st::windowBgOver->c;
				if (material) {
					color = st::windowFg->c;
					color.setAlphaF(paint.materialAlpha);
				}
				paintSurface(p, stroke, paint.shapeInset, paint.focusRing,
					paint.legacyFill != Fill::Surface, color);
			}
			paintLabel(p, ViewRect(paint.label), paint.emphasizeLabel);
			return;
		}
#endif
		const auto hovered = isOver() || isDown();
		const auto focused = hasFocus();
		if (hovered || focused) {
			auto color = isDown() ? st::windowBgRipple->c : st::windowBgOver->c;
			if (material) {
				color = st::windowFg->c;
				color.setAlphaF(isDown() ? .12 : .08);
			}
			paintSurface(p, stroke, focused ? stroke / 2. : 0., focused, hovered, color);
		}
		paintLabel(p, rect().adjusted(labelInset, 0, -labelInset, 0), !material);
	}

private:
	void paintSurface(
			QPainter &p,
			int stroke,
			double inset,
			bool focused,
			bool filled,
			QColor color) {
		auto hq = PainterHighQualityEnabler(p);
		const auto shape = QRectF(rect()).adjusted(inset, inset, -inset, -inset);
		p.setBrush(filled ? QBrush(color) : QBrush(Qt::NoBrush));
		p.setPen(focused ? QPen(st::windowActiveTextFg->c, stroke) : QPen(Qt::NoPen));
		const auto radius = MusicControlRadius(shape.height() / 2.);
		PaintMusicRoundedRect(this, p, shape, radius);
	}

	void paintLabel(QPainter &p, QRect content, bool emphasize) {
		if (!content.isEmpty()) {
			const auto font = st::semiboldFont;
			p.setFont(font);
			p.setPen(emphasize ? st::windowActiveTextFg : st::windowFg);
			DrawMusicLabel(this, p, content, Qt::AlignCenter, font->elided(_label, content.width()));
		}
	}

	QString _label;
};

class HomeShelfHeader final : public Ui::RpWidget {
public:
	HomeShelfHeader(
		QWidget *parent,
		QString title,
		Fn<void()> open = nullptr,
		QString action = PlaylistText("Показать все"))
	: RpWidget(parent)
	, _title(std::move(title)) {
		resize(width(), style::ConvertScale(56));
		if (open) {
			_action = Ui::CreateChild<HomeShelfAction>(
				this, std::move(action), _title, std::move(open));
		}
	}

protected:
	int resizeGetHeight(int newWidth) override {
		if (_action) {
			_action->setGeometry(shelfRects(newWidth).second);
		}
		return style::ConvertScale(56);
	}

	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto title = shelfRects(width()).first;
		auto font = st::semiboldFont->f;
		font.setPixelSize(s(20));
		p.setFont(font);
		p.setPen(st::windowFg);
		DrawMusicLabel(this, p, title, Qt::AlignVCenter | Qt::AlignLeft,
			QFontMetrics(font).elidedText(_title, Qt::ElideRight, title.width()));
	}

private:
	[[nodiscard]] std::pair<QRect, QRect> shelfRects(int width) const {
		const auto side = style::ConvertScale(BoxParts::kOuterSide);
		const auto gap = style::ConvertScale(8);
		const auto available = std::max(width - 2 * side, 0);
		const auto natural = _action ? _action->naturalWidth() : 0;
		const auto actionHeight = _action ? _action->height() : 0;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustPlayerView(this)) {
			auto layout = RustPlayerView::HomeShelfHeader{};
			RustPlayerView::mokagram_home_shelf_header(
				{ width, height() }, side, gap, { natural, actionHeight },
				_action != nullptr, layout);
			return { ViewRect(layout.title), ViewRect(layout.action) };
		}
#endif
		const auto actionWidth = std::min(available, natural);
		const auto action = QRect(width - side - actionWidth, gap, actionWidth, actionHeight);
		const auto right = _action ? action.left() - gap : width - side;
		return { QRect(side, 0, std::max(right - side, 0), height()), action };
	}

	QString _title;
	Ui::AbstractButton *_action = nullptr;
};

class PlaylistCover final : public Ui::RpWidget {
public:
	PlaylistCover(QWidget *parent, const std::vector<Track> &tracks) : RpWidget(parent) {
		setAttribute(Qt::WA_TransparentForMouseEvents);
		for (const auto &track : tracks) {
			if (track.artworkUrl.isEmpty()) continue;
			const auto url = ArtUrl(track.artworkUrl, u"t200x200"_q);
			if (std::find(_urls.begin(), _urls.end(), url) != _urls.end()) continue;
			const auto index = int(_urls.size());
			_urls.push_back(url);
			LoadImage(url, crl::guard(this, [=](QImage image) {
				_art[index] = std::move(image);
				if (!_art[index].isNull() && isVisible() && !anim::Disabled()
					&& !PowerSaving::On(PowerSaving::kAnimations)) {
					_artFade[index].start([=] { update(); }, 0., 1., 220, anim::easeOutCubic);
				}
				update();
			}));
			if (_urls.size() == _art.size()) break;
		}
	}

protected:
	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		const auto hq = PainterHighQualityEnabler(p);
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto cover = rect();
		const auto side = cover.width();
		auto path = QPainterPath();
		const auto coverRadius = MusicControlRadius(s(9));
		path.addRoundedRect(cover, coverRadius, coverRadius);
		p.save();
		p.setClipPath(path);
		const auto material = Appearance::UseMaterial3();
		p.fillRect(cover, material ? QColor(49, 57, 70) : st::windowBgOver->c);
		if (_urls.empty()) {
			p.setPen(material ? QColor(181, 199, 221) : st::windowSubTextFg->c);
			auto font = st::semiboldFont->f;
			font.setPixelSize(s(30));
			p.setFont(font);
			DrawMusicLabel(this, p, cover, Qt::AlignCenter, QString::fromUtf8("♫"));
		} else {
			const auto count = (_urls.size() == 1) ? 1 : 4;
			for (auto i = 0; i != count; ++i) {
				const auto &image = _art[i % _urls.size()];
				const auto x = count == 1 ? 0 : i % 2;
				const auto y = count == 1 ? 0 : i / 2;
				const auto cell = count == 1 ? cover : QRect(
					cover.x() + x * (side / 2), cover.y() + y * (side / 2),
					x ? side - side / 2 : side / 2, y ? side - side / 2 : side / 2);
				p.fillRect(cell, material
					? ((i % 2) ? QColor(57, 65, 79) : QColor(68, 78, 94))
					: ((i % 2) ? st::windowBgRipple->c : st::windowBgOver->c));
				if (!image.isNull()) {
					p.save();
					p.setOpacity((anim::Disabled() || PowerSaving::On(PowerSaving::kAnimations))
						? 1. : _artFade[i % _urls.size()].value(1.));
					const auto dimension = std::min(image.width(), image.height());
					const auto source = QRect((image.width() - dimension) / 2,
						(image.height() - dimension) / 2, dimension, dimension);
					p.drawImage(cell, image, source);
					p.restore();
				}
			}
		}
		p.restore();
	}

private:
	std::vector<QString> _urls;
	std::array<QImage, 4> _art;
	std::array<Ui::Animations::Simple, 4> _artFade;
};

class SearchSuggestionRow final : public Ui::RpWidget {
public:
	struct Item {
		QString label;
		Fn<void()> choose;
		QPixmap cover;
		PeerData *peer = nullptr;
	};

	SearchSuggestionRow(QWidget *parent, std::vector<Item> items, bool centered)
	: RpWidget(parent)
	, _centered(centered) {
		const auto s = [](int v) { return style::ConvertScale(v); };
		for (auto &item : items) {
			const auto button = Ui::CreateChild<QToolButton>(this);
			button->setCursor(Qt::PointingHandCursor);
			button->setFocusPolicy(Qt::StrongFocus);
			button->setFont(st::semiboldFont->f);
			button->setAccessibleName(item.label);
			button->setToolTip(item.label);
			button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
			button->setIconSize(QSize(s(28), s(28)));
			if (item.peer) {
				Data::PeerUserpicImageValue(item.peer, s(28) * style::DevicePixelRatio()
				) | rpl::on_next([=](const QImage &image) {
					button->setIcon(QIcon(QPixmap::fromImage(image)));
				}, lifetime());
			} else if (!item.cover.isNull()) {
				const auto side = s(24);
				const auto ratio = style::DevicePixelRatio();
				const auto size = QSize(side, side);
				const auto sourceSide = std::min(item.cover.width(), item.cover.height());
				const auto source = QRect(
					(item.cover.width() - sourceSide) / 2,
					(item.cover.height() - sourceSide) / 2,
					sourceSide,
					sourceSide);
				auto thumbnail = QPixmap(size * ratio);
				thumbnail.setDevicePixelRatio(ratio);
				thumbnail.fill(Qt::transparent);
				{
					auto p = QPainter(&thumbnail);
					const auto hq = PainterHighQualityEnabler(p);
					const auto target = QRect(QPoint(), size);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
					PaintViewCover(p, target, item.cover.toImage().copy(source), s(6));
#else
					auto clip = QPainterPath();
					clip.addRoundedRect(target, s(6), s(6));
					p.setClipPath(clip);
					p.setRenderHint(QPainter::SmoothPixmapTransform);
					p.drawPixmap(target, item.cover, source);
#endif
				}
				button->setIconSize(size);
				button->setIcon(QIcon(thumbnail));
				button->setStyleSheet(u"QToolButton { padding: 0 %1px; }"_q.arg(s(8)));
			}
			connect(button, &QToolButton::clicked, this, std::move(item.choose), Qt::QueuedConnection);
			_items.push_back({ button, std::move(item.label), item.peer || !item.cover.isNull() });
		}
		const auto updateColors = [=] {
			setStyleSheet(u"QToolButton {background:%1; color:%2; border:%3px solid transparent; border-radius:%4px;} QToolButton:hover,QToolButton:pressed {background:%5;} QToolButton:focus {border-color:%6;}"_q
				.arg(MusicCardColor().name(), st::windowFg->c.name())
				.arg(s(1)).arg(int(MusicControlRadius(s(20))))
				.arg(st::windowBgOver->c.name(), st::windowActiveTextFg->c.name()));
		};
		updateColors();
		style::PaletteChanged() | rpl::on_next(updateColors, lifetime());
	}

protected:
	int resizeGetHeight(int width) override {
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto height = s(40);
		const auto gap = s(8);
		auto x = 0, y = 0;
		auto first = size_t(0);
		const auto finishLine = [&](size_t end) {
			const auto offset = _centered ? (width - x + gap) / 2 : 0;
			for (auto i = first; i != end; ++i) {
				const auto button = _items[i].button;
				const auto left = _items[i].left + offset;
				button->move(rtl() ? width - left - button->width() : left, y);
			}
			first = end;
		};
		for (auto i = size_t(0); i != _items.size(); ++i) {
			auto &[button, label, art, left] = _items[i];
			const auto padding = s(24) + (art ? s(36) : 0);
			const auto w = std::min(width, st::semiboldFont->width(label) + padding);
			if (x && x + w > width) {
				finishLine(i);
				x = 0;
				y += height + gap;
			}
			button->resize(w, height);
			button->setText(st::semiboldFont->elided(label, std::max(0, w - padding))
				.replace(u'&', u"&&"_q));
			left = x;
			x += w + gap;
		}
		finishLine(_items.size());
		return y + height;
	}

private:
	struct Chip {
		QToolButton *button;
		QString label;
		bool art;
		int left = 0;
	};
	std::vector<Chip> _items;
	bool _centered = false;
};

class PlaylistRow final : public Ui::AbstractButton {
public:
	void onStateChanged(State was, StateChangeSource source) override {
		const auto active = isOver() || isDown();
		if (active == _hoverTarget) return;
		const auto from = _hover.value(_hoverTarget ? 1. : 0.);
		_hoverTarget = active;
		if (anim::Disabled() || PowerSaving::On(PowerSaving::kAnimations)) {
			_hover.stop();
			update();
		} else {
			_hover.start([=] { update(); }, from, active ? 1. : 0., 160, anim::easeOutCubic);
		}
	}
	PlaylistRow(
		QWidget *parent,
		not_null<Window::SessionController*> controller,
		Playlist playlist,
		bool selected,
		Fn<void(QString)> open)
	: AbstractButton(parent)
	, _controller(controller)
	, _playlist(std::move(playlist))
	, _selected(selected) {
		const auto s = [](int v) { return style::ConvertScale(v); };
		resize(width(), s(76));
		setPointerCursor(true);
		setFocusPolicy(Qt::TabFocus);
		setAccessibleName(_playlist.name);
		setClickedCallback([=] { open(_playlist.id); });
		_menuButton = new TrackMenuButton(this);
		_menuButton->setAccessibleName(PlaylistText("Действия с плейлистом"));
		_menuButton->setToolTip(PlaylistText("Действия с плейлистом"));
		_menuButton->setVisible(!_playlist.remote);
		connect(_menuButton, &QToolButton::clicked, this, [=] {
			showMenu(_menuButton->mapToGlobal(_menuButton->rect().bottomLeft()));
		});
		_cover = Ui::CreateChild<PlaylistCover>(this, _playlist.tracks);
		paintRequest() | rpl::on_next([=](QRect) { paint(); }, lifetime());
	}
protected:
	void resizeEvent(QResizeEvent *event) override {
		AbstractButton::resizeEvent(event);
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto side = s(54);
		_cover->setGeometry(s(16), (height() - side) / 2, side, side);
		_menuButton->setGeometry(width() - s(54), (height() - s(32)) / 2, s(32), s(32));
	}
	void contextMenuEvent(QContextMenuEvent *event) override {
		if (_playlist.remote) {
			event->accept();
			return;
		}
		showMenu(event->reason() == QContextMenuEvent::Keyboard
			? mapToGlobal(rect().center()) : event->globalPos());
		event->accept();
	}
	void keyPressEvent(QKeyEvent *event) override {
		if (_playlist.remote) {
			AbstractButton::keyPressEvent(event);
			return;
		}
		if (event->key() == Qt::Key_Menu
			|| (event->key() == Qt::Key_F10 && event->modifiers() == Qt::ShiftModifier)) {
			showMenu(mapToGlobal(rect().center()));
			event->accept();
		} else {
			AbstractButton::keyPressEvent(event);
		}
	}
private:
	void paint() {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto card = rect().adjusted(s(8), s(4), -s(8), -s(4));
		const auto hover = (anim::Disabled() || PowerSaving::On(PowerSaving::kAnimations))
			? (isOver() || isDown() ? 1. : 0.)
			: _hover.value(isOver() || isDown() ? 1. : 0.);
		const auto radius = MusicControlRadius(s(12));
		if (_selected || hover > 0.) {
			p.save();
			p.setOpacity(_selected ? 1. : hover);
			p.setPen(Qt::NoPen);
			p.setBrush(st::windowBgOver);
			PaintMusicRoundedRect(this, p, card, radius);
			p.restore();
		}
		if (hasFocus()) {
			p.setPen(QPen(st::windowActiveTextFg->c, s(2)));
			p.setBrush(Qt::NoBrush);
			PaintMusicRoundedRect(this, p, card.adjusted(s(1), s(1), -s(1), -s(1)), radius);
		}
		const auto left = _cover->geometry().right() + s(18);
		const auto textWidth = std::max(width() - left - s(70), 0);
		p.setFont(st::semiboldFont);
		p.setPen(st::windowFg);
		DrawMusicLabel(this, p, QRect(left, height() / 2 - s(21), textWidth, s(23)), Qt::AlignVCenter,
			p.fontMetrics().elidedText(_playlist.name, Qt::ElideRight, textWidth));
		p.setFont(st::normalFont);
		p.setPen(st::windowSubTextFg);
		DrawMusicLabel(this, p, QRect(left, height() / 2 + s(3), textWidth, s(20)), Qt::AlignVCenter,
			PlaylistText("Треков: %1").arg(int(_playlist.tracks.size())));
	}
	void showMenu(QPoint position) {
		_menu = base::make_unique_q<Ui::PopupMenu>(this, st::popupMenuWithIcons);
		const auto id = _playlist.id;
		const auto controller = _controller;
		const auto name = _playlist.name;
		_menu->addAction(PlaylistText("Переименовать"), [=] {
			PlaylistNameBox(controller, PlaylistText("Переименовать плейлист"), name, [=](QString value) {
				RenamePlaylist(id, value);
			});
		}, &st::menuIconEdit);
		_menu->addAction(PlaylistText("Удалить плейлист"), [=] {
			controller->show(Ui::MakeConfirmBox({
				.text = TextWithEntities{ PlaylistText("Удалить плейлист «%1»?").arg(name) },
				.confirmed = [=](Fn<void()> close) { close(); DeletePlaylist(id); },
				.confirmText = PlaylistText("Удалить"),
				.cancelText = PlaylistText("Отмена"),
				.title = rpl::single(PlaylistText("Удалить плейлист")),
			}));
		}, &st::menuIconDelete);
		_menu->popup(position);
	}
	const not_null<Window::SessionController*> _controller;
	Playlist _playlist;
	bool _selected = false;
	PlaylistCover *_cover = nullptr;
	Ui::Animations::Simple _hover;
	bool _hoverTarget = false;
	QToolButton *_menuButton = nullptr;
	base::unique_qptr<Ui::PopupMenu> _menu;
};

void Row::updateAnimation() {
	if (_mode == RowMode::Home) {
		return;
	}
	const auto eligible = isVisible()
		&& QGuiApplication::applicationState() == Qt::ApplicationActive
		&& showsCurrentTrack()
		&& !PowerSaving::On(PowerSaving::kAnimations);
	if (!eligible) {
		_equalizerTimer.stop();
		return;
	}
	const auto state = Media::Player::instance()->getState(AudioMsgId::Type::Song);
	const auto animate = (_mode == RowMode::QueueCurrent || UsesQueue(state.id))
		&& (state.state == Media::Player::State::Playing
			|| state.state == Media::Player::State::Starting
			|| state.state == Media::Player::State::Resuming);
	if (animate && !_equalizerTimer.isActive()) {
		_equalizerClock.start();
		_equalizerTimer.start();
	} else if (!animate) {
		_equalizerTimer.stop();
	}
}

void Row::keyPressEvent(QKeyEvent *e) {
	const auto nativeContext = (e->key() == Qt::Key_Menu
		|| (e->key() == Qt::Key_F10 && e->modifiers() == Qt::ShiftModifier));
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	const auto context = UsesRustCompactPlayerView(this)
		? CompactContextActionFor(e) == RustPlayerView::CompactContextAction::Center
		: nativeContext;
#else
	const auto context = nativeContext;
#endif
	if (context) {
		auto event = QContextMenuEvent(
			QContextMenuEvent::Keyboard,
			rect().center(),
			mapToGlobal(rect().center()));
		QCoreApplication::sendEvent(this, &event);
		e->accept();
	} else {
		AbstractButton::keyPressEvent(e);
	}
}

void Row::showEvent(QShowEvent *e) {
	AbstractButton::showEvent(e);
	updateAnimation();
}

void Row::hideEvent(QHideEvent *e) {
	_equalizerTimer.stop();
	AbstractButton::hideEvent(e);
}

// Альбом в результатах поиска: обложка, название, исполнитель и число треков.
class AlbumRow final : public Ui::AbstractButton {
public:
	AlbumRow(QWidget *parent, not_null<Window::SessionController*> controller, const Album &album, Fn<void()> open)
	: AbstractButton(parent)
	, _album(album) {
		resize(width(), kRowHeight);
		setPointerCursor(true);
		setFocusPolicy(Qt::TabFocus);
		setAccessibleName(QString::fromUtf8(Mokagram::Lang::Tr("Альбом"))
			+ u": "_q + _album.title + u" - "_q + _album.artist);
		setClickedCallback(std::move(open));
		InstallAlbumContextMenu(this, controller, album);
		LoadImage(ArtUrl(album.artworkUrl, u"t200x200"_q), crl::guard(this, [=](QImage image) {
			_art = std::move(image);
			update();
		}));
		paintRequest(
		) | rpl::on_next([=](QRect) {
			paint();
		}, lifetime());
	}

private:
	void paint() {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		if (isOver() || isDown()) {
			p.setPen(Qt::NoPen);
			p.setBrush(st::windowBgOver);
			const auto radius = MusicControlRadius(12);
			PaintMusicRoundedRect(this, p, rect().marginsRemoved({ 8, 4, 8, 4 }), radius);
		}
		if (hasFocus()) {
			p.setPen(QPen(st::windowActiveTextFg->c, 2));
			p.setBrush(Qt::NoBrush);
			const auto radius = MusicControlRadius(8);
			PaintMusicRoundedRect(this, p, rect().adjusted(8, 4, -8, -4), radius);
		}
		const auto art = QRect(20, (height() - kArtSize) / 2, kArtSize, kArtSize);
		PaintMusicCover(this, p, art, _art, MusicControlRadius(10), st::windowBgOver->c);
		const auto left = art.right() + 16;
		const auto right = width() - 24;
		// Стрелка «открыть».
		p.setPen(QPen(st::windowSubTextFg, 2., Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		p.setBrush(Qt::NoBrush);
		const auto cy = height() / 2.;
		p.drawPolyline(QPolygonF({
			QPointF(right - 5, cy - 6),
			QPointF(right + 1, cy),
			QPointF(right - 5, cy + 6) }));
		const auto textWidth = right - 20 - left;
		p.setFont(st::semiboldFont);
		p.setPen(st::windowFg);
		DrawMusicLabel(this, p,
			QRect(left, height() / 2 - 24, textWidth, 22),
			Qt::AlignVCenter | Qt::AlignLeft,
			st::semiboldFont->elided(_album.title, textWidth));
		p.setFont(st::normalFont);
		p.setPen(st::windowSubTextFg);
		const auto subtitle = _album.artist
			+ u" · "_q
			+ QString::fromUtf8(Mokagram::Lang::Tr("треков: %1")).arg(_album.trackCount);
		DrawMusicLabel(this, p,
			QRect(left, height() / 2 + 2, textWidth, 20),
			Qt::AlignVCenter | Qt::AlignLeft,
			st::normalFont->elided(subtitle, textWidth));
	}

	Album _album;
	QImage _art;

};

[[nodiscard]] QString HomeReleaseDateText(const QString &value) {
	const auto year = QDate::currentDate().year();
	const auto date = QDate::fromString(value, Qt::ISODate);
	if (!date.isValid()) {
		return (value == QString::number(year)) ? QString() : value;
	}
	const auto month = ::Lang::MonthDay(date.month())(tr::now);
	const auto day = QString::number(date.day());
	return (date.year() == year)
		? tr::lng_month_day(tr::now, lt_month, month, lt_day, day)
		: tr::lng_month_day_year(
			tr::now, lt_month, month, lt_day, day, lt_year, QString::number(date.year()));
}

[[nodiscard]] QString HomeReleaseKindText(ReleaseKind kind) {
	switch (kind) {
	case ReleaseKind::Single: return PlaylistText("Сингл");
	case ReleaseKind::Ep: return PlaylistText("EP");
	case ReleaseKind::Compilation: return PlaylistText("Сборник");
	case ReleaseKind::Unknown:
	case ReleaseKind::Album: return PlaylistText("Альбом");
	}
	Unexpected("Release kind.");
}

class HomeAlbumCard final : public Ui::AbstractButton {
public:
	void onStateChanged(State was, StateChangeSource source) override {
		_hoverFade.set(isOver() || isDown(), [=] { update(); });
		update();
	}

	HomeAlbumCard(QWidget *parent, not_null<Window::SessionController*> controller, Album album, Fn<void()> open)
	: AbstractButton(parent)
	, _album(std::move(album)) {
		if (!_album.id.isEmpty()) {
			_play = Ui::CreateChild<HomeCardPlayButton>(this, _album.title);
			connect(_play, &QToolButton::clicked, this, [=] {
				if (!_play->loading()) {
					_play->setLoading(true);
					PlayHomeAlbum(controller, _album, crl::guard(_play, [button = _play] {
						button->setLoading(false);
					}));
				}
			});
			const auto refreshPlayback = [=] {
				const auto playback = HomeAlbumPlayback(_album.id);
				if (_playback != playback) {
					_playback = playback;
					update();
				}
			};
			SongPlaybackChanges() | rpl::on_next(refreshPlayback, lifetime());
			QueueState().changes.events(
			) | rpl::on_next(refreshPlayback, lifetime());
			refreshPlayback();
		}
		setPointerCursor(true);
		setFocusPolicy(Qt::TabFocus);
		setAccessibleName(HomeReleaseKindText(_album.releaseKind) + u" · "_q + _album.title
			+ u" · "_q + _album.artist);
		setClickedCallback(std::move(open));
		InstallAlbumContextMenu(this, controller, _album);
		LoadImage(ArtUrl(_album.artworkUrl, u"t200x200"_q), crl::guard(this, [=](QImage image) {
			_art = std::move(image);
			update();
		}));
	}

protected:
	void resizeEvent(QResizeEvent *event) override {
		AbstractButton::resizeEvent(event);
		if (_play) {
			_play->layoutOnCover(width());
		}
	}

	void paintEvent(QPaintEvent *e) override {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		const auto layout = HomeCardLayout(this, width(), height());
		PaintHomeSurface(this, p, rect(), _hoverFade.value(), isDown(), hasFocus(), _playback.current);
		PaintHomeCover(this, p, layout.artwork, _art);
		if (_play) {
			_play->setPresentation(_playback,
				(hasFocus() || _playback.current) ? 1. : _hoverFade.value());
		}
		p.setFont(st::semiboldFont);
		p.setPen(st::windowFg);
		DrawMusicLabel(this, p, layout.title,
			Qt::AlignVCenter | Qt::AlignLeft, st::semiboldFont->elided(_album.title, layout.title.width()));
		p.setFont(st::normalFont);
		p.setPen(MusicSecondaryColor());
		const auto kind = HomeReleaseKindText(_album.releaseKind);
		const auto details = _album.releaseYear > 0
			? QString::number(_album.releaseYear) + u" · "_q + kind
			: kind + u" · "_q + _album.artist;
		DrawMusicLabel(this, p, layout.subtitle,
			Qt::AlignVCenter | Qt::AlignLeft, st::normalFont->elided(details, layout.subtitle.width()));
	}

private:
	Album _album;
	QImage _art;
	HomeCardPlayButton *_play = nullptr;
	HomeTrackPlaybackState _playback;

	HoverFade _hoverFade;

};

class HomeRecentTile final : public Ui::AbstractButton {
public:
	void onStateChanged(State was, StateChangeSource source) override {
		_hoverFade.set(isOver() || isDown(), [=] { update(); });
		update();
	}

	HomeRecentTile(
		QWidget *parent,
		not_null<Window::SessionController*> controller,
		RecentItem item,
		const QStringList &visibleAlbums,
		Fn<void()> activate,
		Fn<void()> play)
	: AbstractButton(parent)
	, _item(std::move(item))
	, _subtitle(_item.isAlbum
		? HomeReleaseKindText(_item.album.releaseKind)
			+ (_item.album.artist.isEmpty() ? QString() : u" · "_q + _item.album.artist)
		: _item.track.artist) {
		setPointerCursor(true);
		setFocusPolicy(Qt::TabFocus);
		const auto title = _item.isAlbum ? _item.album.title : _item.track.title;
		setAccessibleName(title + (_subtitle.isEmpty() ? QString() : u" · "_q + _subtitle));
		const auto playbackState = [=] {
			if (_item.isAlbum) {
				return HomeAlbumPlayback(_item.album.id);
			}
			const auto playback = HomeTrackPlayback(_item.track.id);
			const auto &release = QueueState().album.release;
			return (playback.current && release && visibleAlbums.contains(release->id)
				&& HomeAlbumPlayback(release->id).current)
				? HomeTrackPlaybackState()
				: playback;
		};
		setClickedCallback([=] {
			using Action = RustPlayerView::HomeRecentClick;
			const auto action = actionRect();
			const auto pointer = mapFromGlobal(QCursor::pos());
			const auto current = !_item.isAlbum && playbackState().current;
			const auto route = [&] {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
				if (UsesRustPlayerView(this)) {
					return RustPlayerView::mokagram_home_recent_click({
						action.x(), action.y(), action.width(), action.height(),
					}, { pointer.x(), pointer.y() }, _item.isAlbum, current);
				}
#endif
				return !action.contains(pointer) ? Action::Open
					: current ? Action::TogglePlayback
					: Action::Play;
			}();
			switch (route) {
			case Action::Open: activate(); break;
			case Action::Play: play(); break;
			case Action::TogglePlayback:
				Media::Player::instance()->playPause(AudioMsgId::Type::Song);
				break;
			}
		});
		const auto refreshPlayback = [=] {
			const auto playback = playbackState();
			if (_current != playback.current || _playing != playback.playing) {
				_current = playback.current;
				_playing = playback.playing;
				updateEqualizer();
				update();
			}
		};
		_equalizerTimer.setInterval(33);
		connect(&_equalizerTimer, &QTimer::timeout, this, [=] {
			update(actionRect());
		});
		connect(qApp, &QGuiApplication::applicationStateChanged, this, [=] {
			updateEqualizer();
		});
		PowerSaving::Changes(
		) | rpl::on_next([=] { updateEqualizer(); }, lifetime());
		SongPlaybackChanges() | rpl::on_next(refreshPlayback, lifetime());
		QueueState().changes.events(
		) | rpl::on_next(refreshPlayback, lifetime());
		refreshPlayback();
		const auto recentItem = _item;
		InstallMusicContextMenu(this, [=](not_null<Ui::PopupMenu*> menu) {
			const auto pause = playbackState().playing;
			const auto playOrToggle = [=] {
				if (!recentItem.isAlbum && playbackState().current) {
					Media::Player::instance()->playPause(AudioMsgId::Type::Song);
				} else {
					play();
				}
			};
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (UsesRustPlayerView(this)) {
				using Kind = RustPlayerView::HomeMenuKind;
				AppendHomeMenu({
					.kind = recentItem.isAlbum ? Kind::RecentAlbum : Kind::RecentTrack,
					.forward = !recentItem.isAlbum && CanForwardTrack(recentItem.track),
				}, [&](HomeMenuItem item) {
					switch (item) {
					case HomeMenuItem::Play:
						AddCompactPopupAction(menu, PlaylistText(pause ? "Пауза" : "Воспроизвести"),
							playOrToggle, &st::menuIconSoundOn);
						break;
					case HomeMenuItem::OpenAlbum:
						AddCompactPopupAction(menu, PlaylistText("Открыть альбом"), activate, &st::menuIconSearch);
						break;
					case HomeMenuItem::AlbumPlaylist:
						AddAlbumToPlaylistMenu(menu, controller, recentItem.album, true);
						break;
					default:
						AppendHomeTrackAction(menu, controller, this, recentItem.track, item);
						break;
					}
				});
				return;
			}
#endif
			menu->addAction(PlaylistText(pause ? "Пауза" : "Воспроизвести"), playOrToggle, &st::menuIconSoundOn);
			if (recentItem.isAlbum) {
				menu->addAction(PlaylistText("Открыть альбом"), activate, &st::menuIconSearch);
				AddAlbumToPlaylistMenu(menu, controller, recentItem.album);
				return;
			}
			const auto track = recentItem.track;
			AddRadioAction(menu, controller, track);
			menu->addAction(IsLiked(track.id) ? PlaylistText("Убрать из избранного") : PlaylistText("В избранное"), [=] {
				ToggleTrackLike(track, controller, this);
			}, &st::menuIconFave);
			AddToPlaylistMenu(menu, controller, track);
			menu->addAction(PlaylistText("Играть следующим"), [=] {
				EnqueueNext(track); controller->showToast(PlaylistText("Добавлено в очередь"));
			}, &st::menuIconAbove);
			menu->addAction(PlaylistText("В конец очереди"), [=] {
				EnqueueLast(track); controller->showToast(PlaylistText("Добавлено в очередь"));
			}, &st::menuIconBelow);
			if (CanForwardTrack(track)) menu->addAction(PlaylistText("Переслать"), [=] { ForwardTrack(controller, track); }, &st::menuIconForward);
			menu->addAction(PlaylistText("Скачать"), [=] { SaveToDisk(track); }, &st::menuIconDownload);
			menu->addAction(PlaylistText("Добавить в профиль"), [=] { AddToProfile(controller, track); }, &st::menuIconProfile);
			menu->addAction(PlaylistText("Копировать ссылку"), [=] {
				QGuiApplication::clipboard()->setText(track.permalink);
				controller->showToast(PlaylistText("Ссылка скопирована"));
			}, &st::menuIconLink);
		});
		const auto url = _item.isAlbum ? _item.album.artworkUrl : _item.track.artworkUrl;
		LoadImage(ArtUrl(url, u"t200x200"_q), crl::guard(this, [=](QImage image) {
			_art = std::move(image);
			update();
		}));
	}

protected:
	void showEvent(QShowEvent *e) override {
		AbstractButton::showEvent(e);
		updateEqualizer();
	}

	void hideEvent(QHideEvent *e) override {
		_equalizerTimer.stop();
		AbstractButton::hideEvent(e);
	}

	void paintEvent(QPaintEvent *e) override {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		const auto layout = HomeCardLayout(this, width(), height(), true);
		PaintHomeSurface(this, p, rect(), _hoverFade.value(), isDown(), hasFocus(), _current);
		PaintHomeCover(this, p, layout.artwork, _art);
		paintAction(p, layout.play);
		const auto &title = _item.isAlbum ? _item.album.title : _item.track.title;
		p.setFont(st::semiboldFont);
		p.setPen(st::windowFg);
		DrawMusicLabel(this, p, layout.title, Qt::AlignLeft | Qt::AlignVCenter,
			st::semiboldFont->elided(title, layout.title.width()));
		p.setFont(st::normalFont);
		p.setPen(MusicSecondaryColor());
		DrawMusicLabel(this, p, layout.subtitle,
			Qt::AlignLeft | Qt::AlignVCenter, st::normalFont->elided(_subtitle, layout.subtitle.width()));
	}

private:
	void updateEqualizer() {
		const auto animate = _playing
			&& isVisible()
			&& QGuiApplication::applicationState() == Qt::ApplicationActive
			&& !PowerSaving::On(PowerSaving::kAnimations);
		if (animate && !_equalizerTimer.isActive()) {
			_equalizerClock.start();
			_equalizerTimer.start();
		} else if (!animate && _equalizerTimer.isActive()) {
			_equalizerTimer.stop();
		}
		update(actionRect());
	}

	void paintAction(QPainter &p, const QRect &button) const {
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto shown = (hasFocus() || _current) ? 1. : _hoverFade.value();
		if (button.width() < s(24) || shown <= 0.) {
			return;
		}
		const auto center = QRectF(button).center();
		if (!_playing) {
			p.save();
			p.setOpacity(p.opacity() * shown);
			PaintIslandGlyph(p, IslandGlyphs::kGlyphPlay, center, s(16), st::windowFg->c);
			p.restore();
			return;
		}
		const auto phase = _equalizerTimer.isActive()
			? _equalizerClock.elapsed() / 1000.
			: 0.;
		const auto bottom = center.y() + s(10);
		const auto barWidth = s(4);
		const auto step = s(8);
		const auto radius = barWidth / 2.;
		p.setPen(Qt::NoPen);
		p.setBrush(st::windowActiveTextFg);
		for (auto i = 0; i != 3; ++i) {
			const auto wave = std::sin(phase * (5. + i) + i * 2.1);
			const auto height = s(6) + s(14) * (wave + 1.) / 2.;
			const auto left = center.x() + (i - 1) * step - radius;
			p.drawRoundedRect(QRectF(left, bottom - height, barWidth, height),
				radius, radius);
		}
	}

	[[nodiscard]] QRect actionRect() const {
		return HomeCardLayout(this, width(), height(), true).play;
	}

	RecentItem _item;
	QString _subtitle;
	QImage _art;
	bool _current = false;
	bool _playing = false;
	QTimer _equalizerTimer;
	QElapsedTimer _equalizerClock;

	HoverFade _hoverFade;

};

class HomeArtistCard final : public Ui::AbstractButton {
public:
	void onStateChanged(State was, StateChangeSource source) override {
		AbstractButton::onStateChanged(was, source);
		_hoverFade.set(isOver() || isDown(), [=] { update(); });
		update();
	}

	HomeArtistCard(QWidget *parent, Track track, Fn<void(Track)> open)
	: AbstractButton(parent), _track(std::move(track)) {
		setPointerCursor(true);
		setFocusPolicy(Qt::TabFocus);
		setAccessibleName(QString::fromUtf8(Mokagram::Lang::Tr("Исполнитель")) + u": "_q + _track.artist);
		setClickedCallback([=] { open(_track); });
		const auto url = _track.artistArtworkUrl.isEmpty() ? _track.artworkUrl : _track.artistArtworkUrl;
		LoadImage(ArtUrl(url, u"t200x200"_q), crl::guard(this, [=](QImage image) {
			_art = std::move(image);
			_scaledArt = QImage();
			update();
		}));
	}
protected:
	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		PaintHomeSurface(this, p, rect(), _hoverFade.value(), isDown(), hasFocus());
		const auto layout = HomeCardLayout(this, width(), height());
		paintArtwork(p, layout.artwork);
		p.setFont(st::semiboldFont);
		p.setPen(st::windowFg);
		DrawMusicLabel(this, p, layout.title, Qt::AlignVCenter,
			st::semiboldFont->elided(_track.artist, layout.title.width()));
		p.setFont(st::normalFont);
		p.setPen(MusicSecondaryColor());
		DrawMusicLabel(this, p, layout.subtitle, Qt::AlignVCenter,
			QString::fromUtf8(Mokagram::Lang::Tr("Исполнитель")));
	}

private:
	void paintArtwork(QPainter &p, const QRect &art) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustPlayerView(this)) {
			PaintMusicCover(this, p, art, _art, art.width() / 2., st::windowBgOver->c);
			return;
		}
#endif
		p.save();
		auto clip = QPainterPath();
		clip.addEllipse(art);
		p.setClipPath(clip);
		if (_art.isNull()) {
			p.fillRect(art, st::windowBgOver->c);
		} else {
			if (_scaledArt.isNull() || _scaledArtSize != art.size()) {
				_scaledArt = _art.scaled(art.size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
				_scaledArtSize = art.size();
			}
			p.drawImage(art, _scaledArt, QRect((_scaledArt.width() - art.width()) / 2, (_scaledArt.height() - art.height()) / 2, art.width(), art.height()));
		}
		p.restore();
	}

	Track _track;
	QImage _art;
	QImage _scaledArt;
	QSize _scaledArtSize;
	HoverFade _hoverFade;
};

[[nodiscard]] std::vector<Track> HomeRecommendationArtists(
		const std::vector<Track> &tracks,
		const ArtistInfo *current = nullptr) {
	const auto currentName = current ? current->name.trimmed() : QString();
	const auto excluded = [&](const Track &track, const QString &name) {
		return current && ((!current->id.isEmpty() && track.artistId == current->id)
			|| (!currentName.isEmpty() && name.compare(currentName, Qt::CaseInsensitive) == 0));
	};
	auto result = std::vector<Track>();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	auto ids = std::map<QString, size_t>();
	auto candidates = std::vector<RustPlayerView::HomeArtistCandidate>();
	candidates.reserve(tracks.size());
	for (const auto &track : tracks) {
		const auto name = track.artist.trimmed();
		const auto valid = !name.isEmpty() && !track.artistId.isEmpty() && track.artistId != u"0"_q;
		const auto key = valid ? ids.try_emplace(name.toCaseFolded(), ids.size() + 1).first->second : 0;
		candidates.push_back({ key, excluded(track, name) });
	}
	auto selected = std::vector<size_t>(candidates.size());
	auto seen = std::vector<std::uint8_t>(candidates.size());
	const auto count = RustPlayerView::mokagram_home_select_artists(
		candidates.data(), candidates.size(), seen.data(), selected.data());
	result.reserve(count);
	for (auto i = size_t(0); i != count; ++i) {
		result.push_back(tracks[selected[i]]);
	}
#else
	auto names = std::set<QString>();
	for (const auto &track : tracks) {
		const auto name = track.artist.trimmed();
		if (!name.isEmpty() && !track.artistId.isEmpty() && track.artistId != u"0"_q
			&& names.insert(name.toCaseFolded()).second && !excluded(track, name)) {
			result.push_back(track);
		}
	}
#endif
	return result;
}

#ifndef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
[[nodiscard]] bool SameHomeTrack(const Track &a, const Track &b) {
	if (!a.id.isEmpty() && a.id == b.id) {
		return true;
	}
	const auto normalize = [](QString text) {
		return text.simplified().toCaseFolded();
	};
	if (normalize(a.title) != normalize(b.title)) {
		return false;
	}
	if (a.durationMs > 0 && b.durationMs > 0
		&& std::abs(a.durationMs - b.durationMs) > 5000) {
		return false;
	}
	const auto names = TrackArtistNames(b);
	return std::ranges::any_of(TrackArtistNames(a), [&](const QString &credit) {
		return std::ranges::any_of(names, [&](const QString &other) {
			return normalize(credit) == normalize(other);
		});
	});
}
#endif

// Каталог профиля с дополнением YouTube Music, если оно разрешено настройками.
[[nodiscard]] std::vector<Track> HomeArtistPopular(
		const std::vector<Track> &tracks,
		const std::vector<Track> &youtube) {
	auto result = tracks;
	if (Settings::Bool(u"player.hide_youtube_fallback"_q)) {
		return result;
	}
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	if (youtube.empty()) {
		return result;
	}
	auto keys = std::map<QString, size_t>();
	const auto keyFor = [&](QString text) {
		return keys.try_emplace(std::move(text), keys.size() + 1).first->second;
	};
	const auto folded = [](const QString &text) { return text.simplified().toCaseFolded(); };
	auto catalog = std::vector<RustPlayerView::HomeCatalogTrack>();
	auto credits = std::vector<size_t>();
	catalog.reserve(tracks.size() + youtube.size());
	const auto append = [&](const Track &track) {
		const auto start = credits.size();
		for (const auto &credit : TrackArtistNames(track)) {
			credits.push_back(keyFor(folded(credit)));
		}
		catalog.push_back({
			track.id.isEmpty() ? 0 : keyFor(track.id),
			keyFor(folded(track.title)),
			start,
			credits.size() - start,
			track.durationMs,
		});
	};
	for (const auto &track : tracks) append(track);
	for (const auto &track : youtube) append(track);
	auto kept = std::vector<std::uint8_t>(catalog.size());
	RustPlayerView::mokagram_home_merge_catalog(
		catalog.data(), catalog.size(), tracks.size(),
		credits.data(), credits.size(), kept.data());
	for (auto i = size_t(0); i != youtube.size(); ++i) {
		if (kept[tracks.size() + i]) {
			result.push_back(youtube[i]);
		}
	}
#else
	for (const auto &track : youtube) {
		const auto known = std::ranges::any_of(result, [&](const Track &other) {
			return SameHomeTrack(track, other);
		});
		if (!known) {
			result.push_back(track);
		}
	}
#endif
	return result;
}

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
template <typename Widget>
void PlaceHomeCards(
		const std::vector<Widget*> &widgets,
		const std::vector<RustPlayerView::Rect> &rects) {
	for (auto i = size_t(0); i != widgets.size(); ++i) {
		widgets[i]->setGeometry(ViewRect(rects[i]));
	}
}
#endif

class HomeRecentGrid final : public Ui::RpWidget {
public:
	HomeRecentGrid(
		QWidget *parent,
		not_null<Window::SessionController*> controller,
		const std::vector<RecentItem> &recent,
		Fn<void(Album)> open,
		Fn<void(Track)> openTrack)
	: RpWidget(parent) {
		const auto tracks = std::make_shared<std::vector<Track>>();
		const auto count = std::min(int(recent.size()), 8);
		auto visibleAlbums = QStringList();
		for (auto i = 0; i != count; ++i) {
			if (recent[i].isAlbum) {
				visibleAlbums.push_back(recent[i].album.id);
			}
		}
		for (const auto &item : recent) {
			if (!item.isAlbum) tracks->push_back(item.track);
		}
		auto trackIndex = 0;
		for (auto i = 0; i != count; ++i) {
			const auto item = recent[i];
			if (item.isAlbum) {
				_items.push_back(Ui::CreateChild<HomeRecentTile>(this, controller, item, visibleAlbums,
					[=] { open(item.album); }, [=] { PlayHomeAlbum(controller, item.album); }));
			} else {
				const auto index = trackIndex++;
				_items.push_back(Ui::CreateChild<HomeRecentTile>(this, controller, item, visibleAlbums,
					[=] { openTrack(item.track); }, [=] {
					QueueState().results = *tracks;
					QueueState().setCustom(false);
					PlayFromResults(index);
				}));
			}
		}
	}

protected:
	int resizeGetHeight(int newWidth) override {
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto gap = s(kHomeCardGap);
		const auto side = s(BoxParts::kOuterSide);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustPlayerView(this)) {
			_cardRects.resize(_items.size());
			auto layout = RustPlayerView::HomeGridLayout();
			RustPlayerView::mokagram_home_grid_layout(
				RustPlayerView::HomeGridKind::Recent,
				newWidth,
				{ side, gap, s(240), s(64), 0 },
				_cardRects.data(),
				_cardRects.size(),
				layout);
			PlaceHomeCards(_items, _cardRects);
			return layout.height;
		}
#endif
		const auto count = int(_items.size());
		const auto available = std::max(newWidth - 2 * side, 1);
		const auto columns = std::clamp((available + gap) / (s(240) + gap), 1, 4);
		const auto itemWidth = (available - (columns - 1) * gap) / columns;
		for (auto i = 0; i != count; ++i) {
			_items[i]->setGeometry(side + (i % columns) * (itemWidth + gap),
				(i / columns) * (s(64) + gap), itemWidth, s(64));
		}
		return ((count + columns - 1) / columns) * (s(64) + gap) + s(8);
	}

private:
	std::vector<HomeRecentTile*> _items;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	std::vector<RustPlayerView::Rect> _cardRects;
#endif

};

class HomeCarouselArrow final : public HomeTonalControl {
public:
	HomeCarouselArrow(QWidget *parent, bool forward, Fn<void()> action)
	: HomeTonalControl(parent)
	, _forward(forward) {
		setAccessibleName(PlaylistText(forward ? "Вперёд" : "Назад"));
		setClickedCallback(std::move(action));
	}

protected:
	void paintEvent(QPaintEvent *e) override {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustPlayerView(this)) {
			auto paint = RustPlayerView::HomeCarouselArrowPaint{};
			RustPlayerView::mokagram_home_carousel_arrow_paint(
				{ width(), height() }, _forward, isOver(), paint);
			paintArrow(p, { paint.centerX, paint.centerY }, paint.hover, paint.mirrorGlyph);
			return;
		}
#endif
		paintArrow(p, QRectF(rect()).center(), isOver() ? 1. : 0., !_forward);
	}

private:
	void paintArrow(QPainter &p, QPointF center, double hover, bool mirror) {
		PaintHomeSurface(this, p, rect(), hover, isDown(), hasFocus());
		// Lucide chevron-right, https://lucide.dev/icons/chevron-right (ISC).
		constexpr auto chevron = R"svg(<svg viewBox="0 0 24 24" fill="none"><path d="m9 18 6-6-6-6" stroke="#ffffff" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round"/></svg>)svg";
		p.translate(center);
		if (mirror) {
			p.scale(-1., 1.);
		}
		PaintIslandGlyph(p, chevron, QPointF(), style::ConvertScale(24), st::windowFg->c);
	}

	const bool _forward;

};

[[nodiscard]] std::shared_ptr<HistoryView::StickerPlayer> MusicStickerPlayer(
	not_null<Data::DocumentMedia*> media,
	QSize box);

class HomeWrappedCard final : public Ui::AbstractButton {
public:
	struct Content {
		Fn<void()> open;
		rpl::producer<std::vector<DocumentData*>> mascots;
	};

	HomeWrappedCard(QWidget *parent, Content content)
	: AbstractButton(parent) {
		setPointerCursor(true);
		setFocusPolicy(Qt::TabFocus);
		setAccessibleName(_title + u" · "_q + _subtitle);
		setClickedCallback(std::move(content.open));
		std::move(content.mascots) | rpl::filter([](const std::vector<DocumentData*> &docs) {
			return !docs.empty();
		}) | rpl::take(1) | rpl::on_next([this](const std::vector<DocumentData*> &docs) {
			const auto doc = docs.back();
			const auto media = doc->createMediaView();
			media->checkStickerLarge();
			rpl::single() | rpl::then(
				doc->session().downloaderTaskFinished()
			) | rpl::filter([=] {
				return media->loaded();
			}) | rpl::take(1) | rpl::on_next([=] {
				if (!media->owner()->sticker()) return;
				const auto side = style::ConvertScale(160);
				_mascot = MusicStickerPlayer(media.get(), QSize(side, side));
				_mascot->setRepaintCallback(crl::guard(this, [this] {
					if (_poster.isNull() || animateMascot()) {
						update(HomeCardLayout(this, width(), height()).artwork);
					}
				}));
				update();
			}, lifetime());
		}, lifetime());
	}

	void onStateChanged(State was, StateChangeSource source) override {
		_hoverFade.set(isOver() || isDown(), [=] { update(); });
		update();
	}

protected:
	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		const auto layout = HomeCardLayout(this, width(), height());
		PaintHomeSurface(this, p, rect(), _hoverFade.value(), isDown(), hasFocus());
		const auto cover = layout.artwork;
		auto gradient = QLinearGradient(cover.topLeft(), cover.bottomRight());
		gradient.setColorAt(0., st::premiumButtonBg1->c);
		gradient.setColorAt(.5, st::premiumButtonBg2->c);
		gradient.setColorAt(1., st::premiumButtonBg3->c);
		p.setPen(Qt::NoPen);
		p.setBrush(gradient);
		p.drawRoundedRect(cover, HomeCoverRadius(), HomeCoverRadius());
		if (_mascot && _mascot->ready() && !cover.isEmpty()) {
			const auto inset = cover.width() / 10;
			const auto target = cover.adjusted(inset, inset, -inset, -inset);
			const auto moving = animateMascot();
			if (moving || _poster.isNull() || _posterSize != target.size()) {
				const auto frame = _mascot->frame(target.size(), Qt::transparent,
					false, crl::now(), !moving).image;
				if (!frame.isNull()) {
					_poster = frame;
					_posterSize = target.size();
					if (moving) _mascot->markFrameShown();
				}
			}
			p.drawImage(target, _poster);
		}
		p.setFont(st::semiboldFont);
		p.setPen(st::windowFg);
		DrawMusicLabel(this, p, layout.title, Qt::AlignVCenter | Qt::AlignLeft,
			st::semiboldFont->elided(_title, layout.title.width()));
		p.setFont(st::normalFont);
		p.setPen(MusicSecondaryColor());
		DrawMusicLabel(this, p, layout.subtitle, Qt::AlignVCenter | Qt::AlignLeft,
			st::normalFont->elided(_subtitle, layout.subtitle.width()));
	}

private:
	[[nodiscard]] bool animateMascot() const {
		return (isOver() || hasFocus()) && isVisible() && window()->isActiveWindow()
			&& !anim::Disabled() && !PowerSaving::On(PowerSaving::kAnimations);
	}

	QImage _poster;
	QSize _posterSize;
	std::shared_ptr<HistoryView::StickerPlayer> _mascot;
	const QString _title = PlaylistText("mokaWrapped");
	const QString _subtitle = PlaylistText("Моя музыка в цифрах");
	HoverFade _hoverFade;
};

class HomeMixedGrid final : public Ui::RpWidget {
public:
	HomeMixedGrid(
		QWidget *parent,
		not_null<Window::SessionController*> controller,
		const std::vector<Track> &tracks,
		const std::vector<Album> &albums,
		Fn<void(Album)> open,
		Fn<void(Track)> openTrack,
		bool expanded,
		std::shared_ptr<int> offset,
		std::vector<Track> artists = {},
		Fn<void(Track)> openArtist = nullptr,
		bool homePlaybackControls = true,
		std::optional<HomeWrappedCard::Content> wrapped = std::nullopt)
	: RpWidget(parent)
	, _expanded(expanded)
	, _homePlaybackControls(homePlaybackControls)
	, _offset(std::move(offset)) {
		if (!_expanded) {
			_scroll = Ui::CreateChild<Ui::ScrollArea>(this, st::defaultScrollArea);
			_content = _scroll->setOwnedWidget(object_ptr<Ui::RpWidget>(_scroll));
			const auto makeEdge = [=](bool right) {
				const auto edge = Ui::CreateChild<Ui::RpWidget>(this);
				edge->setAttribute(Qt::WA_TransparentForMouseEvents);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
				struct FadeCache {
					QImage strip;
					QRgb color = 0;
				};
				const auto cache = edge->lifetime().make_state<FadeCache>();
#endif
				edge->paintOn([=](QPainter &p) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
					if (UsesRustPlayerView(edge)) {
						const auto width = int(base::SafeRound(edge->width() * edge->devicePixelRatioF()));
						const auto color = st::boxBg->c.rgba();
						if (cache->strip.width() != width || cache->color != color) {
							auto strip = QImage(width, 1, QImage::Format_ARGB32_Premultiplied);
							if (!strip.isNull() && RustPlayerView::mokagram_home_carousel_fade({
								reinterpret_cast<std::uint32_t*>(strip.bits()),
								std::size_t(width), 1,
							}, color, right)) {
								cache->strip = std::move(strip);
								cache->color = color;
							} else {
								cache->strip = QImage();
							}
						}
						if (!cache->strip.isNull()) {
							p.drawImage(edge->rect(), cache->strip);
							return;
						}
					}
#endif
					const auto outer = right ? edge->width() : 0;
					const auto inner = right ? 0 : edge->width();
					auto fade = QLinearGradient(outer, 0, inner, 0);
					fade.setColorAt(0., st::boxBg->c);
					fade.setColorAt(1., Qt::transparent);
					p.fillRect(edge->rect(), fade);
				});
				return edge;
			};
			_leftEdge = makeEdge(false);
			_rightEdge = makeEdge(true);
			_scroll->setCustomWheelProcess([=](not_null<QWheelEvent*> event) {
				// Keep a trackpad gesture on one axis, including its momentum.
				auto delta = event->pixelDelta();
				if (delta.isNull()) {
					delta = event->angleDelta() / 2;
				}
				const auto shift = event->modifiers().testFlag(Qt::ShiftModifier);
				const auto left = _scroll->scrollLeft();
				auto target = left;
				auto horizontal = false;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
				if (UsesRustPlayerView(this)) {
					using Phase = RustPlayerView::HomeWheelPhase;
					const auto qtPhase = event->phase();
					const auto phase = (qtPhase == Qt::NoScrollPhase) ? Phase::Discrete
						: (qtPhase == Qt::ScrollBegin) ? Phase::Begin
						: (qtPhase == Qt::ScrollEnd) ? Phase::End
						: Phase::Update;
					horizontal = RustPlayerView::mokagram_home_wheel(
						_homeWheelAxis, phase, { delta.x(), delta.y() }, shift, left, target);
				} else
#endif
				{
					if (shift && std::abs(delta.y()) > std::abs(delta.x())) {
						delta = QPoint(delta.y(), 0);
					}
					const auto axis = _wheelDirectionLock.update(
						event->phase(), delta).value_or(
							std::abs(delta.x()) > std::abs(delta.y())
								? Qt::Horizontal
								: Qt::Vertical);
					horizontal = (axis == Qt::Horizontal);
					target = left - delta.x();
				}
				if (!horizontal) {
					// Skip QScrollArea's fallback and let the Home feed scroll.
					event->ignore();
					return true;
				}
				_slide.stop();
				_scroll->scrollToX(target);
				event->accept();
				return true;
			});
			_scroll->scrolls() | rpl::on_next([=] {
				if (!_restoring && _offset) *_offset = _scroll->scrollLeft();
				updateScrollEdges();
			}, lifetime());
			const auto slide = [=](bool forward) {
				const auto from = _scroll->scrollLeft();
				const auto max = _scroll->scrollLeftMax();
				const auto width = _scroll->width();
				const auto to = [&] {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
					if (UsesRustPlayerView(this)) {
						return RustPlayerView::mokagram_home_carousel_step(
							width, from, max, forward);
					}
#endif
					return std::clamp(from + (forward ? width : -width) * 3 / 4, 0, max);
				}();
				_slide.start([=](float64 value) {
					_scroll->scrollToX(int(base::SafeRound(value)));
				}, from, to, 320, anim::easeOutCubic);
			};
			_previous = Ui::CreateChild<HomeCarouselArrow>(this, false, [=] {
				slide(false);
			});
			_next = Ui::CreateChild<HomeCarouselArrow>(this, true, [=] {
				slide(true);
			});
		} else {
			_content = this;
		}
		if (wrapped) {
			_items.push_back(Ui::CreateChild<HomeWrappedCard>(_content, std::move(*wrapped)));
		}
		const auto firstMedia = _items.size();
		const auto results = std::make_shared<std::vector<Track>>(tracks);
		const auto limit = _expanded ? tracks.size() + albums.size() + artists.size() : size_t(12);
		const auto artistKey = (artists.empty() ? 0ULL : artists.front().artistId.toULongLong())
			+ (tracks.empty() ? 0ULL : tracks.front().id.toULongLong());
		using Card = RustPlayerView::HomeCardKind;
		const auto addCard = [&](Card kind, size_t index) {
			switch (kind) {
			case Card::Artist:
				_items.push_back(Ui::CreateChild<HomeArtistCard>(
					_content, artists[index], openArtist));
				break;
			case Card::Album: {
				const auto album = albums[index];
				_items.push_back(Ui::CreateChild<HomeAlbumCard>(
					_content, controller, album, [=] { open(album); }));
			} break;
			case Card::Track:
				_items.push_back(Ui::CreateChild<Row>(
					_content, controller, tracks[index], int(index), RowMode::Home,
					results, -1, openTrack, QString(), _homePlaybackControls));
				break;
			}
		};
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustPlayerView(this)) {
			auto cards = std::vector<RustPlayerView::HomeCardRef>(limit);
			const auto count = RustPlayerView::mokagram_home_card_order(
				{ tracks.size(), albums.size(), artists.size(), artistKey, bool(openArtist) },
				cards.data(),
				cards.size());
			for (auto i = size_t(0); i != count; ++i) {
				addCard(cards[i].kind, cards[i].index);
			}
			return;
		}
#endif
		auto trackIndex = size_t(0);
		auto albumIndex = size_t(0);
		auto artistIndex = size_t(0);
		const auto artistSlot = 1 + int(artistKey % 4);
		while (_items.size() - firstMedia < limit
			&& (trackIndex < tracks.size() || albumIndex < albums.size() || artistIndex < artists.size())) {
			if (artistIndex < artists.size() && openArtist
				&& (((_items.size() - firstMedia) % 4) == artistSlot || (trackIndex >= tracks.size() && albumIndex >= albums.size()))) {
				addCard(Card::Artist, artistIndex++);
			} else if (albumIndex < albums.size()
				&& (((_items.size() - firstMedia) % 3) == 2 || trackIndex >= tracks.size())) {
				addCard(Card::Album, albumIndex++);
			} else if (trackIndex < tracks.size()) {
				addCard(Card::Track, trackIndex++);
			} else {
				break;
			}
		}
	}

protected:
	int resizeGetHeight(int newWidth) override {
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto gap = s(kHomeCardGap);
		const auto side = s(BoxParts::kOuterSide);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustPlayerView(this)) {
			using Kind = RustPlayerView::HomeGridKind;
			_cardRects.resize(_items.size());
			auto layout = RustPlayerView::HomeGridLayout();
			RustPlayerView::mokagram_home_grid_layout(
				_expanded ? Kind::Expanded : Kind::Carousel,
				newWidth,
				{ side, gap, s(_expanded ? 180 : 200),
					s(kHomeCardDetailsHeight), s(40) },
				_cardRects.data(),
				_cardRects.size(),
				layout);
			if (!_expanded) {
				_scroll->setGeometry(0, 0, newWidth, layout.height);
				_content->resize(layout.content.width, layout.content.height);
			}
			PlaceHomeCards(_items, _cardRects);
			if (!_expanded) {
				_previous->setGeometry(ViewRect(layout.previous));
				_next->setGeometry(ViewRect(layout.next));
				refreshCarouselGeometry();
			}
			return layout.height;
		}
#endif
		const auto available = std::max(newWidth - 2 * side, 1);
		if (_expanded) {
			const auto columns = std::clamp((available + gap) / (s(180) + gap), 1, 8);
			const auto cardWidth = (available - (columns - 1) * gap) / columns;
			const auto cardHeight = cardWidth + s(kHomeCardDetailsHeight);
			for (auto i = 0; i != int(_items.size()); ++i) {
				_items[i]->setGeometry(side + (i % columns) * (cardWidth + gap),
					(i / columns) * (cardHeight + gap), cardWidth, cardHeight);
			}
			return ((_items.size() + columns - 1) / columns) * (cardHeight + gap);
		}
		const auto cardWidth = HomeShelfCardWidth(newWidth);
		const auto cardHeight = cardWidth + s(kHomeCardDetailsHeight);
		_scroll->setGeometry(0, 0, newWidth, cardHeight + gap);
		_content->resize(2 * side + int(_items.size()) * (cardWidth + gap) - gap,
			cardHeight + gap);
		for (auto i = 0; i != int(_items.size()); ++i) {
			_items[i]->setGeometry(side + i * (cardWidth + gap), 0, cardWidth, cardHeight);
		}
		const auto arrow = s(40);
		_previous->setGeometry(side, (cardWidth - arrow) / 2, arrow, arrow);
		_next->setGeometry(std::max(newWidth - side - arrow, 0),
			(cardWidth - arrow) / 2, arrow, arrow);
		refreshCarouselGeometry();
		return cardHeight + gap;
	}

private:
	void refreshCarouselGeometry() {
		_previous->raise();
		_next->raise();
		if (!_restoreQueued) {
			_restoreQueued = true;
			crl::on_main(this, [=] {
				if (_offset) _scroll->scrollToX(*_offset);
				_restoring = false;
				updateScrollEdges();
			});
		}
		updateScrollEdges();
	}

	void updateScrollEdges() {
		if (!_previous || !_next) return;
		const auto left = _scroll->scrollLeft();
		const auto max = _scroll->scrollLeftMax();
		const auto width = _scroll->width();
		const auto gap = style::ConvertScale(kHomeCardGap);
		const auto fadeLimit = style::ConvertScale(48);
		const auto updateEdge = [](Ui::RpWidget *edge, QRect geometry) {
			if (!geometry.isEmpty()) {
				edge->setGeometry(geometry);
				edge->show();
			} else {
				edge->hide();
			}
		};
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustPlayerView(this)) {
			auto edges = RustPlayerView::HomeCarouselEdges();
			RustPlayerView::mokagram_home_carousel_edges(
				{ width, _scroll->height() }, left, max, gap, fadeLimit, edges);
			updateEdge(_leftEdge, ViewRect(edges.left));
			updateEdge(_rightEdge, ViewRect(edges.right));
			_previous->setVisible(edges.previous);
			_next->setVisible(edges.next);
			return;
		}
#endif
		const auto right = max - left;
		const auto height = _scroll->height() - gap;
		const auto fade = std::min(fadeLimit, width / 2);
		const auto leftExtent = std::clamp(left, 0, fade);
		const auto rightExtent = std::clamp(right, 0, fade);
		updateEdge(_leftEdge, QRect(0, 0, leftExtent, height));
		updateEdge(_rightEdge, QRect(width - rightExtent, 0, rightExtent, height));
		_previous->setVisible(left > 0);
		_next->setVisible(right > 0);
	}

	bool _expanded = false;
	bool _homePlaybackControls = true;
	bool _restoring = true;
	bool _restoreQueued = false;
	std::shared_ptr<int> _offset;
	Ui::ScrollArea *_scroll = nullptr;
	Ui::RpWidget *_content = nullptr;
	Ui::RpWidget *_leftEdge = nullptr;
	Ui::RpWidget *_rightEdge = nullptr;
	HomeCarouselArrow *_previous = nullptr;
	HomeCarouselArrow *_next = nullptr;
	Ui::Animations::Simple _slide;
	Ui::ScrollDirectionLock _wheelDirectionLock;
	std::vector<Ui::RpWidget*> _items;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	std::vector<RustPlayerView::Rect> _cardRects;
	RustPlayerView::HomeWheelAxis _homeWheelAxis = RustPlayerView::HomeWheelAxis::Unlocked;
#endif

};


enum class CatalogArtwork { Artist, Playlist, Release };

class CatalogEntityRow final : public Ui::AbstractButton {
public:
	CatalogEntityRow(
		QWidget *parent,
		QString title,
		QString subtitle,
		QString type,
		QString artwork,
		CatalogArtwork artworkStyle,
		Fn<void()> open,
		Fn<void(not_null<Ui::RoundButton*>)> play = nullptr)
	: AbstractButton(parent)
	, _title(std::move(title))
	, _subtitle(std::move(subtitle))
	, _artworkStyle(artworkStyle) {
		resize(width(), style::ConvertScale(
			play ? kFeaturedArtistHeight : kGroupedTrackHeight));
		setPointerCursor(true);
		setFocusPolicy(Qt::TabFocus);
		auto accessible = QStringList{ _title, _subtitle, std::move(type) };
		accessible.removeAll(QString());
		setAccessibleName(accessible.join(u" · "_q));
		setClickedCallback(std::move(open));
		if (play) {
			_play = Ui::CreateChild<Ui::RoundButton>(
				this,
				rpl::single(PlaylistText("Слушать")),
				BoxParts::PillLight());
			_play->setFocusPolicy(Qt::TabFocus);
			_play->setClickedCallback([=] { play(_play); });
		}
		LoadImage(ArtUrl(artwork, u"t200x200"_q), crl::guard(this, [=](QImage image) {
			_art = std::move(image);
			update();
		}));
	}

	void setAlbumBackdrop(Album album) {
		if (album.backdropArtworkUrl && album.backdropArtworkUrl->isEmpty()) {
			return;
		}
		_startBackdropLoad = [=, album = std::move(album)] {
			LoadAlbumBackdrop(album, crl::guard(this, [=](QString url) {
				if (url.isEmpty()) {
					return;
				}
				LoadImage(ArtUrl(url, u"t200x200"_q), crl::guard(this, [=](QImage image) {
					_backdrop = std::move(image);
					update();
				}));
			}));
		};
	}

protected:
	void onStateChanged(State, StateChangeSource) override {
		update();
	}

	void resizeEvent(QResizeEvent *event) override {
		AbstractButton::resizeEvent(event);
		if (_play) {
			_play->setFullWidth(style::ConvertScale(kFeaturedArtistButtonWidth));
			_play->moveToRight(style::ConvertScale(30), (height() - _play->height()) / 2);
		}
	}

	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		const auto hq = PainterHighQualityEnabler(p);
		const auto s = [](int value) { return style::ConvertScale(value); };
		if (_play) {
			PaintHomeSurface(this, p, rect(), isOver() ? 1. : 0., isDown(), hasFocus());
		} else {
			PaintTrackListState(p, *this, false);
		}
		const auto side = s(_play ? kFeaturedArtistArtSize : kGroupedTrackLeadWidth);
		const auto art = QRect(s(kGroupedTrackLeadingInset), (height() - side) / 2, side, side);
		const auto release = (_artworkStyle == CatalogArtwork::Release);
		if (release) {
			if (_startBackdropLoad) {
				crl::on_main(this, std::exchange(_startBackdropLoad, {}));
			}
			const auto card = QRectF(art).adjusted(s(2), s(3), -s(2), -s(3)).translated(-s(8), 0);
			const auto local = card.translated(-card.center());
			p.save();
			p.translate(card.center());
			p.rotate(-12);
			auto clip = QPainterPath();
			const auto radius = MusicControlRadius(s(11));
			clip.addRoundedRect(local, radius, radius);
			p.fillPath(clip, Appearance::UseMaterial3()
				? anim::color(st::windowBgOver, st::windowSubTextFg, .28)
				: st::windowBgRipple->c);
			if (!_backdrop.isNull()) {
				p.setClipPath(clip, Qt::IntersectClip);
				p.drawImage(local, _backdrop);
			}
			p.restore();
		}
		const auto radius = (_artworkStyle == CatalogArtwork::Artist)
			? art.width() / 2.
			: MusicControlRadius(s(release ? 12 : 8));
		PaintMusicCover(this, p, art, _art, radius, (_play ? st::windowBgOver : st::windowBg)->c);

		const auto left = art.x() + art.width() + s(kGroupedTrackTextGap);
		const auto right = _play ? _play->x() : width();
		const auto available = std::max(right - left - s(14), 0);
		auto titleFont = st::semiboldFont->f;
		const auto titleHeight = s(_play ? 26 : 20);
		const auto subtitleHeight = _subtitle.isEmpty() ? 0 : s(18);
		titleFont.setPixelSize(s(_play ? 22 : 16));
		const auto top = (height() - titleHeight - subtitleHeight) / 2;
		p.setFont(titleFont);
		p.setPen(st::windowFg);
		DrawMusicLabel(this, p,
			QRect(left, top, available, titleHeight),
			Qt::AlignVCenter,
			QFontMetrics(titleFont).elidedText(_title, Qt::ElideRight, available));
		p.setFont(st::normalFont);
		p.setPen(MusicSecondaryColor());
		DrawMusicLabel(this, p,
			QRect(left, top + titleHeight, available, subtitleHeight),
			Qt::AlignVCenter,
			st::normalFont->elided(_subtitle, available));
	}

private:
	QString _title;
	QString _subtitle;
	CatalogArtwork _artworkStyle;
	QImage _art;
	QImage _backdrop;
	Fn<void()> _startBackdropLoad;
	Ui::RoundButton *_play = nullptr;
};

class AlbumBar final : public Ui::AbstractButton {
public:
	AlbumBar(QWidget *parent, const QString &title, Fn<void()> back, Fn<void()> play)
	: AbstractButton(parent), _title(title) {
		resize(width(), 40);
		setPointerCursor(true);
		setMouseTracking(true);
		setClickedCallback([=] {
			if (playRect().contains(mapFromGlobal(QCursor::pos()))) play();
			else back();
		});
		paintRequest() | rpl::on_next([=](QRect) {
			auto p = QPainter(this);
			auto hq = PainterHighQualityEnabler(p);
			const auto onPlay = playRect().contains(mapFromGlobal(QCursor::pos()));
			p.setPen(QPen(isOver() && !onPlay ? st::windowFg : st::windowSubTextFg,
				2., Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
			const auto cy = height() / 2.;
			p.drawPolyline(QPolygonF({ QPointF(16, cy - 6), QPointF(10, cy), QPointF(16, cy + 6) }));
			const auto available = playRect().left() - 38;
			p.setFont(st::semiboldFont);
			p.setPen(st::windowFg);
			DrawMusicLabel(this, p, QRect(26, 0, available, height()), Qt::AlignVCenter | Qt::AlignLeft,
				st::semiboldFont->elided(_title, available));
			p.setPen(onPlay ? st::windowFg : st::windowActiveTextFg);
			DrawMusicLabel(this, p, playRect(), Qt::AlignVCenter | Qt::AlignRight,
				QString::fromUtf8(Mokagram::Lang::Tr("Слушать альбом")));
		}, lifetime());
	}
protected:
	void mouseMoveEvent(QMouseEvent *event) override {
		AbstractButton::mouseMoveEvent(event);
		update();
	}
private:
	[[nodiscard]] QRect playRect() const {
		const auto w = st::semiboldFont->width(QString::fromUtf8(Mokagram::Lang::Tr("Слушать альбом")));
		return QRect(width() - 8 - w, 0, w, height());
	}
	QString _title;
};

[[nodiscard]] QString HomeReleaseFacts(
		int year,
		int count,
		const std::vector<Track> &tracks,
		bool complete) {
	auto facts = QStringList();
	if (year > 0) {
		facts.push_back(QString::number(year));
	}
	if (count > 0) {
		const auto last = count % 10;
		const auto tens = (count / 10) % 10;
		auto summary = (count == 1) ? PlaylistText("1 трек")
			: PlaylistText(tens == 1 ? "%1 треков"
				: last == 1 ? "%1 трек"
				: (last >= 2 && last <= 4) ? "%1 трека"
				: "%1 треков").arg(count);
		if (complete && tracks.size() == size_t(count)) {
			auto duration = qint64(0);
			for (const auto &track : tracks) {
				if (track.durationMs <= 0) {
					duration = 0;
					break;
				}
				duration += track.durationMs;
			}
			if (duration >= 1000) {
				summary = u"%1, %2"_q.arg(summary, Ui::FormatDurationWords(duration / 1000));
			}
		}
		facts.push_back(std::move(summary));
	}
	return facts.join(u" · "_q);
}

class PlaylistPreviewHeader final : public Ui::RpWidget {
public:
	PlaylistPreviewHeader(QWidget *parent, const Playlist &playlist)
	: RpWidget(parent)
	, _title(playlist.name)
	, _source(playlist.remote ? u"SoundCloud"_q : PlaylistText("Плейлист"))
	, _facts(HomeReleaseFacts(0, int(playlist.tracks.size()), playlist.tracks, true))
	, _cover(Ui::CreateChild<PlaylistCover>(this, playlist.tracks))
	, _play(Ui::CreateChild<Ui::RoundButton>(this,
		rpl::single(PlaylistText("Слушать")), BoxParts::PillActive()))
	, _shuffle(Ui::CreateChild<Ui::RoundButton>(this,
		rpl::single(PlaylistText("Перемешать")), BoxParts::PillLight())) {
		setAccessibleName(_title);
		for (const auto &track : playlist.tracks) {
			if (CanPlayTrack(track)) _playable.push_back(track);
		}
		if (_facts.isEmpty()) _facts = PlaylistText("Треков: %1").arg(0);
		for (const auto button : { _play, _shuffle }) {
			button->setFocusPolicy(Qt::TabFocus);
			button->setDisabled(_playable.empty());
		}
		_play->setClickedCallback([=] {
			if (playback().current) {
				Media::Player::instance()->playPause(AudioMsgId::Type::Song);
			} else {
				PlayAll(_playable, true);
			}
		});
		_shuffle->setClickedCallback([=] {
			if (_playable.empty()) return;
			Core::App().settings().setPlayerOrderMode(Media::OrderMode::Shuffle);
			Core::App().saveSettingsDelayed();
			PlayAll(_playable, true, nullptr, base::RandomIndex(int(_playable.size())));
		});
		const auto refresh = [=] {
			_play->setText(rpl::single(PlaylistText(playback().playing ? "Пауза" : "Слушать")));
		};
		SongPlaybackChanges() | rpl::on_next(refresh, lifetime());
		QueueState().changes.events() | rpl::on_next(refresh, lifetime());
		refresh();
	}

protected:
	int resizeGetHeight(int newWidth) override {
		const auto s = [](int value) { return style::ConvertScale(value); };
		const auto compact = newWidth < s(420);
		const auto side = s(compact ? 76 : 132);
		_cover->setGeometry(s(16), s(12), side, side);
		const auto left = compact ? s(16) : _cover->geometry().right() + s(20);
		const auto y = compact ? _cover->geometry().bottom() + s(12) : s(92);
		const auto available = std::max(newWidth - left - s(24), 0);
		const auto first = std::min(s(104), available / 2);
		_play->setFullWidth(first);
		_shuffle->setFullWidth(std::min(s(136), available - first));
		_play->move(left, y);
		_shuffle->move(left + first + s(8), y);
		return std::max(_cover->geometry().bottom(), y + _play->height()) + s(16);
	}
	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		const auto s = [](int value) { return style::ConvertScale(value); };
		const auto left = _cover->geometry().right() + s(20);
		const auto available = std::max(width() - left - s(16), 0);
		const auto line = [&](const QString &text, int y, int h) {
			DrawMusicLabel(this, p, QRect(left, s(y), available, s(h)),
				Qt::AlignVCenter | Qt::AlignLeft, p.fontMetrics().elidedText(text, Qt::ElideRight, available));
		};
		p.setPen(MusicSecondaryColor());
		p.setFont(st::normalFont);
		line(_source, 12, 19);
		auto font = st::semiboldFont->f;
		font.setPixelSize(s(25));
		p.setPen(st::windowFg);
		p.setFont(font);
		line(_title, 32, 32);
		p.setPen(MusicSecondaryColor());
		p.setFont(st::normalFont);
		line(_facts, 65, 20);
	}

private:
	HomeTrackPlaybackState playback() const {
		const auto &queue = QueueState();
		if (queue.index < 0 || queue.index >= int(_playable.size())
			|| !std::ranges::equal(queue.tracks, _playable, {}, &Track::id, &Track::id)) {
			return {};
		}
		return HomeTrackPlayback(_playable[queue.index].id);
	}
	QString _title;
	QString _source;
	QString _facts;
	PlaylistCover *_cover;
	Ui::RoundButton *_play;
	Ui::RoundButton *_shuffle;
	std::vector<Track> _playable;
};

[[nodiscard]] bool WaffleMotionEnabled() {
	return !anim::Disabled() && !PowerSaving::On(PowerSaving::kAnimations);
}

class WaffleButton final : public HomeTonalControl {
public:
	WaffleButton(QWidget *parent, QImage image, int index)
	: HomeTonalControl(parent)
	, _image(std::move(image))
	, _index(index) {
		setAccessibleName(PlaylistText("Вафля %1").arg(index + 1));
	}

	void floatAt(crl::time now) {
		constexpr auto kFloatPeriod = crl::time(6200);
		_phase = (now % kFloatPeriod) * (2. * std::numbers::pi / kFloatPeriod);
		update();
	}

protected:
	void onStateChanged(State was, StateChangeSource source) override {
		HomeTonalControl::onStateChanged(was, source);
		if (!((was ^ state()) & StateFlag::Down)) return;
		if (!WaffleMotionEnabled()) {
			_press.stop();
			return;
		}
		const auto down = isDown();
		const auto current = _press.value(down ? 0. : 1.);
		const auto from = (!down && isOver()) ? std::max(current, .5) : current;
		_press.start([this] { update(); }, from, down ? 1. : 0.,
			down ? 100 : 160, anim::easeOutQuint);
	}

	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		const auto hq = PainterHighQualityEnabler(p);
		const auto animated = WaffleMotionEnabled();
		const auto press = animated ? _press.value(isDown() ? 1. : 0.) : 0.;
		const auto phase = _phase + 1.7 * _index;
		const auto inset = style::ConvertScale(8);
		const auto available = rect().size() - QSize(2 * inset, 2 * inset);
		const auto size = QSizeF(_image.size()).scaled(available, Qt::KeepAspectRatio);
		p.save();
		p.translate(QRectF(rect()).center());
		if (animated) {
			p.translate(0., style::ConvertScale(4) * std::sin(phase));
		}
		p.rotate((_index % 2 ? 8. : -8.) + (animated ? 4. * std::cos(phase) : 0.));
		p.scale(1. - .08 * press, 1. - .18 * press);
		if (isDown() || isOver()) p.setOpacity(isDown() ? .84 : .94);
		p.drawImage(QRectF(-size.width() / 2., -size.height() / 2.,
			size.width(), size.height()), _image);
		p.restore();
		if (hasFocus()) {
			const auto stroke = style::ConvertScale(2);
			p.setPen(QPen(st::windowFg->c, stroke));
			p.setBrush(Qt::NoBrush);
			p.drawRoundedRect(rect().adjusted(stroke, stroke, -stroke, -stroke),
				inset, inset);
		}
	}

private:
	const QImage _image;
	const int _index;
	double _phase = 0.;
	Ui::Animations::Simple _press;
};

[[nodiscard]] QString ArtistLink(const ArtistInfo &artist) {
	const auto prefix = u"moka://artist?"_q;
	if (artist.id.startsWith(u"yt:"_q)) {
		// Local link targets are case folded. Preserve the channel ID in hex.
		return prefix + u"yt_"_q + QString::fromLatin1(artist.id.mid(3).toUtf8().toHex());
	}
	// Keep the decimal ID out of Telegram's automatic phone detection.
	if (artist.id.toULongLong()) return prefix + u"sc"_q + artist.id;
	return prefix + u"name_"_q + QString::fromLatin1(artist.name.trimmed().toUtf8().toHex());
}

class HomeAlbumHeader final : public Ui::RpWidget {
public:
	HomeAlbumHeader(
		QWidget *parent,
		Album album,
		QString facts,
		QString artistAvatarUrl,
		bool isTrack,
		Fn<void(QImage, QRect)> showCover,
		bool isArtist,
		QString bannerUrl,
		Fn<void()> openArtist,
		Fn<void()> bannerReady,
		const Track *waffleTrack)
	: RpWidget(parent)
	, _album(std::move(album))
	, _isArtist(isArtist)
	, _tyankaAvatar(isArtist && TyankaHikka::IsArtist(_album.title))
	, _kind(isTrack
		? QString()
		: isArtist ? PlaylistText("Исполнитель") : HomeReleaseKindText(_album.releaseKind))
	, _facts(std::move(facts))
	, _showCover(std::move(showCover)) {
		setToolTip(_album.title);
		setAccessibleName(_album.title);
		auto description = QStringList{ _kind, _facts };
		description.removeAll(QString());
		setAccessibleDescription(description.join(u" · "_q));
		_cover = Ui::CreateChild<HomeTonalControl>(this);
		_cover->setAccessibleName(PlaylistText("Открыть обложку"));
		_cover->setClickedCallback([=] { openCover(); });
		_cover->hide();
		_cover->paintOn([=](QPainter &p) {
			if (!_cover->hasFocus()) return;
			auto hq = PainterHighQualityEnabler(p);
			const auto s = [](int v) { return style::ConvertScale(v); };
			const auto radius = _isArtist ? _cover->width() / 2 : MusicControlRadius(s(16));
			p.setBrush(Qt::NoBrush);
			p.setPen(QPen(st::windowActiveTextFg->c, s(2)));
			PaintMusicRoundedRect(this, p, _cover->rect().adjusted(s(1), s(1), -s(1), -s(1)), radius);
		});

		if (!_isArtist && !_album.artist.trimmed().isEmpty()) {
			_authorWidth = st::semiboldFont->width(_album.artist);
		}
		if (_authorWidth > 0 && openArtist) {
			_artist = Ui::CreateChild<HomeTonalControl>(this);
			if (!artistAvatarUrl.isEmpty()) {
				_avatarSpace = style::ConvertScale(30);
				LoadImage(artistAvatarUrl, crl::guard(this, [=](QImage image) {
					_artistAvatar = std::move(image);
					_artist->update();
				}));
			}
			_artist->setToolTip(_album.artist);
			_artist->setAccessibleName(_album.artist);
			_artist->setClickedCallback(std::move(openArtist));
			_artist->paintOn([=](QPainter &p) {
				auto text = _artist->rect();
				const auto avatarSide = style::ConvertScale(24);
				if (_avatarSpace && text.width() > _avatarSpace) {
					const auto avatar = QRect(
						0, (text.height() - avatarSide) / 2, avatarSide, avatarSide);
					const auto hq = PainterHighQualityEnabler(p);
					auto clip = QPainterPath();
					clip.addEllipse(avatar);
					p.save();
					p.setClipPath(clip);
					paintArtwork(p, avatar, _artistAvatar);
					p.restore();
					text.setLeft(_avatarSpace);
				}
				auto font = st::semiboldFont->f;
				font.setUnderline(_artist->isOver() || _artist->isDown() || _artist->hasFocus());
				p.setFont(font);
				p.setPen(st::windowFg);
				DrawMusicLabel(this, p, text, Qt::AlignVCenter | Qt::AlignLeft,
					st::semiboldFont->elided(_album.artist, text.width()));
			});
		}
		LoadImage(ArtUrl(_album.artworkUrl, u"t500x500"_q), crl::guard(this, [=](QImage image) {
			_art = std::move(image);
			_cover->setVisible(!_art.isNull() && _identityOpacity >= .5);
			update();
		}));
		if (_isArtist && !bannerUrl.isEmpty()) {
			LoadImage(bannerUrl, crl::guard(this, [=](QImage image) {
				if (image.isNull()) return;
				_banner = std::move(image);
				_bannerTone = _banner.pixelColor(_banner.width() / 2, _banner.height() - 1);
				resizeToWidth(width());
				update();
				if (bannerReady) bannerReady();
			}));
		}
		if (waffleTrack) {
			setupWaffles(*waffleTrack);
		}
	}

	void setArtistDetails(QString stats, bool verified) {
		if (!stats.isEmpty()) _kind = std::move(stats);
		else if (verified) _kind = PlaylistText("Профиль подтверждён");
	}

	void setArtistShare(Fn<void()> callback) {
		_share = Ui::CreateChild<HomeShelfAction>(this, PlaylistText("Поделиться"),
			_album.title, std::move(callback));
		_shareWidth = _share->width();
		_share->show();
		resizeToWidth(width());
		positionActions();
	}

	void setArtistIdentityOpacity(double opacity) {
		if (_identityOpacity == opacity) return;
		_identityOpacity = opacity;
		_cover->setVisible(!_art.isNull() && opacity >= .5);
		update();
	}

	[[nodiscard]] QColor artistBannerColor() const {
		return _bannerTone.isValid() && _bannerTone.alpha()
			? anim::color(st::windowBg->c, _bannerTone, .16)
			: QColor();
	}

protected:
	void showEvent(QShowEvent *e) override {
		RpWidget::showEvent(e);
		updateWaffleMotion();
	}

	void hideEvent(QHideEvent *e) override {
		if (_waffleMotion.animating()) {
			_waffleMotion.stop();
		}
		RpWidget::hideEvent(e);
	}

	void resizeEvent(QResizeEvent *e) override {
		RpWidget::resizeEvent(e);
		positionActions();
		_cover->setGeometry(_layout.art);
		if (_artist) _artist->setGeometry(_layout.author);
		if (_waffles.front()) {
			for (auto i = 0; i != int(_waffles.size()); ++i) {
				const auto button = _waffles[i];
				const auto visible = _layout.waffles[i].width() > 0;
				if (visible) {
					button->setGeometry(_layout.waffles[i]);
				}
				button->setVisible(visible);
			}
			updateWaffleMotion();
		}
	}

	int resizeGetHeight(int newWidth) override {
		return geometryForWidth(newWidth).card.height();
	}

	void paintEvent(QPaintEvent *) override {
		const auto &layout = _layout;
		if (layout.card.isEmpty()) return;
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		const auto s = [](int v) { return style::ConvertScale(v); };
		PaintMusicCard(this, p, layout.card);
		if (!layout.banner.isEmpty()) {
			auto path = QPainterPath();
			const auto radius = BoxParts::CardRadius();
			path.addRoundedRect(layout.card, radius, radius);
			p.save();
			p.setClipPath(path);
			const auto bottom = layout.banner.y() + layout.banner.height();
			const auto fadeHeight = std::min(s(32), layout.banner.height());
			const auto band = QRect(layout.banner.x(), bottom - fadeHeight,
				layout.banner.width(), fadeHeight);
			p.save();
			p.setClipRect(layout.banner.adjusted(0, 0, 0, -fadeHeight), Qt::IntersectClip);
			paintArtwork(p, layout.banner, _banner);
			p.restore();

			const auto dpr = devicePixelRatioF();
			auto fade = QImage(QSize(
				int(std::ceil(band.width() * dpr)),
				int(std::ceil(band.height() * dpr))),
				QImage::Format_ARGB32_Premultiplied);
			fade.setDevicePixelRatio(dpr);
			fade.fill(Qt::transparent);
			{
				auto layer = QPainter(&fade);
				layer.setRenderHint(QPainter::SmoothPixmapTransform);
				paintArtwork(layer, layout.banner.translated(-band.topLeft()), _banner);
				layer.setCompositionMode(QPainter::CompositionMode_DestinationIn);
				auto alpha = QLinearGradient(0., 0., 0., fadeHeight);
				alpha.setColorAt(0., Qt::black);
				alpha.setColorAt(1., Qt::transparent);
				layer.fillRect(QRect(QPoint(), band.size()), alpha);
			}
			p.drawImage(band.topLeft(), fade);
			p.restore();
		}

		p.setOpacity(_identityOpacity);
		if (!layout.art.isEmpty()) {
			auto path = QPainterPath();
			if (_isArtist) {
				path.addEllipse(layout.art);
			} else {
				const auto radius = MusicControlRadius(s(16));
				path.addRoundedRect(layout.art, radius, radius);
			}
			p.save();
			p.setClipPath(path);
			paintArtwork(p, layout.art, _art);
			p.restore();
		}

		const auto paintText = [&](const QRect &rect, const QFont &font, const QString &text) {
			if (rect.isEmpty()) return;
			p.setFont(font);
			DrawMusicLabel(this, p, rect, Qt::AlignVCenter | Qt::AlignLeft,
				QFontMetrics(font).elidedText(text, Qt::ElideRight, rect.width()));
		};
		p.setPen(MusicSecondaryColor());
		paintText(layout.kind, st::normalFont->f, _kind);
		if (!_artist) paintText(layout.author, st::normalFont->f, _album.artist);
		paintText(layout.facts, st::normalFont->f, _facts);
		if (layout.inlineFacts) {
			paintText(layout.separator, st::normalFont->f, u"·"_q);
		}
		p.setPen(st::windowFg);
		auto font = st::semiboldFont->f;
		font.setPixelSize(layout.titleSize);
		paintText(layout.title, font, _album.title);
	}

private:
	void setupWaffles(const Track &track) {
		using Bark = TyankaHikka::WaffleBark;
		static constexpr auto kWaffles = std::to_array<std::pair<const char*, Bark>>({
			{ ":/gui/art/tyanka_waffle_rect.png", Bark::Double },
			{ ":/gui/art/tyanka_waffle_heart.png", Bark::Single },
			{ ":/gui/art/tyanka_waffle_round.png", Bark::Triple },
			{ ":/gui/art/tyanka_waffle_belgian.png", Bark::Alternate },
		});
		_waffleTrack = track;
		for (auto i = 0; i != int(kWaffles.size()); ++i) {
			const auto [resource, bark] = kWaffles[i];
			const auto button = _waffles[i] = Ui::CreateChild<WaffleButton>(
				this, QImage(QString::fromLatin1(resource)), i);
			button->hide();
			button->setClickedCallback([this, bark] {
				TyankaHikka::PlayWaffleBarks(_waffleTrack, bark);
			});
		}
		_waffleMotion.init([this](crl::time now) {
			if (!visibleRegion().isEmpty()) {
				for (const auto waffle : _waffles) waffle->floatAt(now);
			}
			return true;
		});
		anim::Disables() | rpl::on_next([this] { updateWaffleMotion(); }, lifetime());
		PowerSaving::Changes() | rpl::on_next([this] { updateWaffleMotion(); }, lifetime());
		// Qt can emit this signal outside Sandbox::notify().
		connect(qApp, &QGuiApplication::applicationStateChanged, this, [this] {
			updateWaffleMotion();
		}, Qt::QueuedConnection);
	}

	void updateWaffleMotion() {
		if (!_waffles.front()) return;
		const auto run = _waffles.front()->isVisible() && WaffleMotionEnabled()
			&& QGuiApplication::applicationState() == Qt::ApplicationActive;
		if (run && !_waffleMotion.animating()) {
			_waffleMotion.start();
		} else if (!run && _waffleMotion.animating()) {
			_waffleMotion.stop();
			for (const auto waffle : _waffles) waffle->update();
		}
	}

	[[nodiscard]] int waffleSide(int width) const {
		const auto s = [](int v) { return style::ConvertScale(v); };
		return (!_waffles.front() || width < s(560))
			? 0
			: std::clamp((width - s(440)) / 2 - s(20), s(48), s(80));
	}

	struct HeaderLayout {
		QRect card;
		QRect banner;
		QRect art;
		QRect kind;
		QRect title;
		QRect author;
		QRect separator;
		QRect facts;
		std::array<QRect, 4> waffles;
		int titleSize = 0;
		bool inlineFacts = false;
	};

	[[nodiscard]] HeaderLayout geometryForWidth(int width, bool place = false) const {
		auto result = baseGeometry(width);
		if (!_share) return result;
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto right = result.card.x() + result.card.width() - s(16);
		const auto w = std::min(_shareWidth, std::max(0, result.card.width() - 2 * s(16)));
		const auto h = s(40);
		const auto x = right - w;
		const auto alongside = x - result.title.left() >= s(180);
		const auto y = alongside ? result.art.center().y() - h / 2 : result.card.height();
		if (alongside) {
			result.title.setRight(x - s(8));
			result.kind.setRight(x - s(8));
		} else {
			result.card.setHeight(y + h + s(8));
		}
		if (place) _share->setGeometry(x, y, w, h);
		return result;
	}

	void positionActions() {
		_layout = geometryForWidth(width(), true);
	}

	[[nodiscard]] HeaderLayout baseGeometry(int width) const {
		const auto s = [](int v) { return style::ConvertScale(v); };
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustPlayerView(this)) {
			const auto metrics = RustPlayerView::HomeAlbumHeroMetrics{
				s(BoxParts::kOuterSide), s(4), s(6), s(8), s(12), s(16), s(20),
				s(480), s(420), s(112), s(220), s(64), s(88), s(128), s(200),
				s(28), s(36), s(32), s(60), s(28), s(40), s(48), s(24), s(48),
				s(560), s(440), s(48), s(80),
			};
			auto plan = RustPlayerView::HomeAlbumHeroPlan{};
			RustPlayerView::mokagram_home_album_hero_plan(
				width, metrics, _isArtist, !_banner.isNull(), _waffles.front() != nullptr, plan);
			auto text = RustPlayerView::HomeAlbumHeroText{};
			text.kindHeight = _kind.isEmpty() ? 0 : s(20);
			if (!_isArtist) {
				auto titleFont = st::semiboldFont->f;
				titleFont.setPixelSize(plan.titleSize);
				const auto titleMetrics = QFontMetrics(titleFont);
				text.titleHeight = titleMetrics.height();
				text.titleWidth = titleMetrics.horizontalAdvance(_album.title);
				text.authorWidth = _authorWidth + _avatarSpace;
				text.factsWidth = st::normalFont->width(_facts);
			}
			auto layout = RustPlayerView::HomeAlbumHeroLayout{};
			RustPlayerView::mokagram_home_album_hero_layout(plan, metrics, text, layout);
			auto result = HeaderLayout{
				.card = ViewRect(layout.card),
				.banner = ViewRect(layout.banner),
				.art = ViewRect(layout.art),
				.kind = ViewRect(layout.kind),
				.title = ViewRect(layout.title),
				.author = ViewRect(layout.author),
				.separator = ViewRect(layout.separator),
				.facts = ViewRect(layout.facts),
				.waffles = {},
				.titleSize = layout.titleSize,
				.inlineFacts = layout.inlineFacts,
			};
			for (auto i = 0; i != int(result.waffles.size()); ++i) {
				result.waffles[i] = ViewRect(layout.waffles[i]);
			}
			return result;
		}
#endif
		const auto waffle = waffleSide(width);
		const auto edge = s(BoxParts::kOuterSide);
		const auto side = edge + (waffle ? waffle + s(8) : 0);
		const auto cardWidth = std::max(width - 2 * side, 0);
		const auto inset = std::min(s(16), cardWidth / 2);
		const auto left = side + inset;
		const auto right = side + cardWidth - inset;
		const auto available = right - left;
		auto result = HeaderLayout();
		const auto compact = cardWidth < s(_isArtist ? 480 : 420);
		const auto hasBanner = _isArtist && !_banner.isNull();
		const auto bannerHeight = hasBanner ? std::clamp(cardWidth / 4, s(112), s(220)) : 0;
		result.banner = QRect(side, 0, cardWidth, bannerHeight);
		const auto body = bannerHeight + inset;
		const auto artSide = std::min(available, _isArtist
			? s(compact ? 64 : 88)
			: std::clamp(available / (compact ? 2 : 3), s(128), s(200)));
		result.titleSize = _isArtist
			? s(compact ? 28 : 36)
			: std::clamp(available / 12, s(32), s(60));
		auto titleFont = st::semiboldFont->f;
		titleFont.setPixelSize(result.titleSize);
		const auto titleMetrics = QFontMetrics(titleFont);
		const auto titleHeight = _isArtist
			? s(compact ? 40 : 48)
			: titleMetrics.height();
		const auto kindHeight = _kind.isEmpty() ? 0 : s(20);
		if (_isArtist) {
			const auto row = std::max(artSide, kindHeight + titleHeight);
			const auto textLeft = left + artSide + s(16);
			const auto textWidth = std::max(right - textLeft, 0);
			const auto textTop = body + (row - kindHeight - titleHeight) / 2;
			result.art = QRect(left, body + (row - artSide) / 2, artSide, artSide);
			result.kind = QRect(textLeft, textTop, textWidth, kindHeight);
			result.title = QRect(textLeft, textTop + kindHeight, textWidth, titleHeight);
			result.card = QRect(side, 0, cardWidth, body + row + inset);
		} else {
			const auto textLeft = compact ? left : left + artSide + s(20);
			const auto textWidth = std::max(right - textLeft, 0);
			const auto titleWidth = titleMetrics.horizontalAdvance(_album.title);
			if (titleWidth > textWidth) {
				result.titleSize = std::max(s(28),
					int(qint64(result.titleSize) * textWidth / titleWidth));
			}
			const auto authorWidth = _authorWidth + _avatarSpace;
			const auto factsWidth = st::normalFont->width(_facts);
			const auto separatorWidth = s(12);
			const auto both = authorWidth > 0 && factsWidth > 0;
			result.inlineFacts = both && authorWidth + separatorWidth + factsWidth <= textWidth;
			const auto hasMetadata = authorWidth > 0 || factsWidth > 0;
			const auto metadataHeight = !hasMetadata ? 0
				: (both && !result.inlineFacts) ? s(48) : s(24);
			const auto titleGap = hasMetadata ? s(6) : 0;
			const auto detailsHeight = kindHeight + titleHeight + titleGap + metadataHeight;
			const auto row = compact ? artSide + s(16) + detailsHeight
				: std::max(artSide, detailsHeight);
			const auto textTop = compact ? body + artSide + s(16) : body + (row - detailsHeight) / 2;
			result.art = QRect(compact ? left + (available - artSide) / 2 : left,
				compact ? body : body + (row - artSide) / 2, artSide, artSide);
			result.kind = QRect(textLeft, textTop, textWidth, kindHeight);
			result.title = QRect(textLeft, textTop + kindHeight, textWidth, titleHeight);
			const auto metadataTop = textTop + kindHeight + titleHeight + titleGap;
			result.author = QRect(textLeft, metadataTop, std::min(textWidth, authorWidth), s(24));
			const auto factsLeft = result.inlineFacts ? textLeft + authorWidth + separatorWidth
				: textLeft;
			const auto factsTop = result.inlineFacts || !authorWidth
				? metadataTop : metadataTop + s(24);
			result.separator = QRect(textLeft + authorWidth + s(4), metadataTop,
				separatorWidth - s(4), s(24));
			result.facts = QRect(factsLeft, factsTop, right - factsLeft, factsWidth ? s(24) : 0);
			result.card = QRect(side, 0, cardWidth, body + row + inset);
		}
		if (waffle > 0) {
			for (auto i = 0; i != int(result.waffles.size()); ++i) {
				const auto x = (i < 2) ? edge : width - edge - waffle;
				const auto center = result.card.height() * (1 + 2 * (i % 2)) / 4;
				result.waffles[i] = QRect(x, center - waffle / 2, waffle, waffle);
			}
		}
		return result;
	}

	static void paintArtwork(QPainter &p, const QRect &rect, const QImage &image) {
		if (image.isNull()) {
			p.fillRect(rect, st::windowBgOver);
			return;
		}
		const auto scale = std::min(
			double(image.width()) / rect.width(), double(image.height()) / rect.height());
		const auto sourceWidth = rect.width() * scale;
		const auto sourceHeight = rect.height() * scale;
		p.drawImage(rect, image, QRectF(
			(image.width() - sourceWidth) / 2., (image.height() - sourceHeight) / 2.,
			sourceWidth, sourceHeight));
	}

	void openCover() {
		if (_art.isNull() || _identityOpacity < .5) return;
		const auto show = [this] {
			const auto rect = _cover->rect();
			_showCover(_art, QRect(_cover->mapToGlobal(rect.topLeft()), rect.size()));
		};
		if (!_tyankaAvatar) {
			show();
			return;
		}
		constexpr auto kAvatarClickGap = 800;
		const auto now = crl::now();
		if (now - _lastAvatarClick >= kAvatarClickGap) {
			_avatarClicks = 0;
		}
		_lastAvatarClick = now;
		if (++_avatarClicks == 6) {
			_avatarClicks = 0;
			TyankaHikka::Unlock();
		} else if (_avatarClicks == 1) {
			QTimer::singleShot(kAvatarClickGap, this, [=, this] {
				if (_avatarClicks == 1 && _lastAvatarClick == now
					&& _identityOpacity >= .5) {
					show();
				}
			});
		}
	}

	Album _album;
	bool _isArtist = false;
	bool _tyankaAvatar = false;
	int _avatarClicks = 0;
	crl::time _lastAvatarClick = 0;
	QString _kind;
	QString _facts;
	HeaderLayout _layout;
	HomeShelfAction *_share = nullptr;
	int _shareWidth = 0;
	QImage _art;
	QImage _artistAvatar;
	QImage _banner;
	QColor _bannerTone;
	Fn<void(QImage, QRect)> _showCover;
	HomeTonalControl *_cover = nullptr;
	HomeTonalControl *_artist = nullptr;
	int _authorWidth = 0;
	int _avatarSpace = 0;
	double _identityOpacity = 1.;
	Track _waffleTrack;
	std::array<WaffleButton*, 4> _waffles = {};
	Ui::Animations::Basic _waffleMotion;
};

class HomeArtistSummaryCard final : public HomeTonalControl {
public:
	HomeArtistSummaryCard(
		QWidget *parent,
		QString artworkUrl,
		QString counts,
		QString title,
		QString action,
		Fn<void()> toggle)
	: HomeTonalControl(parent)
	, _title(std::move(title))
	, _counts(std::move(counts))
	, _action(std::move(action)) {
		_actionWidth = st::semiboldFont->width(_action);
		setAccessibleName(_title + u" · "_q + _counts + u" · "_q + _action);
		setClickedCallback(std::move(toggle));
		LoadImage(ArtUrl(artworkUrl, u"t200x200"_q), crl::guard(this, [=](QImage image) {
			_art = std::move(image);
			update();
		}));
	}

protected:
	int resizeGetHeight(int newWidth) override {
		return style::ConvertScale(compact(newWidth) ? 128 : 84);
	}

	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		PaintHomeSurface(this, p, rect(), isOver() ? 1. : 0., isDown(), hasFocus());
		const auto layout = likesLayout(width());
		PaintHomeCover(this, p, myrtlrect(layout.artwork), _art);
		const auto leading = Qt::AlignVCenter | Qt::AlignAbsolute
			| (rtl() ? Qt::AlignRight : Qt::AlignLeft);
		p.setFont(st::semiboldFont);
		p.setPen(st::windowFg);
		DrawMusicLabel(this, p, myrtlrect(layout.title),
			leading, st::semiboldFont->elided(_title, layout.title.width()));
		p.setFont(st::normalFont);
		p.setPen(st::windowSubTextFg);
		DrawMusicLabel(this, p, myrtlrect(layout.counts),
			leading, st::normalFont->elided(_counts, layout.counts.width()));
		p.setFont(st::semiboldFont);
		p.setPen(st::windowFg);
		DrawMusicLabel(this, p, myrtlrect(layout.action), Qt::AlignCenter,
			st::semiboldFont->elided(_action, layout.action.width()));
	}

private:
	struct LikesGeometry {
		QRect artwork, title, counts, action;
	};

	[[nodiscard]] LikesGeometry likesLayout(int width) const {
		const auto s = [](int value) { return style::ConvertScale(value); };
		const auto side = s(14);
		const auto coverSide = s(56);
		const auto actionInset = s(kHomeShelfActionInset);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustPlayerView(this)) {
			auto layout = RustPlayerView::HomeArtistLikesLayout{};
			RustPlayerView::mokagram_home_artist_likes_layout(width, {
				{ side, side, coverSide, coverSide },
				_actionWidth, s(244), s(15), actionInset, s(12),
				s(22), s(78), s(40), s(16), s(24), s(43), s(22),
			}, layout);
			return { ViewRect(layout.artwork), ViewRect(layout.title),
				ViewRect(layout.counts), ViewRect(layout.action) };
		}
#endif
		const auto artwork = QRect(side, side, coverSide, coverSide);
		const auto left = artwork.right() + s(15);
		const auto stacked = compact(width);
		const auto actionWidth = std::min(_actionWidth, std::max(width - 2 * actionInset, 0));
		const auto action = QRect(width - actionInset - actionWidth,
			stacked ? s(78) : s(22), actionWidth, s(40));
		const auto right = stacked ? width - side : action.x() - s(12);
		const auto available = std::max(right - left, 0);
		return { artwork, QRect(left, s(16), available, s(24)),
			QRect(left, s(43), available, s(22)), action };
	}

	[[nodiscard]] bool compact(int width) const {
		const auto reserve = style::ConvertScale(244);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustPlayerView(this)) {
			return RustPlayerView::mokagram_home_artist_likes_compact(width, _actionWidth, reserve);
		}
#endif
		return width < _actionWidth + reserve;
	}

	QString _title;
	QString _counts;
	QString _action;
	int _actionWidth = 0;
	QImage _art;
};

using DiscographyFilter = RustPlayerView::DiscographyFilter;

class MusicChoiceChip final : public HomeTonalControl {
public:
	void setSelected(bool selected) {
		_selected = selected;
		update();
	}

	MusicChoiceChip(QWidget *parent, QString label, bool selected, bool pill = false)
	: HomeTonalControl(parent)
	, _label(std::move(label))
	, _selected(selected)
	, _pill(pill) {
		setAccessibleName(_label);
		setNaturalWidth(st::semiboldFont->width(_label) + style::ConvertScale(24));
	}

	Ui::AccessibilityState accessibilityState() const override {
		auto result = HomeTonalControl::accessibilityState();
		result.checkable = true;
		result.checked = _selected;
		return result;
	}

protected:
	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto material = Appearance::UseMaterial3();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		auto paint = RustPlayerView::HomeChoiceChipPaint{};
		RustPlayerView::mokagram_home_choice_chip_paint(
			{ width(), height() }, { s(1), s(4) }, s(16), material,
			_selected, isOver(), isDown(), hasFocus(), paint);
		const auto shape = QRect(
			paint.shape.x, paint.shape.y, paint.shape.width, paint.shape.height);
		if (material) {
			const auto base = paint.selectionTint > 0.
				? anim::color(st::windowBg->c, st::windowBgActive->c, paint.selectionTint)
				: st::windowBg->c;
			p.setBrush(anim::color(base, st::windowFg->c, paint.stateTint));
		} else {
			using Fill = RustPlayerView::HomeChipFill;
			p.setBrush(paint.legacyFill == Fill::Ripple ? st::windowBgRipple
				: paint.legacyFill == Fill::Hover ? st::windowBgOver : st::windowBg);
		}
		const auto focus = paint.focusRing;
		const auto emphasize = paint.emphasizeLabel;
		const auto labelWidth = paint.labelWidth;
#else
		const auto shape = rect().adjusted(s(1), s(4), -s(1), -s(4));
		if (material) {
			const auto base = _selected
				? anim::color(st::windowBg->c, st::windowBgActive->c, .24)
				: st::windowBg->c;
			p.setBrush(anim::color(base, st::windowFg->c, isDown() ? .12 : isOver() ? .08 : 0.));
		} else {
			p.setBrush(isDown() ? st::windowBgRipple
				: (_selected || isOver()) ? st::windowBgOver : st::windowBg);
		}
		const auto focus = hasFocus();
		const auto emphasize = !material && _selected;
		const auto labelWidth = std::max(shape.width() - s(16), 0);
#endif
		p.setPen(focus
			? QPen(st::windowActiveTextFg->c, s(2))
			: QPen(Qt::NoPen));
		if (_pill && _selected) {
			p.setBrush(isDown() || isOver() ? st::activeButtonBgOver : st::activeButtonBg);
			if (focus) p.setPen(QPen(st::activeButtonFg->c, s(2)));
		}
		const auto radius = _pill ? shape.height() / 2. : MusicControlRadius(s(8));
		PaintMusicRoundedRect(this, p, shape, radius);
		const auto font = st::semiboldFont;
		p.setFont(font);
		p.setPen((_pill && _selected) ? st::activeButtonFg : emphasize ? st::windowActiveTextFg : st::windowFg);
		DrawMusicLabel(this, p, shape, Qt::AlignCenter,
			font->elided(_label, labelWidth));
	}

private:
	QString _label;
	bool _selected = false;
	const bool _pill;
};

[[nodiscard]] std::shared_ptr<HistoryView::StickerPlayer> MusicStickerPlayer(
		not_null<Data::DocumentMedia*> media,
		QSize box) {
	const auto document = media->owner();
	const auto info = document->sticker();
	if (info->isLottie()) {
		return std::make_shared<HistoryView::LottiePlayer>(
			ChatHelpers::LottiePlayerFromDocument(
				media,
				ChatHelpers::StickerLottieSize::ChatIntroHelloSticker,
				box,
				Lottie::Quality::High));
	} else if (info->isWebm()) {
		return std::make_shared<HistoryView::WebmPlayer>(
			document->location(), media->bytes(), box);
	}
	return std::make_shared<HistoryView::StaticStickerPlayer>(
		document->location(), media->bytes(), box);
}

class WavePlayButton final : public QToolButton {
public:
	explicit WavePlayButton(QWidget *parent) : QToolButton(parent) {
		setCursor(Qt::PointingHandCursor);
		setFocusPolicy(Qt::TabFocus);
		setAttribute(Qt::WA_NoMousePropagation);
		connect(this, &QToolButton::pressed, this, [this] { animateFeedback(); });
		connect(this, &QToolButton::released, this, [this] { animateFeedback(); });
	}

	void setPlayback(bool playing, bool loading) {
		if (_playing == playing && isEnabled() == !loading && !accessibleName().isEmpty()) return;
		_playing = playing;
		setEnabled(!loading);
		const auto label = PlaylistText(loading ? "Подбираю музыку под ваш вкус…"
			: playing ? "Пауза" : "Воспроизвести");
		setAccessibleName(label + u": "_q + PlaylistText("mokaWave"));
		setToolTip(label);
		animateFeedback();
		update();
	}

protected:
	void enterEvent(QEnterEvent *event) override {
		QToolButton::enterEvent(event);
		animateFeedback();
	}

	void leaveEvent(QEvent *event) override {
		QToolButton::leaveEvent(event);
		animateFeedback();
	}

	void paintEvent(QPaintEvent *) override {
		using namespace IslandGlyphs;
		auto p = QPainter(this);
		const auto hq = PainterHighQualityEnabler(p);
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto feedback = _feedback.value(_target);
		const auto hover = std::max(0., feedback);
		const auto press = std::max(0., -feedback);
		const auto inset = s(2) * (1. - hover) + s(3) * press;
		const auto face = QRectF(rect()).adjusted(inset, inset, -inset, -inset);
		const auto fill = anim::color(st::activeButtonBg->c, st::activeButtonBgOver->c, hover);
		const auto ink = Ui::CountContrast(fill, st::activeButtonFg->c) >= 3.
			? st::activeButtonFg->c : ContrastingForeground(fill);
		p.setOpacity(isEnabled() ? 1. : .5);
		p.setPen(Qt::NoPen);
		p.setBrush(anim::color(fill, ink, .14 * press));
		const auto radius = _playing && Appearance::UseMaterial3()
			? face.height() * .34 : face.height() / 2.;
		p.drawRoundedRect(face, radius, radius);
		const auto center = face.center() + QPointF(_playing ? 0 : s(1), 0);
		PaintIslandGlyph(p, _playing ? kGlyphPause : kGlyphPlay, center,
			_playing ? s(22) : s(26), ink);
		if (hasFocus()) {
			const auto gap = s(3);
			p.setPen(QPen(ink, s(2)));
			p.setBrush(Qt::NoBrush);
			p.drawRoundedRect(face.adjusted(gap, gap, -gap, -gap), radius - gap, radius - gap);
		}
	}

private:
	void animateFeedback() {
		const auto next = !isEnabled() ? 0. : isDown() ? -1. : underMouse() ? 1. : 0.;
		if (_target == next) return;
		const auto from = _feedback.value(_target);
		_target = next;
		if (anim::Disabled() || PowerSaving::On(PowerSaving::kAnimations)) {
			_feedback.stop();
			update();
		} else {
			_feedback.start([this] { update(); }, from, next,
				isDown() ? 90 : 160, anim::easeOutCubic);
		}
	}

	Ui::Animations::Simple _feedback;
	double _target = 0.;
	bool _playing = false;
};

class HomeWave final : public Ui::RpWidget {
public:
	HomeWave(
		QWidget *parent,
		not_null<Window::SessionController*> controller,
		rpl::producer<std::vector<DocumentData*>> mascots)
	: RpWidget(parent)
	, _play(Ui::CreateChild<WavePlayButton>(this)) {
		connect(_play, &QToolButton::clicked, this, [=] {
			if (playback().current) {
				Media::Player::instance()->playPause(AudioMsgId::Type::Song);
			} else {
				StartWave(controller);
			}
		});
		const auto labels = std::array{ "Микс", "Спокойно", "Энергично", "Новинки" };
		for (auto i = 0; i != int(labels.size()); ++i) {
			const auto mode = WaveMode(i);
			_modes[i] = Ui::CreateChild<MusicChoiceChip>(this, PlaylistText(labels[i]), false, true);
			_modes[i]->setClickedCallback([=] {
				auto &queue = QueueState();
				if (queue.waveChoice == mode) return;
				const auto restart = queue.pendingWave || playback().playing;
				queue.waveChoice = mode;
				queue.waveError.clear();
				if (restart) {
					StartWave(controller);
				} else {
					refresh();
				}
			});
		}
		std::move(mascots) | rpl::on_next([this](const std::vector<DocumentData*> &docs) {
			_docs = docs;
			selectMascot();
		}, lifetime());
		_timer.setInterval(40);
		connect(&_timer, &QTimer::timeout, this, [this] {
			if (!visibleRegion().isEmpty()) update();
		});
		connect(qApp, &QGuiApplication::applicationStateChanged, this, [this] {
			updateMotion();
		}, Qt::QueuedConnection);
		anim::Disables() | rpl::on_next([this] { updateMotion(); }, lifetime());
		PowerSaving::Changes() | rpl::on_next([this] { updateMotion(); }, lifetime());
		SongPlaybackChanges() | rpl::on_next([this] { refresh(); }, lifetime());
		QueueState().changes.events() | rpl::on_next([this] { refresh(); }, lifetime());
		refresh();
	}

protected:
	int resizeGetHeight(int newWidth) override {
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto side = s(BoxParts::kOuterSide);
		const auto left = side + s(16);
		const auto available = std::max(0, newWidth - 2 * left);
		_play->setGeometry(left, s(16), s(56), s(56));
		auto total = -s(8);
		for (const auto chip : _modes) total += chip->naturalWidth() + s(8);
		const auto stacked = available < total + s(400);
		auto x = stacked ? 0 : available - total;
		auto y = stacked ? s(80) : s(24);
		const auto end = stacked ? available : x - s(16);
		const auto art = std::clamp(end - s(340), std::min(end, s(72)), end);
		const auto size = std::min(s(72), art);
		const auto center = std::clamp(available / 2, end - art / 2, end - size / 2);
		_mascotRect = QRect(left + center - size / 2, s(44) - size / 2, size, size);
		_wing = std::min(s(300), std::max(0, std::min(end - center,
			center - s(340)) - size / 2 - s(8)));
		_textWidth = std::max(0, center - size / 2 - _wing - s(88));
		for (const auto chip : _modes) {
			const auto w = std::min(available, chip->naturalWidth());
			if (x && x + w > available) {
				x = 0;
				y += s(40);
			}
			chip->setGeometry(left + x, y, w, s(40));
			x += w + s(8);
		}
		return stacked ? y + s(52) : s(88);
	}

	void showEvent(QShowEvent *event) override {
		RpWidget::showEvent(event);
		updateMotion();
	}

	void hideEvent(QHideEvent *event) override {
		_timer.stop();
		RpWidget::hideEvent(event);
	}

	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto side = s(BoxParts::kOuterSide);
		const auto card = rect().adjusted(side, 0, -side, 0);
		const auto surface = MusicCardColor();
		const auto [accent, end] = gradientColors();
		const auto time = _timer.isActive() ? crl::now() / 1000. : 0.;
		const auto middle = double(_mascotRect.center().x() - side) / std::max(1, card.width());
		auto gradient = QLinearGradient(card.topLeft(), card.bottomRight());
		gradient.setColorAt(0., anim::color(surface, accent, .18));
		gradient.setColorAt(std::clamp(middle, 0., 1.), anim::color(surface, accent, .32));
		gradient.setColorAt(1., anim::color(surface, end, .16));
		p.setPen(Qt::NoPen);
		p.setBrush(gradient);
		const auto radius = MusicControlRadius(s(BoxParts::kCardRadius));
		p.drawRoundedRect(card, radius, radius);
		paintMascot(p, time, surface, accent);
		const auto x = side + s(88);
		auto font = st::semiboldFont->f;
		font.setPixelSize(s(22));
		p.setFont(font);
		p.setPen(st::windowFg);
		DrawMusicLabel(this, p, QRect(x, s(18), _textWidth, s(28)),
			Qt::AlignVCenter | Qt::AlignLeft,
			QFontMetrics(font).elidedText(PlaylistText("mokaWave"), Qt::ElideRight, _textWidth));
		p.setFont(st::normalFont);
		p.setPen(anim::color(st::windowFg->c, surface, .19));
		DrawMusicLabel(this, p, QRect(x, s(48), _textWidth, s(22)),
			Qt::AlignVCenter | Qt::AlignLeft, st::normalFont->elided(_subtitle, _textWidth));
	}

private:
	struct GradientColors {
		QColor accent;
		QColor end;
	};

	[[nodiscard]] GradientColors gradientColors() {
		auto accent = st::windowBgActive->c;
		auto end = accent;
		switch (_gradientMode) {
		case WaveMode::Mix:
			break;
		case WaveMode::Chill:
			accent = anim::color(st::msgFile2Bg->c, st::msgFile1Bg->c, .35);
			end = st::msgFile1Bg->c;
			break;
		case WaveMode::Energy:
			accent = st::msgFile3Bg->c;
			end = st::msgFile4Bg->c;
			break;
		case WaveMode::Fresh:
			accent = st::premiumButtonBg2->c;
			end = st::premiumButtonBg3->c;
			break;
		}
		const auto progress = _gradientFade.value(1.);
		if (progress >= 1.) return { accent, end };
		return {
			anim::color(_gradientFrom.accent, accent, progress),
			anim::color(_gradientFrom.end, end, progress),
		};
	}

	void selectMascot() {
		if (_docs.empty()) return;
		const auto doc = _docs[int(QueueState().waveChoice) % _docs.size()];
		if (_document == doc) return;
		_document = doc;
		_download.destroy();
		_player.reset();
		const auto media = doc->createMediaView();
		media->checkStickerLarge();
		rpl::single() | rpl::then(
			doc->session().downloaderTaskFinished()
		) | rpl::filter([=] {
			return media->loaded();
		}) | rpl::take(1) | rpl::on_next([=] {
			if (!media->owner()->sticker()) return;
			const auto side = style::ConvertScale(72);
			_player = MusicStickerPlayer(media.get(), QSize(side, side));
			_player->setRepaintCallback(crl::guard(this, [this] { update(_mascotRect); }));
			update(_mascotRect);
		}, _download);
	}

	void paintMascot(QPainter &p, double time, QColor surface, QColor accent) {
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto center = QRectF(_mascotRect).center();
		const auto step = s(9);
		const auto bar = s(4);
		const auto count = _wing / step;
		for (auto i = 0; i < count; ++i) {
			const auto fade = 1. - i / double(count);
			const auto pulse = .5 + .3 * std::sin(i * .83 - time * 3.8)
				+ .2 * std::sin(i * 1.71 + time * 2.4);
			const auto h = bar + s(44) * pulse * fade;
			const auto dx = _mascotRect.width() / 2. + s(8) + i * step;
			p.setBrush(anim::color(surface, accent, .23 + fade * .56));
			for (const auto sign : { -1, 1 }) {
				p.drawRoundedRect(QRectF(center.x() + sign * dx - bar / 2.,
					center.y() - h / 2., bar, h), bar / 2., bar / 2.);
			}
		}
		if (!_player || !_player->ready() || _mascotRect.isEmpty()) return;
		const auto moving = _timer.isActive();
		const auto frame = _player->frame(_mascotRect.size(), Qt::transparent,
			false, crl::now(), !moving).image;
		if (frame.isNull()) return;
		p.drawImage(_mascotRect, frame);
		if (moving) _player->markFrameShown();
	}

	HomeTrackPlaybackState playback() const {
		const auto &queue = QueueState();
		if (queue.wave != queue.waveChoice) return {};
		const auto state = Media::Player::instance()->getState(AudioMsgId::Type::Song);
		return UsesQueue(state.id) ? HomePlaybackState(state.state) : HomeTrackPlaybackState();
	}

	void refresh() {
		const auto &queue = QueueState();
		if (_gradientMode != queue.waveChoice) {
			_gradientFrom = gradientColors();
			_gradientMode = queue.waveChoice;
			_gradientFade.stop();
			if (isVisible() && !anim::Disabled() && !PowerSaving::On(PowerSaving::kAnimations)) {
				_gradientFade.start([this] { update(); }, 0., 1., 300, anim::easeOutCubic);
			}
		}
		const auto state = playback();
		for (auto i = 0; i != int(_modes.size()); ++i) {
			_modes[i]->setSelected(queue.waveChoice == WaveMode(i));
		}
		selectMascot();
		_play->setPlayback(state.playing, bool(queue.pendingWave));
		_subtitle = queue.pendingWave ? PlaylistText("Подбираю музыку под ваш вкус…")
			: !queue.waveError.isEmpty() ? queue.waveError
			: state.current ? queue.current.title
			: PlaylistText("Музыка по вашему вкусу без остановки");
		setToolTip(_subtitle);
		updateMotion();
		update();
	}

	void updateMotion() {
		if (anim::Disabled() || PowerSaving::On(PowerSaving::kAnimations)) {
			_gradientFade.stop();
		}
		if (isVisible() && playback().playing && !anim::Disabled()
			&& !PowerSaving::On(PowerSaving::kAnimations)
			&& QGuiApplication::applicationState() == Qt::ApplicationActive) {
			if (!_timer.isActive()) _timer.start();
		} else {
			_timer.stop();
			update();
		}
	}

	WaveMode _gradientMode = QueueState().waveChoice;
	GradientColors _gradientFrom;
	Ui::Animations::Simple _gradientFade;
	WavePlayButton *_play;
	std::array<MusicChoiceChip*, 4> _modes = {};
	QString _subtitle;
	int _textWidth = 0;
	QRect _mascotRect;
	int _wing = 0;
	std::vector<DocumentData*> _docs;
	DocumentData *_document = nullptr;
	std::shared_ptr<HistoryView::StickerPlayer> _player;
	rpl::lifetime _download;
	QTimer _timer;
};

class WrappedView final : public Ui::RpWidget {
	enum class Export { Share, Combined, Separate, Current };
	enum class Page { Time, Activity, Tracks, Artists, Summary };
	static constexpr auto kDuration = 7000;
	static constexpr auto kWidth = 360;
	static constexpr auto kHeight = 640;

public:
	WrappedView(
		QWidget *parent,
		not_null<Window::SessionController*> controller,
		not_null<Ui::ScrollArea*> viewport,
		Fn<void()> dismiss)
	: RpWidget(parent)
	, _controller(controller)
	, _viewport(viewport)
	, _dismiss(std::move(dismiss)) {
		for (auto i = 0; i != 2; ++i) {
			const auto button = _modes[i] = Ui::CreateChild<MusicChoiceChip>(
				this, PlaylistText(i ? "Сводка" : "Сторис"), i == 0);
			button->setClickedCallback([=] {
				if (_overview == bool(i)) return;
				cancelExport();
				_overview = bool(i);
				_modes[0]->setSelected(!_overview);
				_modes[1]->setSelected(_overview);
				_share->setVisible(!_overview && !_pages.empty());
				_download->setVisible(!_overview && !_pages.empty());
				pause(_overview || _pages.empty() || !motion());
				resizeToWidth(width());
				update();
			});
		}
		const auto labels = std::array{
			QString::number(_today.year()), PlaylistText("Этот месяц"),
			PlaylistText("Прошлый месяц"), QString::number(_today.year() - 1),
		};
		for (auto i = 0; i != int(labels.size()); ++i) {
			auto button = _periods[i] = Ui::CreateChild<MusicChoiceChip>(
				this, labels[i], i == 0);
			button->setClickedCallback([=] {
				_periods[_selected]->setSelected(false);
				_selected = i;
				_periods[i]->setSelected(true);
				refresh();
				resizeToWidth(width());
			});
		}
		_share->setClickedCallback([=] {
			if (_exporting) cancelExport();
			else chooseAudio(Export::Share);
		});

		_download->setClickedCallback([=] {
			if (_exporting) return cancelExport();
			pause(true);
			_saveMenu = base::make_unique_q<Ui::PopupMenu>(this);
			const auto add = [&](const char *label, Export mode) {
				_saveMenu->addAction(PlaylistText(label), crl::guard(this, [=] {
					crl::on_main(this, [=] { chooseAudio(mode); });
				}));
			};
			add("Все сторис одним видео", Export::Combined);
			add("Каждую сторис отдельно", Export::Separate);
			add("Только эту сторис", Export::Current);
			_saveMenu->popup(_download->mapToGlobal(QPoint()));
		});
		_download->setFocusPolicy(Qt::TabFocus);
		_share->setFocusPolicy(Qt::TabFocus);
		setFocusPolicy(Qt::StrongFocus);
		QObject::connect(&_timer, &QTimer::timeout, this, [=] {
			const auto now = crl::now();
			const auto delta = std::clamp<crl::time>(now - _last, 0, 100);
			_last = now;
			if (!active()) return;
			_elapsed += delta;
			if (_elapsed >= kDuration) {
				if (_index + 1 == int(_pages.size())) {
					pause(true);
				} else {
					step(1);
				}
			}
			update(_card);
		});
		refresh();
		_viewport->heightValue() | rpl::on_next([=] {
			if (width()) resizeToWidth(width());
		}, lifetime());
	}

	~WrappedView() override {
		if (_exporting) _exporting->store(true);
	}

protected:
	int resizeGetHeight(int newWidth) override {
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto w = std::min(newWidth, s(480));
		const auto left = (newWidth - w) / 2;
		auto x = 0;
		const auto modeWidth = std::min(w / 2 - s(4), s(128));
		for (auto i = 0; i != 2; ++i) {
			_modes[i]->setGeometry(newWidth / 2 + (i ? s(4) : -modeWidth - s(4)),
				0, modeWidth, s(40));
		}
		auto y = s(44);
		for (const auto button : _periods) {
			const auto bw = std::min(w, button->naturalWidth());
			if (x && x + bw > w) {
				x = 0;
				y += s(40);
			}
			button->setGeometry(left + x, y, bw, s(40));
			x += bw + s(8);
		}
		y += s(48);
		if (_overview) {
			_card = {};
			const auto panel = std::min(newWidth, s(1000));
			_content = QRect((newWidth - panel) / 2, y, panel, 0);
			y = layoutReport(nullptr);
		} else if (_report.plays) {
			const auto stacked = w < s(360);
			const auto available = _viewport->height() - y - s(stacked ? 176 : 128);
			const auto side = std::min(w, std::clamp(
				available * 9 / 16, s(260), s(440)));
			_card = QRect((newWidth - side) / 2, y, side, side * 16 / 9);
			y += _card.height() + s(8);
			const auto saveWidth = stacked ? w : s(128);
			_share->setFullWidth(stacked ? w : w - saveWidth - s(8));
			_share->move(left, y);
			_download->setFullWidth(saveWidth);
			if (stacked) y += _share->height() + s(8);
			_download->move(left + w - saveWidth, y);
			y += std::max(_share->height(), _download->height()) + s(12);
		} else {
			_card = {};
		}
		_note->resizeToWidth(std::max(w, 1));
		_note->move(left, y);
		return y + _note->height() + s(20);
	}

	void mousePressEvent(QMouseEvent *e) override {
		if (_exporting) return;
		if (e->button() == Qt::LeftButton && _card.contains(e->pos())) {
			setFocus();
			const auto offset = e->pos().x() - _card.left();
			if (offset < _card.width() / 3) {
				step(-1);
			} else if (offset >= _card.width() * 2 / 3) {
				step(1);
			} else {
				pause(!_paused);
			}
		} else {
			RpWidget::mousePressEvent(e);
		}
	}

	void keyPressEvent(QKeyEvent *e) override {
		if (!_exporting && !_overview && !_pages.empty() && e->modifiers() == Qt::NoModifier) {
			if (e->key() == Qt::Key_Left) return step(-1);
			if (e->key() == Qt::Key_Right) return step(1);
			if (e->key() == Qt::Key_Space) return pause(!_paused);
		}
		RpWidget::keyPressEvent(e);
	}

	void paintEvent(QPaintEvent *) override {
		if (_overview) {
			auto p = QPainter(this);
			auto hq = PainterHighQualityEnabler(p);
			layoutReport(&p);
			return;
		}
		if (_card.isEmpty() || _pages.empty()) return;
		auto p = QPainter(this);
		auto clip = QPainterPath();
		const auto radius = MusicControlRadius(style::ConvertScale(BoxParts::kCardRadius));
		clip.addRoundedRect(_card, radius, radius);
		p.setClipPath(clip);
		p.translate(_card.topLeft());
		const auto story = snapshot(_pages[_index], motion() && active());
		drawStory(p, _card.size(), story, motion() ? _elapsed / 1000. : 1.5);
		const auto ink = story.ink;
		const auto bg = story.background;
		const auto count = int(_pages.size());
		const auto width = (kWidth - 36.) / count;
		for (auto i = 0; i != count; ++i) {
			const auto bar = QRectF(20 + i * width, 16, width - 4, 3);
			p.fillRect(bar, anim::color(bg, ink, .25));
			const auto fraction = (i == _index)
				? std::min(1., _elapsed / double(kDuration)) : (i < _index ? 1. : 0.);
			p.fillRect(QRectF(bar.x(), bar.y(), bar.width() * fraction, bar.height()), ink);
		}
	}

private:
	[[nodiscard]] bool motion() const {
		return !anim::Disabled() && !PowerSaving::On(PowerSaving::kAnimations);
	}

	[[nodiscard]] bool active() const {
		return !_paused && isVisible() && window()->isActiveWindow()
			&& !window()->isMinimized() && !_pages.empty();
	}

	void pause(bool paused) {
		_paused = paused;
		if (paused) {
			_timer.stop();
		} else {
			if (_elapsed >= kDuration) _elapsed = 0;
			_last = crl::now();
			_timer.start(motion() ? 32 : 100);
		}
		update(_card);
	}

	void step(int direction) {
		const auto count = int(_pages.size());
		if (!count) return;
		_index = (_index + direction + count) % count;
		_elapsed = 0;
		pause(_overview || !motion());
		update();
	}

	void refresh() {
		cancelExport();
		const auto date = (_selected == 2) ? _today.addMonths(-1)
			: (_selected == 3) ? _today.addYears(-1) : _today;
		const auto month = (_selected == 1 || _selected == 2);
		_period = date.toString(month ? u"MM.yyyy"_q : u"yyyy"_q);
		++_generation;
		_photos = {};
		_report = MusicWrapped(date.year(), month ? date.month() : 0);
		const auto has = (_report.plays > 0);
		_pages.clear();
		_share->setVisible(has && !_overview);
		_download->setVisible(has && !_overview);
		_note->setText(PlaylistText(has
			? "По сохранённой истории на этом устройстве"
			: "За этот период пока нет прослушиваний") + u"\n"_q
			+ PlaylistText("Учитываем треки, которые играли от 30 секунд или до конца."));
		if (!has) {
			pause(true);
			setAccessibleName(PlaylistText("За этот период пока нет прослушиваний"));
			update();
			return;
		}
		_values = { duration(_report.listenedMs), QString::number(_report.plays),
			QString::number(_report.uniqueTracks), QString::number(_report.days) };
		_pages = { Page::Time, Page::Activity };
		if (!_report.tracks.empty()) _pages.push_back(Page::Tracks);
		if (!_report.artists.empty()) _pages.push_back(Page::Artists);
		_pages.push_back(Page::Summary);
		_index = 0;
		step(0);
		loadPhotos();
		loadMascots();
		auto description = QStringList{ _period, duration(_report.listenedMs),
			PlaylistText("Прослушиваний") + u" "_q + QString::number(_report.plays),
			PlaylistText("Разных треков") + u" "_q + QString::number(_report.uniqueTracks),
			PlaylistText("Дней с музыкой") + u" "_q + QString::number(_report.days) };
		for (const auto list : { &_report.tracks, &_report.artists }) {
			for (const auto &row : *list) {
				description.push_back(row.name + u" "_q + row.artist + u" "_q + QString::number(row.plays));
			}
		}
		setAccessibleName(description.join(u", "_q));
	}

	int layoutReport(QPainter *p) {
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto left = _content.left();
		const auto w = _content.width();
		auto y = _content.top();
		if (!_report.plays) return y;
		const auto label = [&](QRect rect, const QString &text, int size,
				bool muted = false, Qt::Alignment align = Qt::AlignLeft) {
			if (!p || rect.width() <= 0) return;
			auto font = (muted ? st::normalFont : st::semiboldFont)->f;
			font.setPixelSize(s(size));
			p->setFont(font);
			p->setPen(muted ? MusicSecondaryColor() : st::windowFg->c);
			DrawMusicLabel(this, *p, rect, align | Qt::AlignVCenter,
				QFontMetrics(font).elidedText(text, Qt::ElideRight, rect.width()));
		};
		const auto columns = (w >= s(720)) ? 4 : (w >= s(340)) ? 2 : 1;
		const auto step = (w + s(8)) / columns;
		for (auto i = 0; i != 4; ++i) {
			const auto cell = QRect(left + i % columns * step,
				y + i / columns * s(104), step - s(8), s(96));
			if (p) PaintHomeSurface(this, *p, cell, 0., false, false);
			label(cell.adjusted(s(12), s(12), -s(12), -s(42)), _values[i],
				(cell.width() < s(200)) ? 20 : 26, false, Qt::AlignHCenter);
			label(cell.adjusted(s(8), s(54), -s(8), -s(12)), _labels[i], 14, true, Qt::AlignHCenter);
		}
		y += (4 / columns) * s(104);
		const auto wide = w >= s(760);
		const auto panelWidth = wide ? (w - s(16)) / 2 : w;
		const auto panel = [&](int x, int top, const QString &title,
				const std::vector<WrappedRank> &rows) {
			if (rows.empty()) return top;
			label({ x, top, panelWidth, s(52) }, title, 20);
			top += s(52);
			const auto height = s(64) * int(rows.size()) + s(16);
			if (p) PaintHomeSurface(this, *p, { x, top, panelWidth, height }, 0., false, false);
			for (auto i = 0; i != int(rows.size()); ++i) {
				const auto &row = rows[i];
				const auto line = top + s(8) + i * s(64);
				label({ x + s(12), line, s(24), s(60) }, QString::number(i + 1), 16, true, Qt::AlignHCenter);
				const auto name = row.artist.isEmpty() ? row.name : row.name + u" · "_q + row.artist;
				label({ x + s(44), line + s(6), panelWidth - s(120), s(34) }, name, 15);
				label({ x + panelWidth - s(74), line + s(6), s(58), s(34) },
					QString::number(row.plays), 15, false, Qt::AlignRight);
				if (p) {
					const auto length = (panelWidth - s(60)) * (double(row.plays) / rows.front().plays);
					p->setPen(Qt::NoPen);
					p->setBrush(st::windowBgActive);
					p->drawRoundedRect(QRectF(x + s(44), line + s(44), length, s(4)), s(2), s(2));
				}
			}
			return top + height + s(16);
		};
		const auto tracks = panel(left, y, PlaylistText("Топ треков"), _report.tracks);
		const auto artists = panel(wide ? left + panelWidth + s(16) : left,
			wide ? y : tracks, PlaylistText("Топ исполнителей"), _report.artists);
		return std::max(tracks, artists);
	}

	struct Photos {
		std::array<QImage, 5> covers;
		std::array<QImage, 5> portraits;
	};
	Photos _photos;
	int _generation = 0;

	void loadPhotos() {
		const auto generation = _generation;
		const auto load = [=](bool artist, int index, const QString &url) {
			if (generation != _generation || url.isEmpty()) return;
			LoadImage(ArtUrl(url, u"t500x500"_q), crl::guard(this, [=](QImage image) {
				if (generation != _generation || image.isNull()) return;
				(artist ? _photos.portraits : _photos.covers)[index] = std::move(image);
				update(_card);
			}));
		};
		auto known = std::map<QString, Track>();
		for (const auto &item : RecentItems()) {
			if (!item.isAlbum) known.emplace(item.track.id, item.track);
		}
		for (auto &track : LikedTracks()) {
			if (std::ranges::any_of(_report.tracks, [&](const auto &row) {
				return row.trackId == track.id;
			})) known.emplace(track.id, track);
		}
		for (auto i = 0; i != int(_report.tracks.size()); ++i) {
			const auto &id = _report.tracks[i].trackId;
			if (IsTelegramId(id)) continue;
			auto &cover = _photos.covers[i];
			cover = CoverForDocument(DocumentIdForTrack(id));
			if (!cover.isNull()) continue;
			const auto it = known.find(id);
			if (it != known.end() && !it->second.artworkUrl.isEmpty()) {
				load(false, i, it->second.artworkUrl);
			} else if (id.startsWith(u"yt:"_q)) {
				const auto video = id.mid(3);
				static const auto valid = QRegularExpression(u"^[a-zA-Z0-9_-]{11}$"_q);
				if (valid.match(video).hasMatch()) {
					load(false, i, u"https://i.ytimg.com/vi/"_q + video + u"/hqdefault.jpg"_q);
				}
			} else if (id.toULongLong()) {
				auto seed = Track();
				seed.id = id;
				Resolve(seed, crl::guard(this, [=](Track track, const QString &) {
					load(false, i, track.artworkUrl);
				}));
			}
		}
		for (auto i = 0; i != int(_report.artists.size()); ++i) {
			const auto &row = _report.artists[i];
			const auto done = crl::guard(this, [=](ArtistInfo info) {
				load(true, i, info.avatarUrl);
			});
			const auto it = known.find(row.trackId);
			const auto seed = (it != known.end()) ? it->second : Track();
			if (row.trackId.startsWith(u"yt:"_q)) {
				if (seed.artistId.startsWith(u"yt:"_q) && TrackArtistNames(seed).size() == 1) {
					LoadYouTubeMusicArtistInfo(seed.artistId, done);
				} else {
					ResolveYouTubeMusicArtist(row.name, done);
				}
			} else if (row.trackId.toULongLong()) {
				ResolveTrackArtist(seed, row.name, done);
			}
		}
	}

	[[nodiscard]] QSize mascotSize() const {
		const auto side = style::ConvertScale(200);
		return QSize(side, side);
	}

	void loadMascots() {
		if (_loading || !_mascots.empty()) return;
		_loading = true;
		_controller->session().api().request(MTPmessages_GetStickerSet(
			MTP_inputStickerSetShortName(MTP_string(u"mokoru"_q)), MTP_int(0)
		)).done(crl::guard(this, [=](const MTPmessages_StickerSet &set) {
			_loading = false;
			auto &data = _controller->session().data();
			set.match([&](const MTPDmessages_stickerSet &pack) {
				for (const auto &raw : pack.vdocuments().v) {
					const auto doc = data.processDocument(raw);
					if (!doc->sticker()) continue;
					const auto slot = _mascots.size();
					_mascots.emplace_back();
					_entities.emplace_back();
					const auto media = doc->createMediaView();
					media->checkStickerLarge();
					rpl::single() | rpl::then(
						_controller->session().downloaderTaskFinished()
					) | rpl::filter([=] {
						return media->loaded();
					}) | rpl::take(1) | rpl::on_next([=] {
						if (!media->owner()->sticker()) return;
						const auto info = media->owner()->sticker();
						if (info->isLottie() || info->isWebm()) {
							using Kind = Media::Encode::AnimatedEntity::Kind;
							auto &entity = _entities[slot];
							entity.kind = info->isWebm() ? Kind::Webm : Kind::Lottie;
							entity.bytes = media->bytes();
							if (entity.bytes.isEmpty()) {
								auto file = QFile(media->owner()->filepath(true));
								if (file.open(QIODevice::ReadOnly)) entity.bytes = file.readAll();
							}
						}
						auto &player = _mascots[slot];
						player = MusicStickerPlayer(media.get(), mascotSize());
						player->setRepaintCallback(crl::guard(this, [=] { update(_card); }));
						update(_card);
					}, lifetime());
					if (_mascots.size() == 5) break;
				}
			}, [](const auto &) {});
			update(_card);
		})).fail(crl::guard(this, [=] { _loading = false; })).send();
	}

	[[nodiscard]] QString duration(qint64 ms) const {
		const auto seconds = ms / 1000;
		return (seconds >= 3600)
			? PlaylistText("%1 ч %2 мин").arg(seconds / 3600).arg(seconds / 60 % 60)
			: PlaylistText("%1 мин %2 с").arg(seconds / 60).arg(seconds % 60);
	}

	using Music = Media::Encode::MusicTrack;

	[[nodiscard]] Music soundtrack(const Track &track) const {
		if (track.id.isEmpty()) return {};
		if (IsTelegramTrack(track)) {
			const auto item = TrackMessage(track);
			if (!item || !item->allowsForward() || !item->media()) return {};
			const auto doc = item->media()->document();
			if (!doc || doc->forbidsFileSave() || !doc->isSong()) return {};
			return { .path = doc->filepath(true), .bytes = doc->createMediaView()->bytes() };
		}
		const auto numeric = track.id.toULongLong() > 0;
		const auto youtube = track.id.startsWith(u"yt:"_q);
		if (!numeric && !youtube) return {};
		const auto doc = _controller->session().data().document(
			DocumentId(DocumentIdForTrack(track.id)));
		if (const auto path = doc->filepath(true); !path.isEmpty()) {
			return { .path = path };
		}
		// After a restart a cached song may no longer have a document in memory.
		const auto key = youtube ? track.id.mid(3) : track.id;
		if (key.isEmpty() || !std::ranges::all_of(key, [](QChar c) {
			return c.isLetterOrNumber() || c == '-' || c == '_';
		})) return {};
		const auto filters = youtube
			? QStringList{ u"yt-v-"_q + key + u".*"_q }
			: QStringList{ key + u".*"_q, u"yt-"_q + key + u".*"_q };
		const auto files = QDir(CacheDir()).entryInfoList(
			filters, QDir::Files | QDir::NoSymLinks, QDir::Time);
		for (const auto &file : files) {
			const auto ext = file.suffix();
			if (file.size() && (ext == u"mp3" || ext == u"m4a"
				|| ext == u"webm" || ext == u"opus" || ext == u"ogg")) {
				return { .path = file.absoluteFilePath() };
			}
		}
		return {};
	}

	void chooseAudio(Export mode) {
		if (_pages.empty() || _overview || _exporting) return;
		pause(true);
		_musicMenu = base::make_unique_q<Ui::PopupMenu>(this);
		const auto current = PlayingTrack();
		const auto add = [&](const Track &track, const QString &name) {
			const auto audio = soundtrack(track);
			if (audio.empty()) return;
			_musicMenu->addAction(name, crl::guard(this, [=] { chooseDestination(mode, audio); }));
		};
		if (!current.title.isEmpty()) {
			add(current, PlaylistText("Сейчас играет · %1").arg(current.title));
		}
		for (const auto &rank : _report.tracks) {
			if (rank.trackId == current.id) continue;
			auto track = Track();
			track.id = rank.trackId;
			add(track, rank.artist.isEmpty() ? rank.name : rank.name + u" · "_q + rank.artist);
		}
		_musicMenu->addAction(PlaylistText("Выбрать аудиофайл"), crl::guard(this, [=] {
			FileDialog::GetOpenPath(this, PlaylistText("Выберите музыку для сторис"),
				PlaylistText("Музыка (*.mp3 *.m4a *.aac *.wav *.ogg *.flac *.opus *.webm);;")
					+ FileDialog::AllFilesFilter(),
				crl::guard(this, [=](FileDialog::OpenResult &&result) {
					if (!result.paths.isEmpty()) chooseDestination(mode, { .path = result.paths.front() });
				}));
		}));
		const auto anchor = (mode == Export::Share) ? _share : _download;
		_musicMenu->popup(anchor->mapToGlobal(QPoint()));
	}

	// Only value data is used on the encoder thread.
	struct Story {
		Page page;
		QString period;
		WrappedReport report;
		QFont font = st::semiboldFont->f;
		QColor ink = st::videoPlayIconFg->c;
		QColor background = st::imageBg->c;
		Photos photos;
		QImage frame;
		QString brand = PlaylistText("mokaWrapped");
		QString plays = PlaylistText("Прослушиваний");
		QString days = PlaylistText("Дней с музыкой");
		QString unique = PlaylistText("Разных треков");
		QString tracks = PlaylistText("Топ треков");
		QString artists = PlaylistText("Топ исполнителей");
		QString summary = PlaylistText("Мои итоги");
		QString time = PlaylistText("Время с музыкой");
		QString hours = PlaylistText("%1 ч %2 мин");
		QString minutes = PlaylistText("%1 мин %2 с");

		// Coordinates in the 360 x 640 story canvas, shared with the encoder.
		[[nodiscard]] QRectF mascot() const {
			return { 184, 26, 48, 48 };
		}
	};

	[[nodiscard]] Story snapshot(Page page, bool playing) const {
		auto result = Story{ page, _period, _report };
		result.photos = _photos;
		if (!_mascots.empty()) {
			const auto player = _mascots[int(result.page) % _mascots.size()].get();
			if (player && player->ready()) {
				result.frame = player->frame(mascotSize(), Qt::transparent,
					false, crl::now(), !playing).image;
				if (playing && !result.frame.isNull()) player->markFrameShown();
			}
		}
		return result;
	}

	void chooseDestination(Export mode, Music audio) {
		if (mode == Export::Share) return encode(mode, std::move(audio), {});
		const auto folder = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
		const auto name = u"mokaWrapped-"_q + _period;
		if (mode == Export::Separate) {
			FileDialog::GetFolder(this, PlaylistText("Куда сохранить сторис?"), folder,
				crl::guard(this, [=](QString &&path) {
					if (!path.isEmpty()) encode(mode, audio, QDir(path).filePath(name));
				}));
			return;
		}
		const auto suffix = (mode == Export::Current)
			? u"-%1.mp4"_q.arg(_index + 1, 2, 10, QChar('0')) : u".mp4"_q;
		FileDialog::GetWritePath(this, PlaylistText("Сохранить сторис"),
			PlaylistText("Видео MP4 (*.mp4)"), QDir(folder).filePath(name + suffix),
			crl::guard(this, [=](QString &&path) {
				if (path.isEmpty()) return;
				if (!path.endsWith(u".mp4", Qt::CaseInsensitive)) {
					path += u".mp4"_q;
					if (QFileInfo::exists(path)) {
						showStatus(PlaylistText("Не удалось сохранить файл"));
						return;
					}
				}
				encode(mode, audio, path);
			}));
	}

	void showStatus(const QString &text) {
		_note->setText(text);
		resizeToWidth(width());
	}

	struct Scene {
		Story story;
		Media::Encode::AnimatedEntity mascot;
	};

	[[nodiscard]] Scene scene(Page page) const {
		auto result = Scene{ snapshot(page, false), {} };
		auto &story = result.story;
		if (!_entities.empty()) {
			auto &entity = result.mascot;
			entity = _entities[int(page) % _entities.size()];
			if (!entity.bytes.isEmpty()) {
				const auto rect = story.mascot();
				entity.geometry = QRectF(rect.topLeft() * 2, rect.size() * 2);
				story.frame = {};
			}
		}
		story.frame = story.frame.copy();
		return result;
	}

	[[nodiscard]] static QByteArray renderVideo(
			const std::vector<Scene> &scenes,
			int first,
			int count,
			const Music &audio,
			Fn<bool(double)> progress) {
		const auto size = QSize(kWidth * 2, kHeight * 2);
		auto source = Media::Encode::StillSource{
			.base = QImage(size, QImage::Format_ARGB32_Premultiplied),
			.duration = kDuration * count,
			.fps = 30.,
			.music = { audio },
		};
		auto layers = std::vector<Media::Encode::Layer>();
		for (auto i = 0; i != count; ++i) {
			// Keep the slot even when the mascot is a static frame.
			layers.emplace_back(scenes[first + i].mascot);
		}
		return Media::Encode::RunAnimated(std::move(source), std::move(layers),
			[&](QPainter &p, crl::time ms) {
				const auto &story = scenes[first + ms / kDuration].story;
				drawStory(p, size, story, (ms % kDuration) / 1000.);
			}, std::move(progress), kDuration).bytes;
	}

	enum class Failure { None, Encode, Write };

	void encode(Export mode, Music audio, QString path) {
		if (_exporting || _overview || _pages.empty() || audio.empty()) return;
		pause(true);
		auto scenes = std::vector<Scene>();
		if (mode == Export::Share || mode == Export::Current) {
			scenes.push_back(scene(_pages[_index]));
		} else {
			for (const auto page : _pages) scenes.push_back(scene(page));
		}
		audio.loop = true;
		const auto cancelled = _exporting = std::make_shared<std::atomic<bool>>(false);
		const auto progress = crl::guard(this, [=](int value) {
			if (_exporting == cancelled) {
				_share->setText(rpl::single(PlaylistText("Создаю видео… %1%").arg(value)));
			}
		});
		const auto done = crl::guard(this, [=](Failure error, QString saved, QByteArray bytes) {
			if (_exporting != cancelled) return;
			_exporting.reset();
			resetActions();
			if (error == Failure::Write) {
				showStatus(PlaylistText("Не удалось сохранить файл"));
			} else if (error == Failure::Encode) {
				showStatus(PlaylistText("Не удалось создать видео со звуком. Выберите другой трек."));
			} else if (mode == Export::Share) {
				if (isVisible()) sendVideo(std::move(bytes));
			} else {
				showStatus(PlaylistText("Сохранено: ") + saved);
			}
		});
		_download->setText(rpl::single(PlaylistText("Отмена")));
		progress(0);
		crl::async([scenes = std::move(scenes), audio = std::move(audio),
				mode, path, cancelled, progress, done] {
			const auto finish = [&](Failure error, QString saved = {}, QByteArray data = {}) {
				crl::on_main([done, error, saved, data = std::move(data)]() mutable {
					done(error, saved, std::move(data));
				});
			};
			const auto separate = mode == Export::Separate;
			const auto files = separate ? int(scenes.size()) : 1;
			auto staging = std::unique_ptr<QTemporaryDir>();
			if (separate) {
				staging = std::make_unique<QTemporaryDir>(path + u"-XXXXXX"_q);
				if (!staging->isValid()) return finish(Failure::Write);
			}
			auto last = 0;
			for (auto i = 0; i != files; ++i) {
				if (cancelled->load()) return;
				auto bytes = renderVideo(scenes, i, separate ? 1 : int(scenes.size()), audio,
					[&](double fraction) {
						const auto value = int((i + fraction) * 100 / files);
						if (value >= last + 5) {
							last = value;
							crl::on_main([=] { progress(value); });
						}
						return !cancelled->load();
					});
				if (cancelled->load()) return;
				if (bytes.isEmpty()) return finish(Failure::Encode);
				if (mode == Export::Share) {
					return finish(Failure::None, {}, std::move(bytes));
				}
				const auto filePath = separate
					? staging->filePath(u"mokaWrapped-%1.mp4"_q.arg(i + 1, 2, 10, QChar('0')))
					: path;
				auto file = QSaveFile(filePath);
				if (!file.open(QIODevice::WriteOnly)
					|| file.write(bytes) != bytes.size()
					|| cancelled->load()
					|| !file.commit()) {
					return finish(Failure::Write);
				}
			}
			if (!separate) return finish(Failure::None, path);
			if (cancelled->load()) return;
			auto target = path;
			for (auto n = 2; QFileInfo::exists(target); ++n) {
				target = path + u" (%1)"_q.arg(n);
			}
			if (!QDir().rename(staging->path(), target)) return finish(Failure::Write);
			staging->setAutoRemove(false);
			finish(Failure::None, target);
		});
	}

	void resetActions() {
		_share->setText(rpl::single(PlaylistText("Поделиться в Telegram")));
		_download->setText(rpl::single(PlaylistText("Скачать")));
	}

	void sendVideo(QByteArray bytes) {
		const auto path = Media::Encode::TempFileTemplate(u"mp4"_q);
		if (!bytes.isEmpty() && !path.isEmpty()) {
			auto file = std::make_shared<QTemporaryFile>(path);
			if (file->open() && file->write(bytes) == bytes.size() && file->flush()) {
				file->close();
				const auto controller = _controller;
				const auto dismiss = _dismiss;
				Window::ShowChooseRecipientBox(controller, [=](not_null<Data::Thread*> thread) {
					if (!controller->content()->sendPaths(thread, { file->fileName() })) return false;
					// Telegram reads the file again after confirmation. Its private
					// transcode directory already has stale-file cleanup.
					file->setAutoRemove(false);
					dismiss();
					return true;
				}, rpl::single(PlaylistText("Поделиться видео")));
				return;
			}
		}
		_note->setText(PlaylistText("Не удалось создать видео со звуком. Выберите другой трек."));
		resizeToWidth(width());
	}

	void cancelExport() {
		if (!_exporting) return;
		_exporting->store(true);
		_exporting.reset();
		resetActions();
	}

	static void drawStory(QPainter &p, QSize size, const Story &story, double t) {
		const auto page = story.page;
		const auto &report = story.report;
		const auto duration = [&](qint64 ms) {
			const auto seconds = ms / 1000;
			return (seconds >= 3600)
				? story.hours.arg(seconds / 3600).arg(seconds / 60 % 60)
				: story.minutes.arg(seconds / 60).arg(seconds % 60);
		};
		const auto ease = [&](double delay) {
			const auto d = std::clamp((t - delay) / .64, 0., 1.);
			return 1. - (1. - d) * (1. - d) * (1. - d);
		};
		const auto intro = ease(0.);
		const auto ink = story.ink;
		const auto bg = story.background;
		const auto secondary = anim::color(bg, ink, .76);
		p.setRenderHint(QPainter::Antialiasing);
		p.setRenderHint(QPainter::SmoothPixmapTransform);
		p.scale(size.width() / double(kWidth), size.height() / double(kHeight));
		p.fillRect(0, 0, kWidth, kHeight, bg);
		const auto text = [&](QRect rect, QString value, int fontSize, QColor color,
				Qt::Alignment alignment = Qt::AlignHCenter) {
			auto font = story.font;
			font.setWeight(fontSize >= 26 ? QFont::Black : QFont::DemiBold);
			font.setPixelSize(fontSize);
			while (fontSize > 14 && QFontMetrics(font).horizontalAdvance(value) > rect.width()) {
				font.setPixelSize(--fontSize);
			}
			p.setFont(font);
			p.setPen(color);
			p.drawText(rect, alignment | Qt::AlignVCenter,
				QFontMetrics(font).elidedText(value, Qt::ElideRight, rect.width()));
		};
		const auto photo = [&](const QImage &image, QRectF target, bool round) {
			if (image.isNull()) return;
			const auto side = std::min(image.width(), image.height());
			const auto crop = QRectF((image.width() - side) / 2.,
				(image.height() - side) / 2., side, side);
			p.save();
			if (round) {
				auto path = QPainterPath();
				path.addEllipse(target);
				p.setClipPath(path, Qt::IntersectClip);
			}
			p.drawImage(target, image, crop);
			p.restore();
		};
		const auto collage = [&](double y, double side) {
			auto images = std::array<const QImage*, 5>();
			auto count = 0;
			for (const auto &image : story.photos.covers) {
				if (!image.isNull()) images[count++] = &image;
			}
			for (auto i = count - 1; i >= 0; --i) {
				const auto offset = (i % 2 ? -1 : 1) * ((i + 1) / 2);
				const auto progress = ease(.06 * i);
				const auto size = side * (1. - .15 * std::abs(offset));
				p.save();
				p.translate(180. + offset * side * (count > 3 ? .39 : .56) * progress
					+ (count % 2 ? 0. : side * .17), y + std::abs(offset) * side * .08);
				p.rotate(offset * 12. * progress - 4.);
				const auto target = QRectF(-size / 2., -size / 2., size, size);
				p.fillRect(target.adjusted(-2, -2, 2, 2), ink);
				photo(*images[i], target, false);
				p.restore();
			}
			return count;
		};
		const auto ranking = page == Page::Tracks || page == Page::Artists;
		if (!story.frame.isNull()) p.drawImage(story.mascot(), story.frame);
		text({ 22, 30, 158, 38 }, story.brand, 19, ink, Qt::AlignLeft);
		text({ 236, 30, 102, 38 }, story.period, 16, ink, Qt::AlignRight);
		const auto metric = [&](int x, int y, const QString &label, int value) {
			text({ x, y, 150, 58 }, QString::number(qRound(value * intro)), 46, ink, Qt::AlignLeft);
			text({ x, y + 58, 150, 25 }, label, 15, secondary, Qt::AlignLeft);
		};
		if (ranking) {
			const auto tracks = page == Page::Tracks;
			const auto &rows = tracks ? report.tracks : report.artists;
			const auto &images = tracks ? story.photos.covers : story.photos.portraits;
			text({ 22, 82, 316, 48 }, tracks ? story.tracks : story.artists, 34, ink, Qt::AlignLeft);
			for (auto i = 0; i != int(rows.size()); ++i) {
				const auto &row = rows[i];
				const auto progress = ease(.08 + i * .1);
				const auto y = i ? 308 + (i - 1) * 78 : 150;
				const auto h = i ? 56 : 132;
				const auto hasPhoto = !images[i].isNull();
				p.save();
				p.setOpacity(progress);
				p.translate(0., 18. * (1. - progress));
				if (!i) {
					const auto x = hasPhoto ? 168 : 22;
					photo(images[i], QRectF(22, y, h, h), !tracks);
					text({ x, y, 338 - x, 38 }, u"#1"_q, 28, secondary, Qt::AlignLeft);
					text({ x, y + 40, 338 - x, 42 }, row.name, 32, ink, Qt::AlignLeft);
					if (!row.artist.isEmpty()) {
						text({ x, y + 82, 338 - x, 22 }, row.artist, 15, secondary, Qt::AlignLeft);
					}
					text({ x, y + 108, 338 - x, 24 }, QString::number(row.plays)
						+ u" · "_q + story.plays, 15, secondary, Qt::AlignLeft);
				} else {
					text({ 20, y, 28, h }, QString::number(i + 1), 22, secondary, Qt::AlignLeft);
					photo(images[i], QRectF(50, y, h, h), !tracks);
					const auto x = hasPhoto ? 118 : 50;
					const auto extra = !row.artist.isEmpty();
					text({ x, y, 280 - x, extra ? 32 : h }, row.name, 20, ink, Qt::AlignLeft);
					if (extra) text({ x, y + 32, 280 - x, 22 }, row.artist, 14, secondary, Qt::AlignLeft);
					text({ 284, y, 54, h }, QString::number(row.plays), 18, ink, Qt::AlignRight);
				}
				p.restore();
			}
		} else if (page == Page::Summary) {
			if (!collage(148, 112)) {
				text({ 22, 110, 316, 52 }, story.summary, 38, ink, Qt::AlignLeft);
			}
			text({ 22, 232, 316, 74 }, duration(report.listenedMs), 56, ink, Qt::AlignLeft);
			metric(22, 316, story.plays, report.plays);
			metric(188, 316, story.days, report.days);
			const auto best = [&](int y, const QString &label, const std::vector<WrappedRank> &rows) {
				if (rows.empty()) return;
				const auto artist = &rows == &report.artists;
				const auto &image = artist ? story.photos.portraits[0] : story.photos.covers[0];
				const auto x = image.isNull() ? 22 : 106;
				photo(image, QRectF(22, y, 70, 70), artist);
				text({ x, y, 338 - x, 24 }, label, 15, secondary, Qt::AlignLeft);
				text({ x, y + 24, 338 - x, 46 }, rows.front().name, 32, ink, Qt::AlignLeft);
			};
			best(432, story.tracks, report.tracks);
			best(524, story.artists, report.artists);
		} else if (page == Page::Time) {
			const auto y = collage(397, 238) ? 96 : 230;
			text({ 20, y, 320, 36 }, story.time, 22, secondary);
			text({ 16, y + 36, 328, 94 }, duration(qRound64(report.listenedMs * intro)), 74, ink);
			if (!report.tracks.empty()) {
				text({ 22, 554, 316, 34 }, report.tracks.front().name, 23, ink);
				text({ 22, 588, 316, 24 }, report.tracks.front().artist, 16, secondary);
			}
		} else {
			const auto y = collage(394, 140) ? 94 : 170;
			text({ 20, y, 320, 138 }, QString::number(qRound(report.plays * intro)), 116, ink);
			text({ 20, y + 138, 320, 38 }, story.plays, 25, secondary);
			metric(22, 510, story.unique, report.uniqueTracks);
			metric(188, 510, story.days, report.days);
		}
	}

	base::unique_qptr<Ui::PopupMenu> _saveMenu;
	base::unique_qptr<Ui::PopupMenu> _musicMenu;
	std::shared_ptr<std::atomic<bool>> _exporting;
	std::vector<Media::Encode::AnimatedEntity> _entities;
	const not_null<Window::SessionController*> _controller;
	const not_null<Ui::ScrollArea*> _viewport;
	const Fn<void()> _dismiss;
	bool _overview = false;
	std::array<MusicChoiceChip*, 2> _modes = {};
	QRect _content;
	const std::array<QString, 4> _labels = {
		PlaylistText("Время с музыкой"), PlaylistText("Прослушиваний"),
		PlaylistText("Разных треков"), PlaylistText("Дней с музыкой"),
	};
	std::array<QString, 4> _values;
	const QDate _today = QDate::currentDate();
	std::array<MusicChoiceChip*, 4> _periods = {};
	Ui::RoundButton * const _download = Ui::CreateChild<Ui::RoundButton>(this,
		rpl::single(PlaylistText("Скачать")), BoxParts::PillLight());
	Ui::RoundButton * const _share = Ui::CreateChild<Ui::RoundButton>(this,
		rpl::single(PlaylistText("Поделиться в Telegram")), BoxParts::PillActive());
	Ui::FlatLabel * const _note = Ui::CreateChild<Ui::FlatLabel>(this, QString(), st::boxDividerLabel);
	int _selected = 0;
	QString _period;
	WrappedReport _report;
	std::vector<Page> _pages;
	int _index = 0;
	QRect _card;
	QTimer _timer;
	crl::time _last = 0;
	crl::time _elapsed = 0;
	bool _paused = true;
	bool _loading = false;
	std::vector<std::shared_ptr<HistoryView::StickerPlayer>> _mascots;
};

class HomeDiscographyBar final : public Ui::RpWidget {
public:
	HomeDiscographyBar(
		QWidget *parent,
		DiscographyFilter selected,
		bool expanded,
		Fn<void(DiscographyFilter)> filter,
		Fn<void()> toggle)
	: RpWidget(parent) {
		const auto title = PlaylistText("Дискография");
		_title = Ui::CreateChild<Ui::FlatLabel>(this, title, st::boxTitle);
		if (toggle) {
			_toggle = Ui::CreateChild<HomeShelfAction>(
				this,
				PlaylistText(expanded ? "Свернуть" : "Показать все"),
				title,
				std::move(toggle));
		}
		const auto labels = std::array{
			"Все релизы",
			"Альбомы",
			"Синглы и EP",
		};
		for (auto i = 0; i != int(labels.size()); ++i) {
			const auto category = DiscographyFilter(i);
			const auto button = _filters[i] = Ui::CreateChild<MusicChoiceChip>(
				this, PlaylistText(labels[i]), selected == category);
			button->setClickedCallback([=] { filter(category); });
		}
	}

protected:
	int resizeGetHeight(int newWidth) override {
		const auto s = [](int value) { return style::ConvertScale(value); };
		const auto rowHeight = s(44);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto metrics = RustPlayerView::HomeDiscographyMetrics{
			.width = newWidth,
			.toggleNaturalWidth = _toggle ? _toggle->naturalWidth() : 0,
			.rowHeight = rowHeight,
			.titleGap = s(8),
			.chipHeight = s(40),
			.chipGap = s(kHomeCardGap),
			.chipWidths = {
				_filters[0]->naturalWidth(),
				_filters[1]->naturalWidth(),
				_filters[2]->naturalWidth(),
			},
		};
		auto layout = RustPlayerView::HomeDiscographyLayout{};
		RustPlayerView::mokagram_home_discography_layout(metrics, layout);
		_title->resizeToWidth(layout.titleWidth);
		_title->moveToLeft(0, (rowHeight - _title->height()) / 2, newWidth);
		if (_toggle) {
			_toggle->resizeToWidth(layout.toggleWidth);
			_toggle->moveToRight(0, (rowHeight - _toggle->height()) / 2, newWidth);
		}
		for (auto i = 0; i != int(_filters.size()); ++i) {
			const auto &rect = layout.chips[i];
			_filters[i]->resize(rect.width, rect.height);
			_filters[i]->moveToLeft(rect.x, rect.y, newWidth);
		}
		return layout.height;
#else
		const auto toggleWidth = _toggle
			? std::min(_toggle->naturalWidth(), newWidth / 2)
			: 0;
		_title->resizeToWidth(std::max(newWidth - toggleWidth - s(8), 0));
		_title->moveToLeft(0, (rowHeight - _title->height()) / 2, newWidth);
		if (_toggle) {
			_toggle->resizeToWidth(toggleWidth);
			_toggle->moveToRight(0, (rowHeight - _toggle->height()) / 2, newWidth);
		}
		const auto gap = s(kHomeCardGap);
		const auto chipHeight = s(40);
		auto x = 0;
		auto y = rowHeight;
		for (const auto chip : _filters) {
			const auto width = std::min(chip->naturalWidth(), newWidth);
			if (x > 0 && x + width > newWidth) {
				x = 0;
				y += chipHeight + gap;
			}
			chip->resize(width, chipHeight);
			chip->moveToLeft(x, y, newWidth);
			x += width + gap;
		}
		return y + chipHeight;
#endif
	}

private:
	Ui::FlatLabel *_title = nullptr;
	HomeTonalControl *_toggle = nullptr;
	std::array<MusicChoiceChip*, 3> _filters = {};
};

class HomeCoverPreview final : public Ui::RpWidget {
public:
	HomeCoverPreview(QWidget *parent, QImage image, QRect source)
	: RpWidget(parent)
	, _image(std::move(image))
	, _source(source) {
		setGeometry(parent->rect());
		setFocusPolicy(Qt::TabFocus);
		parent->installEventFilter(this);
		show();
		raise();
		setFocus();
		if (!PowerSaving::On(PowerSaving::kAnimations)) {
			_animation.start([=] { update(); }, 0., 1., 220, anim::easeOutCubic);
		}
	}

protected:
	bool eventFilter(QObject *watched, QEvent *event) override {
		if (watched == parentWidget() && event->type() == QEvent::Resize) {
			setGeometry(parentWidget()->rect());
		}
		return RpWidget::eventFilter(watched, event);
	}

	void mouseReleaseEvent(QMouseEvent *event) override {
		if (event->button() != Qt::LeftButton) {
			return;
		}
		const auto pointer = event->pos();
		const auto target = previewGeometry().target;
		const auto outside = [&] {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (UsesRustPlayerView(this)) {
				return RustPlayerView::mokagram_home_cover_preview_outside(
					{ target.x(), target.y(), target.width(), target.height() },
					{ pointer.x(), pointer.y() });
			}
#endif
			return !target.contains(pointer);
		}();
		if (outside) {
			closePreview();
		}
	}

	void keyPressEvent(QKeyEvent *event) override {
		if (event->key() == Qt::Key_Escape) {
			closePreview();
		} else {
			RpWidget::keyPressEvent(event);
		}
	}

	void paintEvent(QPaintEvent *event) override {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		const auto progress = _animation.value(_closing ? 0. : 1.);
		p.fillRect(rect(), QColor(0, 0, 0, int(210 * progress)));
		const auto layout = previewGeometry();
		const auto start = QRectF(_source);
		// Keep the host compiler's floating-point contraction for the animation.
		const auto current = QRectF(
			start.x() + layout.movement.x() * progress,
			start.y() + layout.movement.y() * progress,
			start.width() + layout.movement.width() * progress,
			start.height() + layout.movement.height() * progress);
		p.setOpacity(progress);
		p.setRenderHint(QPainter::SmoothPixmapTransform);
		p.drawImage(current, _image);
		p.setFont(st::semiboldFont);
		p.setPen(Qt::white);
		DrawMusicLabel(this, p, layout.label, Qt::AlignCenter,
			QString::fromUtf8(Mokagram::Lang::Tr("Закрыть")));
	}

private:
	struct PreviewGeometry {
		QRectF target, label, movement;
	};

	[[nodiscard]] PreviewGeometry previewGeometry() const {
		const auto s = [](int v) { return style::ConvertScale(v); };
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustPlayerView(this)) {
			auto geometry = RustPlayerView::HomeCoverPreviewGeometry{};
			RustPlayerView::mokagram_home_cover_preview_geometry(
				{ width(), height() },
				{ _source.x(), _source.y(), _source.width(), _source.height() },
				{ s(48), s(100), s(600), s(40), s(12), s(32) },
				geometry);
			const auto box = [](const RustPlayerView::Selection &r) {
				return QRectF(r.x, r.y, r.width, r.height);
			};
			return { box(geometry.target), box(geometry.label), box(geometry.movement) };
		}
#endif
		const auto side = std::max(std::min({ width() - s(48), height() - s(100), s(600) }), 0);
		const auto target = QRectF(
			(width() - side) / 2., (height() - side - s(40)) / 2., side, side);
		const auto start = QRectF(_source);
		return {
			target,
			QRectF(target.left(), target.bottom() + s(12), target.width(), s(32)),
			QRectF(target.x() - start.x(), target.y() - start.y(),
				target.width() - start.width(), target.height() - start.height()),
		};
	}

	void closePreview() {
		using Close = RustPlayerView::HomeCoverPreviewClose;
		const auto skipAnimation = !_closing && PowerSaving::On(PowerSaving::kAnimations);
		const auto close = [&] {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (UsesRustPlayerView(this)) {
				return RustPlayerView::mokagram_home_cover_preview_close(_closing, skipAnimation);
			}
#endif
			return _closing ? Close::Keep : skipAnimation ? Close::Delete : Close::Animate;
		}();
		if (close == Close::Keep) {
			return;
		}
		_closing = true;
		if (close == Close::Delete) {
			deleteLater();
			return;
		}
		const auto current = _animation.value(1.);
		_animation.start([=] { update(); }, current, 0., 180, anim::easeOutCubic);
		QTimer::singleShot(180, this, [=] { deleteLater(); });
	}

	QImage _image;
	QRect _source;
	Ui::Animations::Simple _animation;
	bool _closing = false;

};

// ---- полноценный плеер ----

class HomeRetryView final : public HomeTonalControl {
public:
	HomeRetryView(QWidget *parent, QString message, Fn<void()> retry)
	: HomeTonalControl(parent)
	, _message(std::move(message)) {
		setAccessibleName(QString::fromUtf8(Mokagram::Lang::Tr("Попробовать снова")));
		setAccessibleDescription(_message);
		setClickedCallback(std::move(retry));
	}

protected:
	int resizeGetHeight(int newWidth) override {
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto wrapInset = s(BoxParts::kOuterSide + 16);
		const auto wrapWidth = [&] {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (UsesRustPlayerView(this)) {
				return RustPlayerView::mokagram_home_retry_wrap_width(newWidth, wrapInset);
			}
#endif
			return std::max(newWidth - 2 * wrapInset, 1);
		}();
		const auto text = QFontMetrics(st::normalFont->f).boundingRect(
			QRect(0, 0, wrapWidth, s(1000)), Qt::TextWordWrap, _message);
		return text.height() + s(64);
	}

	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		const auto s = [](int v) { return style::ConvertScale(v); };
		auto hq = PainterHighQualityEnabler(p);
		const auto side = s(BoxParts::kOuterSide);
		auto body = QRect();
		auto message = QRect();
		auto action = QRect();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustPlayerView(this)) {
			auto layout = RustPlayerView::HomeRetryLayout{};
			RustPlayerView::mokagram_home_retry_layout(
				{ width(), height() }, { side, s(8), s(16), s(12), s(8), s(36), s(32) }, layout);
			body = ViewRect(layout.body);
			message = ViewRect(layout.message);
			action = ViewRect(layout.action);
		} else
#endif
		{
			body = rect().adjusted(side, 0, -side, -s(8));
			const auto text = body.marginsRemoved(QMargins(s(16), s(12), s(16), s(8)));
			message = text.adjusted(0, 0, 0, -s(36));
			action = QRect(text.left(), text.bottom() - s(32) + 1, text.width(), s(32));
		}
		PaintHomeSurface(this, p, body, isOver() ? 1. : 0., isDown(), hasFocus());
		p.setFont(st::normalFont);
		p.setPen(st::windowFg);
		DrawMusicLabel(this, p, message, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, _message);
		p.setFont(st::semiboldFont);
		DrawMusicLabel(this, p, action, Qt::AlignLeft | Qt::AlignVCenter, PlaylistText("Попробовать снова"));
	}

private:
	QString _message;

};

enum class HomeLoadingLayout { Shelf, TrackList };

class HomeLoadingView final : public Ui::RpWidget {
public:
	HomeLoadingView(
		QWidget *parent,
		QString text,
		HomeLoadingLayout layout = HomeLoadingLayout::Shelf)
	: RpWidget(parent)
	, _text(std::move(text))
	, _layout(layout) {
		setAccessibleName(_text);
		if (!anim::Disabled() && !PowerSaving::On(PowerSaving::kAnimations)) {
			_started = crl::now();
			_animation.init([=](crl::time) {
				update(progressBarRect());
				return true;
			});
			_animation.start();
		}
	}

protected:
	int resizeGetHeight(int newWidth) override {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustPlayerView(this)) {
			return (_layout == HomeLoadingLayout::TrackList)
				? rustTrackPlan(newWidth).height
				: rustShelfPlan(newWidth).height;
		}
#endif
		const auto s = [](int v) { return style::ConvertScale(v); };
		if (_layout == HomeLoadingLayout::TrackList) {
			return s(56) + kTrackPlaceholders * s(kGroupedTrackHeight);
		}
		return s(56) + s(kHomeCardDetailsHeight) + s(kHomeCardGap)
			+ HomeShelfCardWidth(newWidth);
	}

	void paintEvent(QPaintEvent *e) override {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto &dirty = e->region();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto rust = UsesRustPlayerView(this);
#else
		const auto rust = false;
#endif
		const auto [text, bar] = headerRects(rust);
		if (dirty.intersects(text)) {
			p.setFont(st::normalFont);
			p.setPen(MusicSecondaryColor());
			DrawMusicLabel(this, p, text, Qt::AlignVCenter | Qt::AlignLeft,
				st::normalFont->elided(_text, text.width()));
		}
		p.setPen(Qt::NoPen);
		if (dirty.intersects(bar)) {
			p.setBrush(st::windowBgOver);
			PaintMusicRoundedRect(this, p, bar, s(2));
			// Сегмент въезжает слева и уезжает вправо за край полоски, поэтому на
			// стыке цикла нет скачка в начало.
			const auto segment = bar.width() * 0.3;
			const auto x = _started
				? bar.left() - segment + (bar.width() + segment)
					* std::fmod((crl::now() - _started) / 1400., 1.)
				: bar.left();
			p.save();
			auto clip = QPainterPath();
			clip.addRoundedRect(bar, s(2), s(2));
			p.setClipPath(clip);
			p.setBrush(st::windowActiveTextFg);
			PaintMusicRoundedRect(this, p, QRectF(x, bar.top(), segment, bar.height()), s(2));
			p.restore();
		}
		const auto cardsTop = s(56);
		if (e->rect().bottom() < cardsTop) {
			return;
		}
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (rust) {
			if (_layout == HomeLoadingLayout::TrackList) {
				paintRustTrackPlaceholders(p, dirty);
			} else {
				paintRustShelfPlaceholders(p, dirty);
			}
			return;
		}
#endif
		if (_layout == HomeLoadingLayout::TrackList) {
			paintTrackPlaceholders(p, dirty, cardsTop);
			return;
		}
		const auto side = s(BoxParts::kOuterSide);
		const auto cardWidth = HomeShelfCardWidth(width());
		const auto cardHeight = cardWidth + s(kHomeCardDetailsHeight);
		const auto step = cardWidth + s(kHomeCardGap);
		const auto art = HomeCardArtRect(cardWidth);
		const auto coverRadius = HomeCoverRadius();
		const auto radius = std::min(BoxParts::CardRadius(), cardWidth / 2);
		for (auto left = side; left < width(); left += step) {
			const auto card = QRect(left, cardsTop, cardWidth, cardHeight);
			if (!dirty.intersects(card)) {
				continue;
			}
			p.setBrush(MusicCardColor());
			PaintMusicRoundedRect(this, p, card, radius);
			p.setBrush(st::windowBgOver);
			PaintMusicRoundedRect(this, p, art.translated(card.topLeft()), coverRadius);
			const auto textLeft = left + art.left();
			PaintMusicRoundedRect(this, p, QRect(textLeft, cardsTop + cardWidth + s(4),
				art.width() * 3 / 4, s(10)), s(5));
			PaintMusicRoundedRect(this, p, QRect(textLeft, cardsTop + cardWidth + s(28),
				art.width() / 2, s(8)), s(4));
		}
	}

private:
	static constexpr auto kTrackPlaceholders = 3;

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	[[nodiscard]] static RustPlayerView::HomeLoadingShelfPlan rustShelfPlan(int width) {
		const auto s = [](int v) { return style::ConvertScale(v); };
		auto plan = RustPlayerView::HomeLoadingShelfPlan{};
		RustPlayerView::mokagram_home_loading_shelf(width, {
			s(BoxParts::kOuterSide), s(200), s(kHomeCardInset), s(56),
			s(kHomeCardDetailsHeight), s(kHomeCardGap), s(4), s(10), s(28), s(8),
		}, plan);
		return plan;
	}

	[[nodiscard]] static RustPlayerView::HomeLoadingTrackPlan rustTrackPlan(int width) {
		const auto s = [](int v) { return style::ConvertScale(v); };
		auto plan = RustPlayerView::HomeLoadingTrackPlan{};
		static_assert(std::size(plan.rows) == kTrackPlaceholders);
		RustPlayerView::mokagram_home_loading_tracks(width, {
			s(BoxParts::kOuterSide), s(56), s(kGroupedTrackHeight),
			s(kGroupedTrackLeadWidth), s(kGroupedTrackLeadingInset), s(kGroupedTrackTextGap),
			s(kGroupedTrackDurationInset), s(kGroupedTrackDurationColumn), s(kGroupedTrackActionSize),
			s(8), s(320), s(12), s(8), s(4), s(10), s(5), s(28),
		}, plan);
		return plan;
	}

	void paintRustShelfPlaceholders(QPainter &p, const QRegion &dirty) const {
		const auto plan = rustShelfPlan(width());
		const auto first = ViewRect(plan.card);
		const auto artwork = ViewRect(plan.artwork);
		const auto title = ViewRect(plan.title);
		const auto subtitle = ViewRect(plan.subtitle);
		const auto radius = std::min(BoxParts::CardRadius(), first.width() / 2);
		const auto coverRadius = HomeCoverRadius();
		const auto titleRadius = style::ConvertScale(5);
		const auto subtitleRadius = style::ConvertScale(4);
		for (auto i = 0; i != plan.count; ++i) {
			const auto offset = i * plan.step;
			const auto card = first.translated(offset, 0);
			if (!dirty.intersects(card)) {
				continue;
			}
			p.setBrush(MusicCardColor());
			PaintMusicRoundedRect(this, p, card, radius);
			p.setBrush(st::windowBgOver);
			PaintMusicRoundedRect(this, p, artwork.translated(offset, 0), coverRadius);
			PaintMusicRoundedRect(this, p, title.translated(offset, 0), titleRadius);
			PaintMusicRoundedRect(this, p, subtitle.translated(offset, 0), subtitleRadius);
		}
	}

	void paintRustTrackPlaceholders(QPainter &p, const QRegion &dirty) const {
		const auto plan = rustTrackPlan(width());
		const auto panel = ViewRect(plan.panel);
		if (!dirty.intersects(panel)) {
			return;
		}
		PaintMusicCard(this, p, panel);
		p.setBrush(st::windowBgOver);
		const auto radius = style::ConvertScale(4);
		for (const auto &row : plan.rows) {
			if (!dirty.intersects(ViewRect(row.bounds))) {
				continue;
			}
			PaintMusicRoundedRect(this, p, ViewRect(row.number), radius);
			PaintMusicRoundedRect(this, p, ViewRect(row.text), radius);
			PaintMusicRoundedRect(this, p, ViewRect(row.duration), radius);
		}
	}
#endif

	void paintTrackPlaceholders(QPainter &p, const QRegion &dirty, int top) const {
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto side = s(BoxParts::kOuterSide);
		const auto pitch = s(kGroupedTrackHeight);
		const auto leadWidth = s(kGroupedTrackLeadWidth);
		const auto leadLeft = side + s(kGroupedTrackLeadingInset);
		const auto left = leadLeft + leadWidth + s(kGroupedTrackTextGap);
		const auto panel = QRect(side, top, std::max(width() - 2 * side, 0),
			kTrackPlaceholders * pitch);
		if (!dirty.intersects(panel)) {
			return;
		}
		PaintMusicCard(this, p, panel);
		p.setBrush(st::windowBgOver);
		const auto durationRight = panel.right() + 1 - s(kGroupedTrackDurationInset);
		const auto textRight = durationRight - s(kGroupedTrackDurationColumn) - s(kGroupedTrackActionSize) - s(8);
		const auto textWidth = std::clamp(textRight - left, 0, s(320));
		for (auto i = 0; i != kTrackPlaceholders; ++i) {
			const auto rowTop = top + i * pitch;
			if (!dirty.intersects(QRect(panel.x(), rowTop, panel.width(), pitch))) {
				continue;
			}
			const auto center = rowTop + pitch / 2;
			const auto radius = s(4);
			PaintMusicRoundedRect(this, p, QRect(leadLeft + (leadWidth - s(12)) / 2,
				center - s(4), s(12), s(8)), radius);
			PaintMusicRoundedRect(this, p, QRect(left, center - s(5),
				textWidth * (4 - i) / 4, s(10)), radius);
			PaintMusicRoundedRect(this, p, QRect(durationRight - s(28),
				center - s(4), s(28), s(8)), radius);
		}
	}

	[[nodiscard]] std::pair<QRect, QRect> headerRects([[maybe_unused]] bool rust) const {
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto side = s(BoxParts::kOuterSide);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (rust) {
			auto header = RustPlayerView::HomeLoadingHeader{};
			RustPlayerView::mokagram_home_loading_header(
				width(), side, s(24), s(32), s(240), s(3), header);
			return { ViewRect(header.text), ViewRect(header.progress) };
		}
#endif
		const auto available = std::max(width() - 2 * side, 1);
		return { QRect(side, 0, available, s(24)),
			QRect(side, s(32), std::min(available, s(240)), s(3)) };
	}

	[[nodiscard]] QRect progressBarRect() const {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		return headerRects(UsesRustPlayerView(this)).second;
#else
		return headerRects(false).second;
#endif
	}

	QString _text;
	HomeLoadingLayout _layout;
	Ui::Animations::Basic _animation;
	crl::time _started = 0;

};

// Загрузка списка: бегущая полоска, подпись и мерцающие заглушки строк.
class LoadingView final : public Ui::RpWidget {
public:
	LoadingView(QWidget *parent, const QString &text)
	: RpWidget(parent)
	, _text(text) {
		resize(width(), kHeaderHeight + kRows * kRowStep + 8);
		paintRequest(
		) | rpl::on_next([=](QRect) {
			paint();
		}, lifetime());
		if (!PowerSaving::On(PowerSaving::kAnimations)) {
			_started = crl::now();
			_animation.init([=](crl::time) {
				update();
				return true;
			});
			_animation.start();
		}
	}

private:
	static constexpr auto kHeaderHeight = 44;
	static constexpr auto kRows = 4;
	static constexpr auto kRowStep = 60;

	void paint() {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		const auto time = _started ? (crl::now() - _started) : crl::time(0);
		const auto skeleton = [&] {
			auto color = st::windowSubTextFg->c;
			color.setAlphaF(0.16);
			return color;
		}();

		// Подпись слегка «дышит».
		auto textColor = st::windowSubTextFg->c;
		textColor.setAlphaF(_started
			? 0.6 + 0.4 * (0.5 + 0.5 * std::sin(time / 260.))
			: 1.);
		p.setPen(textColor);
		p.setFont(st::normalFont);
		DrawMusicLabel(this, p,
			QRect(24, 0, width() - 48, 24),
			Qt::AlignLeft | Qt::AlignVCenter,
			_text);

		// Неопределённая полоска: сегмент бежит слева направо.
		const auto barRect = QRectF(24, 28, width() - 48, 4);
		p.setPen(Qt::NoPen);
		p.setBrush(skeleton);
		PaintMusicRoundedRect(this, p, barRect, 2);
		const auto phase = std::fmod(time / 1100., 1.);
		const auto eased = 1. - std::pow(1. - phase, 2.);
		const auto segment = barRect.width() * 0.32;
		const auto x = _started
			? barRect.left() - segment + (barRect.width() + segment) * eased
			: barRect.left();
		p.save();
		auto clip = QPainterPath();
		clip.addRoundedRect(barRect, 2, 2);
		p.setClipPath(clip);
		p.setBrush(st::windowActiveTextFg->c);
		PaintMusicRoundedRect(this, p, QRectF(x, barRect.top(), segment, barRect.height()), 2);
		p.restore();

		// Заглушки строк с бегущим бликом.
		const auto sweep = _started
			? std::fmod(time / 1400., 1.) * (width() + 160) - 80
			: -1000.;
		for (auto i = 0; i != kRows; ++i) {
			const auto top = kHeaderHeight + i * kRowStep;
			auto shape = QPainterPath();
			shape.addRoundedRect(QRectF(16, top + 6, 44, 44), 8, 8);
			shape.addRoundedRect(QRectF(72, top + 12, width() * 0.45 - i * 14, 10), 5, 5);
			shape.addRoundedRect(QRectF(72, top + 32, width() * 0.28, 9), 4.5, 4.5);
			p.setPen(Qt::NoPen);
			p.setBrush(skeleton);
			p.drawPath(shape);
			p.save();
			p.setClipPath(shape);
			auto glow = QLinearGradient(sweep - 70, 0, sweep + 70, 0);
			auto edge = st::windowFg->c;
			edge.setAlphaF(0.);
			auto mid = st::windowFg->c;
			mid.setAlphaF(0.10);
			glow.setColorAt(0., edge);
			glow.setColorAt(0.5, mid);
			glow.setColorAt(1., edge);
			p.fillRect(QRectF(0, top, width(), kRowStep), glow);
			p.restore();
		}
	}

	const QString _text;
	Ui::Animations::Basic _animation;
	crl::time _started = 0;

};

const auto kSearchHintStickerKey = u"music.hint_sticker"_q;
const auto kMissingLyricsStickerKey = u"music.missing_lyrics_sticker"_q;

// Свой стикер вместо стандартного: документ целиком, с версией формата,
// чтобы после перезапуска не зависеть от загруженных наборов.
[[nodiscard]] DocumentData *LoadHintSticker(
		not_null<Main::Session*> session,
		const QString &key) {
	const auto encoded = Mokagram::Settings::String(key);
	if (encoded.isEmpty()) {
		return nullptr;
	}
	auto bytes = QByteArray::fromBase64(encoded.toLatin1());
	auto stream = QDataStream(&bytes, QIODevice::ReadOnly);
	stream.setVersion(QDataStream::Qt_5_1);
	auto version = qint32();
	stream >> version;
	if (stream.status() != QDataStream::Ok) {
		return nullptr;
	}
	auto document = static_cast<DocumentData*>(nullptr);
	if (key == kMissingLyricsStickerKey) {
		auto setId = quint64();
		auto accessHash = quint64();
		stream >> setId >> accessHash;
		if (stream.status() != QDataStream::Ok) {
			return nullptr;
		}
		document = Serialize::Document::readStickerFromStream(
			session, version, stream, { setId, accessHash, QString() });
	} else {
		document = Serialize::Document::readFromStream(session, version, stream);
	}
	return (stream.status() == QDataStream::Ok
		&& document
		&& document->sticker())
		? document
		: nullptr;
}

void SaveHintSticker(const QString &key, DocumentData *document) {
	if (!document) {
		Mokagram::Settings::Reset(key);
		return;
	}
	auto bytes = QByteArray();
	{
		auto stream = QDataStream(&bytes, QIODevice::WriteOnly);
		stream.setVersion(QDataStream::Qt_5_1);
		stream << qint32(AppVersion);
		if (key == kMissingLyricsStickerKey) {
			const auto &set = document->sticker()->set;
			stream << quint64(set.id) << quint64(set.accessHash);
		}
		Serialize::Document::writeToStream(stream, document);
	}
	Mokagram::Settings::SetString(key, QString::fromLatin1(bytes.toBase64()));
}

class HintStickerMenu {
public:
	void show(
			QWidget *parent,
			QWidget *panelParent,
			not_null<Window::SessionController*> controller,
			QPoint global,
			const QString &key) {
		_menu = base::make_unique_q<Ui::PopupMenu>(
			parent,
			st::popupMenuWithIcons);
		_menu->addAction(
			QString::fromUtf8(Mokagram::Lang::Tr("Сменить стикер")),
			[=] { choose(panelParent, controller, global, key); },
			&st::menuIconStickers);
		if (Mokagram::Settings::IsChanged(key)) {
			_menu->addAction(
				QString::fromUtf8(Mokagram::Lang::Tr("Вернуть стандартный")),
				[=] { SaveHintSticker(key, nullptr); },
				&st::menuIconRestore);
		}
		_menu->popup(global);
	}

	void hide() {
		_menu.reset();
		if (_panel) {
			_panel->hideFast();
		}
	}

private:
	void choose(
			QWidget *parent,
			not_null<Window::SessionController*> controller,
			QPoint global,
			const QString &key) {
		_key = key;
		if (!_panel) {
			using Selector = ChatHelpers::TabbedSelector;
			_panel = base::make_unique_q<ChatHelpers::TabbedPanel>(
				parent,
				controller,
				object_ptr<Selector>(
					nullptr,
					controller->uiShow(),
					Window::GifPauseReason::Layer,
					Selector::Mode::StickersOnly));
			const auto panel = _panel.get();
			panel->setDesiredHeightValues(
				1.,
				st::emojiPanMinHeight / 2,
				st::emojiPanMinHeight);
			panel->selector()->setCurrentPeer(controller->session().user());
			panel->selector()->fileChosen(
			) | rpl::on_next([=](ChatHelpers::FileChosen data) {
				if (data.document->sticker()) {
					SaveHintSticker(_key, data.document);
					panel->hideAnimated();
				}
			}, panel->lifetime());
		}
		const auto panel = _panel.get();
		const auto local = parent->mapFromGlobal(global);
		const auto bottom = std::clamp(
			local.y(),
			std::min(panel->height(), parent->height()),
			parent->height());
		panel->moveBottomRight(bottom, local.x() + panel->width() / 2);
		panel->showAnimated();
	}

	base::unique_qptr<Ui::PopupMenu> _menu;
	base::unique_qptr<ChatHelpers::TabbedPanel> _panel;
	QString _key;
};

class StickerHint final : public Ui::RpWidget {
public:
	enum class Mode { Compact, Fullscreen, MissingLyrics };
	static constexpr auto kVideoWidth = 512;
	static constexpr auto kVideoHeight = 377;
	static constexpr auto kVideoMaxWidth = 220;
	static constexpr auto kMissingLyricsMaxSize = 280;

	StickerHint(
		QWidget *parent,
		not_null<Main::Session*> session,
		Fn<void(QPoint)> showMenu,
		Mode mode = Mode::Compact)
	: RpWidget(parent)
	, _session(session)
	, _showMenu(std::move(showMenu))
	, _mode(mode) {
		if (_mode != Mode::Compact) {
			setFocusPolicy(Qt::StrongFocus);
			connect(qApp, &QGuiApplication::applicationStateChanged, this, [=] {
				update();
			});
			PowerSaving::Changes(
			) | rpl::on_next([=] { update(); }, lifetime());
		} else {
			_sheet = QPixmap(u":/gui/art/mokagram_music_hint.png"_q);
			_sheet.setDevicePixelRatio(2.);
			resize(width(), kSide + 56);
		}
		paintRequest(
		) | rpl::on_next([=](QRect) {
			paint();
		}, lifetime());
		const auto key = (_mode == Mode::MissingLyrics)
			? kMissingLyricsStickerKey
			: kSearchHintStickerKey;
		Mokagram::Settings::StringValue(key) | rpl::on_next([=](const QString &) {
			if (_mode == Mode::MissingLyrics) {
				_session->api().request(base::take(_defaultStickerRequest)).cancel();
				_video = nullptr;
				_missingStickerImage = QImage();
			}
			const auto document = LoadHintSticker(_session, key);
			loadSticker(document);
			if (!document && _mode == Mode::MissingLyrics) {
				loadMissingLyricsSticker();
			}
		}, lifetime());
		if (_mode == Mode::Compact && !PowerSaving::On(PowerSaving::kAnimations)) {
			_started = crl::now();
			_animation.init([=](crl::time) {
				update();
				return true;
			});
			_animation.start();
		}
	}

	~StickerHint() override {
		if (_defaultStickerRequest) {
			_session->api().request(_defaultStickerRequest).cancel();
		}
	}

protected:
	void contextMenuEvent(QContextMenuEvent *e) override {
		if (_showMenu) {
			const auto global = (e->reason() == QContextMenuEvent::Keyboard)
				? mapToGlobal(rect().center())
				: e->globalPos();
			_showMenu(global);
			e->accept();
		}
	}

private:
	void loadMissingLyricsSticker() {
		const auto cached = _session->data().document(kMissingLyricsDocumentId);
		if (cached->sticker()) {
			loadSticker(cached);
			return;
		}
		_defaultStickerRequest = _session->api().request(MTPmessages_GetCustomEmojiDocuments(
			MTP_vector<MTPlong>(1, MTP_long(kMissingLyricsDocumentId))
		)).done(crl::guard(this, [=](const MTPVector<MTPDocument> &result) {
			_defaultStickerRequest = 0;
			if (!result.v.empty()) {
				const auto document = _session->data().processDocument(result.v.front());
				if (document->sticker()) {
					loadSticker(document);
					return;
				}
			}
			loadMissingLyricsFile();
		})).fail(crl::guard(this, [=] {
			loadMissingLyricsFile();
		})).send();
	}

	void loadMissingLyricsFile() {
		// Telegram's sticker file ID contains its DC, document ID and reference.
		const auto reference = QByteArray::fromHex("01000365b46b09937412b81e2581c747b7be8e1ab41eedb533");
		_defaultStickerRequest = _session->api().request(MTPupload_GetFile(
			MTP_flags(MTPupload_GetFile::Flag::f_precise),
			MTP_inputDocumentFileLocation(
				MTP_long(kMissingLyricsDocumentId),
				MTP_long(uint64(-5555775548079956251LL)),
				MTP_bytes(reference),
				MTP_string()),
			MTP_long(0),
			MTP_int(512 * 1024)
		)).done(crl::guard(this, [=](const MTPupload_File &result) {
			_defaultStickerRequest = 0;
			if (result.type() != mtpc_upload_file) return;
			const auto bytes = result.c_upload_file().vbytes().v;
			if (bytes.startsWith(QByteArray::fromHex("1a45dfa3"))) {
				_video = Media::Clip::MakeReader(bytes,
					[=](Media::Clip::Notification) { update(); });
			} else if (bytes.startsWith(QByteArray::fromHex("1f8b"))) {
				const auto side = style::ConvertScale(kMissingLyricsMaxSize)
					* style::DevicePixelRatio();
				_player = std::make_shared<HistoryView::LottiePlayer>(
					std::make_unique<Lottie::SinglePlayer>(
						Lottie::ReadContent(bytes, QString()),
						Lottie::FrameRequest{ QSize(side, side) },
						Lottie::Quality::High));
				_player->setRepaintCallback([=] { update(); });
			} else {
				_missingStickerImage = QImage::fromData(bytes);
			}
			update();
		})).fail(crl::guard(this, [=] {
			_defaultStickerRequest = 0;
		})).toDC(MTP::downloadDcId(2, 0)).send();
	}

	void loadSticker(DocumentData *custom) {
		_playerLifetime.destroy();
		_player = nullptr;
		_custom = custom;
		update();
		if (!_custom) {
			return;
		}
		const auto document = not_null<DocumentData*>(_custom);
		const auto media = document->createMediaView();
		media->checkStickerLarge();
		media->goodThumbnailWanted();
		rpl::single() | rpl::then(
			_session->downloaderTaskFinished()
		) | rpl::filter([=] {
			return media->loaded();
		}) | rpl::take(1) | rpl::on_next([=] {
			const auto side = (_mode == Mode::MissingLyrics)
				? style::ConvertScale(kMissingLyricsMaxSize)
				: (_mode == Mode::Fullscreen) ? style::ConvertScale(kVideoMaxWidth) : kSide;
			_player = MusicStickerPlayer(media.get(), QSize(side, side));
			_player->setRepaintCallback([=] { update(); });
			update();
		}, _playerLifetime);
	}

	void paint() {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		const auto fullscreen = (_mode != Mode::Compact);
		const auto target = fullscreen
			? rect()
			: QRect((width() - kSide) / 2, 28, kSide, kSide);
		if (target.isEmpty()) {
			return;
		}
		const auto paused = fullscreen
			? (!isVisible() || !Mokagram::Perf::UserIsLooking()
				|| PowerSaving::On(PowerSaving::kAnimations))
			: (!_started || !window()->isActiveWindow());
		if (_player && _player->ready()) {
			const auto fitted = fullscreen && _custom
				? _custom->dimensions.scaled(target.size(), Qt::KeepAspectRatio)
				: target.size();
			const auto frame = _player->frame(
				fitted.isEmpty() ? target.size() : fitted,
				QColor(0, 0, 0, 0),
				false,
				crl::now(),
				paused).image;
			if (!frame.isNull()) {
				const auto size = HistoryView::DownscaledSize(
					frame.size() / style::DevicePixelRatio(),
					target.size());
				paintStickerFrame(p,
					QRect(
						target.x() + (target.width() - size.width()) / 2,
						target.y() + (target.height() - size.height()) / 2,
						size.width(),
						size.height()),
					frame);
				if (!fullscreen || !paused) {
					_player->markFrameShown();
				}
				_video = nullptr;
				return;
			}
		}
		if (fullscreen) {
			if (!_missingStickerImage.isNull()) {
				const auto size = _missingStickerImage.size().scaled(target.size(), Qt::KeepAspectRatio);
				paintStickerFrame(p,
					QRect(target.topLeft() + QPoint((target.width() - size.width()) / 2,
						(target.height() - size.height()) / 2), size),
					_missingStickerImage);
			} else if (!_custom || _mode == Mode::Fullscreen) {
				paintVideo(p, target, paused);
			}
			return;
		}
		if (_custom || _sheet.isNull()) {
			return;
		}
		const auto frame = _started
			? int(((crl::now() - _started) / kFrameDuration) % kFrames)
			: 0;
		// Кадр в листе задан в пикселях устройства, а целевой квадрат —
		// в логических, иначе при DPR 2 картинка ужимается и уезжает влево.
		p.drawPixmap(
			target,
			_sheet,
			QRect(
				(frame % kColumns) * kSource,
				(frame / kColumns) * kSource,
				kSource,
				kSource));
	}

	void paintVideo(QPainter &p, const QRect &target, bool paused) {
		if (!_video) {
			auto file = QFile(u":/animations/mokagram_search_empty.webm"_q);
			if (!file.open(QIODevice::ReadOnly)) {
				return;
			}
			_video = Media::Clip::MakeReader(
				file.readAll(),
				[=](Media::Clip::Notification) { update(); });
		}
		if (!_video->ready()) {
			return;
		}
		const auto size = (_mode == Mode::MissingLyrics)
			? QSize(_video->width(), _video->height()).scaled(target.size(), Qt::KeepAspectRatio)
			: target.size();
		if (size.isEmpty()) return;
		const auto request = Media::Clip::FrameRequest{
			.frame = size,
			.outer = size,
			.factor = style::DevicePixelRatio(),
		};
		if (!_video->started()) {
			_video->start(request);
		}
		const auto position = target.topLeft()
			+ QPoint((target.width() - size.width()) / 2, (target.height() - size.height()) / 2);
		paintStickerFrame(p, QRect(position, size),
			_video->current(request, paused ? 0 : crl::now()));
	}

	void paintStickerFrame(QPainter &p, QRect target, const QImage &frame) const {
		if (_mode != Mode::MissingLyrics) {
			p.drawImage(target, frame);
			return;
		}
		const auto radius = style::ConvertScale(12);
		auto clip = QPainterPath();
		clip.addRoundedRect(QRectF(target), radius, radius);
		p.save();
		p.setClipPath(clip, Qt::IntersectClip);
		p.drawImage(target, frame);
		p.restore();
	}

	static constexpr auto kMissingLyricsDocumentId = DocumentId(5368763064789254071ULL);
	static constexpr auto kSource = 192;
	static constexpr auto kSide = kSource / 2;
	static constexpr auto kColumns = 9;
	static constexpr auto kFrames = 49;
	static constexpr auto kFrameDuration = crl::time(1000 / 15);

	const not_null<Main::Session*> _session;
	const Fn<void(QPoint)> _showMenu;
	const Mode _mode;
	QPixmap _sheet;
	Media::Clip::ReaderPointer _video;
	QImage _missingStickerImage;
	mtpRequestId _defaultStickerRequest = 0;
	Ui::Animations::Basic _animation;
	crl::time _started = 0;
	DocumentData *_custom = nullptr;
	std::shared_ptr<HistoryView::StickerPlayer> _player;
	rpl::lifetime _playerLifetime;

};

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
[[nodiscard]] QString PlayerTimeLabel(const RustPlayerView::CompactTimeLabel &time) {
	return QString::fromLatin1(time.ascii, time.length);
}
#endif

[[nodiscard]] QString FormatSeekTime(qint64 seconds) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	auto result = RustPlayerView::CompactTimeLabel{};
	RustPlayerView::mokagram_player_seek_label(seconds, result);
	return PlayerTimeLabel(result);
#else
	const auto time = std::max<qint64>(seconds, 0);
	return u"%1:%2"_q.arg(time / 60).arg(time % 60, 2, 10, QChar('0'));
#endif
}

[[nodiscard]] QColor ContrastingForeground(const QColor &background) {
	return Ui::CountContrast(background, Qt::white) >= Ui::CountContrast(background, Qt::black)
		? QColor(Qt::white)
		: QColor(Qt::black);
}

struct PlaybackBarColors {
	QColor surface;
	QColor onSurface;
	QColor onSurfaceVariant;
	QColor primary;
	QColor inactiveTrack;
};

[[nodiscard]] PlaybackBarColors MakePlaybackBarColors(
		QColor accent = {},
		bool now = false,
		bool video = false) {
	const auto readable = [](QColor background, QColor ink, QColor alternate) {
		return (Ui::CountContrast(background, ink) >= 4.5) ? ink : alternate;
	};
	const auto opaque = [](QColor color) {
		color.setAlpha(255);
		return color;
	};
	const auto base = PlaybackSurfaceColor();
	const auto videoTint = [&] {
		const auto gray = qGray(accent.rgb());
		const auto muted = anim::color(QColor(gray, gray, gray), opaque(accent), .46);
		return anim::color(base, muted, .62);
	};
	const auto surface = !accent.isValid()
		? base
		: video ? videoTint()
		: anim::color(base, opaque(accent), IsLightMusicTheme() ? .16 : .32);
	const auto onSurface = readable(
		surface, opaque(st::windowFg->c), ContrastingForeground(surface));
	const auto material = Appearance::UseMaterial3();
	auto primary = accent.isValid()
		? opaque(accent)
		: !material ? opaque(st::mediaPlayerActiveFg->c)
		: now ? onSurface : opaque(st::activeButtonBg->c);
	if (accent.isValid() && Ui::CountContrast(surface, primary) < 3.) {
		primary = anim::color(primary, onSurface, .48);
	}
	if (Ui::CountContrast(surface, primary) < 3.) {
		primary = accent.isValid() ? onSurface : opaque(st::windowActiveTextFg->c);
		if (Ui::CountContrast(surface, primary) < 3.) {
			primary = onSurface;
		}
	}
	return {
		.surface = surface,
		.onSurface = onSurface,
		.onSurfaceVariant = readable(
			surface, opaque(st::windowSubTextFg->c), onSurface),
		.primary = primary,
		.inactiveTrack = material || accent.isValid()
			? anim::color(surface, onSurface, .25)
			: opaque(st::mediaPlayerInactiveFg->c),
	};
}

[[nodiscard]] double PlaybackStateLayer(double hover, double press) {
	return std::max(.08 * hover, .12 * press);
}

void PaintSeekPreviewPill(QPainter &p, QRectF rect, double opacity = 1.) {
	auto color = st::windowBgOver->c;
	color.setAlphaF(color.alphaF() * opacity);
	p.setPen(Qt::NoPen);
	p.setBrush(color);
	const auto radius = rect.height() / 2.;
	p.drawRoundedRect(rect, radius, radius);
}

class SeekBar final : public Ui::RpWidget {
public:
	explicit SeekBar(QWidget *parent, const PlaybackBarColors *colors = nullptr)
	: RpWidget(parent)
	, _colors(colors) {
		resize(width(), 28);
		setCursor(style::cur_pointer);
		Mokagram::Settings::Changed() | rpl::on_next([=](const QString &key) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (_seekState.expressive && key == u"player.expressive_seek"_q) {
#else
			if (_expressive && key == u"player.expressive_seek"_q) {
#endif
				updateWaveAnimation();
				update();
			}
		}, lifetime());
		paintRequest(
		) | rpl::on_next([=](QRect area) {
			auto p = QPainter(this);
			if (testAttribute(Qt::WA_OpaquePaintEvent)) {
				p.fillRect(area, _colors->surface);
			}
			auto hq = PainterHighQualityEnabler(p);
			if (showsWave()) {
				paintWave(p);
			} else {
				paintTrack(p);
			}
		}, lifetime());
	}

	void enableTimePreview() {
		_timePreview = Ui::CreateChild<Ui::RpWidget>(parentWidget());
		_timePreview->setAttribute(Qt::WA_TransparentForMouseEvents);
		_timePreview->paintOn([=](QPainter &p) {
			auto hq = PainterHighQualityEnabler(p);
			PaintSeekPreviewPill(p, _timePreview->rect());
			p.setFont(st::semiboldFont);
			p.setPen(st::windowFg);
			PlayerText::DrawLabel(p, _timePreview->rect(), Qt::AlignCenter, _previewTime);
		});
		_timePreview->hide();
	}

	void setDuration(qint64 duration) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (!RustSeekWidget::mokagram_seek_widget_set_duration(_seekState, duration)) {
			return;
		}
#else
		if (_duration == duration) return;
		_duration = duration;
#endif
		refreshTimePreview(mapFromGlobal(QCursor::pos()).x());
	}

	void setOpaqueBackground(bool opaque) {
		if (testAttribute(Qt::WA_OpaquePaintEvent) != opaque) {
			setAttribute(Qt::WA_OpaquePaintEvent, opaque);
			update();
		}
	}

	void setExpressive(bool expressive, bool playing) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (!RustSeekWidget::mokagram_seek_widget_set_expressive(
				_seekState, expressive, playing)) {
			return;
		}
#else
		if (_expressive == expressive && _wavePlaying == playing) {
			return;
		}
		_expressive = expressive;
		_wavePlaying = playing;
#endif
		updateWaveAnimation();
		update();
	}
	void setThin(bool thin) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		RustSeekWidget::mokagram_seek_widget_set_thin(_seekState, thin);
#else
		_thin = thin;
#endif
		setMouseTracking(true);
		updateWaveAnimation();
		update();
	}
	void setProgress(float64 value) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (RustSeekWidget::mokagram_seek_widget_set_progress(_seekState, value)) {
			update();
		}
#else
		value = std::clamp(value, 0., 1.);
		if (_progress == value) {
			return;
		}
		_progress = value;
		if (!_dragging) {
			update();
		}
#endif
	}
	[[nodiscard]] bool waveAnimating() const {
		return _waveAnimating.current();
	}
	[[nodiscard]] rpl::producer<bool> waveAnimationChanges() const {
		return _waveAnimating.changes();
	}
	void advanceWave(float64 elapsed) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (RustSeekWidget::mokagram_seek_widget_advance_wave(_seekState, elapsed)) {
			_waveAnimating = false;
		}
#else
		const auto wanted = _wavePlaying ? 1. : 0.;
		_wavePhase += elapsed * 2. * wanted;
		_waveAmp += (wanted - _waveAmp) * (1. - std::exp(-elapsed * 8.));
		if (!_wavePlaying && _waveAmp <= 0.01) {
			_waveAmp = 0.;
			_waveAnimating = false;
		}
#endif
		update();
	}
	[[nodiscard]] rpl::producer<float64> sought() const {
		return _sought.events();
	}
protected:
	void showEvent(QShowEvent *e) override {
		RpWidget::showEvent(e);
		updateWaveAnimation();
	}
	void hideEvent(QHideEvent *e) override {
		_waveAnimating = false;
		if (_timePreview) _timePreview->hide();
		RpWidget::hideEvent(e);
	}
	void enterEventHook(QEnterEvent *e) override {
		setOver(true);
		refreshTimePreview(e->position().toPoint().x());
	}
	void leaveEventHook(QEvent *e) override {
		setOver(false);
		refreshTimePreview(mapFromGlobal(QCursor::pos()).x());
	}
	void mousePressEvent(QMouseEvent *e) override {
		if (e->button() != Qt::LeftButton) {
			e->ignore();
			return;
		}
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		RustSeekWidget::mokagram_seek_widget_pointer(
			_seekState, RustSeekWidget::PointerEvent::Press);
#else
		_dragging = true;
#endif
		startGrow();
		moveTo(e->pos().x());
		refreshTimePreview(e->pos().x());
	}
	void mouseMoveEvent(QMouseEvent *e) override {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (_seekState.dragging) {
#else
		if (_dragging) {
#endif
			moveTo(e->pos().x());
		}
		refreshTimePreview(e->pos().x());
	}
	void mouseReleaseEvent(QMouseEvent *e) override {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (e->button() == Qt::LeftButton
			&& RustSeekWidget::mokagram_seek_widget_pointer(
				_seekState, RustSeekWidget::PointerEvent::Release, rect().contains(e->pos()))) {
#else
		if (_dragging && e->button() == Qt::LeftButton) {
			_dragging = false;
			_over = rect().contains(e->pos());
#endif
			startGrow();
			moveTo(e->pos().x());
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			RustSeekWidget::mokagram_seek_widget_commit_drag(_seekState);
#else
			_progress = _drag;
#endif
			refreshTimePreview(e->pos().x());
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			_sought.fire_copy(_seekState.drag);
#else
			_sought.fire_copy(_drag);
#endif
		}
	}

private:
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	[[nodiscard]] RustSeekWidget::WaveMode waveMode() const {
		using RustSeekWidget::WaveMode;
		const auto mode = RustSeekWidget::mokagram_seek_widget_wave_mode(_seekState);
		return (mode != WaveMode::Hidden
			&& Mokagram::Settings::Bool(u"player.expressive_seek"_q))
			? mode
			: WaveMode::Hidden;
	}
#endif
	[[nodiscard]] bool showsWave() const {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		return waveMode() != RustSeekWidget::WaveMode::Hidden;
#else
		return _thin && _expressive && !_over && !_dragging
			&& Mokagram::Settings::Bool(u"player.expressive_seek"_q);
#endif
	}
	void updateWaveAnimation() {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		_waveAnimating = isVisible() && waveMode() == RustSeekWidget::WaveMode::Moving;
#else
		_waveAnimating = isVisible() && showsWave()
			&& (_wavePlaying || _waveAmp > 0.01);
#endif
	}
	[[nodiscard]] float64 growTarget() const {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		return RustSeekWidget::mokagram_seek_widget_grow_target(_seekState);
#else
		return (_over || _dragging) ? 1. : 0.;
#endif
	}
	void paintTrack(QPainter &p) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto thin = _seekState.thin;
#else
		const auto thin = _thin;
#endif
		// Тонкая полоса: толще на наведении и при перетаскивании.
		const auto grow = thin ? _grow.value(growTarget()) : 0.;
		const auto material = Appearance::UseMaterial3();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto baseHeight = thin ? (material ? 4. : st::mediaPlayerPlayback.lineWidth) : 0.;
		const auto track = RustSeekWidget::mokagram_seek_widget_track(
			_seekState, width(), height(), baseHeight, grow);
		const auto line = QRectF(track.x, track.y, track.width, track.height);
		const auto fillWidth = track.fillWidth;
		const auto lineRadius = track.lineRadius;
		const auto fillRadius = track.fillRadius;
		const auto knob = QPointF(track.knobX, track.knobY);
		const auto knobRadius = track.knobRadius;
		const auto drawFill = track.drawFill;
		const auto drawKnob = track.drawKnob;
#else
		const auto h = thin
			? (material ? 4. : st::mediaPlayerPlayback.lineWidth) + 2. * grow
			: 4.;
		const auto line = thin
			? QRectF(0, height() / 2. - h / 2., width(), h)
			: QRectF(8, height() / 2. - 2, width() - 16, 4);
		const auto progress = _dragging ? _drag : _progress;
		const auto fillWidth = line.width() * progress;
		const auto lineRadius = thin ? h / 2. : 3.;
		const auto fillRadius = thin ? h / 2. : 2.;
		const auto drawFill = !thin || progress > 0.;
		const auto drawKnob = !thin || grow > 0.;
		const auto knobRadius = !thin
			? (_dragging ? 8. : 6.)
			: (drawKnob ? std::min(5. * grow, line.width() / 2.) : 0.);
		const auto knobX = !thin
			? line.x() + fillWidth
			: (drawKnob ? std::clamp(fillWidth, knobRadius, line.width() - knobRadius) : 0.);
		const auto knob = QPointF(knobX, line.center().y());
#endif
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (thin) {
			PaintViewSolid(p, line, _colors->inactiveTrack, lineRadius);
			if (drawFill) {
				auto fill = line;
				fill.setWidth(fillWidth);
				PaintViewSolid(p, fill, _colors->primary, fillRadius);
			}
			if (drawKnob) {
				PaintViewSolid(p, QRectF(knob - QPointF(knobRadius, knobRadius),
					QSizeF(2 * knobRadius, 2 * knobRadius)), _colors->onSurface, knobRadius);
			}
			return;
		}
#endif
		p.setPen(Qt::NoPen);
		if (thin) {
			p.setBrush(_colors->inactiveTrack);
		} else {
			p.setBrush(material ? st::windowBgOver : st::mediaPlayerInactiveFg);
		}
		p.drawRoundedRect(line, lineRadius, lineRadius);
		if (drawFill) {
			auto fill = line;
			fill.setWidth(fillWidth);
			if (thin) {
				p.setBrush(_colors->primary);
			} else {
				p.setBrush(material ? st::windowFg : st::mediaPlayerActiveFg);
			}
			p.drawRoundedRect(fill, fillRadius, fillRadius);
		}
		if (drawKnob) {
			p.setBrush(thin ? _colors->onSurface : (material ? QColor(Qt::white) : st::mediaPlayerActiveFg->c));
			p.drawEllipse(knob, knobRadius, knobRadius);
		}
	}
	void paintWave(QPainter &p) {
		const auto paintInactive = [&](double from, double y) {
			p.setPen(QPen(_colors->inactiveTrack, st::motionWaveStroke,
				Qt::SolidLine, Qt::RoundCap));
			p.drawLine(QPointF(from, y), QPointF(width(), y));
		};
		auto path = QPainterPath();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto wave = RustSeekWidget::mokagram_seek_widget_wave(
			_seekState,
			width(),
			height(),
			{
				.length = st::motionWaveLength,
				.amplitude = st::motionWaveAmplitude,
				.sample = st::motionWaveSample,
				.gap = st::motionWaveGap,
				.handle = st::motionWaveHandle,
				.handleHeight = st::motionWaveHandleHeight,
			},
			{
				.context = &path,
				.append = [](void *context, const RustSeekWidget::WavePoint *points, std::size_t count) {
					auto &target = *static_cast<QPainterPath*>(context);
					for (auto i = std::size_t(0); i != count; ++i) {
						const auto &point = points[i];
						if (point.x == 0.) target.moveTo(point.x, point.y);
						else target.lineTo(point.x, point.y);
					}
				},
			});
		paintInactive(wave.inactiveFrom, wave.centerY);
		const auto handle = QRectF(wave.handleX, wave.handleY, wave.handleWidth, wave.handleHeight);
		const auto handleRadius = wave.handleRadius;
#else
		const auto y = height() / 2.;
		const auto end = width() * _progress;
		const auto phase = _wavePhase;
		const auto amplitude = st::motionWaveAmplitude
			* std::max(_waveAmp, _wavePlaying ? .65 : 0.);
		paintInactive(std::min(end + st::motionWaveGap, double(width())), y);
		for (auto x = 0.; x <= end; x += std::max(st::motionWaveSample, 1)) {
			const auto envelope = std::clamp((end - x) / st::motionWaveLength, 0., 1.);
			const auto point = QPointF(x, y + amplitude * envelope
				* std::sin(x * 2. * M_PI / st::motionWaveLength - phase));
			if (x == 0.) path.moveTo(point); else path.lineTo(point);
		}
		const auto handleWidth = st::motionWaveHandle;
		const auto handleRadius = handleWidth / 2.;
		const auto handle = QRectF(end - handleRadius,
			y - st::motionWaveHandleHeight / 2., handleWidth, st::motionWaveHandleHeight);
#endif
		p.setPen(QPen(_colors->primary, st::motionWaveStroke, Qt::SolidLine, Qt::RoundCap));
		p.drawPath(path);
		p.setPen(Qt::NoPen);
		p.setBrush(_colors->primary);
		p.drawRoundedRect(handle, handleRadius, handleRadius);
	}

	void setOver(bool over) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		using RustSeekWidget::PointerEvent;
		if (RustSeekWidget::mokagram_seek_widget_pointer(
				_seekState, over ? PointerEvent::Enter : PointerEvent::Leave)) {
			startGrow();
		}
#else
		if (_over != over) {
			_over = over;
			startGrow();
		}
#endif
	}
	void startGrow() {
		updateWaveAnimation();
		const auto to = growTarget();
		_grow.start([=] { update(); }, 1. - to, to, 180, anim::easeOutCubic);
	}
#ifndef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	[[nodiscard]] float64 progressAt(int x) const {
		const auto pad = _thin ? 0 : 8;
		return std::clamp((x - pad) / float64(std::max(width() - 2 * pad, 1)), 0., 1.);
	}
#endif
	void moveTo(int x) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		RustSeekWidget::mokagram_seek_widget_move_drag(_seekState, width(), x);
#else
		_drag = progressAt(x);
#endif
		update();
	}
	void refreshTimePreview(int x) {
		if (!_timePreview) return;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto seconds = RustSeekWidget::mokagram_seek_widget_preview_seconds(
			_seekState, isVisible(), width(), x);
		if (seconds < 0) {
			_timePreview->hide();
			return;
		}
		const auto s = [](int value) { return style::ConvertScale(value); };
		const auto time = FormatSeekTime(seconds);
		const auto geometry = RustSeekWidget::mokagram_seek_widget_preview_geometry(x, {
			.widgetX = this->x(),
			.widgetY = y(),
			.widgetWidth = width(),
			.parentWidth = parentWidget()->width(),
			.textWidth = st::semiboldFont->width(time),
			.padding = s(16),
			.offset = s(21),
			.height = s(22),
		});
		_timePreview->setGeometry(geometry.x, geometry.y, geometry.width, geometry.height);
#else
		if (!isVisible() || (!_over && !_dragging) || _duration <= 0) {
			_timePreview->hide();
			return;
		}

		const auto s = [](int value) { return style::ConvertScale(value); };
		const auto progress = progressAt(x);
		const auto time = FormatSeekTime(qint64(_duration * progress / 1000.));
		const auto width = st::semiboldFont->width(time) + s(16);
		const auto left = this->x() + std::clamp(x, 0, this->width()) - width / 2;
		_timePreview->setGeometry(
			std::clamp(left, 0, std::max(parentWidget()->width() - width, 0)),
			y() - s(21), width, s(22));
#endif
		if (time != _previewTime) {
			_previewTime = time;
			_timePreview->update();
		}
		_timePreview->raise();
		_timePreview->show();
	}

	const PlaybackBarColors *const _colors;
	Ui::RpWidget *_timePreview = nullptr;
	QString _previewTime;
#ifndef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	qint64 _duration = 0;
#endif
	Ui::Animations::Simple _grow;
	rpl::variable<bool> _waveAnimating = false;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	RustSeekWidget::State _seekState;
#else
	bool _expressive = false;
	bool _wavePlaying = false;
	float64 _wavePhase = 0.;
	float64 _waveAmp = 0.;
	bool _thin = false;
	bool _over = false;
	float64 _progress = 0.;
	float64 _drag = 0.;
	bool _dragging = false;
#endif
	rpl::event_stream<float64> _sought;

};

struct IslandGlyphKey {
	quintptr svg;
	int size;
	int ratio;
	QRgb color;

	friend bool operator==(const IslandGlyphKey &, const IslandGlyphKey &) = default;

	friend size_t qHash(const IslandGlyphKey &key, size_t seed) noexcept {
		return qHashMulti(seed, key.svg, key.size, key.ratio, key.color);
	}
};

// Значки островка (SVG из mokagram_island_glyphs.h) в квадрат size по центру c.
[[nodiscard]] QImage IslandGlyphImage(
		const char *svg,
		int size,
		QColor color) {
	// Clip palettes can generate new glyph colors throughout playback.
	constexpr auto kCacheBytes = 512 * 1024;
	static auto cache = QCache<IslandGlyphKey, QImage>(kCacheBytes);
	const auto ratio = style::DevicePixelRatio();
	const auto key = IslandGlyphKey{ quintptr(svg), size, ratio, color.rgba() };
	if (const auto cached = cache.object(key)) {
		return *cached;
	}
	auto image = QImage(
		QSize(size, size) * ratio,
		QImage::Format_ARGB32_Premultiplied);
	if (image.isNull()) {
		return image;
	}
	image.setDevicePixelRatio(ratio);
	image.fill(Qt::transparent);
	auto q = QPainter(&image);
	auto renderer = QSvgRenderer(QByteArray(svg));
	renderer.render(&q, QRectF(0, 0, size, size));
	q.setCompositionMode(QPainter::CompositionMode_SourceIn);
	q.fillRect(QRectF(0, 0, size, size), color);
	q.end();
	const auto cost = image.sizeInBytes();
	if (cost <= kCacheBytes) {
		cache.insert(key, new QImage(image), cost);
	}
	return image;
}

void PaintIslandGlyph(QPainter &p, const char *svg, QPointF c, int size, QColor color) {
	p.drawImage(c - QPointF(size / 2., size / 2.), IslandGlyphImage(svg, size, color));
}

namespace PlayerControls = RustPlayerControls;

class VolumeSlider final : public Ui::ContinuousSlider {
public:
	VolumeSlider(QWidget *parent, const PlaybackBarColors &colors)
	: ContinuousSlider(parent)
	, _colors(colors) {
		setFocusPolicy(Qt::TabFocus);
		setAccessibleName(QString::fromUtf8(Mokagram::Lang::Tr("Громкость")));
	}

	void setHovered(bool hovered) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		setHighlight(PlayerControls::mokagram_volume_hover(
			_model, hovered, isChanging(), hasFocus()));
#else
		_hovered = hovered;
		refreshHighlight();
#endif
	}

protected:
	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		const auto seek = QRectF(myrtlrect(getSeekRect()));
		const auto thickness = style::ConvertScale(4);
		const auto y = seek.center().y();
		const auto from = seek.left();
		const auto to = seek.right();
		const auto value = getCurrentValue();
		const auto highlight = _highlight.value();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto visual = PlayerControls::mokagram_volume_paint(from, to, value, highlight);
		const auto radius = thickness / 2.;
		const auto line = [&](double end, QColor color) {
			PaintViewSolid(p, QRectF(std::min(from, end) - radius, y - radius,
				std::abs(end - from) + thickness, thickness), color, radius);
		};
		line(to, _colors.inactiveTrack);
		if (visual.fill) {
			line(visual.x, anim::color(_colors.onSurface, _colors.primary, highlight));
		}
		if (visual.knob) {
			p.setOpacity(highlight);
			const auto knob = style::ConvertScale(6);
			PaintViewSolid(p, QRectF(visual.x - knob, y - knob, 2 * knob, 2 * knob),
				_colors.onSurface, knob);
		}
#else
		const auto visual = PlayerControls::VolumePaint{
			from + (to - from) * value, value > 0., highlight > 0.,
		};
		p.setPen(QPen(_colors.inactiveTrack, thickness,
			Qt::SolidLine, Qt::RoundCap));
		p.drawLine(QPointF(from, y), QPointF(to, y));
		if (visual.fill) {
			const auto color = anim::color(_colors.onSurface, _colors.primary, highlight);
			p.setPen(QPen(color, thickness, Qt::SolidLine, Qt::RoundCap));
			p.drawLine(QPointF(from, y), QPointF(visual.x, y));
		}
		if (visual.knob) {
			p.setOpacity(highlight);
			p.setPen(Qt::NoPen);
			p.setBrush(_colors.onSurface);
			const auto radius = style::ConvertScale(6);
			p.drawEllipse(QPointF(visual.x, y), radius, radius);
		}
#endif
	}

	void mousePressEvent(QMouseEvent *e) override {
		if (e->button() != Qt::LeftButton) {
			e->ignore();
			return;
		}
		ContinuousSlider::mousePressEvent(e);
		refreshHighlight();
	}

	void mouseReleaseEvent(QMouseEvent *e) override {
		if (e->button() != Qt::LeftButton) {
			e->ignore();
			return;
		}
		ContinuousSlider::mouseMoveEvent(e);
		ContinuousSlider::mouseReleaseEvent(e);
		refreshHighlight();
	}

	void focusInEvent(QFocusEvent *e) override {
		ContinuousSlider::focusInEvent(e);
		refreshHighlight();
	}

	void focusOutEvent(QFocusEvent *e) override {
		ContinuousSlider::focusOutEvent(e);
		refreshHighlight();
	}

private:
	// The parent tracks hover across the speaker and the slider together.
	void enterEventHook(QEnterEvent *) override {
	}
	void leaveEventHook(QEvent *) override {
	}
	float64 getOverDuration() const override {
		return 160.;
	}
	QSize getSeekDecreaseSize() const override {
		return QSize(2 * style::ConvertScale(6), 0);
	}
	void refreshHighlight() {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		setHighlight(PlayerControls::mokagram_volume_highlight(
			_model, isChanging(), hasFocus()));
#else
		setHighlight(_hovered || isChanging() || hasFocus());
#endif
	}
	void setHighlight(bool on) {
		_highlight.set(on, [=] { update(); });
	}

	const PlaybackBarColors &_colors;
	HoverFade _highlight;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	PlayerControls::VolumeSlider _model;
#else
	bool _hovered = false;
#endif
};

class VolumeControl final : public Ui::RpWidget {
public:
	VolumeControl(QWidget *parent, const PlaybackBarColors &colors)
	: RpWidget(parent)
	, _mute(Ui::CreateChild<Ui::AbstractButton>(this))
	, _slider(Ui::CreateChild<VolumeSlider>(this, colors)) {
		resize(width(), style::ConvertScale(28));
		_mute->setPointerCursor(true);
		_mute->setFocusPolicy(Qt::TabFocus);
		_mute->paintRequest() | rpl::on_next([=, &colors](QRect) {
			auto p = QPainter(_mute);
			auto hq = PainterHighQualityEnabler(p);
			const auto bounds = QRectF(_mute->rect());
			if (_mute->hasFocus()) {
				const auto inset = style::ConvertScale(2);
				p.setBrush(Qt::NoBrush);
				p.setPen(QPen(colors.onSurface, inset));
				p.drawEllipse(bounds.adjusted(inset, inset, -inset, -inset));
			}
			using namespace Mokagram::Music::IslandGlyphs;
			const auto glyph = muted() ? kGlyphSpeaker : kGlyphOutput;
			const auto color = _mute->isOver() || _mute->hasFocus()
				? colors.onSurface : colors.onSurfaceVariant;
			const auto size = style::ConvertScale(20);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			PaintViewBitmap(p, QRectF(bounds.center() - QPointF(size / 2., size / 2.), QSizeF(size, size)),
				IslandGlyphImage(glyph, size, color));
#else
			PaintIslandGlyph(p, glyph, bounds.center(), size, color);
#endif
		}, _mute->lifetime());

		const auto setVolume = [](float64 value) {
			auto &app = Core::App();
			if (app.settings().songVolume() != value) {
				Media::Player::mixer()->setSongVolume(value);
				app.settings().setSongVolume(value);
				app.saveSettingsDelayed();
			}
		};
		_slider->setChangeProgressCallback(setVolume);
		_slider->setChangeFinishedCallback([](float64 value) {
			if (value > 0.) {
				Core::App().settings().setRememberedSongVolume(value);
			}
		});
		_mute->setClickedCallback([=] {
			auto &settings = Core::App().settings();
			const auto volume = settings.songVolume();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			const auto choice = PlayerControls::mokagram_volume_toggle(
				volume, settings.rememberedSongVolume());
			if (choice.remember) settings.setRememberedSongVolume(volume);
			setVolume(choice.value);
#else
			if (volume > 0.) {
				settings.setRememberedSongVolume(volume);
				setVolume(0.);
			} else {
				setVolume(settings.rememberedSongVolume());
			}
#endif
		});
		const auto refresh = [=](float64 volume) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			const auto visual = PlayerControls::mokagram_volume_refresh(
				_model, volume, _slider->isChanging());
#else
			const auto value = std::clamp(volume, 0., 1.);
			const auto muted = (value == 0.);
			const auto visual = PlayerControls::VolumeRefresh{
				value, value > 0. && !_slider->isChanging(), _muted != muted, muted,
			};
			_muted = muted;
#endif
			_slider->setValue(visual.value);
			if (visual.remember) {
				Core::App().settings().setRememberedSongVolume(visual.value);
			}
			if (visual.muteChanged || _mute->accessibleName().isEmpty()) {
				const auto text = QString::fromUtf8(Mokagram::Lang::Tr(
					visual.muted ? "Включить звук" : "Выключить звук"));
				_mute->setAccessibleName(text);
				_mute->setToolTip(text);
				_mute->update();
			}
		};
		const auto &settings = Core::App().settings();
		refresh(settings.songVolume());
		settings.songVolumeChanges() | rpl::on_next(refresh, lifetime());
	}

protected:
	void enterEventHook(QEnterEvent *e) override {
		RpWidget::enterEventHook(e);
		_slider->setHovered(true);
	}
	void leaveEventHook(QEvent *e) override {
		RpWidget::leaveEventHook(e);
		_slider->setHovered(false);
	}
	void hideEvent(QHideEvent *e) override {
		_slider->setHovered(false);
		RpWidget::hideEvent(e);
	}
	void resizeEvent(QResizeEvent *) override {
		const auto iconWidth = style::ConvertScale(28);
		_mute->setGeometry(0, 0, iconWidth, height());
		_slider->setGeometry(iconWidth, 0, std::max(width() - iconWidth, 0), height());
	}

private:
	[[nodiscard]] bool muted() const {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		return _model.muted;
#else
		return _muted;
#endif
	}

	const not_null<Ui::AbstractButton*> _mute;
	const not_null<VolumeSlider*> _slider;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	PlayerControls::VolumeControl _model;
#else
	bool _muted = false;
#endif
};

enum class Glyph { Previous, Next, Play, Add, Shuffle, Repeat, More, Block, Collapse, Queue, Filter };

[[nodiscard]] QColor PaintPlayerHeaderButton(
		QPainter &p,
		QRectF rect,
		QColor background,
		double hovered,
		double pressed) {
	background.setAlpha(255);
	if (!Appearance::UseMaterial3()) {
		background = pressed > 0. ? st::windowBgRipple->c
			: hovered > 0. ? st::windowBgOver->c
			: background;
		background.setAlpha(255);
	} else if (hovered > 0. || pressed > 0.) {
		background = anim::color(
			background, ContrastingForeground(background), 0.1 * hovered + 0.08 * pressed);
	}
	p.setPen(Qt::NoPen);
	p.setBrush(background);
	const auto radius = MusicControlRadius(rect.height() / 2.);
	p.drawRoundedRect(rect, radius, radius);
	return ContrastingForeground(background);
}

class RoundGlyph final : public Ui::AbstractButton {
public:
	RoundGlyph(QWidget *parent, Glyph glyph, int size, Fn<QColor()> headerBackground = nullptr)
	: AbstractButton(parent)
	, _role(resolveRole(glyph))
	, _headerBackground(std::move(headerBackground)) {
		resize(size, size);
		setPointerCursor(true);
		paintRequest(
		) | rpl::on_next([=](QRect) {
			paint();
		}, lifetime());
	}

	void setPlaying(bool playing) {
		applyAction(Action::Playing, playing);
	}
	void setLiked(bool liked) {
		applyAction(Action::Liked, liked);
	}
	void animateLike(bool liked) {
		applyAction(Action::AnimateLike, liked);
	}
	void setPlaybackColors(const PlaybackBarColors &colors) {
		_playbackColors = &colors;
		applyAction(Action::Playback, true);
	}
	void setQueueOpen(bool open) {
		applyAction(Action::Queue, open);
	}
	// Кнопки полноэкранного плеера: белые значки, тёмный полупрозрачный круг.
	void setOverlay(bool overlay) {
		applyAction(Action::Overlay, overlay);
	}

protected:
	void onStateChanged(State was, StateChangeSource source) override {
		AbstractButton::onStateChanged(was, source);
		using namespace RustButtonWidget;
		const auto interaction = Interaction{ isOver(), isDown() };
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto edges = mokagram_round_button_interaction(_button, interaction);
#else
		_button.interaction = interaction;
		auto edges = RoundEdges{};
		if (_button.path != RoundPath::Body) {
			if ((was & StateFlag::Over) != (state() & StateFlag::Over)) {
				edges.hover = interaction.hovered ? Edge::Enter : Edge::Leave;
			}
			if ((was & StateFlag::Down) != (state() & StateFlag::Down)) {
				edges.press = interaction.pressed ? Edge::Enter : Edge::Leave;
			}
		}
#endif
		const auto start = [&](Ui::Animations::Simple &animation, Edge edge, crl::time duration) {
			if (edge != Edge::None) {
				const auto to = (edge == Edge::Enter) ? 1. : 0.;
				animation.start([=] { update(); }, 1. - to, to, duration, anim::easeOutCubic);
			}
		};
		start(_hover, edges.hover, 180);
		start(_press, edges.press, 120);
	}

private:
	using Action = RustButtonWidget::RoundAction;
	using Role = RustButtonWidget::RoundRole;
	using Icon = RustButtonWidget::Icon;
	using Plan = RustButtonWidget::RoundPlan;
	using Input = RustButtonWidget::RoundInput;
	using Backdrop = RustButtonWidget::RoundBackdrop;

	static Role resolveRole(Glyph glyph) {
		switch (glyph) {
		case Glyph::Previous: return Role::Previous;
		case Glyph::Next: return Role::Next;
		case Glyph::Play: return Role::Play;
		case Glyph::Add: return Role::Add;
		case Glyph::Shuffle: return Role::Shuffle;
		case Glyph::Repeat: return Role::Repeat;
		case Glyph::More: return Role::More;
		case Glyph::Block: return Role::Block;
		case Glyph::Collapse: return Role::Collapse;
		case Glyph::Queue: return Role::Queue;
		case Glyph::Filter: return Role::Filter;
		}
		Unexpected("RoundGlyph role.");
	}

	void applyAction(Action action, bool value) {
		using namespace RustButtonWidget;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto change = mokagram_round_button_action(_button, action, value);
#else
		auto change = RoundChange{};
		switch (action) {
		case Action::Playing:
			change.repaint = (_button.playing != value);
			_button.playing = value;
			break;
		case Action::Liked:
		case Action::AnimateLike:
			change.repaint = (_button.liked != value);
			change.pop = change.repaint && value && (_button.path != RoundPath::Body);
			change.like = (action == Action::AnimateLike);
			_button.liked = value;
			break;
		case Action::Playback:
			_button.path = RoundPath::Playback;
			change.repaint = true;
			break;
		case Action::Queue:
			_button.queueOpen = value;
			change.repaint = true;
			break;
		case Action::Overlay:
			if (_button.path != RoundPath::Playback) {
				_button.path = value ? RoundPath::Overlay : RoundPath::Body;
			}
			change.repaint = true;
			break;
		}
#endif
		if (change.pop) {
			_pop.start([=] { update(); }, 0., 1., 360, anim::easeOutCubic);
		}
		if (change.repaint) {
			update();
		}
		if (change.like && LikeAnimationsEnabled()) {
			_likeAnimation.stop();
			_likeAnimation.start([=] { update(); }, 0., 1., kLikeDuration);
		}
	}

	Input paintInput() const {
		using namespace RustButtonWidget;
		auto input = Input{};
		if (_button.path == RoundPath::Body) {
			if (_role == Role::Add) {
				input.progress = _likeAnimation.value(1.);
			}
		} else {
			input.hover = _hover.value(_button.interaction.hovered ? 1. : 0.);
			input.press = _press.value(_button.interaction.pressed ? 1. : 0.);
			if (_role == Role::Add) {
				input.progress = _pop.value(1.);
				if (_button.path == RoundPath::Overlay) {
					input.width = width();
				}
			}
		}
		if (_role == Role::Shuffle || _role == Role::Repeat) {
			const auto &settings = Core::App().settings();
			const auto mode = settings.playerRepeatMode();
			input.repeat = (mode == Media::RepeatMode::None)
				? Repeat::Off
				: (mode == Media::RepeatMode::One) ? Repeat::One : Repeat::All;
			input.shuffle = (_role == Role::Shuffle)
				&& (settings.playerOrderMode() == Media::OrderMode::Shuffle);
		}
		if (_button.path == RoundPath::Playback) {
			input.material = Appearance::UseMaterial3();
			input.focused = hasFocus();
		}
		return input;
	}

	Plan legacyPlan(const Input &input) const {
		using namespace RustButtonWidget;
		auto plan = Plan{ .scale = 1., .heartScale = 1., .iconSize = 22 };
		switch (_role) {
		case Role::Previous: plan.icon = Icon::Previous; break;
		case Role::Next: plan.icon = Icon::Next; break;
		case Role::Play: plan.icon = _button.playing ? Icon::Pause : Icon::Play; break;
		case Role::Add: plan.icon = _button.liked ? Icon::HeartFill : Icon::Heart; break;
		case Role::Shuffle:
			plan.icon = Icon::Shuffle;
			plan.selected = input.shuffle;
			break;
		case Role::Repeat:
			plan.icon = (input.repeat == Repeat::One) ? Icon::RepeatOne : Icon::Repeat;
			plan.selected = (input.repeat != Repeat::Off);
			break;
		case Role::More: plan.icon = Icon::More; break;
		case Role::Block: plan.icon = Icon::Block; break;
		case Role::Collapse: plan.icon = Icon::Collapse; break;
		case Role::Queue: plan.icon = Icon::Queue; break;
		case Role::Filter: plan.icon = Icon::Filter; break;
		}
		switch (_button.path) {
		case RoundPath::Body:
			if (_role == Role::Add) {
				if (input.progress < 1.) {
					plan.effect = _button.liked ? LikeEffect::Burst : LikeEffect::Scale;
					plan.scale = LikeScale(input.progress, _button.liked);
				}
			} else if (_role == Role::Play) {
				plan.backdrop = Backdrop::BodyPlay;
				plan.alpha = _button.interaction.hovered ? 56 : 38;
			} else if (_role != Role::More && _role != Role::Block
				&& _role != Role::Shuffle && _role != Role::Repeat) {
				plan.icon = (_role == Role::Next) ? Icon::Next : Icon::Previous;
				if (_button.interaction.hovered) {
					plan.backdrop = Backdrop::BodyHover;
				}
			}
			break;
		case RoundPath::Overlay:
			plan.scale = 1. - 0.08 * input.press;
			plan.backdrop = (_role == Role::Collapse) ? Backdrop::OverlayDark : Backdrop::OverlayLight;
			plan.alpha = (_role == Role::Play)
				? int(36 + 20 * input.hover)
				: (_role == Role::Collapse) ? int(80 + 50 * input.hover) : int(40 * input.hover);
			if (_role == Role::Add) {
				const auto pop = 1. + 0.3 * std::sin(input.progress * M_PI) + 0.06 * input.hover;
				const auto base = (input.width >= 44) ? 1.05 : 0.8;
				plan.heartScale = pop * base;
			} else if (_role == Role::More || _role == Role::Block) {
				plan.icon = Icon::Previous;
			}
			break;
		case RoundPath::Playback: {
			const auto layer = PlaybackStateLayer(input.hover, input.press);
			plan.scale = 1. - 0.12 * input.press;
			switch (_role) {
			case Role::Previous:
			case Role::Next: plan.iconSize = 34; break;
			case Role::Play: plan.iconSize = 30; break;
			case Role::Queue: plan.selected = _button.queueOpen; break;
			case Role::Add:
				plan.ink = _button.liked ? PlaybackInk::Surface : PlaybackInk::Variant;
				plan.scale *= 1. + 0.3 * std::sin(input.progress * M_PI);
				break;
			case Role::Shuffle:
			case Role::Repeat: break;
			default:
				plan.icon = Icon::None;
				return plan;
			}
			if (input.material) {
				if (_role != Role::Play && (plan.selected || layer > 0.)) {
					plan.backdrop = Backdrop::PlaybackCircle;
					plan.layer = plan.selected ? .10 + layer : layer;
				}
				if (_role == Role::Queue && input.focused) {
					plan.focus = RoundFocus::Circle;
				}
			} else {
				if (plan.selected) {
					plan.ink = PlaybackInk::Primary;
				}
				if (layer > 0.) {
					plan.backdrop = Backdrop::PlaybackRounded;
					plan.layer = layer;
				}
				if (input.focused) {
					plan.focus = RoundFocus::Rounded;
				}
			}
		} break;
		}
		return plan;
	}

	static const style::icon &orderIcon(Icon icon) {
		return (icon == Icon::Shuffle)
			? st::mediaPlayerOrderIconShuffle
			: (icon == Icon::RepeatOne)
			? st::mediaPlayerRepeatOneIcon
			: st::mediaPlayerRepeatDisabledIcon;
	}

	void paintOverlay(QPainter &p, const Plan &plan, const Input &input) {
		auto hq = PainterHighQualityEnabler(p);
		const auto r = QRectF(rect());
		const auto c = r.center();
		p.translate(c);
		p.scale(plan.scale, plan.scale);
		p.translate(-c);
		const auto background = _headerBackground ? _headerBackground() : QColor();
		auto foreground = QColor(Qt::white);
		if (background.isValid()) {
			foreground = PaintPlayerHeaderButton(p, r, background, input.hover, input.press);
		} else {
			p.setPen(Qt::NoPen);
			// Play: тёмный полупрозрачный круг с белым значком, как кнопки в шапке.
			p.setBrush((plan.backdrop == Backdrop::OverlayDark)
				? QColor(0, 0, 0, plan.alpha)
				: QColor(255, 255, 255, plan.alpha));
			p.drawEllipse(r);
		}
		const auto pen = QPen(foreground, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
		const auto u = r.width() / 48.;
		if (plan.icon == Icon::Collapse) {
			p.setPen(pen);
			p.setBrush(Qt::NoBrush);
			p.drawPolyline(QPolygonF({
				c + QPointF(-7, -3) * u * 1.2,
				c + QPointF(0, 4) * u * 1.2,
				c + QPointF(7, -3) * u * 1.2 }));
			return;
		}
		if (plan.icon == Icon::Filter) {
			p.setPen(pen);
			for (auto i = 0; i != 3; ++i) {
				const auto x = c.x() + (i - 1) * 7 * u;
				const auto y = c.y() + (i - 1) * 3 * u;
				p.drawLine(QPointF(x, c.y() - 9 * u), QPointF(x, y - 2 * u));
				p.drawLine(QPointF(x, y + 2 * u), QPointF(x, c.y() + 9 * u));
				p.drawEllipse(QPointF(x, y), 2 * u, 2 * u);
			}
			return;
		}
		if (plan.icon == Icon::Queue) {
			p.setPen(pen);
			p.setBrush(Qt::NoBrush);
			for (auto i = 0; i != 3; ++i) {
				const auto y = c.y() + (i - 1) * 6 * u * 1.2;
				p.drawLine(QPointF(c.x() - 3 * u * 1.2, y), QPointF(c.x() + 8 * u * 1.2, y));
				p.drawPoint(QPointF(c.x() - 8 * u * 1.2, y));
			}
			return;
		}
		if (plan.icon == Icon::Heart || plan.icon == Icon::HeartFill) {
			p.translate(c);
			p.scale(plan.heartScale, plan.heartScale);
			auto heart = QPainterPath();
			heart.moveTo(QPointF(0, 8.5));
			heart.cubicTo(QPointF(-14, -1), QPointF(-8.5, -11.5), QPointF(0, -4));
			heart.cubicTo(QPointF(8.5, -11.5), QPointF(14, -1), QPointF(0, 8.5));
			heart.closeSubpath();
			if (plan.icon == Icon::HeartFill) {
				p.setPen(Qt::NoPen);
				p.setBrush(QColor(0xFF, 0x3B, 0x5C));
			} else {
				p.setPen(QPen(Qt::white, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
				p.setBrush(Qt::NoBrush);
			}
			p.drawPath(heart);
			return;
		}
		if (plan.icon == Icon::Shuffle || plan.icon == Icon::Repeat || plan.icon == Icon::RepeatOne) {
			const auto &icon = orderIcon(plan.icon);
			// Включённый режим: яркий значок и точка под ним, выключенный приглушён.
			if (plan.selected) {
				p.setBrush(Qt::white);
				p.drawEllipse(QPointF(c.x(), c.y() + 17. * u), 2. * u, 2. * u);
			}
			const auto scale = 28. / std::max(icon.width(), icon.height());
			p.translate(
				c.x() - icon.width() * scale / 2.,
				c.y() - icon.height() * scale / 2.);
			p.scale(scale, scale);
			icon.paint(
				p,
				QPoint(),
				icon.width(),
				plan.selected ? QColor(Qt::white) : QColor(255, 255, 255, 150));
			return;
		}
		p.setBrush(Qt::white);
		p.setPen(Qt::NoPen);
		if (plan.icon == Icon::Play || plan.icon == Icon::Pause) {
			if (plan.icon == Icon::Pause) {
				p.drawRoundedRect(QRectF(c.x() - 11 * u, c.y() - 12 * u, 8 * u, 24 * u), 2.5 * u, 2.5 * u);
				p.drawRoundedRect(QRectF(c.x() + 3 * u, c.y() - 12 * u, 8 * u, 24 * u), 2.5 * u, 2.5 * u);
			} else {
				auto path = QPainterPath();
				path.moveTo(c.x() - 7 * u, c.y() - 12 * u);
				path.lineTo(c.x() + 13 * u, c.y());
				path.lineTo(c.x() - 7 * u, c.y() + 12 * u);
				path.closeSubpath();
				p.drawPath(path);
			}
			return;
		}
		const auto dir = (plan.icon == Icon::Next) ? 1. : -1.;
		auto path = QPainterPath();
		path.moveTo(c.x() + dir * (-9) * u, c.y() - 11 * u);
		path.lineTo(c.x() + dir * 7 * u, c.y());
		path.lineTo(c.x() + dir * (-9) * u, c.y() + 11 * u);
		path.closeSubpath();
		p.drawPath(path);
		p.drawRoundedRect(QRectF(c.x() + dir * 9 * u - 2 * u, c.y() - 11 * u, 4 * u, 22 * u), 1.5 * u, 1.5 * u);
	}

	void paintPlaybackButton(QPainter &p, const Plan &plan) {
		using namespace Mokagram::Music::IslandGlyphs;
		using namespace RustButtonWidget;
		auto hq = PainterHighQualityEnabler(p);
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto c = QRectF(rect()).center();
		const auto &colors = *_playbackColors;
		const auto color = (plan.ink == PlaybackInk::Primary) ? colors.primary
			: (plan.ink == PlaybackInk::Variant) ? colors.onSurfaceVariant
			: colors.onSurface;
		auto svg = (const char*)nullptr;
		switch (plan.icon) {
		case Icon::Previous: svg = kGlyphBack; break;
		case Icon::Next: svg = kGlyphForward; break;
		case Icon::Play: svg = kGlyphPlay; break;
		case Icon::Pause: svg = kGlyphPause; break;
		case Icon::Queue: svg = kGlyphQueue; break;
		case Icon::Heart: svg = kGlyphHeart; break;
		case Icon::HeartFill: svg = kGlyphHeartFill; break;
		case Icon::Shuffle: svg = kGlyphShuffle; break;
		case Icon::Repeat: svg = kGlyphRepeat; break;
		case Icon::RepeatOne: svg = kGlyphRepeatOne; break;
		default: return;
		}
		if (plan.backdrop == Backdrop::PlaybackCircle) {
			const auto radius = (std::min(width(), height()) - s(4)) / 2.;
			const auto color = anim::color(colors.surface, colors.onSurface, plan.layer);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			PaintViewSolid(p, QRectF(c - QPointF(radius, radius), QSizeF(2 * radius, 2 * radius)),
				color, radius);
#else
			p.setPen(Qt::NoPen);
			p.setBrush(color);
			p.drawEllipse(c, radius, radius);
#endif
		}
		if (plan.focus == RoundFocus::Circle) {
			const auto radius = s(17);
			p.setPen(QPen(colors.onSurface, s(1)));
			p.setBrush(Qt::NoBrush);
			p.drawEllipse(c, radius, radius);
		}
		if (plan.backdrop == Backdrop::PlaybackRounded || plan.focus == RoundFocus::Rounded) {
			const auto shape = rect().adjusted(s(2), s(2), -s(2), -s(2));
			const auto radius = MusicControlRadius(shape.height() / 2.);
			if (plan.backdrop == Backdrop::PlaybackRounded) {
				const auto color = anim::color(colors.surface, colors.onSurface, plan.layer);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
				PaintViewSolid(p, shape, color, radius);
#else
				p.setPen(Qt::NoPen);
				p.setBrush(color);
				p.drawRoundedRect(shape, radius, radius);
#endif
			}
			if (plan.focus == RoundFocus::Rounded) {
				p.setPen(QPen(colors.primary, s(1)));
				p.setBrush(Qt::NoBrush);
				p.drawRoundedRect(shape, radius, radius);
			}
		}
		const auto size = s(plan.iconSize);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto extent = size * plan.scale;
		p.drawImage(QRectF(c - QPointF(extent / 2., extent / 2.), QSizeF(extent, extent)),
			IslandGlyphImage(svg, size, color));
#else
		p.translate(c);
		p.scale(plan.scale, plan.scale);
		PaintIslandGlyph(p, svg, QPointF(), size, color);
#endif
	}

	void paint() {
		using namespace RustButtonWidget;
		auto p = QPainter(this);
		const auto input = paintInput();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto plan = mokagram_round_button_plan(_role, _button, input);
#else
		const auto plan = legacyPlan(input);
#endif
		switch (_button.path) {
		case RoundPath::Body: paintBody(p, plan, input); break;
		case RoundPath::Overlay: paintOverlay(p, plan, input); break;
		case RoundPath::Playback: paintPlaybackButton(p, plan); break;
		}
	}

	void paintBody(QPainter &p, const Plan &plan, const Input &input) {
		using RustButtonWidget::LikeEffect;
		auto hq = PainterHighQualityEnabler(p);
		const auto r = QRectF(rect());
		const auto c = r.center();
		p.setPen(Qt::NoPen);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (UsesRustCompactPlayerView(this)) {
			using CompactIcon = RustPlayerView::CompactIcon;
			if (plan.icon == Icon::More || plan.icon == Icon::Block) {
				PaintCompactIcon(p, rect(),
					plan.icon == Icon::More ? CompactIcon::More : CompactIcon::Block,
					_button.interaction.hovered ? st::windowActiveTextFg->c : st::windowFg->c);
				return;
			}
			if (plan.icon == Icon::Heart || plan.icon == Icon::HeartFill) {
				if (plan.effect == LikeEffect::Burst) {
					DrawLikeBurst(p, c, 18., input.progress, QColor(0xFF, 0x3B, 0x5C));
				}
				if (plan.effect != LikeEffect::None) {
					p.translate(c);
					p.scale(plan.scale, plan.scale);
					p.translate(-c);
				}
				const auto filled = plan.icon == Icon::HeartFill;
				PaintCompactIcon(p, rect(), filled ? CompactIcon::HeartFill : CompactIcon::Heart,
					filled ? QColor(0xFF, 0x3B, 0x5C) : st::windowFg->c);
				return;
			}
		}
#endif
		if (plan.icon == Icon::Heart || plan.icon == Icon::HeartFill) {
			// Лайк: контурное сердце, после добавления в профиль закрашено.
			auto heart = QPainterPath();
			heart.moveTo(c + QPointF(0, 8.5));
			heart.cubicTo(
				c + QPointF(-14, -1),
				c + QPointF(-8.5, -11.5),
				c + QPointF(0, -4));
			heart.cubicTo(
				c + QPointF(8.5, -11.5),
				c + QPointF(14, -1),
				c + QPointF(0, 8.5));
			heart.closeSubpath();
			if (plan.effect != LikeEffect::None) {
				if (plan.effect == LikeEffect::Burst) {
					DrawLikeBurst(p, c, 18., input.progress, QColor(0xFF, 0x3B, 0x5C));
				}
				p.translate(c);
				p.scale(plan.scale, plan.scale);
				p.translate(-c);
			}
			if (plan.icon == Icon::HeartFill) {
				p.setPen(Qt::NoPen);
				p.setBrush(QColor(0xFF, 0x3B, 0x5C));
			} else {
				p.setPen(QPen(
					QColor(st::windowFg->c),
					2.,
					Qt::SolidLine,
					Qt::RoundCap,
					Qt::RoundJoin));
				p.setBrush(Qt::NoBrush);
			}
			p.drawPath(heart);
			return;
		}
		if (plan.icon == Icon::More || plan.icon == Icon::Block) {
			const auto pen = QPen(
				_button.interaction.hovered ? QColor(st::windowActiveTextFg->c) : QColor(st::windowFg->c),
				2.,
				Qt::SolidLine,
				Qt::RoundCap,
				Qt::RoundJoin);
			p.setPen(pen);
			p.setBrush(Qt::NoBrush);
			if (plan.icon == Icon::More) {
				p.drawLine(c + QPointF(-8, 0), c + QPointF(8, 0));
				p.drawLine(c + QPointF(0, -8), c + QPointF(0, 8));
			} else {
				p.drawEllipse(c, 9., 9.);
				p.drawLine(c + QPointF(-6.4, 6.4), c + QPointF(6.4, -6.4));
			}
			return;
		}
		if (plan.icon == Icon::Shuffle || plan.icon == Icon::Repeat || plan.icon == Icon::RepeatOne) {
			const auto &icon = orderIcon(plan.icon);
			const auto scale = 22. / std::max(icon.width(), icon.height());
			p.translate(
				c.x() - icon.width() * scale / 2.,
				c.y() - icon.height() * scale / 2.);
			p.scale(scale, scale);
			icon.paint(p, QPoint(), icon.width(), plan.selected
				? QColor(st::windowActiveTextFg->c)
				: QColor(st::windowFg->c));
			return;
		}
		if (plan.backdrop == Backdrop::BodyPlay) {
			auto fill = QColor(st::windowFg->c);
			fill.setAlpha(plan.alpha);
			p.setBrush(fill);
			p.drawEllipse(r.adjusted(2, 2, -2, -2));
			p.setBrush(st::windowFg);
			const auto u = r.width() / 100.;
			if (plan.icon == Icon::Pause) {
				p.drawRoundedRect(QRectF(c.x() - 14 * u, c.y() - 17 * u, 10 * u, 34 * u), 3 * u, 3 * u);
				p.drawRoundedRect(QRectF(c.x() + 4 * u, c.y() - 17 * u, 10 * u, 34 * u), 3 * u, 3 * u);
			} else {
				auto path = QPainterPath();
				path.moveTo(c.x() - 11 * u, c.y() - 19 * u);
				path.lineTo(c.x() + 19 * u, c.y());
				path.lineTo(c.x() - 11 * u, c.y() + 19 * u);
				path.closeSubpath();
				p.drawPath(path);
			}
			return;
		}
		if (plan.backdrop == Backdrop::BodyHover) {
			p.setBrush(st::windowBgOver);
			p.drawEllipse(r);
		}
		p.setBrush(st::windowFg);
		const auto u = r.width() / 48.;
		const auto dir = (plan.icon == Icon::Next) ? 1. : -1.;
		auto tri = [&](double x) {
			auto path = QPainterPath();
			path.moveTo(c.x() + dir * (x - 8) * u, c.y() - 11 * u);
			path.lineTo(c.x() + dir * (x + 8) * u, c.y());
			path.lineTo(c.x() + dir * (x - 8) * u, c.y() + 11 * u);
			path.closeSubpath();
			p.drawPath(path);
		};
		tri(-2);
		p.drawRoundedRect(QRectF(c.x() + dir * 9 * u - 2 * u, c.y() - 11 * u, 4 * u, 22 * u), 1.5 * u, 1.5 * u);
	}

	const Role _role;
	Fn<QColor()> _headerBackground;
	const PlaybackBarColors *_playbackColors = nullptr;
	Ui::Animations::Simple _likeAnimation;
	RustButtonWidget::RoundState _button;
	Ui::Animations::Simple _hover;
	Ui::Animations::Simple _press;
	Ui::Animations::Simple _pop;

};

} // namespace

void AddSoundCloudAccountCard(
		not_null<Ui::VerticalLayout*> parent,
		Fn<void()> login,
		Fn<void()> logout) {
	parent->add(object_ptr<SoundCloudAccountBar>(
		parent,
		std::move(login),
		std::move(logout)));
}

Track details::PlayingTrack() {
	const auto current = Media::Player::instance()->current(AudioMsgId::Type::Song);
	const auto document = current.audio();
	if (!document) {
		return {};
	}
	const auto &track = QueueState().current;
	if (OwnsTrack(current)
		&& !track.id.isEmpty()
		&& document->id == DocumentIdForTrack(track.id)) {
		return track;
	}
	if (const auto item = document->session().data().message(current.contextId())) {
		return TrackFromMessage(item);
	}
	const auto name = Ui::Text::FormatSongNameFor(document).composedName();
	auto result = Track();
	result.id = u"telegram:%1"_q.arg(document->id);
	result.title = name.title;
	result.artist = name.performer;
	result.durationMs = document->duration();
	return result;
}

// Комментарии: у SoundCloud-трека свой id, у локальной песни id двойника.
void details::ResolveCommentsTrack(const Track &track, Fn<void(QString)> done) {
	LOG(("[moka-dbg] comments track id '%1' tg %2 title '%3' artist '%4'").arg(track.id).arg(IsTelegramTrack(track) ? 1 : 0).arg(track.title).arg(track.artist));
	if (track.id.toULongLong()
		&& QString::number(track.id.toULongLong()) == track.id) {
		done(track.id);
	} else if (!IsTelegramTrack(track)) {
		done(QString());
	} else {
		ResolveLocalSoundCloud(track, [=](Track match) {
			LOG(("[moka-dbg] comments match '%1' artist '%2'").arg(match.id).arg(match.artist));
			done(match.id);
		});
	}
}

void details::LoadPlaybackArtwork(const Track &track) {
	const auto id = track.id;
	// Обложка SC имеет приоритет; прежний поиск остаётся запасным вариантом.
	const auto current = Media::Player::instance()->current(AudioMsgId::Type::Song);
	const auto document = current.audio();
	if (!document
		|| !CoverForDocument(document->id).isNull()) {
		return;
	}
	const auto documentId = document->id;
	if (!IsTelegramTrack(track)) {
		if (!track.artworkUrl.isEmpty()) {
			LoadQueuePlaybackCover(documentId, track);
		}
		return;
	}
	LoadLocalArtwork(track, [=](QImage image) {
		if (!image.isNull()) {
			SetCover(documentId, std::move(image));
			return;
		}
		FetchArtwork(
			id,
			track.title,
			track.artist,
			track.durationMs,
			[=](QImage fallback) {
				if (!fallback.isNull()) {
					SetCover(documentId, std::move(fallback));
				}
			});
	}, true);
}

namespace {

[[nodiscard]] QColor ComputeAccent(const QImage &cover) {
	if (cover.isNull()) {
		return QColor();
	}
	const auto small = cover.scaled(
		24,
		24,
		Qt::IgnoreAspectRatio,
		Qt::SmoothTransformation).convertToFormat(QImage::Format_ARGB32);
	constexpr auto kBins = 12;
	double weight[kBins] = {};
	double sumR[kBins] = {}, sumG[kBins] = {}, sumB[kBins] = {};
	for (auto y = 0; y != small.height(); ++y) {
		for (auto x = 0; x != small.width(); ++x) {
			const auto c = QColor(small.pixel(x, y));
			const auto s = c.hsvSaturationF();
			const auto v = c.valueF();
			if (v < 0.12) {
				continue;
			}
			const auto bin = std::clamp(int(std::max(c.hsvHueF(), 0.f) * kBins), 0, kBins - 1);
			const auto w = (0.05 + s * s) * (0.3 + v);
			weight[bin] += w;
			sumR[bin] += w * c.redF();
			sumG[bin] += w * c.greenF();
			sumB[bin] += w * c.blueF();
		}
	}
	auto totalS = 0., totalV = 0., total = 0.;
	for (auto y = 0; y != small.height(); ++y) {
		for (auto x = 0; x != small.width(); ++x) {
			const auto c = QColor(small.pixel(x, y));
			totalS += c.hsvSaturationF();
			totalV += c.valueF();
			total += 1.;
		}
	}
	const auto avgS = totalS / total;
	const auto avgV = totalV / total;
	// Почти чёрно-белая обложка: нейтральный серый, без случайного оттенка.
	if (avgS < 0.16) {
		return QColor::fromHsvF(0., 0., std::clamp(avgV, 0.3, 0.5));
	}
	auto best = 0;
	for (auto i = 1; i != kBins; ++i) {
		if (weight[i] > weight[best]) {
			best = i;
		}
	}
	if (weight[best] <= 0.) {
		return QColor();
	}
	auto result = QColor::fromRgbF(
		sumR[best] / weight[best],
		sumG[best] / weight[best],
		sumB[best] / weight[best]);
	auto h = 0.f, s = 0.f, v = 0.f;
	result.getHsvF(&h, &s, &v);
	return QColor::fromHsvF(
		h < 0 ? 0.f : h,
		std::clamp(s, 0.25f, 0.8f),
		std::clamp(v, 0.4f, 0.7f));
}

constexpr auto kFullscreenSide = 56;

[[nodiscard]] QColor TintedNavTrack(const QColor &accent) {
	const auto light = IsLightMusicTheme();
	return anim::color(st::windowBgOver->c, light ? accent : accent.darker(220),
		light ? .12 : .65);
}

struct NavColors {
	QColor track;
	QColor selected;
};

class ClipHeaderButton final : public Ui::RoundButton {
public:
	using Ui::RoundButton::RoundButton;

	void setLoading(bool loading) {
		if (std::exchange(_loading, loading) == loading) {
			return;
		}
		if (loading) {
			_spinner.start(st::defaultInfiniteRadialAnimation.linearPeriod);
		} else {
			_spinner.stop(anim::type::instant);
		}
		setToolTip(loading ? accessibilityName() : QString());
		setAccessibleName(accessibilityName());
		accessibilityNameChanged();
		applyColors();
	}

	QString accessibilityName() override {
		return _loading
			? PlaylistText("Отменить загрузку клипа")
			: Ui::RoundButton::accessibilityName();
	}

	void setColors(NavColors colors) {
		if (_colors.track == colors.track && _colors.selected == colors.selected) {
			return;
		}
		_colors = colors;
		applyColors();
	}

protected:
	void paintEvent(QPaintEvent *event) override {
		Ui::RoundButton::paintEvent(event);
		if (!_loading) {
			return;
		}
		auto p = QPainter(this);
		const auto diameter = style::ConvertScale(18);
		const auto thickness = style::ConvertScale(2);
		const auto area = QRect((width() - diameter) / 2, (height() - diameter) / 2,
			diameter, diameter);
		const auto pen = QPen(_loadingInk);
		Ui::InfiniteRadialAnimation::Draw(
			p, _spinner.computeState(), area.topLeft(), area.size(), width(), pen, thickness);
	}

	void onStateChanged(State was, StateChangeSource source) override {
		Ui::RoundButton::onStateChanged(was, source);
		applyColors();
	}

private:
	void applyColors() {
		if (!_colors.selected.isValid()) {
			_loadingInk = st::windowFg->c;
			setTextFgOverride(_loading ? std::optional<QColor>(Qt::transparent) : std::nullopt);
			return;
		}
		auto background = _colors.selected;
		if (isDisabled()) {
			background = anim::color(background, _colors.track, .55);
		} else if (isOver() || isDown()) {
			background = anim::color(
				background, ContrastingForeground(background), isDown() ? .18 : .10);
		}
		const auto foreground = ContrastingForeground(background);
		const auto secondary = MusicSecondaryColor();
		_loadingInk = foreground;
		auto ripple = foreground;
		ripple.setAlpha(32);
		setBrushOverride(QBrush(background));
		setTextFgOverride(_loading ? QColor(Qt::transparent)
			: (isDisabled() && Ui::CountContrast(background, secondary) >= 4.5)
			? secondary
			: foreground);
		setRippleOverride(ripple);
	}

	NavColors _colors;
	QColor _loadingInk;
	bool _loading = false;
	Ui::InfiniteRadialAnimation _spinner{
		[this] { update(); },
		st::defaultInfiniteRadialAnimation,
	};
};

[[nodiscard]] QColor MusicBackdropBase() {
	return !Appearance::UseMaterial3() || IsLightMusicTheme()
		? st::boxBg->c
		: QColor(0x14, 0x14, 0x15);
}

// Полноэкранный плеер: размытый цветной фон, крупный текст песни, тонкая полоса времени.
// Пункт навигации полноэкранного плеера или кнопка возврата.
class NavItem final : public Ui::AbstractButton {
public:
	NavItem(
		QWidget *parent,
		const QString &text,
		bool centered,
		Fn<NavColors()> colors = nullptr,
		Fn<QColor()> headerBackground = nullptr)
	: AbstractButton(parent)
	, _text(text)
	, _colors(std::move(colors))
	, _headerBackground(std::move(headerBackground))
	, _nav{ {}, centered, false } {
		setPointerCursor(true);
		setFocusPolicy(Qt::TabFocus);
		setAccessibleName(text);
		setToolTip(text);
		paintRequest(
		) | rpl::on_next([=](QRect) {
			paint();
		}, lifetime());
	}

	void setActive(bool active) {
		const auto was = _nav.active;
		if (!setNavState(RustButtonWidget::NavAction::Active, active)) {
			return;
		}
		const auto from = _fade.value(was ? 1. : 0.);
		if (isPageTab()) {
			accessibilityStateChanged({ .selected = true });
		}
		if (anim::Disabled() || PowerSaving::On(PowerSaving::kAnimations)) {
			_fade.stop();
			update();
		} else {
			_fade.start(
				[=] { update(); },
				from,
				_nav.active ? 1. : 0.,
				kSwitchDuration,
				anim::easeOutCubic);
		}
	}
	void setCentered(bool centered) {
		if (setNavState(RustButtonWidget::NavAction::Centered, centered)) {
			update();
		}
	}

	Ui::AccessibilityState accessibilityState() const override {
		auto state = AbstractButton::accessibilityState();
		state.selectable = isPageTab();
		state.selected = isPageTab() && _nav.active;
		return state;
	}

protected:
	void onStateChanged(State was, StateChangeSource source) override {
		AbstractButton::onStateChanged(was, source);
		_nav.interaction = { isOver(), isDown() };
		update();
	}

private:
	bool setNavState(RustButtonWidget::NavAction action, bool value) {
		using namespace RustButtonWidget;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		return mokagram_nav_button_action(_nav, action, value);
#else
		auto &field = (action == NavAction::Active) ? _nav.active : _nav.centered;
		const auto changed = (field != value);
		field = value;
		return changed;
#endif
	}

	void paint() {
		using namespace RustButtonWidget;
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto font = PlayerStyle::kControlLabel.musicFont();
		p.setFont(font);
		const auto background = _headerBackground ? _headerBackground() : QColor();
		const auto header = background.isValid();
		const auto palette = bool(_colors);
		const auto fade = _fade.value(_nav.active ? 1. : 0.);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto plan = mokagram_nav_button_plan(_nav, fade, header, palette, hasFocus());
#else
		const auto plan = NavPlan{
			.fade = fade,
			.backdrop = header ? NavBackdrop::Header : palette ? NavBackdrop::Track : NavBackdrop::Plain,
			.centered = _nav.centered || header,
			.hovered = _nav.interaction.hovered,
			.pressed = _nav.interaction.pressed,
			.focused = hasFocus(),
		};
#endif
		auto inactive = plan.hovered ? st::windowFg->c : MusicSecondaryColor();
		auto active = MusicTabActiveInk(st::windowFg->c);
		if (plan.backdrop == NavBackdrop::Header) {
			inactive = active = PaintPlayerHeaderButton(p, rect(), background, plan.hovered, plan.pressed);
		} else if (plan.backdrop == NavBackdrop::Track) {
			const auto colors = _colors();
			if (Ui::CountContrast(colors.track, inactive) < 4.5) {
				inactive = ContrastingForeground(colors.track);
			}
			if (Appearance::UseMaterial3()) {
				active = ContrastingForeground(colors.selected);
			} else if (Ui::CountContrast(colors.track, active) < 4.5) {
				active = inactive;
			}
		}
		p.setPen(anim::color(inactive, active, plan.fade));
		const auto centered = plan.centered;
		const auto inset = std::min(s(centered ? PlayerStyle::kSpace4 : PlayerStyle::kSpace16), width() / 2);
		const auto inner = rect().adjusted(inset, 0, -inset, 0);
		PlayerText::DrawLabel(p,
			inner,
			(centered ? Qt::AlignHCenter : Qt::AlignLeft) | Qt::AlignVCenter,
			QFontMetrics(font).elidedText(_text, Qt::ElideRight, inner.width()));
		if (plan.focused) {
			p.setPen(QPen(plan.backdrop == NavBackdrop::Header ? inactive : st::windowFg->c, s(1)));
			p.setBrush(Qt::NoBrush);
			const auto radius = MusicControlRadius(s(18));
			p.drawRoundedRect(rect().adjusted(s(2), s(2), -s(2), -s(2)),
				radius, radius);
		}
	}

	QString _text;
	Fn<NavColors()> _colors;
	Fn<QColor()> _headerBackground;
	Ui::Animations::Simple _fade;
	RustButtonWidget::NavState _nav;

};

// Переключатель из двух-трёх сегментов с общей дорожкой и движущимся индикатором.
class Segmented final : public Ui::AbstractButton {
public:
	Segmented(QWidget *parent, std::vector<QString> labels, Fn<void(int)> chosen)
	: AbstractButton(parent)
	, _labels(std::move(labels)) {
		setPointerCursor(true);
		setClickedCallback([=] {
			const auto x = mapFromGlobal(QCursor::pos()).x();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			const auto index = PlayerControls::mokagram_segmented_pick(x, width(), int(_labels.size()));
#else
			const auto index = std::clamp(
				x * int(_labels.size()) / std::max(width(), 1),
				0,
				int(_labels.size()) - 1);
#endif
			if (index >= 0 && index != selectedIndex()) {
				setIndex(index);
				chosen(index);
			}
		});
		paintRequest(
		) | rpl::on_next([=](QRect) {
			paint();
		}, lifetime());
	}

	void setIndex(int index) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto previous = PlayerControls::mokagram_segmented_select(_selection, index);
		if (previous != index) {
			_slide.start([=] { update(); }, previous, index, 220, anim::easeOutCubic);
		}
#else
		if (_index != index) {
			_slide.start([=] { update(); }, _index, index, 220, anim::easeOutCubic);
			_index = index;
		}
#endif
	}

private:
	[[nodiscard]] int selectedIndex() const {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		return _selection.index;
#else
		return _index;
#endif
	}

	void paint() {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
		const auto s = [](int v) { return style::ConvertScale(v); };
		PaintMusicTabTrack(p, rect(), st::windowBgOver->c, height() / 2.);
		const auto count = int(_labels.size());
		const auto inset = s(3);
		const auto at = _slide.value(selectedIndex());
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto visual = PlayerControls::mokagram_segmented_paint(width(), inset, count, at);
#else
		const auto segment = (width() - 2 * inset) / double(count);
		const auto visual = PlayerControls::SegmentPaint{ inset + segment * at, segment };
#endif
		const auto active = QRectF(
			visual.x,
			inset,
			visual.width,
			height() - 2 * inset);
		PaintMusicTabSelection(p, active, st::windowActiveTextFg->c);
		auto font = st::semiboldFont->f;
		font.setPixelSize(s(15));
		p.setFont(font);
		for (auto i = 0; i != count; ++i) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			const auto label = PlayerControls::mokagram_segmented_label(inset, visual.width, at, i);
#else
			const auto label = PlayerControls::SegmentLabel{
				inset + visual.width * i, std::clamp(1. - std::abs(at - i), 0., 1.),
			};
#endif
			p.setPen(anim::color(st::windowSubTextFg, MusicTabActiveInk(Qt::white), label.inkMix));
			PlayerText::DrawLabel(p,
				QRectF(label.x, 0, visual.width, height()),
				Qt::AlignCenter,
				_labels[i]);
		}
	}

	std::vector<QString> _labels;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	PlayerControls::Segmented _selection;
#else
	int _index = 0;
#endif
	Ui::Animations::Simple _slide;

};

class SearchSkeleton final : public Ui::RpWidget {
public:
	SearchSkeleton(
		QWidget *parent,
		not_null<Ui::ScrollArea*> scroll,
		std::optional<SearchCategory> category,
		int headerHeight = 0)
	: RpWidget(parent)
	, _category(category)
	, _collection(headerHeight > 0)
	, _animation([this] { update(); }) {
		setAttribute(Qt::WA_TransparentForMouseEvents);
		scroll->heightValue() | rpl::on_next([this, headerHeight](int height) {
			resize(width(), std::max(height - headerHeight, 0));
		}, lifetime());
		PowerSaving::Changes(
		) | rpl::on_next([this] { updateAnimation(); }, lifetime());
		connect(qApp, &QGuiApplication::applicationStateChanged, this, [this] {
			updateAnimation();
		});
	}

protected:
	void showEvent(QShowEvent *event) override {
		RpWidget::showEvent(event);
		updateAnimation();
	}

	void hideEvent(QHideEvent *event) override {
		if (_animation.animating()) {
			_animation.stop();
		}
		RpWidget::hideEvent(event);
	}

	void paintEvent(QPaintEvent *event) override {
		auto p = QPainter(this);
		const auto hq = PainterHighQualityEnabler(p);
		const auto s = [](int value) { return style::ConvertScale(value); };
		const auto catalog = _category.has_value();
		const auto rowHeight = s(kGroupedTrackHeight);
		const auto featured = _category == SearchCategory::All;
		const auto featuredHeight = featured ? s(kFeaturedArtistHeight) + s(kMusicListGap) : 0;
		const auto artSize = s(kGroupedTrackLeadWidth);
		const auto hasTrackActions = !_category
			|| featured
			|| _category == SearchCategory::Tracks;
		const auto hasMenu = catalog || !_collection;
		const auto durationRight = width() - s(hasMenu ? kGroupedTrackMenuInset : kGroupedTrackDurationInset);
		const auto actionsLeft = durationRight - s(kGroupedTrackDurationColumn) - s(kGroupedTrackActionSize);
		const auto textRight = hasTrackActions ? actionsLeft - s(8) : width() - s(14);
		const auto left = s(kGroupedTrackLeadingInset) + artSize + s(kGroupedTrackTextGap);
		const auto widths = std::array{ 184, 132, 216, 156, 248, 110, 196 };
		const auto subWidths = std::array{ 84, 100, 68, 112, 90, 72, 128 };
		constexpr auto kPulseDuration = crl::time(1700);
		const auto elapsed = _animation.animating()
			? crl::now() % kPulseDuration
			: 0;
		const auto pulse = (1. - std::cos(elapsed * 2. * M_PI / kPulseDuration)) / 2.;
		auto base = st::windowSubTextFg->c;
		base.setAlphaF(0.18 + 0.08 * pulse);
		p.setPen(Qt::NoPen);
		p.setBrush(base);
		const auto bar = [&](int x, int center, int right, int w, int h) {
			const auto width = std::clamp(right - x, 0, s(w));
			const auto height = s(h);
			p.drawRoundedRect(QRect(x, center - height / 2, width, height),
				height / 2., height / 2.);
		};
		PaintMusicCard(this, p, rect().adjusted(0, featuredHeight, 0, 0));
		p.setBrush(base);
		if (featured && event->rect().top() < featuredHeight) {
			const auto center = s(kFeaturedArtistHeight) / 2;
			const auto side = s(kFeaturedArtistArtSize);
			const auto card = QRect(0, 0, width(), s(kFeaturedArtistHeight));
			PaintMusicCard(this, p, card);
			p.setBrush(base);
			p.drawEllipse(QRect(s(kGroupedTrackLeadingInset), center - side / 2, side, side));
			const auto textLeft = s(kGroupedTrackLeadingInset + kGroupedTrackTextGap) + side;
			const auto buttonRight = width() - s(30);
			const auto buttonLeft = buttonRight - s(kFeaturedArtistButtonWidth);
			bar(textLeft, center - s(12), buttonLeft - s(14), 174, 14);
			bar(textLeft, center + s(10), buttonLeft - s(14), 88, 8);
			bar(std::max(buttonLeft, textLeft), center, buttonRight,
				kFeaturedArtistButtonWidth, 40);
		}
		const auto first = std::max(event->rect().top() - featuredHeight, 0)
			/ rowHeight;
		auto top = featuredHeight + first * rowHeight;
		for (auto i = first; top <= event->rect().bottom(); ++i, top += rowHeight) {
			const auto center = top + rowHeight / 2;
			const auto art = QRect(s(kGroupedTrackLeadingInset), center - artSize / 2, artSize, artSize);
			if (_category == SearchCategory::Artists) {
				p.drawEllipse(art);
			} else {
				const auto radius = MusicControlRadius(s(8));
				p.drawRoundedRect(art, radius, radius);
			}
			const auto index = i % widths.size();
			bar(left, center - s(8), textRight, widths[index], 10);
			bar(left, center + s(9), textRight, subWidths[index], 8);
			if (hasTrackActions && actionsLeft >= left + s(32)) {
				bar(durationRight - s(36), center, durationRight, 36, 8);
				if (catalog || _collection) {
					bar(actionsLeft + s(kGroupedTrackActionSize / 2 - 6), center, durationRight, 12, 12);
				}
				if (hasMenu) {
					bar(width() - s(40), center, width() - s(16), 16, 6);
				}
			}
		}
	}

private:
	void updateAnimation() {
		const auto animate = isVisible()
			&& QGuiApplication::applicationState() == Qt::ApplicationActive
			&& !anim::Disabled()
			&& !PowerSaving::On(PowerSaving::kAnimations);
		if (animate && !_animation.animating()) {
			_animation.start();
		} else if (!animate && _animation.animating()) {
			_animation.stop();
		}
		update();
	}

	const std::optional<SearchCategory> _category;
	const bool _collection;
	Ui::Animations::Basic _animation;
};

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
class MusicSearchField final : public QLineEdit {
public:
	using QLineEdit::QLineEdit;

protected:
	void paintEvent(QPaintEvent *event) override {
		{
			auto p = QPainter(this);
			const auto material = Appearance::UseMaterial3();
			const auto radius = MusicControlRadius(height() / 2);
			PaintViewSolid(p, rect(), (material ? st::windowBgOver : st::windowBg)->c, radius);
			if (hasFocus() || !material) {
				auto path = QPainterPath();
				const auto border = style::ConvertScale(1);
				const auto inset = border / 2.;
				const auto corner = std::max(radius - inset, 0.);
				path.addRoundedRect(QRectF(rect()).adjusted(inset, inset, -inset, -inset),
					corner, corner);
				PaintViewStroke(p, path, QPen(
					(hasFocus() ? st::windowActiveTextFg : st::inputBorderFg)->c, border));
			}
		}
		QLineEdit::paintEvent(event);
	}
};

class QueueSearchField final : public Ui::InputField {
public:
	using Ui::InputField::InputField;

protected:
	void paintEvent(QPaintEvent *event) override {
		if (Appearance::UseMaterial3()) {
			auto p = QPainter(this);
			const auto inset = style::ConvertScale(1) * .75;
			PaintViewSolid(p, QRectF(rect()).adjusted(inset, inset, -inset, -inset),
				st::boxBg->c, style::ConvertScale(14) - inset);
		}
		Ui::InputField::paintEvent(event);
	}
};
#endif

class SearchIndicator final : public QWidget {
public:
	explicit SearchIndicator(QWidget *parent) : QWidget(parent) {
		setAttribute(Qt::WA_TransparentForMouseEvents);
		_timer.setInterval(40);
		connect(&_timer, &QTimer::timeout, this, [=] {
			if (PowerSaving::On(PowerSaving::kAnimations)) {
				_timer.stop();
			}
			update();
		});
		connect(qApp, &QGuiApplication::applicationStateChanged, this, [=] {
			setLoading(_loading);
		});
	}

	void setLoading(bool loading) {
		_loading = loading;
		if (_loading && isVisible()
			&& QGuiApplication::applicationState() == Qt::ApplicationActive
			&& !PowerSaving::On(PowerSaving::kAnimations)) {
			_clock.start();
			_timer.start();
		} else {
			_timer.stop();
		}
		update();
	}

protected:
	void showEvent(QShowEvent *event) override {
		QWidget::showEvent(event);
		setLoading(_loading);
	}
	void hideEvent(QHideEvent *event) override {
		_timer.stop();
		QWidget::hideEvent(event);
	}
	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		p.setRenderHint(QPainter::Antialiasing);
		p.setPen(QPen(st::windowSubTextFg->c, style::ConvertScale(2), Qt::SolidLine, Qt::RoundCap));
		const auto unit = width() / 20.;
		p.scale(unit, unit);
		if (_loading) {
			const auto angle = PowerSaving::On(PowerSaving::kAnimations)
				? 0 : int((_clock.elapsed() % 1000) * 360 / 1000);
			p.drawArc(QRectF(3, 3, 14, 14), -angle * 16, 260 * 16);
		} else {
			p.drawEllipse(QRectF(3, 3, 10, 10));
			p.drawLine(QPointF(12, 12), QPointF(17, 17));
		}
	}

private:
	QTimer _timer;
	QElapsedTimer _clock;
	bool _loading = false;
};

using RustPlayerView::PaintOp;

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
template <typename Paint>
[[nodiscard]] RustPlayerView::PaintSink ViewPaintSink(const Paint &paint) {
	return { &paint, [](const void *context, PaintOp op, double opacity) noexcept {
		(*static_cast<const Paint*>(context))(op, opacity);
	} };
}
#endif

constexpr auto kBarHeight = 108;
constexpr auto kBarMaxWidth = 1040;
constexpr auto kBarCover = 72;

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
[[nodiscard]] const RustPlayerView::Metrics &FullscreenViewMetrics() {
	using namespace PlayerStyle;
	static auto scale = 0;
	static auto metrics = RustPlayerView::Metrics{};
	const auto currentScale = style::Scale();
	if (scale != currentScale) {
		const auto s = [=](int value) { return style::ConvertScale(value, currentScale); };
		metrics = {
			.space2 = s(kSpace2),
			.space4 = s(kSpace4),
			.space8 = s(kSpace8),
			.space12 = s(kSpace12),
			.space16 = s(kSpace16),
			.space24 = s(kSpace24),
			.space32 = s(kSpace32),
			.headerHeight = s(40),
			.headerDoubleHeight = s(80),
			.backWidth = s(96),
			.navMinWidth = s(240),
			.navMaxWidth = s(900),
			.verticalNavWidth = s(720),
			.detailNavWidth = s(540),
			.barHeight = s(kBarHeight),
			.barMaxWidth = s(kBarMaxWidth),
			.barCover = s(kBarCover),
			.ultraWidth = s(560),
			.compactWidth = s(900),
			.barInfoMaxWidth = s(380),
			.queueMinWidth = s(280),
			.queueMaxWidth = s(360),
			.wideCoverWidth = s(800),
			.coverColumnMin = s(190),
			.coverColumnMax = s(460),
			.wideCoverMax = s(420),
			.narrowCoverHeightMax = s(360),
			.coverMin = s(128),
			.coverInfoHeight = kTrackTitle.lineHeight() + s(kSpace2) + kTrackArtist.lineHeight(),
			.timeWidth = s(44),
			.seekRowMaxWidth = s(568),
			.volumeWidth = s(28) + s(100),
			.listMaxWidth = s(kMusicListMaxWidth),
		};
		scale = currentScale;
	}
	return metrics;
}

[[nodiscard]] RustPlayerView::Rect ViewRect(QRect rect) {
	return { rect.x(), rect.y(), rect.width(), rect.height() };
}

[[nodiscard]] QPoint ViewPoint(RustPlayerView::Point point) {
	return { point.x, point.y };
}

[[nodiscard]] RustPlayerView::Size ViewSize(QSize size) {
	return { size.width(), size.height() };
}
#endif
constexpr auto kBarRadius = 40;
using HomeExpandedShelfKind = RustPlayerView::HomeExpandedShelfKind;
constexpr auto kHomeWrappedSection = -1;
constexpr auto kHomeFavoritesSection = int(HomeExpandedShelfKind::Favorites);
constexpr auto kHomeTrendingSection = int(HomeExpandedShelfKind::Trending);
constexpr auto kHomeWeeklySection = int(HomeExpandedShelfKind::Weekly);
constexpr auto kHomeDailySection = int(HomeExpandedShelfKind::Daily);
[[maybe_unused]] constexpr auto kHomeFirstRecommendationSection = int(HomeExpandedShelfKind::RecommendationPage);

[[nodiscard]] int HomeRecommendationShelfId(int page) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	return RustPlayerView::mokagram_home_recommendation_shelf_id(page);
#else
	return kHomeFirstRecommendationSection + 2 * page;
#endif
}

[[nodiscard]] RustPlayerView::HomeExpandedShelf HomeExpandedShelf(int section, int pages) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	auto result = RustPlayerView::HomeExpandedShelf{};
	RustPlayerView::mokagram_home_expanded_shelf(section, pages, result);
	return result;
#else
	using Kind = HomeExpandedShelfKind;
	if (section >= kHomeFirstRecommendationSection) {
		const auto offset = section - kHomeFirstRecommendationSection;
		const auto page = offset / 2;
		if (offset % 2 == 0 && page < pages) {
			return { page, Kind::RecommendationPage, true, page == 0 };
		}
	}
	const auto kind = (section == kHomeFavoritesSection) ? Kind::Favorites
		: (section == kHomeTrendingSection) ? Kind::Trending
		: (section == kHomeWeeklySection) ? Kind::Weekly
		: (section == kHomeDailySection) ? Kind::Daily
		: Kind::ForYou;
	return { 0, kind, false, true };
#endif
}
constexpr auto kSeekFrameInterval = 33;
constexpr auto kBackdropFrameInterval = 100;
constexpr auto kClipPaletteInterval = 60;
constexpr auto kHomeSideGlowMin = 96;

[[nodiscard]] int PlaybackBarRadius() {
	return Appearance::UseMaterial3()
		? style::ConvertScale(kBarRadius)
		: BoxParts::CardRadius();
}

[[nodiscard]] double PlaybackCornerSmoothing() {
	return Appearance::UseMaterial3() ? 0.6 : 0.;
}

[[nodiscard]] QPainterPath PlaybackBarPath(QRectF rect) {
	return Ui::SquirclePath(rect, PlaybackBarRadius(), PlaybackCornerSmoothing());
}

[[nodiscard]] int HomeSideGlowWidth(int width, QRect column) {
	return std::max(0, std::min(column.x(), width - column.right() - 1));
}

void PaintHomeSideGlow(
		QPainter &p,
		QSize window,
		QRect column,
		QColor tint,
		bool light,
		double pulse) {
	const auto side = HomeSideGlowWidth(window.width(), column);
	const auto minimum = style::ConvertScale(kHomeSideGlowMin);
	if (side <= minimum || window.isEmpty() || column.isEmpty() || !tint.alpha()) {
		return;
	}
	const auto strength = std::min(
		(side - minimum) / double(style::ConvertScale(64)), 1.);
	const auto opacity = light ? (.32 + .12 * pulse) : (.68 + .18 * pulse);
	tint.setAlphaF(std::min(tint.alphaF() * strength * opacity, .82));
	const auto depth = style::ConvertScale(64);
	const auto width = window.width();
	const auto height = window.height();
	auto transparent = tint;
	transparent.setAlpha(0);
	auto glow = QLinearGradient(0., 0., depth, 0.);
	glow.setColorAt(0., tint);
	glow.setColorAt(1., transparent);
	p.fillRect(QRect(0, 0, depth, height), glow);
	glow.setStart(width, 0.);
	glow.setFinalStop(width - depth, 0.);
	p.fillRect(QRect(width - depth, 0, depth, height), glow);
}

struct PlayerSpringSpec {
	double damping;
	double stiffness;
};

// Material 3 Standard Motion, unit mass. Effects are critically damped.
constexpr auto kSpatial = PlayerSpringSpec{ 0.9, 700. };
constexpr auto kFastSpatial = PlayerSpringSpec{ 0.9, 1400. };
constexpr auto kEffects = PlayerSpringSpec{ 1., 1600. };
constexpr auto kFastEffects = PlayerSpringSpec{ 1., 3800. };
constexpr auto kSlowEffects = PlayerSpringSpec{ 1., 800. };
// Canvas follows video scene changes slowly enough to avoid flashing.
constexpr auto kAmbientEffects = PlayerSpringSpec{ 1., 16. };

[[nodiscard]] bool PlayerMotionEnabled() {
	return !anim::Disabled() && !PowerSaving::On(PowerSaving::kAnimations);
}

class PlayerSpring final {
public:
	template <typename Callback>
	explicit PlayerSpring(Callback callback)
	: _animation([this, callback = std::move(callback)](crl::time now) {
		const auto enabled = PlayerMotionEnabled();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto elapsed = (enabled && now > _last)
			? (now - _last) / (1000. * anim::SlowMultiplier())
			: 0.;
		if (enabled && now > _last) {
			_last = now;
		}
		const auto keep = enabled && RustPlayerView::mokagram_player_view_spring_tick(_state, elapsed);
#else
		if (enabled && now > _last) {
			step((now - _last) / (1000. * anim::SlowMultiplier()));
			_last = now;
		}
		const auto keep = enabled
			&& (std::abs(_value - _target) >= 0.001 || std::abs(_velocity) >= 0.02);
#endif
		if (!keep) {
			stop();
		}
		callback();
		return keep;
	}) {
	}

	void start(double from, double target, PlayerSpringSpec spec) {
		if (!PlayerMotionEnabled()) {
			stop();
			return;
		}
		const auto running = animating();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (running && _state.target == target) {
			return;
		}
		if (!RustPlayerView::mokagram_player_view_spring_start(
				_state, from, target, spec.damping, spec.stiffness, running)) {
			stop();
			return;
		}
#else
		if (running) {
			if (_target == target) {
				return;
			}
			// Retarget without discarding the current position or velocity.
		} else {
			_value = from;
			_velocity = 0.;
		}
		_target = target;
		if (_value == _target && _velocity == 0.) {
			stop();
			return;
		}
		const auto frequency = std::sqrt(spec.stiffness);
		_decay = spec.damping * frequency;
		_oscillation = std::sqrt(1. - spec.damping * spec.damping) * frequency;
#endif
		_last = crl::now();
		if (!running) {
			_animation.start();
		}
	}

	void stop() {
		if (animating()) {
			_animation.stop();
		}
	}

	[[nodiscard]] bool animating() const { return _animation.animating(); }
	[[nodiscard]] double value(double target) const {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		return animating() ? _state.value : target;
#else
		return animating() ? _value : target;
#endif
	}
	[[nodiscard]] double unitValue(double target) const {
		return std::clamp(value(target), 0., 1.);
	}
	[[nodiscard]] double velocity() const {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		return animating() ? _state.velocity : 0.;
#else
		return animating() ? _velocity : 0.;
#endif
	}

private:
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	RustPlayerView::Spring _state;
#else
	void step(double dt) {
		// Exact solution for critical and under damping, even on a dropped frame.
		const auto x = _value - _target;
		const auto y = _velocity + _decay * x;
		const auto angle = _oscillation * dt;
		const auto c = _oscillation ? std::cos(angle) : 1.;
		const auto s = _oscillation ? std::sin(angle) / _oscillation : dt;
		const auto envelope = std::exp(-_decay * dt);
		const auto next = (x * c + y * s) * envelope;
		const auto crossed = !_oscillation && (x * next < 0.);
		_value = crossed ? _target : _target + next;
		_velocity = crossed
			? 0.
			: (y * c - x * _oscillation * _oscillation * s) * envelope - _decay * next;
	}

	double _value = 0.;
	double _velocity = 0.;
	double _target = 0.;
	double _decay = 0.;
	double _oscillation = 0.;
#endif
	crl::time _last = 0;
	Ui::Animations::Basic _animation;
};

[[nodiscard]] QRectF CoverSourceRect(QSizeF source, QSizeF target) {
	const auto scale = std::max(target.width() / source.width(), target.height() / source.height());
	const auto crop = target / scale;
	return QRectF(QPointF(source.width() - crop.width(), source.height() - crop.height()) / 2., crop);
}

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
struct ViewRasterLayer {
	QImage image;
	QRectF source;
	QColor color;
	double opacity = 0.;
};

[[nodiscard]] RustPlayerView::RasterLayer ViewRasterSource(const ViewRasterLayer &layer) {
	const auto &source = layer.image;
	const auto &rect = layer.source;
	return {
		.pixels = reinterpret_cast<const std::uint32_t*>(source.constBits()),
		.width = std::size_t(source.width()),
		.height = std::size_t(source.height()),
		.stride = std::size_t(source.bytesPerLine()) / sizeof(std::uint32_t),
		.source = { rect.x(), rect.y(), rect.width(), rect.height() },
		.color = layer.color.isValid() ? layer.color.rgba() : 0U,
		.opacity = layer.opacity,
	};
}

[[nodiscard]] ViewRasterLayer ViewCoverLayer(
		const QImage &image,
		QSizeF size,
		QColor color,
		double opacity) {
	return {
		.image = opacity > 0. ? image.convertToFormat(QImage::Format_ARGB32_Premultiplied) : QImage(),
		.source = image.isNull() ? QRectF() : CoverSourceRect(image.size(), size),
		.color = color,
		.opacity = opacity,
	};
}

[[nodiscard]] QImage RasterizePlayerView(
		QRectF rect,
		QRect pixels,
		double ratio,
		const QPainterPath &outline,
		const std::array<ViewRasterLayer, 3> &layers,
		double shade,
		bool evenOdd) {
	const auto scale = QTransform::fromScale(ratio, ratio);
	auto image = QImage(pixels.size(), QImage::Format_ARGB32_Premultiplied);
	if (image.isNull()) {
		return {};
	}
	image.fill(Qt::transparent);
	image.setDevicePixelRatio(ratio);
	auto points = std::vector<RustPlayerView::RasterPoint>();
	const auto polygon = outline.toFillPolygon(scale);
	points.reserve(polygon.size());
	for (const auto &point : polygon) {
		points.push_back({ point.x() - pixels.x(), point.y() - pixels.y() });
	}
	const auto local = scale.mapRect(rect).translated(-pixels.topLeft());
	RustPlayerView::RasterLayer sources[3] = {};
	for (auto i = 0; i != int(layers.size()); ++i) {
		sources[i] = ViewRasterSource(layers[i]);
	}
	if (!RustPlayerView::mokagram_player_view_raster(
			{ reinterpret_cast<std::uint32_t*>(image.bits()),
				std::size_t(image.width()), std::size_t(image.height()) },
			{ local.x(), local.y(), local.width(), local.height() },
			points.data(), points.size(), sources, shade, evenOdd)) {
		return {};
	}
	return image;
}

[[nodiscard]] bool PaintViewRaster(
		QPainter &p,
		QRectF rect,
		const QPainterPath &outline,
		const std::array<ViewRasterLayer, 3> &layers,
		double shade = 0.,
		bool evenOdd = false) {
	const auto bounds = p.hasClipping() ? rect.intersected(p.clipBoundingRect()) : rect;
	if (bounds.isEmpty() || outline.isEmpty()) {
		return true;
	}
	const auto ratio = p.device()->devicePixelRatioF();
	const auto pixels = QTransform::fromScale(ratio, ratio).mapRect(bounds).toAlignedRect();
	const auto image = RasterizePlayerView(rect, pixels, ratio, outline, layers, shade, evenOdd);
	if (image.isNull()) {
		return false;
	}
	p.drawImage(QPointF(pixels.topLeft()) / ratio, image);
	return true;
}

struct ViewRasterKey {
	qint64 content;
	QRectF rect;
	double ratio;
	double radius;

	friend bool operator==(const ViewRasterKey &a, const ViewRasterKey &b) {
		return a.content == b.content && a.ratio == b.ratio && a.radius == b.radius
			&& a.rect.x() == b.rect.x() && a.rect.y() == b.rect.y()
			&& a.rect.width() == b.rect.width() && a.rect.height() == b.rect.height();
	}

	friend size_t qHash(const ViewRasterKey &key, size_t seed) noexcept {
		return qHashMulti(seed, key.content, key.rect.x(), key.rect.y(),
			key.rect.width(), key.rect.height(), key.ratio, key.radius);
	}
};

void PaintViewSolid(
		QPainter &p,
		QRectF rect,
		QColor color,
		double radius,
		bool cacheSurface) {
	if (radius <= 0.) {
		// Fill the backing store directly, including during full-window repaints.
		p.fillRect(rect, color);
		return;
	}
	const auto layers = std::array<ViewRasterLayer, 3>{ ViewRasterLayer{
		.image = {}, .source = {}, .color = color, .opacity = 1.,
	} };
	if (cacheSurface) {
		if (rect.isEmpty() || (p.hasClipping() && !p.clipBoundingRect().intersects(rect))) {
			return;
		}
		const auto ratio = p.device()->devicePixelRatioF();
		const auto pixels = QTransform::fromScale(ratio, ratio).mapRect(rect).toAlignedRect();
		const auto bytes = qint64(pixels.width()) * pixels.height() * qint64(sizeof(std::uint32_t));
		constexpr auto kSurfaceBytes = 2 * 1024 * 1024;
		if (bytes <= kSurfaceBytes) {
			// Cards at rest share the same raster even when they occupy different slots.
			const auto origin = QPointF(pixels.topLeft()) / ratio;
			const auto local = rect.translated(-origin);
			const auto key = ViewRasterKey{ color.rgba(), local, ratio, radius };
			static auto cache = QCache<ViewRasterKey, QImage>(8 * 1024 * 1024);
			if (const auto image = cache.object(key)) {
				p.drawImage(origin, *image);
				return;
			}
			auto outline = QPainterPath();
			outline.addRoundedRect(local, radius, radius);
			auto image = RasterizePlayerView(local, QRect(QPoint(), pixels.size()),
				ratio, outline, layers, 0., false);
			if (!image.isNull()) {
				p.drawImage(origin, image);
				const auto cost = image.sizeInBytes();
				cache.insert(key, new QImage(std::move(image)), cost);
				return;
			}
		}
	}
	auto path = QPainterPath();
	path.addRoundedRect(rect, radius, radius);
	if (!PaintViewRaster(p, rect, path, layers)) {
		p.fillPath(path, color);
	}
}

void PaintViewStroke(QPainter &p, const QPainterPath &path, const QPen &pen) {
	if (path.isEmpty()) {
		return;
	}
	const auto outline = QPainterPathStroker(pen).createStroke(path);
	const auto layers = std::array<ViewRasterLayer, 3>{ ViewRasterLayer{
		.image = {}, .source = {}, .color = pen.color(), .opacity = 1.,
	} };
	if (!PaintViewRaster(p, outline.boundingRect(), outline, layers, 0., true)) {
		p.strokePath(path, pen);
	}
}

void PaintViewBitmap(QPainter &p, QRectF rect, const QImage &image, double radius) {
	if (image.isNull()) {
		return;
	}
	auto path = QPainterPath();
	if (radius > 0.) {
		path.addRoundedRect(rect, radius, radius);
	} else {
		path.addRect(rect);
	}
	const auto layers = std::array<ViewRasterLayer, 3>{ ViewRasterLayer{
		.image = image,
		.source = image.rect(),
		.color = {},
		.opacity = 1.,
	} };
	if (!PaintViewRaster(p, rect, path, layers)) {
		p.save();
		p.setClipPath(path, Qt::IntersectClip);
		p.drawImage(rect, image);
		p.restore();
	}
}

void PaintViewCover(QPainter &p, QRectF rect, const QImage &image, double radius) {
	if (rect.isEmpty() || (p.hasClipping() && !p.clipBoundingRect().intersects(rect))) {
		return;
	}
	const auto ratio = p.device()->devicePixelRatioF();
	const auto pixels = QTransform::fromScale(ratio, ratio).mapRect(rect).toAlignedRect();
	constexpr auto kCacheBytes = 32 * 1024 * 1024;
	constexpr auto kMaxCoverBytes = 4 * 1024 * 1024;
	const auto bytes = qint64(pixels.width()) * pixels.height() * qint64(sizeof(std::uint32_t));
	if (bytes > kMaxCoverBytes) {
		PaintViewBitmap(p, rect, image, radius);
		return;
	}
	// Keep the subpixel offset while allowing the same raster to move with the list.
	const auto origin = QPointF(pixels.topLeft()) / ratio;
	const auto local = rect.translated(-origin);
	const auto key = ViewRasterKey{ image.cacheKey(), local, ratio, radius };
	static auto cache = QCache<ViewRasterKey, QImage>(kCacheBytes);
	if (const auto raster = cache.object(key)) {
		p.drawImage(origin, *raster);
		return;
	}

	auto outline = QPainterPath();
	if (radius > 0.) {
		outline.addRoundedRect(local, radius, radius);
	} else {
		outline.addRect(local);
	}
	const auto layers = std::array<ViewRasterLayer, 3>{ ViewRasterLayer{
		.image = image.convertToFormat(QImage::Format_ARGB32_Premultiplied),
		.source = image.rect(),
		.color = {},
		.opacity = 1.,
	} };
	auto raster = RasterizePlayerView(
		local, QRect(QPoint(), pixels.size()), ratio, outline, layers, 0., false);
	if (raster.isNull()) {
		PaintViewBitmap(p, rect, image, radius);
		return;
	}
	p.drawImage(origin, raster);
	const auto cost = raster.sizeInBytes();
	cache.insert(key, new QImage(std::move(raster)), cost);
}

struct PlayerCoverSamples {
	ViewRasterKey key{};
	QImage image;

	[[nodiscard]] ViewRasterLayer layer(
			const QPixmap &cover,
			QRectF rect,
			QRect pixels,
			double ratio,
			QColor color,
			double opacity) {
		if (cover.isNull() || opacity <= 0.) {
			return ViewCoverLayer({}, rect.size(), color, opacity);
		}
		const auto local = QTransform::fromScale(ratio, ratio).mapRect(rect).translated(-pixels.topLeft());
		const auto next = ViewRasterKey{ cover.cacheKey(), local, ratio, 0. };
		if (image.isNull() || key != next || pixels.size() != image.size()) {
			const auto source = ViewCoverLayer(cover.toImage(), rect.size(), color, 1.);
			constexpr auto kMaxBytes = 8 * 1024 * 1024;
			if (source.image.isNull()
				|| qint64(pixels.width()) * pixels.height() * sizeof(QRgb) > kMaxBytes) {
				image = {};
				return { source.image, source.source, color, opacity };
			}
			// Cache the crop before rounding or shading. Both effects must be
			// applied just once, after blending the two covers.
			auto bounds = QPainterPath();
			bounds.addRect(QRectF(QPointF(pixels.topLeft()) / ratio, QSizeF(pixels.size()) / ratio));
			image = RasterizePlayerView(rect, pixels, ratio, bounds, { source, {}, {} }, 0., false);
			if (image.isNull()) {
				return { source.image, source.source, color, opacity };
			}
			key = next;
		}
		return { image, local, color, opacity };
	}
};

struct PlayerSurfaceRaster {
	bool paint(
			QPainter &p,
			QRectF rect,
			double radius,
			double smoothing,
			QColor color,
			const QPixmap *artwork = nullptr,
			double shade = 0.,
			const QPixmap *previous = nullptr,
			double fade = 1.) {
		if (rect.isEmpty() || (p.hasClipping() && !p.clipBoundingRect().intersects(rect))) {
			return true;
		}
		const auto ratio = p.device()->devicePixelRatioF();
		const auto pixels = QTransform::fromScale(ratio, ratio).mapRect(rect).toAlignedRect();
		const auto origin = QPointF(pixels.topLeft()) / ratio;
		const auto local = rect.translated(-origin);
		const auto key = ViewRasterKey{ artwork ? artwork->cacheKey() : 0, local, ratio, radius };
		const auto previousKey = previous ? previous->cacheKey() : 0;
		if (_image.isNull() || key != _key || color != _color
			|| smoothing != _smoothing || shade != _shade
			|| previousKey != _previousKey || fade != _fade) {
			auto layers = std::array<ViewRasterLayer, 3>{};
			if (previous && artwork) {
				if (previousKey != key.content && previousKey == _current.key.content) {
					_previous = std::exchange(_current, PlayerCoverSamples{});
				}
				layers[0] = _previous.layer(*previous, rect, pixels, ratio, color, 1. - fade);
				layers[1] = _current.layer(*artwork, rect, pixels, ratio, color, fade);
			} else {
				_previous = {};
				layers[0] = artwork
					? _current.layer(*artwork, rect, pixels, ratio, color, 1.)
					: ViewCoverLayer({}, local.size(), color, 1.);
			}
			_image = RasterizePlayerView(rect, pixels, ratio,
				Ui::SquirclePath(rect, radius, smoothing), layers, shade, false);
			_key = key;
			_color = color;
			_smoothing = smoothing;
			_shade = shade;
			_previousKey = previousKey;
			_fade = fade;
		}
		if (_image.isNull()) {
			return false;
		}
		p.drawImage(origin, _image);
		return true;
	}

private:
	ViewRasterKey _key{};
	QColor _color;
	double _smoothing = 0.;
	double _shade = 0.;
	qint64 _previousKey = 0;
	double _fade = 1.;
	PlayerCoverSamples _current;
	PlayerCoverSamples _previous;
	QImage _image;
};

void PaintViewTabTrack(QPainter &p, QRectF rect, QColor materialColor, double radius) {
	if (Appearance::UseMaterial3()) {
		PaintViewSolid(p, rect, materialColor, radius);
	} else {
		PaintViewSolid(p, rect, st::windowBg->c);
		const auto line = st::lineWidth;
		PaintViewSolid(p, QRectF(rect.left(), rect.bottom() - line, rect.width(), line), st::shadowFg->c);
	}
}

void PaintViewTabSelection(QPainter &p, QRectF rect, QColor materialColor) {
	if (Appearance::UseMaterial3()) {
		PaintViewSolid(p, rect, materialColor, rect.height() / 2.);
	} else {
		const auto line = style::ConvertScale(2);
		PaintViewSolid(p, QRectF(rect.left(), rect.bottom() - line, rect.width(), line),
			st::windowActiveTextFg->c);
	}
}
#else
void PaintViewTabTrack(QPainter &p, QRectF rect, QColor color, double radius) {
	PaintMusicTabTrack(p, rect, color, radius);
}

void PaintViewTabSelection(QPainter &p, QRectF rect, QColor color) {
	PaintMusicTabSelection(p, rect, color);
}
#endif

class CoverTransition final {
public:
	void prepare(
			QRectF compact,
			double compactRadius,
			QRectF expanded,
			double expandedRadius) {
		_fromRect = compact;
		_toRect = expanded;
		_fromRadius = compactRadius;
		_toRadius = expandedRadius;
		update(0.);
	}
	void update(double progress) {
		_expanded = std::clamp(progress, 0., 1.);
		_rect = QRectF(
			_fromRect.topLeft() + (_toRect.topLeft() - _fromRect.topLeft()) * _expanded,
			_fromRect.size() + (_toRect.size() - _fromRect.size()) * _expanded);
		// Mokagram: Qt may remove degenerate segments at any scale.
		// Interpolate geometry instead of indexing two incompatible paths.
		const auto radius = _fromRadius + (_toRadius - _fromRadius) * _expanded;
		_path = _rect.isEmpty() ? QPainterPath() : Ui::SquirclePath(
			_rect, radius, PlaybackCornerSmoothing() * (1. - _expanded));
	}
	[[nodiscard]] const QRectF &rect() const { return _rect; }
	[[nodiscard]] const QPainterPath &path() const { return _path; }
	[[nodiscard]] double expanded() const { return _expanded; }

private:
	double _fromRadius = 0.;
	double _toRadius = 0.;
	QRectF _rect;
	QRectF _fromRect;
	QRectF _toRect;
	QPainterPath _path;
	double _expanded = 0.;
};

void StepMusicTransport(
		not_null<Media::Player::Instance*> instance,
		int delta,
		[[maybe_unused]] bool rustView) {
	const auto type = AudioMsgId::Type::Song;
	const auto owned = OwnsTrack(instance->current(type));
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	if (rustView) {
		using Command = RustPlayerView::CompactCommand;
		using Action = RustPlayerView::CompactAction;
		const auto command = delta < 0 ? Command::Previous : Command::Next;
		switch (RustPlayerView::mokagram_compact_action(command, { .ownsTrack = owned })) {
		case Action::QueuePrevious: Step(-1); break;
		case Action::QueueNext: Step(1); break;
		case Action::PlayerPrevious: instance->previous(type); break;
		case Action::PlayerNext: instance->next(type); break;
		default: break;
		}
		return;
	}
#endif
	if (owned) {
		Step(delta);
	} else if (delta > 0) {
		instance->next(type);
	} else {
		instance->previous(type);
	}
}

void CycleMusicRepeat([[maybe_unused]] bool rustView) {
	auto &settings = Core::App().settings();
	const auto mode = settings.playerRepeatMode();
	using Mode = Media::RepeatMode;
	const auto next = [&] {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (rustView) {
			using Repeat = RustPlayerView::CompactRepeat;
			switch (RustPlayerView::mokagram_compact_next_repeat(mode == Mode::All, mode == Mode::One)) {
			case Repeat::None: return Mode::None;
			case Repeat::All: return Mode::All;
			case Repeat::One: return Mode::One;
			}
		}
#endif
		return (mode == Mode::None) ? Mode::All
			: (mode == Mode::All) ? Mode::One
			: Mode::None;
	}();
	settings.setPlayerRepeatMode(next);
	Core::App().saveSettingsDelayed();
}

// Keeping an increasing subsequence of old positions minimizes row moves.
// Each VerticalLayout reorder performs a full layout and an accessibility event.
[[nodiscard]] std::vector<bool> StableQueueRows(std::span<const int> positions) {
	auto tail = std::vector<int>();
	tail.reserve(positions.size());
	auto previous = std::vector<int>(positions.size(), -1);
	for (auto i = 0; i != int(positions.size()); ++i) {
		const auto at = std::lower_bound(
			tail.begin(), tail.end(), positions[i], [&](int existing, int index) {
				return positions[existing] < index;
			});
		if (at != tail.begin()) {
			previous[i] = *std::prev(at);
		}
		if (at == tail.end()) {
			tail.push_back(i);
		} else {
			*at = i;
		}
	}
	auto keep = std::vector<bool>(positions.size());
	for (auto i = tail.empty() ? -1 : tail.back(); i >= 0; i = previous[i]) {
		keep[i] = true;
	}
	return keep;
}

bool SyncQueueRows(
		not_null<Window::SessionController*> controller,
		not_null<Ui::VerticalLayout*> list,
		std::span<const Track> tracks,
		RowMode mode,
		int first,
		int step,
		const QStringList &terms) {
	const auto valid = [&](int index) {
		return index >= 0 && index < int(tracks.size());
	};
	auto unchanged = 0;
	for (; valid(first); first += step) {
		const auto &track = tracks[first];
		if (!TrackMatchesTerms(track, terms)) {
			continue;
		}
		if (unchanged == list->count()) {
			break;
		}
		const auto row = static_cast<Row*>(list->widgetAt(unchanged).get());
		if (!row->isQueueTrack(track.id, first) || !row->matchesQueueTrack(track, mode)) {
			break;
		}
		++unchanged;
	}
	if (!valid(first)) {
		const auto removed = (list->count() > unchanged);
		while (list->count() > unchanged) {
			delete list->widgetAt(list->count() - 1).get();
		}
		return removed;
	}
	auto existing = std::vector<Row*>();
	existing.reserve(list->count() - unchanged);
	auto byId = std::multimap<QString, int>();
	for (auto i = unchanged; i != list->count(); ++i) {
		const auto row = static_cast<Row*>(list->widgetAt(i).get());
		existing.push_back(row);
		byId.emplace(row->queueTrackId(), i - unchanged);
	}
	struct Match {
		int trackIndex;
		Row *row;
		int oldPosition;
	};
	auto rows = std::vector<Match>();
	for (auto i = first; valid(i); i += step) {
		const auto &track = tracks[i];
		if (!TrackMatchesTerms(track, terms)) {
			continue;
		}
		const auto [begin, end] = byId.equal_range(track.id);
		auto match = end;
		for (auto candidate = begin; candidate != end; ++candidate) {
			const auto row = existing[candidate->second];
			if (!row->matchesQueueTrack(track, mode)) {
				continue;
			}
			if (match == end) {
				match = candidate;
			}
			if (row->isQueueTrack(track.id, i)) {
				match = candidate;
				break;
			}
		}
		auto row = (Row*)nullptr;
		const auto oldPosition = (match != end) ? match->second : -1;
		if (oldPosition >= 0) {
			row = std::exchange(existing[oldPosition], nullptr);
			byId.erase(match);
			row->setQueueIndex(i);
		}
		rows.push_back({ i, row, oldPosition });
	}
	if (rows.size() == existing.size()
		&& std::ranges::all_of(rows, [](const Match &match) { return match.row != nullptr; })) {
		auto positions = std::vector<int>();
		positions.reserve(rows.size());
		for (const auto &match : rows) {
			positions.push_back(match.oldPosition);
		}
		const auto keep = StableQueueRows(positions);
		auto anchor = list->count();
		for (auto i = int(rows.size()); i != 0; --i) {
			const auto row = rows[i - 1].row;
			auto position = anchor - 1;
			if (position < unchanged || list->widgetAt(position).get() != row) {
				position = unchanged;
				while (list->widgetAt(position).get() != row) {
					++position;
				}
			}
			if (!keep[i - 1]) {
				const auto target = (position < anchor) ? (anchor - 1) : anchor;
				if (position != target) {
					list->reorderRows(position, target);
				}
				anchor = target;
			} else {
				anchor = position;
			}
		}
		return true;
	}
	// Remove rows that disappeared before reordering, so advancing or
	// filtering the queue keeps the remaining widgets in place.
	for (auto i = int(existing.size()); i > 0; --i) {
		delete existing[i - 1];
	}
	for (auto i = 0; i != int(rows.size()); ++i) {
		const auto [trackIndex, row, oldPosition] = rows[i];
		const auto target = unchanged + i;
		if (!row) {
			list->insert(target, object_ptr<Row>(
				list, controller, tracks[trackIndex], trackIndex, mode));
		} else if (list->widgetAt(target).get() != row) {
			auto position = target + 1;
			while (list->widgetAt(position).get() != row) {
				++position;
			}
			list->reorderRows(position, target);
		}
	}
	return true;
}

class ResumeButton final : public Ui::RoundButton {
public:
	explicit ResumeButton(QWidget *parent)
	: RoundButton(parent, rpl::single(QString()), BoxParts::PillActive()) {
		setAccessibleName(PlaylistText("Продолжить"));
	}

protected:
	void paintEvent(QPaintEvent *event) override {
		RoundButton::paintEvent(event);
		auto p = QPainter(this);
		const auto icon = style::ConvertScale(16);
		const auto gap = style::ConvertScale(8);
		p.setFont(PlayerStyle::kControlLabel.musicFont());
		const auto text = p.fontMetrics().elidedText(
			accessibleName(), Qt::ElideRight, std::max(width() - icon - 3 * gap, 0));
		const auto left = (width() - p.fontMetrics().horizontalAdvance(text) - icon - gap) / 2;
		const auto ink = st::activeButtonFg->c;
		PaintIslandGlyph(p, IslandGlyphs::kGlyphPlay,
			QPointF(left + icon / 2., height() / 2.), icon, ink);
		p.setPen(ink);
		p.drawText(rect().adjusted(icon + gap, 0, 0, 0), Qt::AlignCenter, text);
	}
};

class ListeningHeader final : public Ui::RpWidget {
public:
	ListeningHeader(
		QWidget *parent,
		const std::vector<Track> &recent,
		Fn<void()> search,
		Fn<void()> repaintBackground)
	: RpWidget(parent)
	, _primary(recent.empty()
		? new Ui::RoundButton(this, rpl::single(PlaylistText("Найти музыку")), BoxParts::PillActive())
		: new ResumeButton(this)) {
		_primary->setFocusPolicy(Qt::TabFocus);
		if (recent.empty()) {
			_title = PlaylistText("Что послушаем?");
			_primary->setClickedCallback(std::move(search));
		} else {
			_title = recent.front().title;
			_artist = recent.front().artist;
			_primary->setClickedCallback([recent] { PlayAll(recent, true); });
		}
		auto liked = LikedTracks();
		std::erase_if(liked, [](const Track &track) { return !CanPlayTrack(track); });
		if (!liked.empty()) {
			_shuffle = new Ui::RoundButton(this,
				rpl::single(PlaylistText("Перемешать избранное")), BoxParts::PillLight());
			_shuffle->setFocusPolicy(Qt::TabFocus);
			_shuffle->setClickedCallback([liked = std::move(liked)] {
				Core::App().settings().setPlayerOrderMode(Media::OrderMode::Shuffle);
				Core::App().saveSettingsDelayed();
				PlayAll(liked, true, nullptr, base::RandomIndex(int(liked.size())));
			});
		}
		if (!recent.empty() && !recent.front().artworkUrl.isEmpty()) {
			_hasCover = true;
			LoadImage(ArtUrl(recent.front().artworkUrl, u"t500x500"_q),
				crl::guard(this, [=](QImage image) {
					if (image.isNull()) return;
					const auto side = std::min(image.width(), image.height());
					_art = image.copy((image.width() - side) / 2,
						(image.height() - side) / 2, side, side);
					_color = ComputeAccent(_art);
					update();
					repaintBackground();
				}));
		}
	}

	void paintBackground(QPainter &p, QSize size) const {
		if (!_color.isValid() || !Settings::Bool(u"player.cover_colors"_q)) return;
		auto color = _color;
		auto glow = QRadialGradient(QPointF(size.width() * (_wide ? .32 : .5),
			size.height() * .36), .65 * std::max(size.width(), size.height()));
		color.setAlphaF(IsLightMusicTheme() ? .14 : .28);
		glow.setColorAt(0., color);
		color.setAlpha(0);
		glow.setColorAt(1., color);
		p.fillRect(QRect(QPoint(), size), glow);
	}

	void setWide(bool wide) {
		_wide = wide;
	}

protected:
	int resizeGetHeight(int w) override {
		using namespace PlayerStyle;
		const auto s = [](int v) { return style::ConvertScale(v); };
		_side = _hasCover ? std::min(w, s(_wide ? 384 : 248)) : 0;
		_textTop = _side ? _side + s(24) : 0;
		const auto top = _textTop + kTrackTitle.lineHeight() + s(24)
			+ (_artist.isEmpty() ? 0 : s(4) + kTrackArtist.lineHeight());
		const auto buttons = std::min(w, s(384));
		const auto left = (w - buttons) / 2;
		_primary->setFullWidth(buttons);
		_primary->move(left, top);
		auto bottom = top + _primary->height();
		if (_shuffle) {
			_shuffle->setFullWidth(buttons);
			_shuffle->move(left, bottom + s(8));
			bottom = _shuffle->y() + _shuffle->height();
		}
		return bottom;
	}

	void paintEvent(QPaintEvent *) override {
		using namespace PlayerStyle;
		auto p = QPainter(this);
		const auto hq = PainterHighQualityEnabler(p);
		if (_side) {
			const auto cover = QRectF((width() - _side) / 2., 0, _side, _side);
			PaintMusicCover(this, p, cover, _art, MusicControlRadius(BoxParts::CardRadius()),
				st::windowBgOver->c);
			if (_art.isNull()) {
				p.setPen(MusicSecondaryColor());
				p.setFont(kLyrics.musicFont());
				p.drawText(cover, Qt::AlignCenter, _title.left(1).toUpper());
			}
		}
		const auto line = [&](int y, const QString &text, TextStyle font, QColor color) {
			p.setFont(font.musicFont());
			p.setPen(color);
			DrawMusicLabel(this, p, QRect(0, y, width(), font.lineHeight()), Qt::AlignCenter,
				p.fontMetrics().elidedText(text, Qt::ElideRight, width()));
		};
		line(_textTop, _title, kTrackTitle, st::windowFg->c);
		line(_textTop + kTrackTitle.lineHeight() + style::ConvertScale(4),
			_artist, kTrackArtist, MusicSecondaryColor());
	}

private:
	QString _title, _artist;
	Ui::RoundButton *_primary;
	Ui::RoundButton *_shuffle = nullptr;
	QImage _art;
	QColor _color;
	bool _hasCover = false;
	bool _wide = false;
	int _side = 0;
	int _textTop = 0;
};

class ListeningPage final : public Ui::RpWidget {
public:
	explicit ListeningPage(QWidget *parent) : RpWidget(parent) {
	}

	ListeningHeader *header = nullptr;
	Ui::VerticalLayout *history = nullptr;

protected:
	int resizeGetHeight(int w) override {
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto inset = s(BoxParts::kOuterSide);
		const auto wide = history && w >= s(880);
		const auto left = wide ? std::min(w * 2 / 5, s(432)) : w;
		header->setWide(wide);
		header->resizeToWidth(std::max(0, left - 2 * inset));
		const auto gap = wide ? s(32) : 0;
		const auto right = wide ? w - left - gap : std::min(w, s(640));
		if (history) history->resizeToWidth(right);
		const auto h = header->height();
		const auto list = history ? history->height() : 0;
		const auto total = wide ? std::max(h, list) : h + list;
		header->move(inset, s(16) + (wide ? (total - h) / 2 : 0));
		if (history) {
			history->move(wide ? left + gap : (w - right) / 2,
				s(16) + (wide ? (total - list) / 2 : h));
		}
		return total + s(32);
	}

	void visibleTopBottomUpdated(int top, int bottom) override {
		setChildVisibleTopBottom(history, top, bottom);
	}
};

class FullscreenPlayer final : public Ui::RpWidget {
public:
	FullscreenPlayer(
		not_null<Ui::RpWidget*> parent,
		not_null<Window::SessionController*> controller,
		bool openHome)
	: RpWidget(parent.get())
	, _controller(controller)
	, _view(Ui::CreateChild<LyricsView>(this))
	, _tabScroll(Ui::CreateChild<Ui::ScrollArea>(this, st::defaultScrollArea))
	, _queuePanel(Ui::CreateChild<Ui::RpWidget>(this))
	, _queueScroll(Ui::CreateChild<Ui::ScrollArea>(_queuePanel, st::defaultScrollArea))
	, _playbackBar(Ui::CreateChild<Ui::RpWidget>(this))
	, _seek(Ui::CreateChild<SeekBar>(_playbackBar, &_playbackColors))
	, _heart(Ui::CreateChild<RoundGlyph>(_playbackBar, Glyph::Add, 44))
	, _collapse(Ui::CreateChild<RoundGlyph>(
			this, Glyph::Collapse, 44, [=] { return headerControlBackground(); }))
	, _filter(Ui::CreateChild<RoundGlyph>(
			this, Glyph::Filter, 44, [=] { return headerControlBackground(); }))
	, _queueToggle(Ui::CreateChild<RoundGlyph>(_playbackBar, Glyph::Queue, 44))
	, _volume(Ui::CreateChild<VolumeControl>(_playbackBar, _playbackColors))
	, _tabTransition(Ui::CreateChild<Ui::RpWidget>(this))
	, _coverOverlay(Ui::CreateChild<Ui::RpWidget>(this))
	, _clipView(Ui::CreateChild<Ui::RpWidget>(this))
	, _clipToggle(Ui::CreateChild<ClipHeaderButton>(
		this, rpl::single(PlaylistText("Клип")), BoxParts::PillLight()))
	, _tab(openHome ? Tab::Home : Tab::Now)
	, _shuffle(Ui::CreateChild<RoundGlyph>(_playbackBar, Glyph::Shuffle, 44))
	, _previous(Ui::CreateChild<RoundGlyph>(_playbackBar, Glyph::Previous, 52))
	, _play(Ui::CreateChild<RoundGlyph>(_playbackBar, Glyph::Play, 52))
	, _next(Ui::CreateChild<RoundGlyph>(_playbackBar, Glyph::Next, 52))
	, _repeat(Ui::CreateChild<RoundGlyph>(_playbackBar, Glyph::Repeat, 44))
	, _canvas(this, [=] {
		update(computeLayout().cover);
	})
	, _upcomingCanvas(this, [] {}, true) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		setProperty(kRustPlayerViewProperty, true);
#endif
		// Steady-state paints cover the window. Qt handles translucency while
		// the opening or closing graphics effect is attached.
		setAttribute(Qt::WA_OpaquePaintEvent, st::boxBg->c.alpha() == 255);
		setFocusPolicy(Qt::TabFocus);
		setMouseTracking(true);
		_view->setBig(true);
		_view->setBackground([=](QPainter &p, QRect area) {
			paintBackgroundPart(p, area, _view->pos());
		});
		_view->setAttribute(Qt::WA_OpaquePaintEvent);
		_seek->setThin(true);
		_seek->enableTimePreview();
		_seek->setExpressive(true, false);
		_homeBack = Ui::CreateChild<NavItem>(
			this,
			u"‹  "_q + QString::fromUtf8(Mokagram::Lang::Tr("Назад")),
			false,
			nullptr,
			[=] { return headerControlBackground(); });
		_homeBack->setClickedCallback(crl::guard(this, [=] {
			using Target = RustPlayerView::HomeBackTarget;
			const auto target = homeBackTarget();
			if (target == Target::Search) {
				setTab(Tab::Search);
				_tabScroll->scrollToY(_searchReturnScroll);
				return;
			}
			if (target == Target::Artist) {
				openHomeArtist(_homeArtistProfile, _homeArtistSeed);
				return;
			}
			rememberNavigation();
			animateHomeBackExit();
			clearHomeSideGlow();
			closeHomeDetail(false);
			++_homeAlbumGeneration;
			relayout();
			rebuildTab();
			_tabScroll->scrollToY(_homeNavigation.returnScroll);
		}));
		_homeBack->hide();
		const auto viewport = _tabScroll->viewport();
		_tabScrollFade = new QGraphicsOpacityEffect(viewport);
		_tabScrollFade->setOpacity(1.);
		_tabScrollFade->setEnabled(false);
		viewport->setGraphicsEffect(_tabScrollFade);
		_homeBarFade = Ui::CreateChild<Ui::RpWidget>(viewport);
		_homeBarFade->setAttribute(Qt::WA_TransparentForMouseEvents);
		_homeBarFade->paintOn([=](QPainter &p) {
			p.drawImage(QPoint(), _homeBarFadeImage);
		});
		_homeBarFade->hide();
		_homeArtistBar = Ui::CreateChild<Ui::RpWidget>(this);
		_homeArtistBar->setAttribute(Qt::WA_TransparentForMouseEvents);
		_homeArtistBarOpacity = new QGraphicsOpacityEffect(_homeArtistBar);
		_homeArtistBarOpacity->setOpacity(0.);
		_homeArtistBar->setGraphicsEffect(_homeArtistBarOpacity);
		_homeArtistBar->paintOn([=](QPainter &p) {
			const auto s = [](int value) { return style::ConvertScale(value); };
			auto hq = PainterHighQualityEnabler(p);
			const auto side = s(BoxParts::kOuterSide);
			const auto inner = _homeArtistBar->rect().adjusted(side, 0, -side, -s(kMusicListGap));
			p.setPen(Qt::NoPen);
			p.setBrush(st::boxBg);
			const auto radius = BoxParts::CardRadius();
			p.drawRoundedRect(inner, radius, radius);
			PaintMusicCard(this, p, inner);
			const auto text = inner.adjusted(s(16), 0, -s(16), 0);
			p.setFont(st::semiboldFont);
			p.setPen(st::windowFg);
			PlayerText::DrawLabel(p, text, Qt::AlignVCenter | Qt::AlignLeft,
				st::semiboldFont->elided(_homeArtistProfile.name, text.width()));
		});
		_homeArtistBar->hide();
		AttachMissingLyricsComments(controller, this, _view.get(), [=] {
			return showsMissingLyrics();
		});
		_filter->setToolTip(QString::fromUtf8(Mokagram::Lang::Tr("Звуковой фильтр")));
		_filter->setClickedCallback([=] {
			_filterMenu = base::make_unique_q<Ui::PopupMenu>(this, st::popupMenuWithIcons);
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
				for (auto i = 0; i != entry.choices.size(); ++i) {
					const auto label = entry.choices[i]
						+ (i == current ? u"  ✓"_q : QString());
					_filterMenu->addAction(label, [=] {
						Mokagram::Settings::SetInt(u"player.audio_filter"_q, i);
					}, (i < icons.size()) ? icons[i] : nullptr);
				}
				break;
			}
			_filterMenu->popup(_filter->mapToGlobal(QPoint(0, _filter->height())));
		});
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto queueTitle = QString::fromUtf8(Mokagram::Lang::Tr("Очередь"));
		_queueToggle->setToolTip(queueTitle);
		_queueToggle->setAccessibleName(queueTitle);
		_queueToggle->setFocusPolicy(Qt::TabFocus);
		_queueToggle->setClickedCallback([=] {
			setQueuePanelOpen(!_queuePanelOpen);
		});
		_queuePanel->hide();
		_queueTabBar = Ui::CreateChild<Ui::RpWidget>(_queuePanel);
		_queueTabs[0] = Ui::CreateChild<NavItem>(_queueTabBar, queueTitle, true);
		_queueTabs[1] = Ui::CreateChild<NavItem>(
			_queueTabBar, PlaylistText("Недавно"), true);
		_queueTabBar->paintOn([=](QPainter &p) {
			const auto hq = PainterHighQualityEnabler(p);
			const auto area = _queueTabBar->rect();
			const auto inset = s(PlayerStyle::kSpace4);
			const auto segment = std::max(area.width() - 2 * inset, 0) / 2.;
			const auto at = _queueTabSlide.unitValue(_queueHistory ? 1. : 0.);
			const auto paint = [&](PaintOp op, double = 0.) {
				switch (op) {
				case PaintOp::QueueTrack:
					PaintViewTabTrack(p, area, st::boxBg->c, area.height() / 2.);
					break;
				case PaintOp::QueueSelection:
					PaintViewTabSelection(p, QRectF(inset + segment * at, inset,
						segment, area.height() - 2 * inset), Appearance::UseMaterial3()
						? anim::color(st::windowBgOver->c, st::windowFg->c, .08)
						: st::windowActiveTextFg->c);
					break;
				default: Unexpected("Unexpected queue tab paint command.");
				}
			};
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			RustPlayerView::mokagram_player_view_paint_queue_tabs(ViewPaintSink(paint));
#else
			paint(PaintOp::QueueTrack);
			paint(PaintOp::QueueSelection);
#endif
		});
		for (auto i = 0; i != int(_queueTabs.size()); ++i) {
			_queueTabs[i]->setIsPageTab(true);
			_queueTabs[i]->setActive(i == 0);
			_queueTabs[i]->setClickedCallback([=] { setQueueHistory(i == 1); });
		}
		_queueContent = _queueScroll->setOwnedWidget(
			object_ptr<Ui::VerticalLayout>(_queueScroll));
		const auto queueViewport = _queueScroll->viewport();
		_queueEdgeFade = new QGraphicsOpacityEffect(queueViewport);
		_queueEdgeFade->setOpacity(1.);
		_queueEdgeFade->setEnabled(false);
		queueViewport->setGraphicsEffect(_queueEdgeFade);
		_queueScroll->scrollTopChanges() | rpl::on_next([=] {
			updateArtworkRange(_queueScroll, _queueContent);
			updateQueueEdgeFade(_queueScroll, _queueEdgeFade);
		}, lifetime());
		_queueSlide.setEasingCurve(QEasingCurve::InOutCubic);
		connect(&_queueSlide, &QVariantAnimation::valueChanged, this, [=](const QVariant &value) {
			_queueProgress = value.toDouble();
			relayout();
		});
		const auto addLabel = [&](QString text, const style::FlatLabel &style, QMargins padding) {
			return _queueContent->add(object_ptr<Ui::SlideWrap<Ui::FlatLabel>>(
				_queueContent, object_ptr<Ui::FlatLabel>(_queueContent, std::move(text), style),
				padding));
		};
		static const auto sectionStyle = [] {
			auto result = st::defaultSubsectionTitle;
			result.textFg = st::windowFg;
			result.minWidth = 0;
			return result;
		}();
		_queueNowLabel = addLabel(PlaylistText("Сейчас играет"), sectionStyle,
			QMargins(s(PlayerStyle::kSpace8), s(PlayerStyle::kSpace2),
				s(PlayerStyle::kSpace8), s(PlayerStyle::kSpace2)));
		_queueNow = _queueContent->add(object_ptr<CompactQueueList>(_queueContent));
		_queueNow->paintOn([=](QPainter &p) {
			if (!_queueAdvanceExit.isNull()) {
				const auto progress = _queueAdvance.unitValue(1.);
				p.setOpacity(1. - progress);
				p.drawPixmap(0, -qRound(_queueNow->height() * progress), _queueAdvanceExit);
			}
		});
		_queueNextLabel = addLabel(PlaylistText("Далее в очереди"), sectionStyle,
			QMargins(s(PlayerStyle::kSpace8), s(PlayerStyle::kSpace12),
				s(PlayerStyle::kSpace8), s(PlayerStyle::kSpace2)));
		_queueListSlot = _queueContent->count();
		_queueList = _queueContent->add(object_ptr<CompactQueueList>(_queueContent));
		const auto queueRowPad = s(PlayerStyle::kSpace8);
		_queueEmpty = addLabel({}, st::boxDividerLabel, QMargins(queueRowPad, queueRowPad, queueRowPad, 0));
		_queueReorder = std::make_unique<Ui::VerticalLayoutReorder>(_queueList, _queueScroll);
		_queueReorder->updates() | rpl::on_next([=](Ui::VerticalLayoutReorder::Single change) {
			using State = Ui::VerticalLayoutReorder::State;
			const auto row = QPointer(dynamic_cast<Row*>(change.widget.get()));
			if (!row) {
				return;
			}
			if (change.state == State::Started) {
				stopQueueAdvance();
				row->setQueueDragging(true);
				return;
			}
			const auto revision = _queueLayoutRevision;
			const auto first = _queueUpcomingFirst;
			Ui::PostponeCall(this, [=] {
				if (row) {
					row->setQueueDragging(false);
				}
				if (change.state == State::Applied && _queueLayoutRevision == revision) {
					QueueMove(first + change.oldPosition, change.newPosition - change.oldPosition);
				}
			});
		}, lifetime());
		const auto queueSearchLabel = QString::fromUtf8(Mokagram::Lang::Tr("Поиск в очереди"));
		static const auto queueSearchStyle = [] {
			auto result = st::defaultInputField;
			const auto s = [](int value) { return style::ConvertScale(value); };
			const auto height = s(44);
			const auto line = std::max(result.style.lineHeight, result.style.font->height);
			const auto top = std::max((height - line) / 2, 0);
			if (Appearance::UseMaterial3()) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
				result.textBg = result.textBgActive = st::transparent;
#else
				result.textBg = result.textBgActive = st::boxBg;
#endif
			} else {
				result.border = st::lineWidth;
			}
			const auto side = s(PlayerStyle::kSpace16);
			result.textMargins = QMargins(side, top, side, std::max(height - line - top, 0));
			result.placeholderFg = result.placeholderFgActive = st::windowSubTextFg;
			result.placeholderScale = 0.;
			result.placeholderShift = 0;
			result.placeholderFont = result.style.font;
			result.borderRadius = Appearance::UseMaterial3() ? s(14) : BoxParts::CardRadius();
			result.heightMin = height;
			return result;
		}();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		_queueSearch = Ui::CreateChild<QueueSearchField>(
#else
		_queueSearch = Ui::CreateChild<Ui::InputField>(
#endif
			_queuePanel, queueSearchStyle, rpl::single(queueSearchLabel));
		_queueSearch->setAccessibleName(queueSearchLabel);
		_queueSearch->changes() | rpl::on_next([=] {
			_queueScroll->scrollToY(0);
			refreshQueuePanel();
		}, lifetime());
		_queuePanel->paintOn([=](QPainter &p) {
			const auto tinted = Appearance::UseMaterial3()
				&& _tab == Tab::Now && _coverAccent.isValid();
			const auto paint = [&](PaintOp op, double = 0.) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
				const auto rect = _queuePanel->rect();
				PaintViewSolid(p, rect, op == PaintOp::QueueTint
					? anim::color(MusicCardColor(), _coverAccent, .10)
					: HomeSurfaceColor(0., false, false),
					op == PaintOp::QueueTint ? BoxParts::CardRadius() : std::min(
						BoxParts::CardRadius(), std::min(rect.width(), rect.height()) / 2));
#else
				switch (op) {
				case PaintOp::QueueTint: {
					auto hq = PainterHighQualityEnabler(p);
					const auto radius = BoxParts::CardRadius();
					p.setPen(Qt::NoPen);
					p.setBrush(anim::color(MusicCardColor(), _coverAccent, .10));
					p.drawRoundedRect(_queuePanel->rect(), radius, radius);
				} break;
				case PaintOp::QueueCard: PaintMusicCard(this, p, _queuePanel->rect()); break;
				default: Unexpected("Unexpected queue card paint command.");
				}
#endif
			};
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			RustPlayerView::mokagram_player_view_paint_queue_card(tinted, ViewPaintSink(paint));
#else
			paint(tinted ? PaintOp::QueueTint : PaintOp::QueueCard);
#endif
		});
		_shuffle->resize(s(36), s(36));
		_previous->resize(s(40), s(40));
		_play->resize(s(44), s(44));
		_next->resize(s(40), s(40));
		_repeat->resize(s(36), s(36));
		_seek->resize(_seek->width(), s(20));
		_tabContent = _tabScroll->setOwnedWidget(
			object_ptr<Ui::PaddingWrap<Ui::VerticalLayout>>(
				_tabScroll,
				object_ptr<Ui::VerticalLayout>(_tabScroll),
				QMargins()));
		const auto content = _tabContent->entity();
		_libraryToolbar = content->add(object_ptr<Ui::SlideWrap<LibraryToolbar>>(
			content, object_ptr<LibraryToolbar>(content, [=] {
				if (_tab == Tab::Library) {
					_tabScroll->scrollToY(0);
					scheduleTabRebuild();
				}
			}), QMargins(s(BoxParts::kOuterSide), s(4), s(BoxParts::kOuterSide), s(8))));
		_libraryToolbar->hide(anim::type::instant);
		_tabList = content->add(object_ptr<Ui::VerticalLayout>(content));
		_playlistScroll = Ui::CreateChild<Ui::ScrollArea>(this, st::defaultScrollArea);
		_playlistList = _playlistScroll->setOwnedWidget(object_ptr<Ui::VerticalLayout>(_playlistScroll));
		_playlistScroll->hide();
		_playbackBar->setMouseTracking(true);
		_playbackBar->paintRequest() | rpl::on_next([=](QRect area) {
			if (_tab == Tab::Home || _tab == Tab::Now) {
				auto p = QPainter(_playbackBar);
				const auto hq = PainterHighQualityEnabler(p);
				p.setClipRect(area);
				p.translate(-_playbackBar->pos());
				const auto layout = computeLayout();
				paintPlaybackBar(p, layout, true);
			}
		}, _playbackBar->lifetime());
		style::PaletteChanged() | rpl::on_next([=] {
			setAttribute(Qt::WA_OpaquePaintEvent, st::boxBg->c.alpha() == 255);
			updateCoveredContent();
			updatePlaybackBarColors(true);
			repaintBackdrop();
			if (_tab == Tab::Home) updateHomeArtistBar();
			if (_tab == Tab::Search) relayout();
		}, lifetime());
		_clipView->setAttribute(Qt::WA_OpaquePaintEvent);
		_clipView->setAttribute(Qt::WA_TransparentForMouseEvents);
		_clipView->hide();
		_clipView->paintOn([=](QPainter &p) { paintClip(p); });
		_clipToggle->setFocusPolicy(Qt::TabFocus);
		_clipToggle->setClickedCallback([=] { toggleClip(); });
		_clipToggle->hide();
		_coverOverlay->setAttribute(Qt::WA_TransparentForMouseEvents);
		_coverOverlay->hide();
		_coverOverlay->paintOn([=](QPainter &p) {
			const auto hq = PainterHighQualityEnabler(p);
			paintFullscreenCover(p, computeLayout());
		});
		_tabTransition->setAttribute(Qt::WA_TransparentForMouseEvents);
		_tabTransition->hide();
		_tabTransition->paintRequest(
		) | rpl::on_next([=] {
			if (_tabTransitionNow.isNull()) {
				return;
			}
			auto p = QPainter(_tabTransition);
			const auto progress = _tabTransitionSlide.unitValue(1.);
			const auto opacity = _tabTransitionFade.unitValue(1.);
			const auto shift = style::ConvertScale(28) * _tabTransitionDirection;
			p.drawPixmap(0, 0, _tabTransitionNow);
			p.setOpacity(1. - opacity);
			p.drawPixmap(
				int(base::SafeRound(-shift * progress)),
				0,
				_tabTransitionWas);
			p.setOpacity(opacity);
			p.drawPixmap(
				int(base::SafeRound(shift * (1. - progress))),
				0,
				_tabTransitionNow);
		}, lifetime());
		_homeMoreRetryTimer.setSingleShot(true);
		connect(&_homeMoreRetryTimer, &QTimer::timeout, this, [=] {
			scheduleHomeMoreIfNeeded();
		});
		_tabScroll->scrollTopChanges() | rpl::on_next([=](int top) {
			if (_rebuildingTab || _closing) return;
			updateArtworkRange(_tabScroll, _tabContent);
			if (_tab == Tab::Home) {
				updateHomeArtistBar();
				if (homeDetailOpen()) update();
			} else if (_tab == Tab::Library) {
				updateTabScrollFade(-1);
			}
			if (!_rebuildingTab) {
				scheduleHomeMoreIfNeeded();
			}
		}, lifetime());
		const auto names = std::array{
			"Сейчас играет", "Главная", "Поиск", "Библиотека", "Плейлисты" };
		for (auto i = 0; i != int(names.size()); ++i) {
			const auto item = Ui::CreateChild<NavItem>(
				this,
				QString::fromUtf8(Mokagram::Lang::Tr(names[i])),
				false,
				[=] { return navColors(); });
			item->setClickedCallback([=] { setTab(Tab(i)); });
			_nav[i] = item;
		}
		_nav[int(_tab)]->setActive(true);
		Account::Changes() | rpl::on_next([=] {
			if (_tab == Tab::Library) {
				syncLibrary();
			}
			resetHomeDiscover();
			_homeSoundCloudError.clear();
			_homeTrending.clear();
			_homeWeeklyWave = {};
			_homeDailyDrops = {};
			if (_tab == Tab::Home && !homeDetailOpen()) {
				_homeSection = 0;
				rebuildTab();
			}
		}, lifetime());
		Account::LikeWriteErrors() | rpl::on_next([=](QString error) {
			_controller->showToast(error);
		}, lifetime());
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		_searchField = Ui::CreateChild<MusicSearchField>(this);
#else
		_searchField = Ui::CreateChild<QLineEdit>(this);
#endif
		_searchField->setFrame(false);
		_searchField->setAccessibleName(QString::fromUtf8(Mokagram::Lang::Tr("Поиск музыки")));
		_searchIndicator = new SearchIndicator(_searchField);
		const auto retryLabel = PlaylistText("Повторить");
		if (Appearance::UseMaterial3()) {
			const auto retry = new QPushButton(retryLabel, this);
			retry->setCursor(Qt::PointingHandCursor);
			retry->setStyleSheet(u"QPushButton { background: %1; color: %2; border: 0; border-radius: 8px; padding: 0 12px; } QPushButton:hover, QPushButton:focus { background: %3; }"_q
				.arg(st::windowBgOver->c.name(), st::windowFg->c.name(), st::windowActiveTextFg->c.name()));
			connect(retry, &QPushButton::clicked, this, [=] { runSearch(); });
			_searchRetry = retry;
		} else {
			const auto retry = Ui::CreateChild<Ui::RoundButton>(
				this, rpl::single(retryLabel), st::defaultLightButton);
			retry->setFullWidth(s(110));
			retry->setFocusPolicy(Qt::TabFocus);
			retry->setClickedCallback([=] { runSearch(); });
			_searchRetry = retry;
		}
		_searchRetry->hide();
		_searchField->setPlaceholderText(
			QString::fromUtf8(Mokagram::Lang::Tr("Поиск на SoundCloud")));
		_searchField->hide();
		_searchTimer.setSingleShot(true);
		_searchTimer.setInterval(kTypingDelay);
		Settings::Register({
			.key = followedArtistsKey(),
			.kind = Settings::Kind::String,
			.defaultValue = QString(),
			.hidden = true,
		});
		for (const auto chats : { false, true }) {
			Settings::Register({
				.key = searchHistoryKey(chats),
				.kind = Settings::Kind::String,
				.defaultValue = QString(),
				.hidden = true,
			});
		}
		connect(_searchField, &QLineEdit::editingFinished, this, [=] {
			rememberSearch(_searchField->text());
		});
		connect(&_searchTimer, &QTimer::timeout, this, [=] { runSearch(); });
		connect(_searchField, &QLineEdit::textChanged, this, [=] {
			if (_searchField->text().trimmed().isEmpty()) {
				rememberSearch(_completedQuery);
			}
			_completedQuery.clear();
			++_searchGen;
			_searchIndicator->setLoading(false);
			_searchPending = !_searchField->text().trimmed().isEmpty();
			_searchFailed = false;
			_searchTracks.clear();
			_catalogItems.clear();
			resetCatalogFilters();
			_searchStatus = _searchField->text().trimmed().isEmpty()
				? QString() : QString::fromUtf8(Mokagram::Lang::Tr("Ищу…"));
			if (_tab == Tab::Search) {
				rebuildTab();
				_tabScroll->scrollToY(0);
			}
			_searchTimer.start();
		});
		_chooseSearchChat = Ui::CreateChild<Ui::RoundButton>(this,
			rpl::single(QString::fromUtf8(Mokagram::Lang::Tr("Выбрать чат"))),
			st::defaultLightButton);
		_chooseSearchChat->hide();
		_chooseSearchChat->setClickedCallback([=] {
			if (_searchChat) {
				setSearchChat(nullptr);
				return;
			}
			ShowMusicSourceBox(
				_controller,
				crl::guard(this, [=](not_null<Data::Thread*> thread) {
					setSearchChat(thread->owningHistory()->peer);
					return true;
				}));
		});
		_sourceSwitch = Ui::CreateChild<Segmented>(
			this,
			std::vector<QString>{
				u"SoundCloud"_q,
				QString::fromUtf8(Mokagram::Lang::Tr("Из чатов")) },
			[=](int index) {
				rememberSearch(_completedQuery);
				_completedQuery.clear();
				_searchChats = (index == 1);
				{
					const QSignalBlocker blocker(_searchField);
					_searchField->clear();
				}
				_searchChat = {};
				_chooseSearchChat->setText(rpl::single(PlaylistText("Выбрать чат")));
				_chooseSearchChat->setToolTip(PlaylistText("Выбрать чат"));
				_recentChatLookup.reset();
				_recentChatStatus.clear();
				_recentChatFailed = false;
				_recentMusicChats.clear();
				resetCatalogFilters();
				_searchField->setPlaceholderText(QString::fromUtf8(Mokagram::Lang::Tr(
					_searchChats ? "Поиск по чатам" : "Поиск на SoundCloud")));
				relayout();
				runSearch();
			});
		const auto categories = std::array{
			std::pair{ SearchCategory::All, "Всё" },
			std::pair{ SearchCategory::Tracks, "Треки" },
			std::pair{ SearchCategory::Playlists, "Плейлисты" },
			std::pair{ SearchCategory::Albums, "Альбомы" },
			std::pair{ SearchCategory::Artists, "Исполнители" },
		};
		for (const auto &[category, text] : categories) {
			const auto chip = new QPushButton(PlaylistText(text), this);
			chip->setCursor(Qt::PointingHandCursor);
			chip->setCheckable(true);
			chip->setAutoExclusive(true);
			chip->setChecked(category == _searchCategory);
			chip->hide();
			const auto filter = category;
			connect(chip, &QPushButton::clicked, this, [=] {
				if (_searchCategory == filter) {
					return;
				}
				_searchCategory = filter;
				runSearch();
			});
			_searchFilters[int(category)] = chip;
		}
		_sourceSwitch->hide();
		QueueState().changes.events(
		) | rpl::on_next([=] {
			refreshQueueViews();
		}, lifetime());
		for (const auto button : { _collapse, _filter }) {
			button->setOverlay(true);
		}
		for (const auto button : { _heart, _queueToggle, _shuffle, _previous, _play, _next, _repeat }) {
			button->setPlaybackColors(_playbackColors);
		}
		_heart->setToolTip(QString::fromUtf8(Mokagram::Lang::Tr("Нравится")));
		_collapse->setToolTip(QString::fromUtf8(Mokagram::Lang::Tr("Свернуть")));
		_shuffle->setToolTip(QString::fromUtf8(Mokagram::Lang::Tr("Перемешать")));
		_repeat->setToolTip(QString::fromUtf8(Mokagram::Lang::Tr("Повтор")));

		const auto instance = Media::Player::instance();
		_collapse->setClickedCallback([=] { close(); });
		_heart->setClickedCallback([=] {
			ToggleTrackLike(PlayingTrack(), _controller, this);
		});
		const auto step = [=](int delta) {
			StepMusicTransport(instance, delta, true);
		};
		_previous->setClickedCallback([=] { step(-1); });
		_next->setClickedCallback([=] { step(1); });
		_play->setClickedCallback([=] {
			instance->playPause(AudioMsgId::Type::Song);
		});
		_shuffle->setClickedCallback([=] {
			auto &settings = Core::App().settings();
			settings.setPlayerOrderMode(
				settings.playerOrderMode() == Media::OrderMode::Shuffle
					? Media::OrderMode::Default
					: Media::OrderMode::Shuffle);
			Core::App().saveSettingsDelayed();
		});
		_repeat->setClickedCallback([] {
			CycleMusicRepeat(true);
		});
		Core::App().settings().playerOrderModeValue(
		) | rpl::on_next([=] { _shuffle->update(); }, lifetime());
		Core::App().settings().playerRepeatModeValue(
		) | rpl::on_next([=] { _repeat->update(); }, lifetime());
		rpl::merge(
			Core::App().settings().playerOrderModeChanges() | rpl::to_empty,
			Core::App().settings().playerRepeatModeChanges() | rpl::to_empty
		) | rpl::on_next([=] { refresh(); }, lifetime());
		const auto seek = [=](float64 progress) {
			_view->followPlayback();
			instance->startSeeking(AudioMsgId::Type::Song);
			instance->finishSeeking(AudioMsgId::Type::Song, std::clamp(progress, 0., 1.));
		};
		_seek->sought() | rpl::on_next(seek, lifetime());
		_view->lineClicked() | rpl::on_next([=](qint64 ms) {
			const auto state = instance->getState(AudioMsgId::Type::Song);
			const auto lengthMs = state.length * 1000
				/ std::max<int64>(state.frequency, 1);
			if (lengthMs > 0) {
				seek(float64(ms) / float64(lengthMs));
			}
		}, lifetime());

		parent->events(
		) | rpl::filter([](not_null<QEvent*> e) {
			return e->type() == QEvent::Resize;
		}) | rpl::on_next([=] {
			setGeometry(parentWidget()->rect());
		}, lifetime());
		instance->updatedNotifier(
		) | rpl::filter([](const Media::Player::TrackState &state) {
			return state.id.type() == AudioMsgId::Type::Song;
		}) | rpl::on_next([=](const Media::Player::TrackState &state) {
			if (_closing) {
				return;
			}
			const auto current = instance->current(AudioMsgId::Type::Song);
			if (state.id != current || current != _refreshedSong
				|| state.state != _refreshedSongState
				|| _canvas.loading() != _refreshedCanvasLoading) {
				refresh();
			} else if (_hasPlaybackTrack) {
				if (_clipActive || (_clipPath && activeClip())) {
					refreshClip(PlayingTrack(), current);
				}
				refreshPosition(state, _isPlaying);
			}
		}, lifetime());
		instance->tracksFinished(
		) | rpl::filter([=](AudioMsgId::Type type) {
			return type == AudioMsgId::Type::Song && !instance->current(type).audio();
		}) | rpl::on_next([=] { refresh(); }, lifetime());
		QueueState().changes.events(
		) | rpl::on_next([=] { refresh(); }, lifetime());
		CoversChanged() | rpl::on_next([=] { refresh(); }, lifetime());
		RecentChanged() | rpl::on_next([=] {
			scheduleHomeRecentRefresh();
			if (showListeningHeader()) scheduleTabRebuild();
			if (_queuePanelOpen && _queueHistory) {
				scheduleQueuePanelRefresh();
			}
		}, lifetime());
		PlaylistsChanged() | rpl::on_next([=] {
			if (_tab == Tab::Playlists || (_tab == Tab::Home && homeArtistOpen())) {
				scheduleTabRebuild();
			}
		}, lifetime());
		LikesChanged() | rpl::on_next([=] {
			refresh();
			if (_tab == Tab::Library || _tab == Tab::Home || showListeningHeader()) {
				scheduleTabRebuild();
			}
		}, lifetime());
		MotionChanges() | rpl::on_next([=] {
			_motionFor.clear();
			_motionCover = nullptr;
			_spotifyCanvas = nullptr;
			refresh();
		}, lifetime());
		LyricsAvailabilityChanges() | rpl::on_next([=] { relayout(); }, lifetime());
		Mokagram::Settings::Changed() | rpl::on_next([=](const QString &key) {
			if (key == u"lyrics.comments"_q) relayout();
			if (key == u"player.hide_youtube_fallback"_q) {
				if (homeArtistOpen()) {
					if (_tab == Tab::Home) {
						rebuildTab();
					}
					if (_homeArtistYouTubeDeferred && !Settings::Bool(key)) {
						loadHomeArtistYouTube(_homeAlbumGeneration);
					}
				}
				return;
			}
			if (key == u"player.hide_trending"_q) {
				const auto closeTrending = (_homeSection == kHomeTrendingSection)
					&& Mokagram::Settings::Bool(key);
				if (closeTrending) {
					_homeSection = 0;
					_homeNavigation.returnScroll = _homeFeedScroll;
				}
				if (_tab == Tab::Home && !_homeSection && !homeDetailOpen()) {
					rebuildTab();
					if (closeTrending) {
						_tabScroll->scrollToY(_homeFeedScroll);
					}
				}
				return;
			}
			if (key == u"lyrics.provider"_q) {
				refresh();
			} else if (key.startsWith(u"player."_q)) {
				if (key == u"player.motion_covers"_q || key == u"player.spotify_canvas"_q) {
					_motionFor.clear();
					_motionCover = nullptr;
					_spotifyCanvas = nullptr;
				}
				if ((key == u"player.cover_colors"_q || key == u"player.dynamic_background"_q)
					&& !Mokagram::Settings::Bool(key)) {
					_homeSideGlowFade.stop();
				}
				refresh();
				updateAmbientTimer();
				repaintBackdrop();
			}
		}, lifetime());
		connect(&_ambientTimer, &QTimer::timeout, this, [=] {
			const auto now = crl::now();
			const auto elapsed = std::min((now - _ambientAt) / 1000., 0.1);
			_ambientAt = now;
			const auto backdrop = animatesBackdrop();
			if (backdrop || _homeSideGlowPulsing) {
				const auto previous = int(_backgroundPulse * 100.);
				updateBackdropEnergy(elapsed);
				if (_homeSideGlowPulsing && int(_backgroundPulse * 100.) != previous) {
					repaintHomeSideGlow();
				}
			}
			// A fresh video frame already invalidates the backdrop and uses the latest pulse.
			if (backdrop && (!hasClipPalette() || now - _clipFrameAt > 150)) {
				repaintAnimatedBackdrop(now);
			}
			if (_seek->waveAnimating()) {
				_seek->advanceWave(elapsed);
			}
		});
		_seek->waveAnimationChanges(
		) | rpl::on_next([=] { updateAmbientTimer(); }, lifetime());
		connect(qApp, &QGuiApplication::applicationStateChanged, this, [=] {
			refresh();
			updateAmbientTimer();
		});

		PowerSaving::Changes(
		) | rpl::on_next([=] {
			if (!PlayerMotionEnabled()) {
				_homeSideGlowFade.stop();
			}
			refresh();
			updateAmbientTimer();
			repaintBackdrop();
		}, lifetime());

		qApp->installEventFilter(this);
		setGeometry(parent->rect());
		refresh();
		rebuildTab();
		const auto animateOpening = PlayerMotionEnabled();
		if (animateOpening) {
			const auto effect = new QGraphicsOpacityEffect(this);
			effect->setOpacity(0.);
			setGraphicsEffect(effect);
		}
		show();
		raise();
		setFocus();
		if (animateOpening) {
			_fade.start(0., 1., kEffects);
		}
	}

	[[nodiscard]] bool canReuse(
			not_null<Window::SessionController*> controller) const {
		return !_closing && _controller == controller;
	}

	[[nodiscard]] rpl::producer<int> likeToastOffset() const {
		return _playbackBar->geometryValue() | rpl::map([=](QRect bar) {
			return height() - bar.y();
		});
	}

	void showNow() {
		setTab(Tab::Now);
	}

	void showLinkedArtist(ArtistInfo artist) {
		openHomeArtist(std::move(artist), {});
	}

	void showHome() {
		if (_tab != Tab::Home) {
			setTab(Tab::Home);
		} else if (_homeSection || homeDetailOpen()) {
			rememberNavigation();
			resetHomeNavigation();
			relayout();
			rebuildTab();
			_tabScroll->scrollToY(0);
		}
	}

	void close() {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		dispatchWidgetEvent(RustPlayerView::WidgetEvent::Close);
#else
		if (_closing) {
			return;
		}
		_closing = true;
		leaveClip();
		_coveredContent.destroy();
		_stickerHintMenu.hide();
		stopHomeBackExit();
		_ambientTimer.stop();
		_songVisualizer.destroy();
		releaseMotion();
		_upcomingCanvas.refresh({}, {}, {}, false);
		finishClose();
#endif
	}
private:
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	void dispatchWidgetEvent(RustPlayerView::WidgetEvent event) {
		RustPlayerView::mokagram_fullscreen_event(event, _closing, this,
			[](void *context, RustPlayerView::WidgetOp op) noexcept {
				static_cast<FullscreenPlayer*>(context)->applyWidgetOp(op);
			});
	}

	void applyWidgetOp(RustPlayerView::WidgetOp op) {
		using Op = RustPlayerView::WidgetOp;
		switch (op) {
		case Op::CoverContent: updateCoveredContent(); break;
		case Op::ShowCanvas: _canvas.setVisible(true); break;
		case Op::Refresh: refresh(); break;
		case Op::UpdateTitle: updateCoverTitleScroll(); break;
		case Op::UpdateTimer: updateAmbientTimer(); break;
		case Op::BeginClose: _closing = true; break;
		case Op::LeaveClip: leaveClip(); break;
		case Op::ReleaseContent: _coveredContent.destroy(); break;
		case Op::StopGlow:
			_homeSideGlowFade.stop();
			_homeSideGlowPulsing = false;
			break;
		case Op::HideHint: _stickerHintMenu.hide(); break;
		case Op::StopBack: stopHomeBackExit(); break;
		case Op::StopTimer: _ambientTimer.stop(); break;
		case Op::ReleaseVisualizer: _songVisualizer.destroy(); break;
		case Op::StopTitle:
			_coverTitleAnimation.stop();
			_titleElapsed = {};
			break;
		case Op::HideCanvas: _canvas.setVisible(false); break;
		case Op::ReleaseMotion: releaseMotion(); break;
		case Op::ClearUpcoming: _upcomingCanvas.refresh({}, {}, {}, false); break;
		case Op::ClearBackdrop: _preparedBackdrop = QImage(); break;
		case Op::FinishClose: finishClose(); break;
		}
	}
#endif
	void releaseMotion() {
		if (_cancelMotion) _cancelMotion();
		_motionCover = nullptr;
		_spotifyCanvas = nullptr;
		_canvas.refresh({}, {}, {}, false);
	}

	void finishClose() {
		if (!PlayerMotionEnabled()) {
			_fade.stop();
			hide();
			deleteLater();
			return;
		}
		if (!graphicsEffect()) {
			const auto effect = new QGraphicsOpacityEffect(this);
			effect->setOpacity(1.);
			setGraphicsEffect(effect);
		}
		_fade.start(1., 0., kFastEffects);
		if (!_fade.animating()) {
			hide();
			deleteLater();
		}
	}
public:
	~FullscreenPlayer() override {
		cancelClipDownload();
		if (_cancelMotion) _cancelMotion();
	}

protected:
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	bool focusNextPrevChild(bool next) override {
		if (_closing || !isVisible()) {
			return RpWidget::focusNextPrevChild(next);
		}
		const auto focused = QApplication::focusWidget();
		if (focused && focused != this && !isAncestorOf(focused)) {
			return RpWidget::focusNextPrevChild(next);
		}
		auto stops = std::vector<QWidget*>();
		auto eligible = std::vector<std::uint8_t>();
		auto current = std::optional<std::size_t>();
		for (auto widget = nextInFocusChain(); widget != this; widget = widget->nextInFocusChain()) {
			if (widget->window() != window() || !isAncestorOf(widget)) {
				continue;
			}
			if (widget == focused) {
				current = stops.size();
			}
			stops.push_back(widget);
			eligible.push_back((widget->focusPolicy() & Qt::TabFocus) != 0
				&& !widget->focusProxy() && widget->isVisible() && widget->isEnabled());
		}
		const auto target = RustPlayerView::mokagram_player_view_focus(
			eligible.data(), eligible.size(), current.value_or(eligible.size()), next);
		if (target < stops.size()) {
			stops[target]->setFocus(next ? Qt::TabFocusReason : Qt::BacktabFocusReason);
		}
		return true;
	}
#endif
	void showEvent(QShowEvent *event) override {
		RpWidget::showEvent(event);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		dispatchWidgetEvent(RustPlayerView::WidgetEvent::Show);
#else
		updateCoveredContent();
		_canvas.setVisible(true);
		refresh();
		updateCoverTitleScroll();
		updateAmbientTimer();
#endif
	}
	void hideEvent(QHideEvent *event) override {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		dispatchWidgetEvent(RustPlayerView::WidgetEvent::Hide);
#else
		leaveClip();
		_coveredContent.destroy();
		_homeSideGlowFade.stop();
		_homeSideGlowPulsing = false;
		_stickerHintMenu.hide();
		_ambientTimer.stop();
		_songVisualizer.destroy();
		_coverTitleAnimation.stop();
		_titleElapsed = {};
		_canvas.setVisible(false);
		_upcomingCanvas.refresh({}, {}, {}, false);
		_preparedBackdrop = QImage();
#endif
		RpWidget::hideEvent(event);
	}
	bool eventFilter(QObject *watched, QEvent *event) override {
		const auto type = event->type();
		const auto mouse = type == QEvent::MouseButtonPress
			|| type == QEvent::MouseButtonRelease || type == QEvent::MouseButtonDblClick;
		if (type != QEvent::KeyPress && !mouse) {
			return RpWidget::eventFilter(watched, event);
		}
		const auto widget = qobject_cast<QWidget*>(watched);
		if (_closing || !isVisible() || !widget || (widget != this && !isAncestorOf(widget))
			|| widget->window() != window()) {
			return RpWidget::eventFilter(watched, event);
		}
		if (type == QEvent::KeyPress && _tab == Tab::Home
			&& _homeSection == kHomeWrappedSection
			&& (widget == _tabList || _tabList->isAncestorOf(widget))) {
			return RpWidget::eventFilter(watched, event);
		}
		if (_tab == Tab::Search && widget == _searchField && type == QEvent::KeyPress) {
			const auto key = static_cast<QKeyEvent*>(event)->key();
			if (key == Qt::Key_Return || key == Qt::Key_Enter) {
				rememberSearch(_searchField->text());
			}
		}
		if (_tab != Tab::Search && mouse) {
			const auto button = static_cast<QMouseEvent*>(event)->button();
			if (button == Qt::BackButton || button == Qt::ForwardButton) {
				if (type == QEvent::MouseButtonPress) {
					stepNavigation(button == Qt::BackButton);
				}
				return true;
			}
		}
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (type == QEvent::KeyPress && handleViewKey(widget, *static_cast<QKeyEvent*>(event))) {
			return true;
		}
#else
		if (_tab != Tab::Search) {
			if (type == QEvent::KeyPress && !qobject_cast<QLineEdit*>(widget)
				&& widget != _queueSearch && !_queueSearch->isAncestorOf(widget)) {
				const auto key = static_cast<QKeyEvent*>(event);
				if (key->modifiers() == Qt::NoModifier) {
					Ui::AbstractButton *button = nullptr;
					switch (key->key()) {
					case Qt::Key_Space: button = _play.get(); break;
					case Qt::Key_E: button = _next.get(); break;
					case Qt::Key_Q: button = _previous.get(); break;
					case Qt::Key_W: button = _queueToggle.get(); break;
					case Qt::Key_L: button = _heart.get(); break;
					case Qt::Key_H: button = _nav[int(Tab::Home)]; break;
					case Qt::Key_N: button = _nav[int(Tab::Now)]; break;
					case Qt::Key_S: button = _nav[int(Tab::Search)]; break;
					case Qt::Key_P: button = _nav[int(Tab::Playlists)]; break;
					default: break;
					}
					if (button) {
						if (!key->isAutoRepeat() && !button->isDisabled()) {
							button->clicked(Qt::NoModifier, Qt::LeftButton);
						}
						return true;
					}
				}
			}
		}
		if (_tab == Tab::Search && type == QEvent::KeyPress) {
			const auto key = static_cast<QKeyEvent*>(event);
			if (watched == _searchField && key->key() == Qt::Key_Escape) {
				if (!_searchField->text().isEmpty()) _searchField->clear();
				else _searchField->clearFocus();
				return true;
			}
			const auto current = std::find(_searchResultWidgets.begin(), _searchResultWidgets.end(), watched);
			if (key->key() == Qt::Key_Down || key->key() == Qt::Key_Up) {
				if (watched == _searchField || current != _searchResultWidgets.end()) {
					if (_searchResultWidgets.empty()) return false;
					const auto index = current == _searchResultWidgets.end() ? -1 : int(current - _searchResultWidgets.begin());
					const auto next = key->key() == Qt::Key_Down ? index + 1 : index - 1;
					if (next < 0) _searchField->setFocus();
					else if (next < int(_searchResultWidgets.size())) {
						auto widget = _searchResultWidgets[next];
						widget->setFocus();
						const auto top = widget->mapTo(_tabContent, QPoint()).y();
						_tabScroll->scrollToY(top, top + widget->height());
					}
					return true;
				}
			}
			if (current != _searchResultWidgets.end() && key->key() == Qt::Key_Space) {
				return true;
			}
			if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter) {
				if (watched == _searchField) {
					if (_searchTimer.isActive()) runSearch();
					else if (!_searchResultWidgets.empty() && !key->isAutoRepeat()) {
						const auto first = static_cast<Ui::AbstractButton*>(_searchResultWidgets.front());
						first->clicked(Qt::NoModifier, Qt::LeftButton);
					}
					return true;
				} else if (current != _searchResultWidgets.end()) {
					if (!key->isAutoRepeat()) {
						static_cast<Ui::AbstractButton*>(widget)->clicked(Qt::NoModifier, Qt::LeftButton);
					}
					return true;
				}
			}
		}
#endif
		return RpWidget::eventFilter(watched, event);
	}
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	[[nodiscard]] static RustPlayerView::InputKey viewKey(int key) {
		using Key = RustPlayerView::InputKey;
		switch (key) {
		case Qt::Key_Space: return Key::Space;
		case Qt::Key_E: return Key::E;
		case Qt::Key_Q: return Key::Q;
		case Qt::Key_W: return Key::W;
		case Qt::Key_L: return Key::L;
		case Qt::Key_H: return Key::H;
		case Qt::Key_N: return Key::N;
		case Qt::Key_S: return Key::S;
		case Qt::Key_P: return Key::P;
		case Qt::Key_Escape: return Key::Escape;
		case Qt::Key_Down: return Key::Down;
		case Qt::Key_Up: return Key::Up;
		case Qt::Key_Return:
		case Qt::Key_Enter: return Key::Enter;
		default: return Key::Other;
		}
	}
	[[nodiscard]] bool handleViewKey(QWidget *widget, const QKeyEvent &event) {
		using namespace RustPlayerView;
		const auto searching = (_tab == Tab::Search);
		const auto field = (widget == _searchField);
		const auto key = viewKey(event.key());
		const auto it = (searching && !field)
			? std::find(_searchResultWidgets.begin(), _searchResultWidgets.end(), widget)
			: _searchResultWidgets.end();
		const auto input = KeyboardInput{
			.resultIndex = std::size_t(it - _searchResultWidgets.begin()),
			.resultCount = _searchResultWidgets.size(),
			.key = key,
			.searching = searching,
			.searchField = field,
			.textInput = !searching && (qobject_cast<QLineEdit*>(widget)
				|| widget == _queueSearch || _queueSearch->isAncestorOf(widget)),
			.modified = (event.modifiers() != Qt::NoModifier),
			.repeat = event.isAutoRepeat(),
			.searchText = field && key == InputKey::Escape && !_searchField->text().isEmpty(),
			.searchPending = _searchTimer.isActive(),
		};
		auto decision = KeyDecision{};
		mokagram_player_view_key(input, decision);
		Ui::AbstractButton *button = nullptr;
		switch (decision.action) {
		case KeyAction::Pass: return false;
		case KeyAction::Consume: return true;
		case KeyAction::Play: button = _play.get(); break;
		case KeyAction::Next: button = _next.get(); break;
		case KeyAction::Previous: button = _previous.get(); break;
		case KeyAction::Queue: button = _queueToggle.get(); break;
		case KeyAction::Favorite: button = _heart.get(); break;
		case KeyAction::Home: button = _nav[int(Tab::Home)]; break;
		case KeyAction::Now: button = _nav[int(Tab::Now)]; break;
		case KeyAction::Search: button = _nav[int(Tab::Search)]; break;
		case KeyAction::Playlists: button = _nav[int(Tab::Playlists)]; break;
		case KeyAction::ClearSearch: _searchField->clear(); return true;
		case KeyAction::BlurSearch: _searchField->clearFocus(); return true;
		case KeyAction::FocusSearch: _searchField->setFocus(); return true;
		case KeyAction::FocusResult: {
			const auto row = _searchResultWidgets[decision.row];
			row->setFocus();
			const auto top = row->mapTo(_tabContent, QPoint()).y();
			_tabScroll->scrollToY(mokagram_player_view_reveal_row(
				_tabScroll->scrollTop(), _tabScroll->scrollTopMax(), _tabScroll->height(),
				top, row->height()));
			return true;
		}
		case KeyAction::RunSearch: runSearch(); return true;
		case KeyAction::ActivateResult:
			static_cast<Ui::AbstractButton*>(_searchResultWidgets[decision.row])->clicked(
				Qt::NoModifier, Qt::LeftButton);
			return true;
		}
		if (button && !button->isDisabled()) {
			button->clicked(Qt::NoModifier, Qt::LeftButton);
		}
		return true;
	}
#endif
	void keyPressEvent(QKeyEvent *e) override {
		if (e->key() == Qt::Key_Escape) {
			if (_queuePanelOpen) {
				setQueuePanelOpen(false);
			} else {
				close();
			}
			e->accept();
		} else {
			RpWidget::keyPressEvent(e);
		}
	}
	void mousePressEvent(QMouseEvent *e) override {
		setFocus();
		if (e->button() != Qt::LeftButton) {
			return;
		}
		_stickerHintMenu.hide();
		if (!_clipView->isHidden() && _clipView->geometry().contains(e->pos())) {
			return;
		}
		const auto hover = infoAt(e->pos());
		if (hover == InfoHover::None) {
			return;
		}
		if (hover == InfoHover::BarCover) {
			openNowPlayingFromBar();
			return;
		}
		if (hover == InfoHover::Cover) {
			setHover(InfoHover::None);
			if (_coverMorph.animating()) {
				startCoverTransition(!_coverExpanding);
			} else {
				startCoverTransition(false);
			}
			return;
		}
		const auto track = PlayingTrack();
		const auto artist = track.artist.trimmed();
		if (hover == InfoHover::Title || hover == InfoHover::BarTitle) {
			setHover(InfoHover::None);
			openHomeTrack(track);
		} else if (!artist.isEmpty()) {
			setHover(InfoHover::None);
			chooseTrackArtist(track);
		}
	}
	void contextMenuEvent(QContextMenuEvent *e) override {
		const auto layout = computeLayout();
		const auto point = e->pos();
		if ((_tab == Tab::Now && _hasPlaybackTrack && layout.cover.contains(point))
			|| layout.barCover.contains(point)
			|| barInfoRect(layout).contains(point)) {
			ShowCurrentTrackMenu(_controller, e->globalPos(), this);
			e->accept();
		} else {
			RpWidget::contextMenuEvent(e);
		}
	}
	void mouseMoveEvent(QMouseEvent *e) override {
		setHover(!_clipView->isHidden() && _clipView->geometry().contains(e->pos())
			? InfoHover::None
			: infoAt(e->pos()));
	}
	void leaveEventHook(QEvent *e) override {
		setHover(InfoHover::None);
	}
	using InfoHover = RustPlayerView::InfoHover;
	void setHover(InfoHover hover) {
		if (_hover != hover) {
			if (_coverTitleAnimation.animating()) advanceTitleClock();
			_hover = hover;
			updateTitleAnimation();
			setCursor((hover == InfoHover::None)
				? style::cur_default
				: style::cur_pointer);
			const auto layout = computeLayout();
			update(layout.info);
			update(layout.bar);
		}
	}
	using Tab = RustPlayerView::PlayerTab;
	struct Layout {
		bool verticalNav = false;
		bool compact = false;
		bool ultra = false;
		bool barShown = false;
		bool secondaryControls = false;
		bool volumeVisible = false;
		bool lyricsVisible = false;
		bool pagesVisible = false;
		QRect nav;
		QRect homeBack;
		QRect center;
		QRect bar;
		int contentBottom = 0;
		int scrollTop = 0;
		QRect cover;
		QRect info;
		QRect lyrics;
		QRect queuePanel;
		QRect barCover;
		QRect barInfo;
		QRect seek;
		QRect timeNow;
		QRect timeTotal;
		QRect volume;
		QPoint heart;
		QPoint queue;
		QPoint collapse;
		int controlsLeft = 0;
		int controlsWidth = 0;
		int controlsTop = 0;
		int scrollWidth = 0;
		int scrollBottom = 0;
		int bottomPadding = 0;
	};
	[[nodiscard]] bool showingClip() const {
		return _tab == Tab::Now && _clipActive;
	}

	[[nodiscard]] bool showListeningHeader() const {
		return _tab == Tab::Now && !_hasPlaybackTrack;
	}

	[[nodiscard]] bool showsMissingLyrics() const {
		return _tab == Tab::Now && _hasPlaybackTrack && _lyricsMissing && !showingClip();
	}

	[[nodiscard]] int clipTop(QRect nav) const {
		return nav.y() + nav.height() + style::ConvertScale(PlayerStyle::kSpace8);
	}

	[[nodiscard]] int clipBarWidth(int videoHeight) const {
		const auto video = _clipSize.isEmpty() ? QSize(16, 9) : _clipSize;
		return std::max(style::ConvertScale(kBarMaxWidth),
			qRound(std::max(videoHeight, 0) * (double(video.width()) / video.height())));
	}

	[[nodiscard]] int clipHeaderWidth() const {
		if (_closing || _tab != Tab::Now || _clipVideoId.isEmpty()) {
			return 0;
		}
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto margin = s(width() < s(560) ? 8 : 16);
		const auto fixed = 2 * (margin + _collapse->width() + s(16));
		const auto available = std::max((width() - fixed - s(180)) / 2, 0);
		return std::min(_clipHeaderNaturalWidth, available);
	}

	[[nodiscard]] Layout computeLayout() const {
		const auto video = showingClip();
		const auto clipWidth = clipHeaderWidth();
		const auto clipReserve = clipWidth > 0
			? clipWidth + style::ConvertScale(PlayerStyle::kSpace8)
			: 0;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto home = (_tab == Tab::Home);
		const auto search = (_tab == Tab::Search);
		const auto input = RustPlayerView::LayoutInput{
			.window = ViewSize(size()),
			.collapse = ViewSize(_collapse->size() + QSize(clipReserve, 0)),
			.queue = ViewSize(_queueToggle->size()),
			.heart = ViewSize(_heart->size()),
			.filterWidth = _filter->width(),
			.playHeight = _play->height(),
			.seekHeight = _seek->height(),
			.volumeHeight = _volume->height(),
			.queueProgress = _queueProgress,
			.barProgress = _barSlide.unitValue(_hasPlaybackTrack ? 1. : 0.),
			.now = (_tab == Tab::Now && _hasPlaybackTrack),
			.home = home,
			.homeDetail = home && homeDetailOpen(),
			.search = search,
			.missingLyrics = showsMissingLyrics(),
			.hasTrack = _hasPlaybackTrack,
		};
		auto result = RustPlayerView::Layout{};
		auto metrics = FullscreenViewMetrics();
		if (_tab == Tab::Home && homeArtistOpen()) metrics.listMaxWidth = style::ConvertScale(1600);
		RustPlayerView::mokagram_player_view_layout(metrics, input, result);
		if (video) {
			metrics.barMaxWidth = clipBarWidth(result.bar.y - clipTop(ViewRect(result.nav)));
			RustPlayerView::mokagram_player_view_layout(metrics, input, result);
		}
		return {
			.verticalNav = result.verticalNav,
			.compact = result.compact,
			.ultra = result.ultra,
			.barShown = result.barShown,
			.secondaryControls = result.secondaryControls,
			.volumeVisible = result.volumeVisible,
			.lyricsVisible = result.lyricsVisible && !video,
			.pagesVisible = result.pagesVisible,
			.nav = ViewRect(result.nav),
			.homeBack = ViewRect(result.homeBack),
			.center = ViewRect(result.center),
			.bar = ViewRect(result.bar),
			.contentBottom = result.contentBottom,
			.scrollTop = result.center.y + (search ? searchHeaderHeight(result.center.width) : 0),
			.cover = video ? QRect() : ViewRect(result.cover),
			.info = video ? QRect() : ViewRect(result.info),
			.lyrics = ViewRect(result.lyrics),
			.queuePanel = ViewRect(result.queuePanel),
			.barCover = ViewRect(result.barCover),
			.barInfo = ViewRect(result.barInfo),
			.seek = ViewRect(result.seek),
			.timeNow = ViewRect(result.timeNow),
			.timeTotal = ViewRect(result.timeTotal),
			.volume = ViewRect(result.volume),
			.heart = ViewPoint(result.heart),
			.queue = ViewPoint(result.queue),
			.collapse = ViewPoint(result.collapse) + QPoint(clipReserve, 0),
			.controlsLeft = result.controlsLeft,
			.controlsWidth = result.controlsWidth,
			.controlsTop = result.controlsTop,
			.scrollWidth = result.scrollWidth,
			.scrollBottom = result.scrollBottom,
			.bottomPadding = result.bottomPadding,
		};
#else
		const auto s = [](int v) { return style::ConvertScale(v); };
		auto result = Layout();
		const auto windowWidth = width();
		using namespace PlayerStyle;
		const auto margin = s(windowWidth < s(560) ? kSpace8 : kSpace16);
		const auto gap = s(kSpace12);
		const auto pad = s(kSpace16);
		const auto now = (_tab == Tab::Now && _hasPlaybackTrack);
		const auto queueWidth = std::min(
			std::max(windowWidth - 2 * margin, 0),
			std::clamp(windowWidth / 4, s(280), s(360)));
		const auto panelWidth = std::min(queueWidth, std::max((windowWidth - 3 * margin) / 2, 0));
		const auto queueLeft = windowWidth - margin - panelWidth;
		const auto contentRight = windowWidth - margin - qRound((panelWidth + gap) * _queueProgress);
		const auto contentWidth = std::max(contentRight - margin, 0);

		const auto barHeight = s(kBarHeight);
		const auto barProgress = _barSlide.unitValue(_hasPlaybackTrack ? 1. : 0.);
		result.barShown = _hasPlaybackTrack || barProgress > 0.;
		// Список меняет размер один раз, каждый кадр двигается сама панель.
		result.contentBottom = height() - gap
			- (_hasPlaybackTrack ? margin + barHeight : 0);

		// Сверху ряд вкладок по центру основной области, справа кнопка «свернуть».
		const auto homeDetail = (_tab == Tab::Home && homeDetailOpen());
		const auto headerGap = s(kSpace8);
		const auto back = QRect(margin + _filter->width() + headerGap, margin, s(96), s(40));
		const auto reserve = margin + _collapse->width() + headerGap + clipReserve;
		const auto leftReserve = homeDetail ? back.x() + back.width() + headerGap : reserve;
		const auto tabsBelow = homeDetail && (windowWidth - leftReserve - reserve < s(240));
		const auto navLeft = tabsBelow ? margin : leftReserve;
		const auto navRight = tabsBelow ? margin : reserve;
		const auto navWidth = std::clamp(windowWidth - navLeft - navRight, 0, s(900));
		result.verticalNav = windowWidth < s(720) || (homeDetail && navWidth < s(540));
		result.nav = QRect(
			std::max((windowWidth - navWidth) / 2, navLeft),
			tabsBelow ? margin + s(40) + gap : margin,
			navWidth,
			s(result.verticalNav ? 80 : 40));
		result.collapse = QPoint(
			windowWidth - margin - _collapse->width(),
			margin + (s(40) - _collapse->height()) / 2);
		if (homeDetail) {
			result.homeBack = back;
		}
		const auto barTop = height() - int(base::SafeRound((margin + barHeight) * barProgress));
		const auto barWidth = std::min(contentWidth,
			video ? clipBarWidth(barTop - clipTop(result.nav)) : s(kBarMaxWidth));
		result.bar = QRect(margin + (contentWidth - barWidth) / 2, barTop, barWidth, barHeight);

		const auto top = result.nav.y() + result.nav.height() + gap;
		const auto areaBottom = result.contentBottom;
		const auto areaHeight = std::max(areaBottom - top, 0);
		result.queuePanel = QRect(queueLeft, top, panelWidth, areaHeight);

		if (now) {
			auto lyricsLeft = margin;
			auto lyricsTop = top;
			if (contentRight + margin >= s(800)) {
				// Обложка слева, текст песни по центру остального экрана.
				const auto colWidth = std::clamp(int((contentRight + margin) * 0.29), s(190), s(460));
				const auto side = std::max(std::min({
					colWidth - 2 * pad,
					std::max(areaHeight - pad, 0) * 4 / 5,
					s(420) }), 0);
				const auto coverHeight = side * 5 / 4;
				const auto y = top + std::max((areaHeight - coverHeight) / 2, 0);
				result.cover = QRect(margin + (colWidth - side) / 2, y, side, coverHeight);
				lyricsLeft = showsMissingLyrics()
					? result.cover.x() + result.cover.width() + gap
					: margin + colWidth + s(kSpace32);
			} else {
				// В узком окне обложка над текстом, если по высоте хватает места для обоих.
				const auto coverHeight = std::min(areaHeight * 2 / 5, s(360));
				const auto side = std::min(contentWidth - 2 * pad, coverHeight * 4 / 5);
				if (side >= s(128)) {
					result.cover = QRect(margin + (contentWidth - side) / 2, top, side, side * 5 / 4);
					lyricsTop += result.cover.height() + gap;
				}
			}
			if (!result.cover.isEmpty()) {
				const auto cover = result.cover;
				const auto infoInset = std::min(s(kSpace24), cover.width() / 4);
				const auto infoHeight = kTrackTitle.lineHeight()
					+ s(kSpace2) + kTrackArtist.lineHeight();
				result.info = QRect(
					cover.x() + infoInset,
					cover.y() + std::max(cover.height() - infoHeight - s(kSpace24), 0),
					cover.width() - 2 * infoInset,
					std::min(infoHeight, cover.height()));
			}
			result.lyrics = QRect(
				lyricsLeft,
				lyricsTop,
				std::max(contentRight - lyricsLeft, 0),
				std::max(areaBottom - lyricsTop, 0));
		} else {
			result.center = QRect(margin, top, contentWidth, areaHeight);
			result.scrollTop = result.center.y()
				+ (_tab == Tab::Search ? searchHeaderHeight(contentWidth) : 0);
		}

		// Внизу: полоса управления воспроизведением.
		const auto &bar = result.bar;
		// Обложка концентрична капсуле: одинаковый отступ сверху, снизу и слева.
		const auto barInset = (bar.height() - s(kBarCover)) / 2;
		result.ultra = bar.width() < s(560);
		result.compact = bar.width() < s(900);
		const auto volumeWidth = s(28) + s(100);
		const auto leftWidth = result.ultra
			? 0
			: result.compact
			? barInset + s(kBarCover) + pad / 2
			: std::clamp(int(bar.width() * 0.3), s(280), s(380));
		const auto actionGap = s(kSpace2);
		const auto volumeGap = s(kSpace12);
		const auto rightWidth = pad + _queueToggle->width() + actionGap + _heart->width() + pad
			+ (result.compact ? 0 : volumeWidth + volumeGap);
		const auto sideWidth = std::max(leftWidth, rightWidth);
		const auto centerWidth = std::max(bar.width() - (result.ultra ? rightWidth + pad : 2 * sideWidth), 0);
		const auto centerLeft = result.ultra
			? bar.x() + pad
			: bar.x() + (bar.width() - centerWidth) / 2;
		result.controlsLeft = centerLeft;
		result.controlsWidth = centerWidth;
		result.controlsTop = bar.y()
			+ (bar.height() - _play->height() - _seek->height()) / 2;
		const auto seekTop = result.controlsTop + _play->height();
		const auto rowWidth = std::max(std::min(
			result.ultra ? bar.width() - 2 * pad : centerWidth - pad, s(568)), 0);
		const auto rowLeft = result.ultra
			? bar.x() + (bar.width() - rowWidth) / 2
			: centerLeft + (centerWidth - rowWidth) / 2;
		const auto timeWidth = s(44);
		const auto timeGap = s(kSpace4);
		result.timeNow = QRect(rowLeft, seekTop, timeWidth - timeGap, _seek->height());
		result.seek = QRect(
			rowLeft + timeWidth,
			seekTop,
			std::max(rowWidth - 2 * timeWidth, 0),
			_seek->height());
		result.timeTotal = QRect(
			rowLeft + rowWidth - timeWidth + timeGap,
			seekTop,
			timeWidth - timeGap,
			_seek->height());
		result.queue = QPoint(
			bar.x() + bar.width() - barInset - _queueToggle->width(),
			result.ultra ? result.controlsTop + (_play->height() - _queueToggle->height()) / 2
				: bar.y() + (bar.height() - _queueToggle->height()) / 2);
		result.heart = QPoint(
			result.queue.x() - actionGap - _heart->width(),
			result.ultra ? result.controlsTop + (_play->height() - _heart->height()) / 2
				: bar.y() + (bar.height() - _heart->height()) / 2);
		if (!result.compact) {
			result.volume = QRect(
				result.heart.x() - volumeGap - volumeWidth,
				bar.y() + (bar.height() - _volume->height()) / 2,
				volumeWidth,
				_volume->height());
		}
		if (!result.ultra) {
			result.barCover = QRect(
				bar.x() + barInset,
				bar.y() + barInset,
				s(kBarCover),
				s(kBarCover));
			const auto infoLeft = result.barCover.x() + result.barCover.width() + s(kSpace16);
			result.barInfo = QRect(
				infoLeft,
				result.barCover.y(),
				std::max(bar.x() + leftWidth - infoLeft - s(kSpace8), 0),
				s(kBarCover));
		}
		const auto home = (_tab == Tab::Home);
		result.scrollBottom = home
			? (_hasPlaybackTrack ? height() : result.contentBottom)
			: result.center.bottom() + 1 - s(12);
		result.bottomPadding = (home && _hasPlaybackTrack) ? height() - result.contentBottom : 0;
		result.scrollWidth = ((home && homeDetailOpen()) || _tab == Tab::Search)
			? std::min(result.center.width(), s(home && homeArtistOpen() ? 1600 : kMusicListMaxWidth))
			: result.center.width();
		result.secondaryControls = result.barShown && !result.ultra;
		result.volumeVisible = result.barShown && !result.compact;
		result.lyricsVisible = now && !showsMissingLyrics() && !video;
		result.pagesVisible = !now;
		if (video) {
			result.cover = result.info = QRect();
		}
		return result;
#endif
	}
	struct MetadataLines {
		QRect title;
		QRect artist;
	};

	[[nodiscard]] static MetadataLines metadataLines(QRect area, bool compact) {
		using namespace PlayerStyle;
		const auto titleHeight = (compact ? kCompactTitle : kTrackTitle).lineHeight();
		const auto artistHeight = (compact ? kCompactArtist : kTrackArtist).lineHeight();
		const auto gap = style::ConvertScale(kSpace2);
		const auto top = area.y()
			+ std::max((area.height() - titleHeight - gap - artistHeight) / 2, 0);
		return {
			QRect(area.x(), top, area.width(), titleHeight),
			QRect(area.x(), top + titleHeight + gap, area.width(), artistHeight),
		};
	}
	void advanceTitleClock() {
		const auto now = crl::now();
		const auto delta = now - _titleTickAt;
		_titleTickAt = now;
		if (_coverTitleMoves && _hover != InfoHover::Title) {
			_titleElapsed[0] += delta;
		}
		if (_barTitleMoves && _hover != InfoHover::BarTitle) {
			_titleElapsed[1] += delta;
		}
	}

	void updateCoverTitleScroll() {
		using namespace PlayerStyle;
		_titleResumeAt = {};
		const auto layout = computeLayout();
		const auto coverTitle = metadataLines(layout.info, false).title;
		const auto barTitle = metadataLines(barInfoRect(layout), true).title;
		const auto moves = [&](QRect rect, TextStyle style) {
			return !rect.isEmpty()
				&& QFontMetricsF(style.musicFont()).horizontalAdvance(_title) > rect.width();
		};
		_coverTitleMoves = _tab == Tab::Now && moves(coverTitle, kTrackTitle);
		_barTitleMoves = layout.barShown && !layout.ultra && !layout.compact
			&& moves(barTitle, kCompactTitle);
		_titleRects = { coverTitle, barTitle };
		if (!_coverTitleMoves && !_barTitleMoves) {
			_titleElapsed = {};
		}
		updateTitleAnimation();
	}

	void updateTitleAnimation() {
		const auto moving = (_coverTitleMoves && _hover != InfoHover::Title)
			|| (_barTitleMoves && _hover != InfoHover::BarTitle);
		if (isVisible() && moving) {
			if (!_coverTitleAnimation.animating()) {
				_titleTickAt = crl::now();
				_coverTitleAnimation.start();
			}
		} else {
			_coverTitleAnimation.stop();
		}
	}

	void repaintMovingTitles() {
		advanceTitleClock();
		auto [cover, bar] = _titleRects;
		const auto moving = _coverMorph.animating() || _plainAnim.animating() || _barSlide.animating();
		if (moving) {
			const auto layout = computeLayout();
			cover = metadataLines(layout.info, false).title;
			bar = metadataLines(barInfoRect(layout), true).title;
		}
		// The first paint after wrapping records when each title will move again.
		const auto due = [&](int index) {
			return moving || _tab != Tab::Now || _titleElapsed[index] >= _titleResumeAt[index];
		};
		if (_coverTitleMoves && _hover != InfoHover::Title && due(0)) {
			update(cover);
		}
		if (_barTitleMoves && _hover != InfoHover::BarTitle && due(1)) {
			if (_tab == Tab::Home || _tab == Tab::Now) {
				_playbackBar->update(bar.translated(-_playbackBar->pos()));
			} else {
				update(bar);
			}
		}
	}

	void paintMovingTitle(
			QPainter &p,
			QRect rect,
			const QString &title,
			bool compact,
			bool current) const {
		using namespace PlayerStyle;
		const auto hover = compact ? InfoHover::BarTitle : InfoHover::Title;
		const auto font = (compact ? kCompactTitle : kTrackTitle).musicFont(current && _hover == hover);
		const auto sinceTick = (_coverTitleAnimation.animating() && _hover != hover)
			? crl::now() - _titleTickAt
			: 0;
		const auto elapsed = current ? _titleElapsed[compact] + sinceTick : 0;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		p.setFont(font);
		const auto resumeAt = (current && _tab == Tab::Now && _hover != hover
			&& (!p.hasClipping() || p.clipBoundingRect().contains(rect)))
			? &_titleResumeAt[compact] : nullptr;
		if (PlayerText::DrawScrollingLabel(p, rect, title, elapsed, resumeAt)) {
			return;
		}
#endif
		PaintMovingTitle(p, rect, title, font, elapsed, devicePixelRatioF(), _titlePaths[compact]);
	}
	[[nodiscard]] QRect barInfoRect(const Layout &layout) const {
		const auto shown = _coverMorph.animating()
			? 1. - _coverTransition.expanded()
			: _plainAnim.unitValue(_tab == Tab::Now ? 0. : 1.);
		const auto shift = int((layout.barInfo.x() - layout.barCover.x()) * (1. - shown));
		return layout.barInfo.adjusted(-shift, 0, 0, 0);
	}
	// Где под курсором название или исполнитель (по ширине самого текста, не всей строки).
	[[nodiscard]] InfoHover infoAt(QPoint point) const {
		if (showListeningHeader()) return InfoHover::None;
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto layout = computeLayout();
		const auto transition = _coverMorph.animating() && _coverTransition.rect().contains(point);
		using namespace PlayerStyle;
		const auto hitRect = [](QRect line, TextStyle style, const QString &text) {
			line.setWidth(std::min(line.width(), QFontMetrics(style.musicFont()).horizontalAdvance(text)));
			return line;
		};
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		auto hit = RustPlayerView::InfoHit{};
		hit.transition = transition;
		if (!transition) {
			hit.now = (_tab == Tab::Now);
			hit.ultra = layout.ultra;
			hit.compact = layout.compact;
			hit.barInfoHasWidth = (layout.barInfo.width() > 0);
			hit.barCoverWide = (width() >= s(760));
			hit.barCover = layout.barCover.contains(point);
			hit.hasArtist = !_artist.trimmed().isEmpty();
			if (!layout.ultra && !layout.compact && hit.barInfoHasWidth) {
				const auto info = barInfoRect(layout);
				const auto lines = metadataLines(info, true);
				hit.barArtist = hitRect(lines.artist, kCompactArtist, _artist).contains(point);
				hit.barInfo = info.contains(point);
				hit.hasTitle = !_title.trimmed().isEmpty();
			}
			if (!layout.cover.isEmpty()) {
				const auto lines = metadataLines(layout.info, false);
				hit.coverTitle = hitRect(lines.title, kTrackTitle, _title).contains(point);
				hit.coverArtist = hitRect(lines.artist, kTrackArtist, _artist).contains(point);
				hit.cover = layout.cover.contains(point);
			}
		}
		return RustPlayerView::mokagram_player_view_info_hit(hit);
#else
		if (transition) {
			return InfoHover::Cover;
		}
		const auto lines = metadataLines(layout.info, false);
		auto title = lines.title;
		title.setWidth(std::min(title.width(), QFontMetrics(kTrackTitle.musicFont()).horizontalAdvance(_title)));
		const auto artist = hitRect(lines.artist, kTrackArtist, _artist);
		if (_tab != Tab::Now
			&& !layout.ultra
			&& width() >= s(760)
			&& layout.barCover.contains(point)) {
			return InfoHover::BarCover;
		}
		if (!layout.ultra && !layout.compact && layout.barInfo.width() > 0) {
			const auto info = barInfoRect(layout);
			const auto artistRect = hitRect(
				metadataLines(info, true).artist, kCompactArtist, _artist);
			if (artistRect.contains(point) && !_artist.trimmed().isEmpty()) {
				return InfoHover::BarArtist;
			} else if (info.contains(point) && !_title.trimmed().isEmpty()) {
				return InfoHover::BarTitle;
			}
		}
		if (layout.cover.isEmpty()) {
			return InfoHover::None;
		}
		return title.contains(point)
			? InfoHover::Title
			: (artist.contains(point) && !_artist.trimmed().isEmpty())
			? InfoHover::Artist
			: layout.cover.contains(point)
			? InfoHover::Cover
			: InfoHover::None;
#endif
	}

	void resizeEvent(QResizeEvent *e) override {
		const auto s = [](int v) { return style::ConvertScale(v); };
		auto layout = computeLayout();
		if (showListeningHeader()) {
			layout.scrollWidth = std::min(layout.center.width(), s(1160));
		}
		const auto barOrigin = layout.bar.topLeft();
		layoutPlaybackBar(layout);
		layoutClip(layout);
		_collapse->move(layout.collapse);
		_filter->move(width() - layout.collapse.x() - _collapse->width(), layout.collapse.y());
		if (_homeBackOverlay && (!layout.homeBack.isEmpty() || e->size() != e->oldSize())) {
			stopHomeBackExit();
		}
		_homeBack->setGeometry(layout.homeBack);
		_homeBack->setVisible(!layout.homeBack.isEmpty());
		_queueToggle->move(layout.queue - barOrigin);
		_heart->move(layout.heart - barOrigin);
		for (const auto button : { _previous.get(), _play.get(), _next.get(), _queueToggle.get() }) {
			button->setVisible(layout.barShown);
		}
		_shuffle->setVisible(layout.secondaryControls);
		_repeat->setVisible(layout.secondaryControls);
		_seek->setVisible(layout.barShown);
		_heart->setVisible(layout.barShown && _heartOwn);
		_volume->setVisible(layout.volumeVisible);
		if (!layout.compact) {
			_volume->setGeometry(layout.volume.translated(-barOrigin));
		}
		_seek->setGeometry(layout.seek.translated(-barOrigin));
		// The seek bar can restore its own background inside the solid panel.
		// This keeps its animation from invalidating the scrolling feed below.
		const auto inset = s(1);
		_seek->setOpaqueBackground(_tab == Tab::Home && !layout.seek.isEmpty()
			&& PlaybackBarPath(QRectF(layout.bar)).contains(
				QRectF(layout.seek).adjusted(-inset, -inset, inset, inset)));
		_view->setVisible(layout.lyricsVisible);
		_view->setGeometry(layout.lyrics);
		_tabScroll->setVisible(layout.pagesVisible);
		_queuePanelTarget = layout.queuePanel;
		layoutQueuePanel();
		if (!showListeningHeader()) _tabContent->setPadding(QMargins(0, 0, 0, layout.bottomPadding));
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		auto pages = RustPlayerView::PageWidgets{};
		RustPlayerView::mokagram_fullscreen_pages({
			.splitAt = s(800), .maxWidth = s(1320), .sidebarMin = s(260),
			.sidebarMax = s(360), .gap = s(16), .stackAt = s(500),
			.fieldMax = s(760), .buttonMax = s(240), .inset = s(10),
			.horizontalPadding = s(20), .spacing = s(8), .fieldHeight = s(52),
			.rowGap = s(12), .buttonHeight = s(40), .rowStep = s(48),
		}, _tab, ViewRect(layout.center), layout.scrollWidth,
			layout.scrollTop, layout.scrollBottom, pages);
		const auto split = pages.split;
		_tabScroll->setGeometry(ViewRect(pages.page));
		_playlistScroll->setVisible(split);
		if (split) {
			_playlistScroll->setGeometry(ViewRect(pages.sidebar));
			_playlistList->resizeToWidth(pages.sidebar.width);
		}
#else
		const auto split = _tab == Tab::Playlists && layout.scrollWidth >= s(800);
		const auto scrollWidth = split ? std::min(layout.scrollWidth, s(1320)) : layout.scrollWidth;
		const auto left = layout.center.x() + (layout.center.width() - scrollWidth) / 2;
		const auto scrollHeight = std::max(layout.scrollBottom - layout.scrollTop, 0);
		const auto sidebar = split ? std::clamp(scrollWidth / 3, s(260), s(360)) : 0;
		const auto previewOffset = split ? sidebar + s(16) : 0;
		_tabScroll->setGeometry(left + previewOffset, layout.scrollTop, scrollWidth - previewOffset, scrollHeight);
		_playlistScroll->setVisible(split);
		if (split) {
			_playlistScroll->setGeometry(left, layout.scrollTop, sidebar, scrollHeight);
			_playlistList->resizeToWidth(sidebar);
		}
#endif
		if (_playlistSplit != split) {
			_playlistSplit = split;
			if (_tab == Tab::Playlists) scheduleTabRebuild();
		}
		if (_missingLyricsSticker) {
			_missingLyricsSticker->setGeometry(missingLyricsStickerGeometry(layout));
		}
		if (_tabContent->width() != _tabScroll->width()) {
			_tabContent->resizeToWidth(_tabScroll->width());
		}
		centerListeningPage();
		updateHomeArtistBar();

		// Навигация: ряд пилюль сверху по центру.
		{
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			RustPlayerView::Rect items[int(Tab::Count)] = {};
			RustPlayerView::mokagram_player_view_nav_items(
				FullscreenViewMetrics(), ViewRect(layout.nav), layout.verticalNav, items);
			for (auto i = 0; i != int(_nav.size()); ++i) {
				_nav[i]->setCentered(true);
				_nav[i]->setGeometry(ViewRect(items[i]));
			}
#else
			const auto inset = s(4);
			const auto count = int(_nav.size());
			const auto inner = std::max(layout.nav.width() - 2 * inset, 0);
			const auto columns = layout.verticalNav ? 3 : count;
			for (auto i = 0; i != count; ++i) {
				const auto at = navColumn(i, columns);
				const auto left = layout.nav.x() + inset + int(inner * at / columns);
				const auto right = layout.nav.x() + inset + int(inner * (at + 1.) / columns);
				_nav[i]->setCentered(true);
				_nav[i]->setGeometry(left, layout.nav.y() + s(40) * (i / columns), right - left, s(40));
			}
#endif
		}
		{
			const auto left = layout.center.x() + s(10);
			const auto fieldHeight = s(52);
			_searchIndicator->setGeometry(s(18), (fieldHeight - s(20)) / 2, s(20), s(20));
			_searchRetry->setGeometry(left, layout.scrollTop + s(52), s(110), s(32));
			auto font = st::normalFont->f;
			font.setPixelSize(s(15));
			_searchField->setFont(font);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			const auto fieldStyle = u"QLineEdit { background: transparent; color: %1; border: 1px solid transparent; padding: 0 %2px 0 %3px; selection-background-color: %4; }"_q
				.arg(st::windowFg->c.name())
				.arg(s(20))
				.arg(s(50))
				.arg(st::windowActiveTextFg->c.name());
#else
			const auto material = Appearance::UseMaterial3();
			const auto border = material ? u"transparent"_q : st::inputBorderFg->c.name();
			const auto fieldStyle = u"QLineEdit { background: %3; color: %4; border: 1px solid %7; border-radius: %1px; padding: 0 %2px 0 %6px; selection-background-color: %5; } QLineEdit:focus { border: 1px solid %5; }"_q
				.arg(int(MusicControlRadius(fieldHeight / 2)))
				.arg(s(20))
				.arg((material ? st::windowBgOver : st::windowBg)->c.name())
				.arg(st::windowFg->c.name())
				.arg(st::windowActiveTextFg->c.name())
				.arg(s(50))
				.arg(border);
#endif
			if (_searchField->styleSheet() != fieldStyle) {
				_searchField->setStyleSheet(fieldStyle);
			}
			if (!_searchChats) {
				layoutCatalogHeader(layout.center);
			} else {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
				_searchField->setGeometry(ViewRect(pages.field));
				_sourceSwitch->setGeometry(ViewRect(pages.source));
				_chooseSearchChat->setGeometry(ViewRect(pages.choose));
#else
				const auto inner = std::max(layout.center.width() - s(20), 0);
				const auto fieldTop = layout.center.y() + s(8);
				const auto fieldWidth = std::min(inner, s(760));
				_searchField->setGeometry(left + (inner - fieldWidth) / 2, fieldTop, fieldWidth, fieldHeight);
				const auto switchTop = fieldTop + fieldHeight + s(12);
				const auto stacked = layout.center.width() < s(500);
				const auto switchWidth = stacked
					? std::min(inner, s(240))
					: std::min(std::max((inner - s(8)) / 2, 0), s(240));
				const auto groupWidth = stacked ? switchWidth : 2 * switchWidth + s(8);
				const auto groupLeft = left + (inner - groupWidth) / 2;
				_sourceSwitch->setGeometry(groupLeft, switchTop, switchWidth, s(40));
				_chooseSearchChat->setGeometry(
					stacked ? groupLeft : groupLeft + switchWidth + s(8),
					stacked ? switchTop + s(48) : switchTop,
					switchWidth,
					s(40));
#endif
			}
		}

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const RustPlayerView::Size buttons[] = {
			ViewSize(_shuffle->size()), ViewSize(_previous->size()), ViewSize(_play->size()),
			ViewSize(_next->size()), ViewSize(_repeat->size()),
		};
		auto positions = RustPlayerView::Transport{};
		RustPlayerView::mokagram_player_view_transport(
			layout.controlsWidth,
			{ layout.controlsLeft - barOrigin.x(), layout.controlsTop - barOrigin.y() },
			layout.ultra,
			buttons,
			s(PlayerStyle::kSpace2),
			s(PlayerStyle::kSpace16),
			positions);
		if (!layout.ultra) {
			_shuffle->move(ViewPoint(positions.shuffle));
		}
		_previous->move(ViewPoint(positions.previous));
		_play->move(ViewPoint(positions.play));
		_next->move(ViewPoint(positions.next));
		if (!layout.ultra) {
			_repeat->move(ViewPoint(positions.repeat));
		}
#else
		const auto row = { _shuffle, _previous, _play, _next, _repeat };
		auto widths = 0;
		auto count = 0;
		for (const auto button : row) {
			if (layout.ultra && (button == _shuffle || button == _repeat)) continue;
			widths += button->width();
			++count;
		}
		const auto gap = std::clamp((layout.controlsWidth - widths) / (count - 1),
			s(PlayerStyle::kSpace2), s(PlayerStyle::kSpace16));
		const auto top = layout.controlsTop - barOrigin.y();
		auto x = layout.controlsLeft - barOrigin.x()
			+ (layout.controlsWidth - widths - gap * (count - 1)) / 2;
		for (const auto button : row) {
			if (layout.ultra && (button == _shuffle || button == _repeat)) continue;
			button->move(x, top + (_play->height() - button->height()) / 2);
			x += button->width() + gap;
		}
#endif
		for (const auto button : { _collapse.get(), _filter.get(), _queueToggle.get(), _heart.get() }) {
			button->raise();
		}
		RpWidget::resizeEvent(e);
		updateCoverTitleScroll();
		scheduleHomeMoreIfNeeded();
		_coverOverlay->setGeometry(rect());
		if (_tab == Tab::Home) {
			updateAmbientTimer();
		}
		if (e->size() != e->oldSize() && _coverMorph.animating()) {
			if (!prepareCoverTransition(layout)) {
				_coverMorph.stop();
			}
			updateCoverTransition();
		}
	}

	void centerListeningPage() {
		if (!showListeningHeader()) return;
		const auto space = std::max(0, _tabScroll->height() - _tabList->height());
		_tabContent->setPadding(QMargins(0, space / 2, 0, 0));
	}

	void relayout() {
		auto event = QResizeEvent(size(), size());
		resizeEvent(&event);
		update();
	}

	void layoutPlaybackBar(const Layout &layout) {
		const auto previous = _playbackBar->geometry();
		_playbackBar->setGeometry(layout.bar);
		_playbackBar->setVisible(layout.barShown);
		if (_tab != Tab::Home && previous != layout.bar) {
			update(previous.united(layout.bar));
		}
	}

	void setPlaybackBarShown(bool shown) {
		if (_hasPlaybackTrack == shown) {
			return;
		}
		const auto from = _hasPlaybackTrack ? 1. : 0.;
		_hasPlaybackTrack = shown;
		if (_tab == Tab::Now) {
			updateMissingLyricsHint();
			scheduleTabRebuild();
		}
		if (!isVisible()) {
			_barSlide.stop();
		} else {
			_barSlide.start(from, shown ? 1. : 0., kFastSpatial);
		}
		if (!shown && _queuePanelOpen) {
			setQueuePanelOpen(false);
		}
		relayout();
	}

#ifndef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	[[nodiscard]] double navColumn(int index, int columns) const {
		const auto rowStart = index - index % columns;
		const auto rowSize = std::min(columns, int(_nav.size()) - rowStart);
		return index % columns + (columns - rowSize) / 2.;
	}
#endif

	void layoutQueuePanel() {
		const auto &target = _queuePanelTarget;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		auto panel = RustPlayerView::QueuePanel{};
		RustPlayerView::mokagram_player_view_queue_panel(
			FullscreenViewMetrics(),
			{ target.x(), target.y(), target.width(), target.height() },
			width(),
			_queuePanelOpen,
			_queueProgress,
			panel);
		if (!panel.shown) {
			_queuePanel->hide();
			return;
		}
		const auto geometry = ViewRect(panel.geometry);
#else
		if (target.isEmpty() || (!_queuePanelOpen && _queueProgress <= 0.)) {
			_queuePanel->hide();
			return;
		}
		const auto offset = qRound((width() - target.x()) * (1. - _queueProgress));
		const auto geometry = target.translated(offset, 0);
#endif
		const auto resize = (_queuePanel->size() != target.size());
		if (_queuePanel->geometry() != geometry) {
			_queuePanel->setGeometry(geometry);
			_queuePanel->update();
		}
		if (resize) {
			stopQueueAdvance();
			const auto s = [](int v) { return style::ConvertScale(v); };
			using namespace PlayerStyle;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			_queueTabBar->setGeometry(ViewRect(panel.tabs));
			_queueTabs[0]->setGeometry(ViewRect(panel.first));
			_queueTabs[1]->setGeometry(ViewRect(panel.second));
			_queueSearch->resizeToWidth(panel.searchWidth);
			_queueSearch->moveToLeft(panel.tabs.x, panel.searchTop, target.width());
			const auto gap = s(kSpace8);
#else
			const auto tabsTop = s(kSpace12);
			const auto tabsHeight = s(40);
			const auto side = s(kSpace16);
			const auto tabWidth = std::max(target.width() - 2 * side, 0);
			_queueTabBar->setGeometry(side, tabsTop, tabWidth, tabsHeight);
			const auto inset = s(kSpace4);
			const auto inner = std::max(tabWidth - 2 * inset, 0);
			const auto first = inner / 2;
			_queueTabs[0]->setGeometry(inset, 0, first, tabsHeight);
			_queueTabs[1]->setGeometry(inset + first, 0, inner - first, tabsHeight);
			_queueSearch->resizeToWidth(std::max(tabWidth, 1));
			const auto gap = s(kSpace8);
			_queueSearch->moveToLeft(side, tabsTop + tabsHeight + gap, target.width());
#endif
			const auto scrollTop = _queueSearch->y() + _queueSearch->height() + gap;
			_queueScroll->setGeometry(
				gap, scrollTop, std::max(target.width() - 2 * gap, 0),
				std::max(target.height() - scrollTop - s(kSpace12), 0));
			if (_queueContent->width() != _queueScroll->width()) {
				_queueContent->resizeToWidth(_queueScroll->width());
			}
			updateQueueEdgeFade(_queueScroll, _queueEdgeFade);
		}
		if (_queuePanel->isHidden()) {
			_queuePanel->show();
		}
	}

	static void updateQueueEdgeFade(Ui::ScrollArea *scroll, QGraphicsOpacityEffect *effect) {
		const auto height = scroll->viewport()->height();
		const auto depth = std::min(style::ConvertScale(14), height / 2);
		const auto top = scroll->scrollTop();
		const auto above = top > 0;
		const auto below = top < scroll->scrollTopMax();
		effect->setEnabled(depth > 0 && (above || below));
		if (!effect->isEnabled()) return;

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		auto column = QImage(1, height, QImage::Format_ARGB32_Premultiplied);
		if (!column.isNull()) {
			RustPlayerView::mokagram_player_view_scroll_mask(
				reinterpret_cast<std::uint32_t*>(column.bits()), height, depth, above, below);
			effect->setOpacityMask(QBrush(column));
			return;
		}
#endif
		const auto fraction = depth / double(height);
		auto mask = QLinearGradient(0., 0., 0., height);
		mask.setColorAt(0., above ? Qt::transparent : Qt::black);
		mask.setColorAt(fraction, Qt::black);
		mask.setColorAt(1. - fraction, Qt::black);
		mask.setColorAt(1., below ? Qt::transparent : Qt::black);
		effect->setOpacityMask(QBrush(mask));
	}

	void setQueuePanelOpen(bool open, bool automatic = false) {
		if (!automatic) _lyricsOpenedQueue = false;
		if (_queuePanelOpen == open) {
			return;
		}
		const auto from = _queueProgress;
		const auto to = open ? 1. : 0.;
		_queuePanelOpen = open;
		if (!open) {
			stopQueueAdvance();
		}
		_queueToggle->setQueueOpen(open);
		if (open) {
			_queuePanel->raise();
		} else if (const auto focused = QApplication::focusWidget()) {
			if (_queuePanel->isAncestorOf(focused)) {
				_queueToggle->setFocus();
			}
		}
		{
			const auto block = QSignalBlocker(&_queueSlide);
			_queueSlide.stop();
			_queueSlide.setDuration(std::max(120, qRound(360 * std::abs(to - from))));
			_queueSlide.setStartValue(from);
			_queueSlide.setEndValue(to);
			_queueSlide.setCurrentTime(0);
		}
		_queueSlide.start();
		relayout();
		if (open) {
			refreshQueuePanel();
		}
	}

	[[nodiscard]] static bool catalogSourceInline(int width) {
		return width >= style::ConvertScale(680);
	}

	[[nodiscard]] bool showCatalogFilterSkeleton() const {
		return _searchPending && !_searchChats
			&& !_searchFilterAvailable[int(SearchCategory::All)];
	}

	[[nodiscard]] bool catalogFiltersWrap(int width) const {
		return width < style::ConvertScale(480)
			&& (showCatalogFilterSkeleton()
				|| std::ranges::count(_searchFilterAvailable, true) > 3);
	}

	[[nodiscard]] static int catalogFiltersTop(int width) {
		return style::ConvertScale(catalogSourceInline(width) ? 70 : 114);
	}

	[[nodiscard]] int searchHeaderHeight(int width) const {
		if (_searchChats) {
			return style::ConvertScale((width < style::ConvertScale(500)) ? 172 : 124);
		}
		if (!_searchFilterAvailable[int(SearchCategory::All)] && !showCatalogFilterSkeleton()) {
			return style::ConvertScale(catalogSourceInline(width) ? 72 : 120);
		}
		return catalogFiltersTop(width)
			+ style::ConvertScale(catalogFiltersWrap(width) ? 86 : 46);
	}

	void layoutCatalogHeader(const QRect &area) {
		const auto s = [](int value) { return style::ConvertScale(value); };
		const auto inner = std::max(area.width() - s(40), 0);
		const auto inlineSource = catalogSourceInline(area.width());
		const auto sourceWidth = std::min(inner, s(240));
		const auto gap = s(12);
		const auto fieldWidth = inlineSource
			? std::min(inner - sourceWidth - gap, s(760))
			: inner;
		const auto headerWidth = inlineSource ? fieldWidth + gap + sourceWidth : inner;
		const auto left = area.x() + s(20) + (inner - headerWidth) / 2;
		_searchField->setGeometry(left, area.y() + s(8), fieldWidth, s(52));
		_sourceSwitch->setGeometry(
			inlineSource ? left + fieldWidth + gap : left,
			area.y() + s(inlineSource ? 14 : 68),
			sourceWidth,
			s(40));

		const auto skeleton = showCatalogFilterSkeleton();
		if (!_searchFilterAvailable[int(SearchCategory::All)] && !skeleton) {
			return;
		}
		const auto material = Appearance::UseMaterial3();
		const auto light = IsLightMusicTheme();
		const auto selected = !material ? st::windowBgOver->c
			: light ? MusicSelectionColor() : st::activeButtonBg->c;
		const auto selectedHover = !material ? st::windowBgRipple->c
			: light ? anim::color(selected, st::windowFg->c, .06) : st::activeButtonBgOver->c;
		const auto selectedInk = !material ? st::windowActiveTextFg->c
			: light ? st::windowFg->c : st::activeButtonFg->c;
		const auto sheet = u"QPushButton { background: %1; color: %2; border: %7px solid transparent; border-radius: %8px; } "
			u"QPushButton:hover { background: %3; } QPushButton:pressed { background: %4; } "
			u"QPushButton:checked { background: %4; color: %5; } "
			u"QPushButton:checked:hover { background: %6; } "
			u"QPushButton:focus { border-color: %9; } QPushButton:checked:focus { border-color: %5; }"_q
			.arg(st::boxBg->c.name(), st::windowFg->c.name(), st::windowBgOver->c.name(),
				selected.name(), selectedInk.name(), selectedHover.name())
			.arg(s(2))
			.arg(int(MusicControlRadius(s(16))))
			.arg(st::windowActiveTextFg->c.name());
		const auto wrap = catalogFiltersWrap(area.width());
		auto x = left;
		auto y = area.y() + catalogFiltersTop(area.width());
		auto placed = 0;
		for (auto i = 0; i != int(_searchFilters.size()); ++i) {
			if (!_searchFilterAvailable[i] && !skeleton) {
				continue;
			}
			if (wrap && placed == 3) {
				x = left;
				y += s(40);
			}
			const auto chip = _searchFilters[i];
			if (chip->styleSheet() != sheet) {
				chip->setStyleSheet(sheet);
				chip->setFont(st::semiboldFont->f);
			}
			const auto width = st::semiboldFont->width(chip->text()) + s(24);
			chip->setGeometry(x, y, width, s(32));
			x += width + s(6);
			++placed;
		}
	}

	void setCatalogFilterAvailability(std::array<bool, 5> available) {
		if (_searchFilterAvailable != available) {
			_searchFilterAvailable = available;
			if (_tab == Tab::Search && !_searchChats) {
				relayout();
			}
		}
	}

	void resetCatalogFilters() {
		_searchCategory = SearchCategory::All;
		_searchFilters[int(SearchCategory::All)]->setChecked(true);
		setCatalogFilterAvailability({});
	}

	void updateCatalogFilters() {
		auto available = std::array<bool, 5>();
		available[int(SearchCategory::All)] = !_catalogItems.empty();
		for (const auto &item : _catalogItems) {
			const auto category = [&] {
				if (const auto album = std::get_if<Album>(&item)) {
					return (album->releaseKind == ReleaseKind::Unknown)
						? SearchCategory::Playlists
						: SearchCategory::Albums;
				}
				return std::holds_alternative<Track>(item)
					? SearchCategory::Tracks
					: SearchCategory::Artists;
			}();
			available[int(category)] = true;
		}
		setCatalogFilterAvailability(available);
	}

	void openCatalogCollection(Album album) {
		openHomeAlbum(std::move(album));
	}

	void setResultTrackLinks(not_null<Row*> row, QStringView hiddenArtist = {}) {
		row->setTextLinks(
			crl::guard(this, [=](Track track) {
				openHomeTrack(std::move(track));
			}),
			crl::guard(this, [=](const Track &track, const QString &name) {
				openTrackArtist(track, name);
			}),
			hiddenArtist);
	}

	void showArtistProfile(ArtistInfo artist, Track track = {}) {
		openHomeArtist(std::move(artist), std::move(track));
	}

	void openTrackArtist(const Track &track, const QString &name) {
		const auto generation = ++_artistLinkGeneration;
		const auto externalTrack = IsTelegramTrack(track)
			|| track.id.startsWith(u"yt:"_q);
		if (_tab == Tab::Home && homeArtistOpen()
			&& !_homeArtistProfile.id.isEmpty()
			&& name.simplified().compare(
				_homeArtistProfile.name.simplified(), Qt::CaseInsensitive) == 0
			&& track.artistId == _homeArtistProfile.id) {
			return;
		}
		const auto tab = _tab;
		const auto searchGeneration = _searchGen;
		const auto homeGeneration = _homeAlbumGeneration;
		const auto done = crl::guard(this, [=, seed = track](ArtistInfo artist) {
			if (generation != _artistLinkGeneration || tab != _tab
				|| searchGeneration != _searchGen
				|| homeGeneration != _homeAlbumGeneration) {
				return;
			}
			if (artist.id.isEmpty()) {
				if (!externalTrack || seed.id.startsWith(u"yt:"_q)) {
					_controller->showToast(PlaylistText("Профиль «%1» не найден").arg(name));
					return;
				}
				artist = { {}, name, seed.artistArtworkUrl, {} };
			}
			showArtistProfile(std::move(artist), seed);
		});
		if (track.id.startsWith(u"yt:"_q)) {
			if (track.artistId.startsWith(u"yt:"_q)
				&& TrackArtistNames(track).size() == 1) {
				done(ArtistInfo{ track.artistId, name, track.artistArtworkUrl, {} });
			} else {
				ResolveYouTubeMusicArtist(name, done);
			}
		} else {
			ResolveTrackArtist(track, name, done);
		}
	}

	void chooseTrackArtist(const Track &track) {
		const auto names = TrackArtistNames(track);
		if (names.isEmpty()) {
			return;
		} else if (names.size() == 1) {
			openTrackArtist(track, names.front());
			return;
		}
		_trackArtistsMenu = base::make_unique_q<Ui::PopupMenu>(this, st::popupMenuWithIcons);
		for (const auto &name : names) {
			_trackArtistsMenu->addAction(name, [=, seed = track] {
				openTrackArtist(seed, name);
			}, nullptr);
		}
		_trackArtistsMenu->popup(QCursor::pos());
	}

	void addCatalogArtist(const ArtistInfo &artist, MusicTrackList *results = nullptr) {
		const auto featured = (results == nullptr);
		auto play = Fn<void(not_null<Ui::RoundButton*>)>();
		if (featured) {
			play = [=](not_null<Ui::RoundButton*> button) {
				button->setDisabled(true);
				button->setText(rpl::single(PlaylistText("Загрузка…")));
				UserTracks(artist.id, 20, crl::guard(button, [=](std::vector<Track> tracks) {
					if (tracks.empty()) {
						button->setText(rpl::single(PlaylistText("Нет треков")));
						return;
					}
					button->setText(rpl::single(PlaylistText("Слушать")));
					button->setDisabled(false);
					QueueState().results = std::move(tracks);
					PlayFromResults(0);
				}));
			};
		}
		const auto list = featured ? _tabList : results;
		const auto side = style::ConvertScale(BoxParts::kOuterSide);
		list->add(object_ptr<CatalogEntityRow>(
			list,
			artist.name,
			PlaylistText("Исполнитель"),
			QString(),
			artist.avatarUrl,
			CatalogArtwork::Artist,
			crl::guard(this, [=] {
				showArtistProfile(artist);
			}),
			std::move(play)), featured ? QMargins(side, 0, side, style::ConvertScale(kMusicListGap)) : QMargins());
	}

	void fillCatalogResults() {
		const auto mixed = _searchCategory == SearchCategory::All;
		const auto query = _searchField->text().trimmed();
		auto featured = static_cast<const ArtistInfo*>(nullptr);
		if (mixed) {
			featured = std::get_if<ArtistInfo>(&_catalogItems.front());
			if (!featured) {
				for (const auto &item : _catalogItems) {
					const auto artist = std::get_if<ArtistInfo>(&item);
					if (artist && artist->name.trimmed().compare(query, Qt::CaseInsensitive) == 0) {
						featured = artist;
						break;
					}
				}
			}
			if (featured) {
				addCatalogArtist(*featured);
			}
		}

		auto playable = std::make_shared<std::vector<Track>>();
		for (const auto &item : _catalogItems) {
			if (const auto track = std::get_if<Track>(&item)) {
				playable->push_back(*track);
			}
		}
		QueueState().results = *playable;
		auto index = 0;
		if (featured && _catalogItems.size() == 1) {
			return;
		}
		const auto list = AddMusicTrackList(_tabList);
		for (const auto &item : _catalogItems) {
			if (const auto track = std::get_if<Track>(&item)) {
				const auto row = list->add(object_ptr<Row>(
					list, _controller, *track, index, RowMode::Results, playable, index));
				setResultTrackLinks(row);
				++index;
			} else if (const auto album = std::get_if<Album>(&item)) {
				const auto type = [&] {
					switch (album->releaseKind) {
					case ReleaseKind::Single: return PlaylistText("Сингл");
					case ReleaseKind::Ep: return PlaylistText("EP");
					case ReleaseKind::Compilation: return PlaylistText("Сборник");
					case ReleaseKind::Album: return PlaylistText("Альбом");
					case ReleaseKind::Unknown: return PlaylistText("Плейлист");
					}
					return QString();
				}();
				const auto playlist = (album->releaseKind == ReleaseKind::Unknown);
				const auto row = list->add(object_ptr<CatalogEntityRow>(
					list,
					album->title,
					album->artist,
					type,
					album->artworkUrl,
					playlist ? CatalogArtwork::Playlist : CatalogArtwork::Release,
					crl::guard(this, [=, album = *album] { openCatalogCollection(album); })));
				if (!playlist) {
					row->setAlbumBackdrop(*album);
					InstallAlbumContextMenu(row, _controller, *album);
				}
			} else if (const auto artist = std::get_if<ArtistInfo>(&item); artist && artist != featured) {
				addCatalogArtist(*artist, list);
			}
		}
	}

	void runSearch() {
		_searchTimer.stop();
		const auto query = _searchField->text().trimmed();
		const auto generation = ++_searchGen;
		_searchPending = !query.isEmpty() || (_searchChats && _searchChat);
		_searchIndicator->setLoading(_searchPending);
		_searchFailed = false;
		_searchTracks.clear();
		_catalogItems.clear();
		_chatSearch = nullptr;
		_searchStatus.clear();
		const auto finish = [=](bool empty, QString error, size_t appendFrom = 0) {
			_searchPending = false;
			_searchIndicator->setLoading(false);
			_searchFailed = !error.isEmpty();
			_completedQuery = _searchFailed ? QString() : query;
			_searchStatus = !error.isEmpty()
				? error
				: empty
				? (query.isEmpty()
					? PlaylistText("Ничего не найдено")
					: PlaylistText("Ничего не найдено по запросу «%1»").arg(query))
				: QString();
			if (_tab == Tab::Search) {
				if (appendFrom && !_searchFailed && _chatSearchRows) {
					_searchRetry->hide();
					appendChatSearchRows(appendFrom);
				} else {
					rebuildTab();
				}
			}
		};
		if (_tab == Tab::Search) {
			rebuildTab();
			_tabScroll->scrollToY(0);
		}
		if (!_searchPending) {
			return;
		}
		if (!_searchChats) {
			SearchCatalog(query, _searchCategory, crl::guard(this, [=](
					std::vector<CatalogItem> items,
					QString error) {
				if (generation == _searchGen) {
					_catalogItems = std::move(items);
					if (_searchCategory == SearchCategory::All) {
						updateCatalogFilters();
					}
					finish(_catalogItems.empty(), std::move(error));
				}
			}));
		} else if (const auto session = QueueState().session.get()) {
			_chatSearch = std::make_unique<ChatMusicSearch>(
				session,
				crl::guard(this, [=](std::vector<Track> tracks, QString error) {
					if (generation == _searchGen) {
						const auto previous = _searchTracks.size();
						_searchTracks = std::move(tracks);
						finish(_searchTracks.empty(), std::move(error), previous);
					}
				}),
				_searchChat);
			_chatSearch->search(query);
		} else {
			finish(true, PlaylistText("Поиск по чатам недоступен"));
		}
	}

	[[nodiscard]] QRectF expandedCoverRect(const Layout &layout) const {
		const auto scale = 0.94 + 0.06 * _playAnim.value(_isPlaying ? 1. : 0.);
		const auto rect = QRectF(layout.cover);
		const auto size = rect.size() * scale;
		return QRectF(rect.center() - QPointF(size.width(), size.height()) / 2., size);
	}
	[[nodiscard]] double barCoverRadius(const Layout &layout) const {
		return Appearance::UseMaterial3()
			? style::ConvertScale(kBarRadius) - (layout.barCover.y() - layout.bar.y())
			: style::ConvertScale(4);
	}
	bool prepareCoverTransition(const Layout &layout) {
		if (layout.cover.isEmpty() || layout.barCover.isEmpty()) {
			return false;
		}
		const auto scale = 0.94 + 0.06 * _playAnim.value(_isPlaying ? 1. : 0.);
		_coverTransition.prepare(
			QRectF(layout.barCover),
			barCoverRadius(layout),
			expandedCoverRect(layout),
			BoxParts::CardRadius() * scale);
		return true;
	}
	void startCoverTransition(bool expanding) {
		const auto running = _coverMorph.animating();
		_coverExpanding = expanding;
		if (!PlayerMotionEnabled()
			|| (!running && !prepareCoverTransition(computeLayout()))) {
			_coverMorph.stop();
			updateCoverTransition();
			return;
		}
		// Same geometry and progress in both directions; only the target flips.
		_coverMorph.start(expanding ? 0. : 1., expanding ? 1. : 0., kSpatial);
		_coverOverlay->setGeometry(rect());
		if (_coverMorph.animating()) {
			_coverOverlay->show();
			_coverOverlay->raise();
		}
		updateCoverTransition();
	}
	void updateCoverTransition() {
		if (_coverMorph.animating()) {
			_coverTransition.update(_coverMorph.unitValue(_coverExpanding ? 1. : 0.));
			_coverOverlay->update();
		} else {
			_coverOverlay->hide();
			if (!_coverExpanding && _tab == Tab::Now) {
				setTab(Tab::Home);
				_plainAnim.stop();
				updateHomeArtistBar();
				_playbackBar->update();
				if (_tab == Tab::Home && PlayerMotionEnabled()) {
					const auto effect = new QGraphicsOpacityEffect(_tabScroll);
					effect->setOpacity(0.);
					_tabScroll->setGraphicsEffect(effect);
					_homeEntrance.start(0., 1., kEffects);
				}
			}
			updateCoverTitleScroll();
		}
		update();
	}
	void openNowPlayingFromBar() {
		setTab(Tab::Now);
		setHover(InfoHover::None);
		startCoverTransition(true);
	}
	void animateHomeBackExit() {
		if (!_homeBack->isVisible() || anim::Disabled()
			|| PowerSaving::On(PowerSaving::kAnimations)) {
			return;
		}
		const auto image = Ui::GrabWidget(_homeBack);
		if (image.isNull()) {
			return;
		}
		const auto overlay = _homeBackOverlay.emplace(this);
		overlay->setAttribute(Qt::WA_TransparentForMouseEvents);
		overlay->setGeometry(_homeBack->geometry());
		overlay->paintOn([=](QPainter &p) {
			const auto hq = PainterHighQualityEnabler(p);
			const auto progress = _homeBackExit.unitValue(1.);
			const auto center = QRectF(overlay->rect()).center();
			const auto scale = 1. - 0.03 * progress;
			p.setOpacity(1. - progress);
			p.translate(center);
			p.scale(scale, scale);
			p.translate(-center);
			p.drawPixmap(0, 0, image);
		});
		_homeBackExit.start(0., 1., kFastEffects);
		overlay->show();
		overlay->raise();
	}
	void stopHomeBackExit() {
		_homeBackExit.stop();
		_homeBackOverlay.reset();
	}

	[[nodiscard]] bool homeDetailOpen() const {
		return _homeNavigation.detail != RustPlayerView::HomeDetail::Feed;
	}

	[[nodiscard]] bool homeArtistOpen() const {
		return _homeNavigation.detail == RustPlayerView::HomeDetail::Artist;
	}

	[[nodiscard]] bool homeTrackOpen() const {
		return _homeNavigation.detail == RustPlayerView::HomeDetail::Track;
	}

	[[nodiscard]] RustPlayerView::HomeBackTarget homeBackTarget() const {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		return RustPlayerView::mokagram_home_nav_back(_homeNavigation);
#else
		using Target = RustPlayerView::HomeBackTarget;
		return _homeNavigation.returnToArtist ? Target::Artist
			: _homeNavigation.backToSearch ? Target::Search
			: Target::Feed;
#endif
	}

	void closeHomeDetail(bool reset) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		RustPlayerView::mokagram_home_nav_close(_homeNavigation, reset);
#else
		_homeNavigation.detail = RustPlayerView::HomeDetail::Feed;
		if (reset) {
			_homeNavigation.returnToArtist = false;
			_homeNavigation.backToSearch = false;
		}
#endif
	}

	bool openHomeDetail(RustPlayerView::HomeDetail detail) {
		const auto scroll = _tabScroll->scrollTop();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		return RustPlayerView::mokagram_home_nav_open(_homeNavigation, detail, scroll);
#else
		using Detail = RustPlayerView::HomeDetail;
		if (detail == Detail::Feed) {
			return false;
		}
		const auto artist = (detail == Detail::Artist);
		const auto resetArtist = artist && !_homeNavigation.returnToArtist;
		if (resetArtist) {
			_homeNavigation.artistFeedScroll = scroll;
		}
		if (detail == Detail::Album || artist) {
			_homeNavigation.returnToArtist = detail == Detail::Album && homeArtistOpen();
		}
		_homeNavigation.returnScroll = artist ? _homeNavigation.artistFeedScroll : scroll;
		_homeNavigation.detail = detail;
		return resetArtist;
#endif
	}

	void resetHomeNavigation() {
		clearHomeSideGlow();
		_homeSection = 0;
		closeHomeDetail(true);
		++_artistLinkGeneration;
		++_homeAlbumGeneration;
	}
	struct NavigationPage {
		Tab tab;
		int scroll = 0;
		int homeSection = 0;
		bool homeBackToSearch = false;
		int searchReturnScroll = 0;
		QString playlist;
		std::variant<std::monostate, Track, Album, std::pair<ArtistInfo, Track>> detail;
	};

	[[nodiscard]] NavigationPage navigationPage() const {
		auto page = NavigationPage{
			_tab, _tabScroll->scrollTop(), _homeSection,
			_homeNavigation.backToSearch, _searchReturnScroll, _openedPlaylist, {},
		};
		if (_tab == Tab::Home && homeDetailOpen()) {
			if (homeArtistOpen()) {
				page.detail = std::pair(_homeArtistProfile, _homeArtistSeed);
			} else if (homeTrackOpen() && !_homeAlbumTracks.empty()) {
				page.detail = _homeAlbumTracks.front();
			} else {
				page.detail = _homeAlbum;
			}
		}
		return page;
	}

	void rememberNavigation() {
		if (_restoringNavigation) return;
		_navigationBack.push_back(navigationPage());
		_navigationForward.clear();
		if (_navigationBack.size() > 64) {
			_navigationBack.erase(_navigationBack.begin());
		}
	}

	void stepNavigation(bool back) {
		auto &from = back ? _navigationBack : _navigationForward;
		auto &to = back ? _navigationForward : _navigationBack;
		if (from.empty()) return;
		to.push_back(navigationPage());
		auto page = std::move(from.back());
		from.pop_back();

		_restoringNavigation = true;
		setTab(page.tab);
		if (page.tab == Tab::Home) {
			resetHomeNavigation();
			_homeSection = page.homeSection;
			_homeNavigation.backToSearch = page.homeBackToSearch;
			_searchReturnScroll = page.searchReturnScroll;
			if (auto track = std::get_if<Track>(&page.detail)) {
				openHomeTrack(std::move(*track));
			} else if (auto album = std::get_if<Album>(&page.detail)) {
				openHomeAlbum(std::move(*album));
			} else if (auto artist = std::get_if<std::pair<ArtistInfo, Track>>(&page.detail)) {
				openHomeArtist(std::move(artist->first), std::move(artist->second));
			} else {
				relayout();
				rebuildTab();
			}
		} else if (page.tab == Tab::Playlists && _openedPlaylist != page.playlist) {
			_openedPlaylist = std::move(page.playlist);
			rebuildTab();
		}
		_tabScroll->scrollToY(page.scroll);
		_restoringNavigation = false;
	}

	void setTab(Tab tab, bool record = true) {
		// Mokagram: changing focus can synchronously navigate while rows are removed.
		if (_closing || tab == Tab::Count) return;
		if (_rebuildingTab || _switchingTab) {
			_pendingTab = std::make_pair(tab, record);
			if (!_navigationQueued) {
				_navigationQueued = true;
				crl::on_main(this, [=] {
					_navigationQueued = false;
					if (const auto next = std::exchange(_pendingTab, std::nullopt)) {
						setTab(next->first, next->second);
					}
				});
			}
			return;
		}
		_pendingTab.reset();
		_switchingTab = true;
		const auto switchingGuard = gsl::finally([&] { _switchingTab = false; });
		const auto coverMoving = _coverMorph.animating();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		auto transition = RustPlayerView::TabTransition();
		RustPlayerView::mokagram_player_tab_transition(
			_tab, tab, coverMoving, PlayerMotionEnabled(), transition);
#else
		const auto transition = RustPlayerView::TabTransition{
			.direction = (int(tab) > int(_tab)) ? 1 : -1,
			.reverseCover = coverMoving && tab == Tab::Now,
			.cancelCover = coverMoving && tab != Tab::Now,
			.changeTab = _tab != tab,
			.animate = _tab != tab && _tab != Tab::Now
				&& tab != Tab::Now && PlayerMotionEnabled(),
			.syncLibrary = tab == Tab::Library,
			.syncPlaylists = tab == Tab::Playlists,
		};
#endif
		if (transition.reverseCover) {
			startCoverTransition(true);
			return;
		}
		if (transition.cancelCover) {
			// Other navigation still takes effect synchronously for its callers.
			_coverMorph.stop();
			_coverOverlay->hide();
		}
		if (!transition.changeTab) {
			if (transition.syncLibrary) {
				syncLibrary();
			}
			return;
		}
		if (record) rememberNavigation();
		_stickerHintMenu.hide();
		stopHomeBackExit();
		const auto oldLayout = computeLayout();
		const auto transitionTop = oldLayout.center.isEmpty()
			? oldLayout.lyrics.y()
			: oldLayout.center.y();
		const auto transitionArea = QRect(
			0,
			transitionTop,
			width(),
			std::max(oldLayout.contentBottom - transitionTop, 0));
		auto was = transition.animate && isVisible() && !transitionArea.isEmpty()
			? Ui::GrabWidget(this, transitionArea)
			: QPixmap();
		clearTabTransition();
		_homeEntrance.stop();
		_tabScroll->setGraphicsEffect(nullptr);
		_plainAnim.start(_tab == Tab::Now ? 0. : 1., tab == Tab::Now ? 0. : 1., kEffects);
		const auto navFrom = double(int(_tab));
		_tab = tab;
		if (tab != Tab::Now && _clipLoading) {
			cancelClipDownload();
		}
		syncMissingLyricsQueue();
		updatePlaybackBarColors();
		_backdropDirty = true;
		updateAmbientTimer();
		if (oldLayout.verticalNav) {
			_navSlide.stop();
		} else {
			_navSlide.start(navFrom, double(int(tab)), kFastSpatial);
		}
		update(computeLayout().nav);
		resetHomeNavigation();
		for (auto i = 0; i != int(_nav.size()); ++i) {
			_nav[i]->setActive(i == int(tab));
		}
		if (transition.syncLibrary) {
			syncLibrary();
		} else if (transition.syncPlaylists) {
			syncPlaylists();
		}
		rebuildTab();
		auto event = QResizeEvent(size(), size());
		resizeEvent(&event);
		refresh();
		if (transition.animate && !was.isNull()) {
			_tabTransitionWas = std::move(was);
			_tabTransitionNow = Ui::GrabWidget(this, transitionArea);
			if (!_tabTransitionNow.isNull()) {
				_tabTransitionDirection = transition.direction;
				_tabTransition->setGeometry(transitionArea);
				_tabTransition->show();
				_tabTransition->raise();
				_queuePanel->raise();
				_tabTransitionSlide.start(0., 1., kFastSpatial);
				_tabTransitionFade.start(0., 1., kSlowEffects);
			}
		}
	}
	void clearTabTransition() {
		_tabTransitionSlide.stop();
		_tabTransitionFade.stop();
		_tabTransition->hide();
		_tabTransitionWas = QPixmap();
		_tabTransitionNow = QPixmap();
	}
	void updateTabTransition() {
		if (_tabTransitionSlide.animating() || _tabTransitionFade.animating()) {
			_tabTransition->update();
		} else {
			clearTabTransition();
		}
	}
	void syncLibrary() {
		if (!Account::IsLoggedIn()
			|| _librarySyncLoading
			|| (_librarySyncSucceeded
				&& crl::now() - _librarySyncSucceeded < 15 * 1000)) {
			return;
		}
		_librarySyncLoading = true;
		Account::SyncLikes(crl::guard(this, [=](int, int, QString error) {
			_librarySyncLoading = false;
			if (error.isEmpty()) {
				_librarySyncSucceeded = crl::now();
			} else if (_tab == Tab::Library) {
				_controller->showToast(error);
			}
		}));
	}
	void syncPlaylists() {
		if (!Account::IsLoggedIn()
			|| _playlistsSyncLoading
			|| (_playlistsSyncSucceeded
				&& crl::now() - _playlistsSyncSucceeded < 15 * 1000)) {
			return;
		}
		_playlistsSyncLoading = true;
		Account::SyncPlaylists(crl::guard(this, [=](int, int, QString error) {
			_playlistsSyncLoading = false;
			if (error.isEmpty() && Account::IsLoggedIn()) {
				_playlistsSyncSucceeded = crl::now();
			} else if (!Account::IsLoggedIn()) {
				_playlistsSyncSucceeded = 0;
			} else if (_tab == Tab::Playlists) {
				_controller->showToast(error);
			}
			if (_tab == Tab::Playlists) {
				scheduleTabRebuild();
			}
		}));
	}
	void loadHomeAlbums(int page) {
		if (page < 0 || page >= int(_homePages.size())) {
			return;
		}
		auto artist = QString();
		for (const auto &track : _homePages[page].tracks) {
			const auto candidate = track.artist.trimmed();
			if (!candidate.isEmpty() && _homeArtists.insert(candidate.toCaseFolded()).second) {
				artist = candidate;
				break;
			}
		}
		if (artist.isEmpty()) {
			return;
		}
		_homePages[page].artist = artist;
		SearchAlbums(artist, 12, crl::guard(this, [=](std::vector<Album> albums, QString error) {
			if (page >= int(_homePages.size())) {
				return;
			}
			for (auto &album : albums) {
				if (!album.id.isEmpty() && _homeAlbumIds.insert(album.id).second) {
					_homePages[page].albums.push_back(std::move(album));
				}
			}
			if (_tab == Tab::Home && !_homeSection && !homeDetailOpen()) {
				rebuildTab();
			}
		}));
	}

	void resetHomeDiscover() {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		RustPlayerView::mokagram_home_discover_reset(_homeDiscover);
#else
		_homeDiscover = { _homeDiscover.generation + 1, 0, false };
#endif
	}

	[[nodiscard]] RustPlayerView::HomeDiscoverReply homeDiscoverReply(
			uint64 generation,
			RustPlayerView::HomeDiscoverSource source,
			bool incomingError,
			bool hasResults) {
		const auto currentError = !_homeSoundCloudError.isEmpty();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		auto result = RustPlayerView::HomeDiscoverReply{};
		RustPlayerView::mokagram_home_discover_reply(
			_homeDiscover, generation, source, incomingError,
			currentError, hasResults, result);
		return result;
#else
		const auto bit = std::uint8_t(source);
		if (generation != _homeDiscover.generation || !(_homeDiscover.pending & bit)) {
			return {};
		}
		_homeDiscover.pending &= ~bit;
		_homeDiscover.loaded = !_homeDiscover.pending;
		const auto storeError = incomingError
			&& (source == RustPlayerView::HomeDiscoverSource::Playlists || !currentError);
		return { true, storeError, _homeDiscover.loaded,
			_homeDiscover.loaded && !hasResults && !currentError && !storeError };
#endif
	}

	void loadHomeSoundCloudSections() {
		using Source = RustPlayerView::HomeDiscoverSource;
		const auto feedOpen = !_homeSection && !homeDetailOpen();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (!RustPlayerView::mokagram_home_discover_begin(_homeDiscover, feedOpen)) {
			return;
		}
#else
		if (_homeDiscover.pending || _homeDiscover.loaded || !feedOpen) {
			return;
		}
		++_homeDiscover.generation;
		_homeDiscover.pending = std::uint8_t(Source::Playlists) | std::uint8_t(Source::Trending);
#endif
		_homeSoundCloudError.clear();
		const auto generation = _homeDiscover.generation;
		const auto finished = [=](RustPlayerView::HomeDiscoverReply reply) {
			if (reply.showEmptyError) {
				_homeSoundCloudError = QString::fromUtf8(Mokagram::Lang::Tr(
					"SoundCloud не вернул подборки для этого аккаунта."));
			}
			if (reply.finished && _tab == Tab::Home && !_homeSection && !homeDetailOpen()) {
				rebuildTab();
			}
		};
		LoadDiscoverPlaylists(crl::guard(this, [=](
				std::vector<Album> albums,
				QString error) {
			auto weekly = std::optional<Album>();
			auto daily = std::optional<Album>();
			for (auto &album : albums) {
				const auto title = album.title.simplified().toCaseFolded();
				if (title == u"weekly wave"_q) {
					weekly = std::move(album);
				} else if (title == u"daily drops"_q) {
					daily = std::move(album);
				}
			}
			const auto hasResults = !_homeTrending.empty()
				|| !(weekly ? weekly->id : _homeWeeklyWave.id).isEmpty()
				|| !(daily ? daily->id : _homeDailyDrops.id).isEmpty();
			const auto reply = homeDiscoverReply(
				generation, Source::Playlists, !error.isEmpty(), hasResults);
			if (!reply.accepted) return;
			if (reply.storeError) _homeSoundCloudError = std::move(error);
			if (weekly) _homeWeeklyWave = std::move(*weekly);
			if (daily) _homeDailyDrops = std::move(*daily);
			finished(reply);
		}));
		LoadTrending(24, crl::guard(this, [=](
				std::vector<Track> tracks,
				QString error) {
			const auto hasResults = !tracks.empty()
				|| !_homeWeeklyWave.id.isEmpty() || !_homeDailyDrops.id.isEmpty();
			const auto reply = homeDiscoverReply(
				generation, Source::Trending, !error.isEmpty(), hasResults);
			if (!reply.accepted) return;
			if (reply.storeError) _homeSoundCloudError = std::move(error);
			_homeTrending = std::move(tracks);
			finished(reply);
		}));
	}

	[[nodiscard]] QColor homeArtistBannerColor() {
		return (_tab == Tab::Home && homeArtistOpen() && _homeAlbumHeader)
			? _homeAlbumHeader->artistBannerColor()
			: QColor();
	}

	[[nodiscard]] QColor homeDetailAccent() {
		const auto bannerColor = homeArtistBannerColor();
		return bannerColor.isValid()
			? bannerColor
			: ((_tab == Tab::Home && homeDetailOpen()) ? _homeAccent : QColor());
	}

	[[nodiscard]] NavColors navColors() {
		if (!Appearance::UseMaterial3()) {
			return { st::windowBg->c, st::windowActiveTextFg->c };
		}
		if (_tab == Tab::Now && !_clipVideoId.isEmpty()) {
			return { QColor(0x24, 0x24, 0x26), QColor(0x64, 0x64, 0x67) };
		}
		const auto plainTrack = st::windowBgOver->c;
		const auto light = IsLightMusicTheme();
		const auto plainSelected = light
			? MusicSelectionColor()
			: st::windowActiveTextFg->c;
		const auto detail = homeDetailAccent();
		// Follow the composited backdrop while artwork and Canvas fade.
		const auto backdrop = _backdropRaster.isNull()
			? MusicBackdropBase()
			: _backdropRaster.pixelColor(_backdropRaster.rect().center());
		const auto accent = detail.isValid() ? detail : backdrop;
		const auto selected = detail.isValid()
			? detail
			: anim::color(backdrop, st::windowFg->c, .32);
		const auto plain = detail.isValid() ? 0. : _plainAnim.unitValue(_tab == Tab::Now ? 0. : 1.);
		return {
			anim::color(TintedNavTrack(accent), plainTrack, plain),
			light ? plainSelected : anim::color(selected, plainSelected, plain),
		};
	}

	[[nodiscard]] QColor headerControlBackground() {
		if (!Appearance::UseMaterial3()) {
			return st::windowBg->c;
		}
		const auto accent = homeDetailAccent();
		return accent.isValid() ? TintedNavTrack(accent) : st::windowBgOver->c;
	}

	[[nodiscard]] QColor homeSideGlowColor() const {
		if (!_homeSideGlowFade.animating()) {
			return _homeSideGlow;
		}
		auto from = _homeSideGlowFrom;
		auto to = _homeSideGlow;
		if (!from.alpha()) {
			from = to;
			from.setAlpha(0);
		} else if (!to.alpha()) {
			to = from;
			to.setAlpha(0);
		}
		return anim::color(from, to, _homeSideGlowFade.value(1.));
	}

	void repaintHomeSideGlow() {
		const auto side = HomeSideGlowWidth(width(), _tabScroll->geometry());
		update(QRect(0, 0, side, height()));
		update(QRect(width() - side, 0, side, height()));
	}

	void setHomeSideGlow(QColor accent) {
		const auto target = accent.isValid() ? accent : QColor(Qt::transparent);
		if (_homeSideGlow == target) {
			return;
		}
		_homeSideGlowFrom = homeSideGlowColor();
		_homeSideGlow = target;
		_homeSideGlowFade.stop();
		if (isVisible() && PlayerMotionEnabled()
			&& HomeSideGlowWidth(width(), _tabScroll->geometry())
				> style::ConvertScale(kHomeSideGlowMin)
			&& Mokagram::Settings::Bool(u"player.cover_colors"_q)
			&& Mokagram::Settings::Bool(u"player.dynamic_background"_q)) {
			_homeSideGlowFade.start(
				[=] { repaintHomeSideGlow(); },
				0., 1., 250, anim::easeOutCubic);
		}
		updateAmbientTimer();
	}

	void clearHomeSideGlow() {
		_homeSideGlowFade.stop();
		_homeSideGlow = Qt::transparent;
	}

	void loadHomeAccent(const QString &url, int generation) {
		_homeAccent = QColor();
		update();
		LoadImage(ArtUrl(url, u"t500x500"_q), crl::guard(this, [=](QImage image) {
			if (generation != _homeAlbumGeneration
				|| (homeArtistOpen() && _homeAlbum.artworkUrl != url)) {
				return;
			}
			_homeAccent = ComputeAccent(image);
			setHomeSideGlow(_homeAccent);
			_queuePanel->update();
			update();
		}));
	}

	void mergeHomeArtistAlbum(Album album) {
		const auto nativeYouTube = _homeArtistProfile.id.startsWith(u"yt:"_q);
		const auto key = [](const QString &title) {
			return title.normalized(QString::NormalizationForm_C).simplified().toCaseFolded();
		};
		const auto titleKey = key(album.title);
		const auto i = std::ranges::find_if(_homeArtistAlbums, [&](const Album &other) {
			return other.id == album.id || (other.releaseKind == album.releaseKind
				&& key(other.title) == titleKey
				&& (!other.releaseYear || !album.releaseYear
					|| other.releaseYear == album.releaseYear));
		});
		if (i == _homeArtistAlbums.end()) {
			_homeArtistAlbums.push_back(std::move(album));
		} else if (i->id.startsWith(u"yt:"_q) != nativeYouTube
			&& album.id.startsWith(u"yt:"_q) == nativeYouTube) {
			*i = std::move(album);
		}
	}

	void loadHomeArtistYouTube(int generation) {
		if (!homeArtistOpen() || _homeArtistProfile.name.isEmpty()) {
			return;
		}
		const auto nativeYouTube = _homeArtistProfile.id.startsWith(u"yt:"_q);
		_homeArtistYouTubeDeferred = !nativeYouTube
			&& Settings::Bool(u"player.hide_youtube_fallback"_q);
		if (_homeArtistYouTubeDeferred || _homeArtistYouTubeLoading) {
			return;
		}
		_homeArtistYouTubeLoading = true;
		const auto load = crl::guard(this, [=](ArtistInfo artist) {
			if (generation != _homeAlbumGeneration || !homeArtistOpen()) return;
			if (artist.id.isEmpty()) {
				_homeArtistYouTubeLoading = false;
				return;
			}
			if (!nativeYouTube) {
				LoadYouTubeMusicArtistInfo(artist.id, crl::guard(this, [=](ArtistInfo info) {
					if (generation != _homeAlbumGeneration || !homeArtistOpen()) return;
					_homeArtistProfile.videos = std::move(info.videos);
					if (_tab == Tab::Home && !_homeArtistProfile.videos.empty()) scheduleTabRebuild();
				}));
			}
			LoadYouTubeMusicArtistCatalog(artist.id, crl::guard(this, [=](
					std::vector<Track> tracks, std::vector<Album> albums, QString error) {
				if (generation != _homeAlbumGeneration || !homeArtistOpen()) return;
				_homeArtistYouTubeLoading = false;
				if (nativeYouTube) {
					_homeArtistTracks = std::move(tracks);
					if (_homeArtistSeed.id.isEmpty() && !_homeArtistTracks.empty()) {
						loadHomeSimilar(_homeArtistTracks.front(), generation);
					}
				} else {
					_homeArtistYouTubeTracks = std::move(tracks);
				}
				for (auto &album : albums) {
					mergeHomeArtistAlbum(std::move(album));
				}
				if (_tab == Tab::Home) {
					if (!error.isEmpty()) _controller->showToast(error);
					scheduleTabRebuild();
				}
			}));
		});
		if (nativeYouTube) {
			load(_homeArtistProfile);
		} else {
			ResolveYouTubeMusicArtist(_homeArtistProfile.name, load);
		}
	}

	void loadHomeArtist(
			const QString &name,
			const QString &artistId,
			const QString &trackId,
			const QString &albumId,
			int generation) {
		_homeArtistAlbums.clear();
		_homeArtistTracks.clear();
		_homeArtistYouTubeTracks.clear();
		_homeArtistYouTubeDeferred = false;
		_homeArtistYouTubeLoading = false;
		if (homeArtistOpen()) {
			loadHomeArtistYouTube(generation);
		}
		if (artistId.startsWith(u"yt:"_q) || albumId.startsWith(u"yt:"_q)) {
			return;
		}
		if (homeArtistOpen() && !_homeArtistSeed.id.isEmpty()) {
			_homeArtistTracks.push_back(_homeArtistSeed);
		}
		const auto artistPage = homeArtistOpen();
		const auto searchAlbums = [=] {
			if (name.isEmpty()) return;
			SearchAlbums(name, 50, crl::guard(this, [=](std::vector<Album> albums, QString) {
				if (generation != _homeAlbumGeneration) {
					return;
				}
				const auto artist = name.simplified().toCaseFolded();
				for (auto &album : albums) {
					const auto matchesId = !artistId.isEmpty() && artistId != u"0"_q
						&& artistId == album.artistId;
					const auto matchesName = album.artist.simplified().toCaseFolded() == artist;
					if ((!matchesId && !matchesName) || album.id == albumId) {
						continue;
					}
					mergeHomeArtistAlbum(std::move(album));
				}
				if (_tab == Tab::Home && homeDetailOpen()) {
					rebuildTab();
				}
			}));
		};
		if (artistPage && !artistId.isEmpty()) {
			LoadArtistAlbums(artistId, crl::guard(this, [=](std::vector<Album> albums) {
				if (generation != _homeAlbumGeneration) {
					return;
				}
				for (auto &album : albums) {
					mergeHomeArtistAlbum(std::move(album));
				}
				if (_tab == Tab::Home && !_homeArtistAlbums.empty()) rebuildTab();
				searchAlbums();
			}));
		} else {
			searchAlbums();
		}
		if (!artistId.isEmpty()) {
			UserTracks(artistId, artistPage ? 0 : 12, crl::guard(this, [=](std::vector<Track> tracks) {
				if (generation != _homeAlbumGeneration) {
					return;
				}
				if (!homeArtistOpen()) {
					std::erase_if(tracks, [&](const Track &other) {
						return other.id == trackId;
					});
				}
				const auto hasPlayable = std::ranges::any_of(tracks, CanPlayTrack);
				if (homeArtistOpen()) {
					if (!hasPlayable && !_homeArtistSeed.id.isEmpty()
						&& std::ranges::none_of(tracks, [&](const Track &track) {
							return track.id == _homeArtistSeed.id;
						})) {
						tracks.push_back(_homeArtistSeed);
					}
					std::stable_sort(tracks.begin(), tracks.end(), [](const Track &a, const Track &b) {
						return a.playbackCount > b.playbackCount;
					});
				}
				_homeArtistTracks = std::move(tracks);
				if (homeArtistOpen() && !_homeArtistTracks.empty()) {
					if (_homeArtistSeed.id.isEmpty()) loadHomeSimilar(_homeArtistTracks.front(), generation);
					for (auto i = 0; i < std::min(2, int(_homeArtistTracks.size())); ++i) {
						loadArtistCollections(_homeArtistTracks[i], generation);
					}
				}
				if (_tab == Tab::Home && homeDetailOpen()) {
					rebuildTab();
				}
			}), homeArtistOpen());
		}
	}

	// Похожее по звучанию: жанр и слова из названия трека, а не его автор.
	void loadHomeSimilar(const Track &seed, int generation) {
		_homeSimilarTracks.clear();
		_homeSimilarLoading = true;
		auto avoid = std::vector<Track>();
		avoid.push_back(seed);
		for (const auto &track : _homeAlbumTracks) {
			avoid.push_back(track);
		}
		for (const auto &track : _homeArtistTracks) {
			avoid.push_back(track);
		}
		for (const auto &track : _homeArtistYouTubeTracks) {
			avoid.push_back(track);
		}
		BuildSimilar(seed, avoid, 24, crl::guard(this, [=](std::vector<Track> tracks, QString) {
			if (generation != _homeAlbumGeneration) {
				return;
			}
			_homeSimilarLoading = false;
			_homeSimilarTracks = std::move(tracks);
			if (_tab == Tab::Home && homeDetailOpen()) rebuildTab();
		}));
	}

	void updateHomeArtistBar() {
		const auto home = (_tab == Tab::Home);
		const auto artist = home && homeArtistOpen() && _homeAlbumHeader;
		const auto s = [](int value) { return style::ConvertScale(value); };
		const auto height = s(56);
		const auto scrollTop = _tabScroll->scrollTop();
		const auto remaining = artist ? _homeAlbumHeader->height() - scrollTop : 2 * height;
		const auto ratio = std::clamp((2 * height - remaining) / double(height), 0., 1.);
		const auto opacity = ratio * ratio * (3. - 2. * ratio);
		if (artist) {
			_homeAlbumHeader->setArtistIdentityOpacity(1. - opacity);
		}
		const auto viewport = _tabScroll->viewport();
		const auto barHeight = (opacity > 0.) ? height + s(kMusicListGap) : 0;
		_homeArtistBar->setVisible(barHeight > 0);
		if (barHeight > 0) {
			_homeArtistBar->setGeometry(QRect(
				viewport->mapTo(this, QPoint()), QSize(viewport->width(), barHeight)));
			_homeArtistBarOpacity->setOpacity(opacity);
			_homeArtistBar->raise();
			_homeArtistBar->update();
		}
		updateTabScrollFade(home && scrollTop > 0 ? qRound(barHeight * opacity) : -1);
	}

	void updateTabScrollFade(int top) {
		const auto viewport = _tabScroll->viewport();
		const auto size = viewport->size();
		const auto libraryEdgeDepth = (_tab == Tab::Library)
			? std::clamp(
				_tabScroll->scrollTopMax() - _tabScroll->scrollTop(),
				0,
				std::min(style::ConvertScale(14), size.height() / 2))
			: 0;
		const auto depth = style::ConvertScale(28);
		const auto feather = style::ConvertScale(16);
		const auto bar = (_tab == Tab::Home && _hasPlaybackTrack)
			? _playbackBar->geometry().translated(-viewport->mapTo(this, QPoint()))
			: QRect();
		const auto fadeBounds = bar.marginsAdded(QMargins(feather, feather, feather, feather));
		const auto bottom = (bar.width() > 0
			&& _tabScroll->scrollTop() < _tabScroll->scrollTopMax()
			&& fadeBounds.intersects(viewport->rect()))
			? fadeBounds
			: QRect();
		const auto enabled = !size.isEmpty()
			&& (top >= 0 || !bottom.isEmpty() || libraryEdgeDepth > 0);
		// On the solid Home feed, cover only the area around the floating bar.
		// An opacity effect on the viewport rerenders the whole feed on scroll.
		const auto background = st::boxBg->c;
		const auto homeOverlay = enabled && _tab == Tab::Home && !homeDetailOpen()
			&& top < 0 && !_plainAnim.animating() && !bottom.isEmpty()
			&& background.alpha() == 255;
		_tabScrollFade->setEnabled(enabled && !homeOverlay);
		if (!homeOverlay) {
			_homeBarFade->hide();
		}
		if (!enabled) return;

		const auto ink = homeOverlay ? background : QColor(Qt::black);
		const auto key = std::tuple(size, top, bottom, depth, feather, libraryEdgeDepth,
			homeOverlay, ink);
		if (_tabScrollFadeKey == key) {
			_homeBarFade->setVisible(homeOverlay);
			return;
		}
		_tabScrollFadeKey = key;
		if (libraryEdgeDepth > 0) {
			auto edge = QLinearGradient(0., size.height() - libraryEdgeDepth, 0., size.height());
			edge.setColorAt(0., Qt::black);
			edge.setColorAt(1., Qt::transparent);
			_tabScrollFade->setOpacityMask(QBrush(edge));
			return;
		}
		auto topFade = QLinearGradient(0., top, 0., top + depth);
		topFade.setColorAt(0., Qt::transparent);
		topFade.setColorAt(1., Qt::black);
		if (bottom.isEmpty()) {
			_tabScrollFade->setOpacityMask(QBrush(topFade));
			return;
		}

		auto cutout = QImage(bottom.size(), QImage::Format_ARGB32_Premultiplied);
		cutout.fill(Qt::transparent);
		{
			auto p = QPainter(&cutout);
			auto hq = PainterHighQualityEnabler(p);
			p.setCompositionMode(QPainter::CompositionMode_Source);
			const auto capsule = QRectF(bar.translated(-bottom.topLeft()));
			const auto radius = PlaybackBarRadius();
			const auto smoothing = PlaybackCornerSmoothing();
			const auto layers = 16;
			for (auto i = 1; i <= layers; ++i) {
				const auto ratio = i / double(layers);
				const auto spread = feather * (1. - ratio);
				const auto alpha = ratio * ratio * (3. - 2. * ratio);
				auto color = ink;
				color.setAlpha(qRound(255. * alpha));
				p.fillPath(
					Ui::SquirclePath(capsule.adjusted(-spread, -spread, spread, spread),
						radius + spread, smoothing),
					color);
			}
		}
		if (homeOverlay) {
			_homeBarFadeImage = std::move(cutout);
			_homeBarFade->setGeometry(bottom);
			_homeBarFade->raise();
			_homeBarFade->show();
			_homeBarFade->update();
			return;
		}
		auto mask = QImage(size, QImage::Format_ARGB32_Premultiplied);
		{
			auto p = QPainter(&mask);
			p.setCompositionMode(QPainter::CompositionMode_Source);
			p.fillRect(mask.rect(), top >= 0 ? QBrush(topFade) : QBrush(Qt::black));
			p.setCompositionMode(QPainter::CompositionMode_DestinationOut);
			p.drawImage(bottom.topLeft(), cutout);
		}
		_tabScrollFade->setOpacityMask(QBrush(mask));
	}

	void beginHomeDetail() {
		rememberNavigation();
		const auto fromSearch = (_tab == Tab::Search);
		if (fromSearch) {
			_searchReturnScroll = _tabScroll->scrollTop();
		}
		setTab(Tab::Home, false);
		if (fromSearch) {
			_homeNavigation.backToSearch = true;
		}
	}

	void loadArtistCollections(const Track &track, int generation) {
		if (!track.id.toULongLong() || _artistLookups.size() >= 4
			|| !_artistLookups.insert(track.id).second) return;
		const auto merge = crl::guard(this, [=](std::vector<Album> albums, bool playlists) {
			if (generation != _homeAlbumGeneration || !homeArtistOpen()) return;
			auto &items = playlists ? _artistPlaylists : _artistAppearances;
			const auto before = items.size();
			for (auto &album : albums) {
				if (!playlists && (album.artist.isEmpty()
					|| album.artistId == _homeArtistProfile.id
					|| !album.artist.compare(_homeArtistProfile.name, Qt::CaseInsensitive))) continue;
				if (std::ranges::find(items, album.id, &Album::id) == items.end()) {
					items.push_back(std::move(album));
				}
			}
			if (items.size() != before && _tab == Tab::Home) scheduleTabRebuild();
		});
		TrackAlbums(track.id, [=](std::vector<Album> albums) { merge(std::move(albums), false); });
		TrackPlaylists(track.id, [=](std::vector<Album> albums) { merge(std::move(albums), true); });
	}

	void openHomeArtist(ArtistInfo artist, Track track) {
		beginHomeDetail();
		if (openHomeDetail(RustPlayerView::HomeDetail::Artist)) {
			_homeArtistLikesOpen = false;
			_homeArtistTracksExpanded = false;
			_discographyFilter = DiscographyFilter::All;
			_discographyExpanded = false;
			*_discographyOffset = 0;
		}
		_homeArtistSeed = track;
		_homeArtistProfile = artist;
		_artistAppearances.clear();
		_artistPlaylists.clear();
		_artistMatches.clear();
		_artistLookups.clear();
		_artistLinks.clear();
		const auto generation = ++_homeAlbumGeneration;
		_homeArtistBannerUrl = artist.bannerUrl;
		const auto art = artist.avatarUrl.isEmpty() ? track.artworkUrl : artist.avatarUrl;
		_homeAlbum = { {}, artist.name, {}, art, 0 };
		_homeAlbumTracks.clear();
		_homeAlbumNote.clear();
		_homeAlbumLoading = false;
		loadHomeAccent(art, generation);
		const auto updateArtist = crl::guard(this, [=](ArtistInfo info) {
			if (generation != _homeAlbumGeneration || !homeArtistOpen()) {
				return;
			}
			if (info.id.isEmpty()) {
				return;
			}
			if (!info.avatarUrl.isEmpty() && _homeAlbum.artworkUrl != info.avatarUrl) {
				_homeAlbum.artworkUrl = info.avatarUrl;
				loadHomeAccent(info.avatarUrl, generation);
			}
			if (!info.avatarUrl.isEmpty()) {
				_homeArtistProfile.avatarUrl = info.avatarUrl;
			}
			_homeArtistProfile.bannerUrl = info.bannerUrl;
			_homeArtistProfile.description = info.description;
			_homeArtistProfile.permalink = info.permalink;
			_homeArtistProfile.subscribers = info.subscribers;
			_homeArtistProfile.verified = info.verified;
			if (!info.videos.empty()) _homeArtistProfile.videos = std::move(info.videos);
			_homeArtistBannerUrl = info.bannerUrl;
			if (_tab == Tab::Home) {
				rebuildTab();
			}
		});
		if (artist.id.startsWith(u"yt:"_q)) {
			LoadYouTubeMusicArtistInfo(artist.id, updateArtist);
		} else if (!artist.id.isEmpty()) {
			LoadArtistInfo(artist.id, updateArtist, true);
			LoadArtistLinks(artist.id, crl::guard(this, [=](QStringList links) {
				if (generation != _homeAlbumGeneration || !homeArtistOpen()) return;
				_artistLinks = std::move(links);
				if (!_artistLinks.empty() && _tab == Tab::Home) scheduleTabRebuild();
			}));
		}
		if (!artist.name.trimmed().isEmpty()) {
			SearchLimited(artist.name, 50, crl::guard(this, [=](std::vector<Track> tracks) {
				if (generation != _homeAlbumGeneration || !homeArtistOpen()) return;
				const auto credit = QRegularExpression(
					u"(?<![\\p{L}\\p{N}])"_q + QRegularExpression::escape(artist.name)
						+ u"(?![\\p{L}\\p{N}])"_q, QRegularExpression::CaseInsensitiveOption);
				auto guests = 0;
				for (auto &item : tracks) {
					const auto credited = credit.match(item.artist).hasMatch();
					if (!credited && !credit.match(item.title).hasMatch()) continue;
					if (credited && item.artistId != artist.id && guests++ < 2) {
						loadArtistCollections(item, generation);
					}
					_artistMatches.push_back(std::move(item));
				}
				if (artist.id.isEmpty()) {
					for (const auto &item : _artistMatches) {
						if (TrackArtistNames(item).contains(artist.name, Qt::CaseInsensitive)) {
							_homeArtistTracks.push_back(item);
						}
					}
					if (!_homeArtistTracks.empty() && track.id.isEmpty()) {
						loadHomeSimilar(_homeArtistTracks.front(), generation);
					}
				}
				if (_tab == Tab::Home) scheduleTabRebuild();
			}));
		}
		loadHomeArtist(artist.name, artist.id, {}, {}, generation);
		if (track.id.isEmpty()) {
			_homeSimilarTracks.clear();
			_homeSimilarLoading = false;
		} else {
			loadHomeSimilar(track, generation);
		}
		syncLibrary();
		syncPlaylists();
		relayout();
		rebuildTab();
		_tabScroll->scrollToY(0);
	}

	void openHomeTrack(Track track) {
		beginHomeDetail();
		openHomeDetail(RustPlayerView::HomeDetail::Track);
		const auto generation = ++_homeAlbumGeneration;
		loadHomeAccent(track.artworkUrl, generation);
		loadHomeArtist(track.artist, track.artistId, track.id, {}, generation);
		loadHomeSimilar(track, generation);
		_homeAlbum = { {}, track.title, track.artist, track.artworkUrl, 1 };
		_homeAlbumTracks = { std::move(track) };
		_homeAlbumLoading = false;
		_homeAlbumNote.clear();
		relayout();
		rebuildTab();
		_tabScroll->scrollToY(0);
	}

	void openHomeAlbum(Album album) {
		beginHomeDetail();
		openHomeDetail(RustPlayerView::HomeDetail::Album);
		relayout();
		_homeAlbum = album;
		RecordRecentAlbum(album);
		loadHomeAlbum();
		_tabScroll->scrollToY(0);
	}

	void loadHomeAlbum() {
		_homeAlbumTracks.clear();
		_homeReleaseArtistAvatar.clear();
		_homeAlbumLoading = true;
		_homeAlbumNote = QString::fromUtf8(Mokagram::Lang::Tr("Загружаю альбом…"));
		const auto generation = ++_homeAlbumGeneration;
		loadHomeAccent(_homeAlbum.artworkUrl, generation);
		loadHomeArtist(_homeAlbum.artist, _homeAlbum.artistId, {}, _homeAlbum.id, generation);
		rebuildTab();
		AlbumTracks(_homeAlbum.id, crl::guard(this, [=](std::vector<Track> tracks, QString error) {
			if (generation != _homeAlbumGeneration) {
				return;
			}
			_homeAlbumLoading = false;
			for (auto &track : tracks) {
				if (track.artworkUrl.isEmpty()) track.artworkUrl = _homeAlbum.artworkUrl;
			}
			_homeAlbumTracks = std::move(tracks);
			const auto artist = std::ranges::find_if(_homeAlbumTracks, [&](const Track &track) {
				return !track.artistArtworkUrl.isEmpty()
					&& (!_homeAlbum.artistId.isEmpty()
						? _homeAlbum.artistId == track.artistId
						: _homeAlbum.artist.trimmed().compare(
							track.artist.trimmed(), Qt::CaseInsensitive) == 0);
			});
			if (artist != _homeAlbumTracks.end()) {
				_homeReleaseArtistAvatar = artist->artistArtworkUrl;
			} else if (_homeAlbum.artistId.startsWith(u"yt:"_q)) {
				LoadYouTubeMusicArtistInfo(_homeAlbum.artistId, crl::guard(this, [=](ArtistInfo info) {
					if (generation != _homeAlbumGeneration || info.avatarUrl.isEmpty()) return;
					_homeReleaseArtistAvatar = std::move(info.avatarUrl);
					if (_tab == Tab::Home && homeDetailOpen()) scheduleTabRebuild();
				}));
			}
			if (!_homeAlbumTracks.empty() && !_homeAlbumTracks.front().artistId.isEmpty()) {
				const auto artistId = _homeAlbumTracks.front().artistId;
				if (_homeAlbum.artistId.isEmpty()) {
					_homeAlbum.artistId = artistId;
				}
				const auto updateRelated = crl::guard(this, [=](std::vector<Track> related) {
					if (generation != _homeAlbumGeneration) {
						return;
					}
					std::erase_if(related, [&](const Track &track) {
						return std::any_of(_homeAlbumTracks.begin(), _homeAlbumTracks.end(),
							[&](const Track &albumTrack) { return albumTrack.id == track.id; });
					});
					_homeArtistTracks = std::move(related);
					if (_tab == Tab::Home && homeDetailOpen()) rebuildTab();
				});
				if (artistId.startsWith(u"yt:"_q)) {
					LoadYouTubeMusicArtistCatalog(artistId, crl::guard(this, [=](
							std::vector<Track> related, std::vector<Album> albums, QString) {
						if (generation != _homeAlbumGeneration) return;
						for (auto &album : albums) {
							if (album.id != _homeAlbum.id) {
								mergeHomeArtistAlbum(std::move(album));
							}
						}
						updateRelated(std::move(related));
					}));
				} else {
					UserTracks(artistId, 12, updateRelated);
				}
			}
			_homeAlbumNote = !error.isEmpty() ? error : _homeAlbumTracks.empty()
				? QString::fromUtf8(Mokagram::Lang::Tr("В альбоме нет доступных треков"))
				: QString();
			if (_tab == Tab::Home && homeDetailOpen()) {
				rebuildTab();
			}
		}));
	}

	[[nodiscard]] bool advanceHomePagination(bool begin) {
		const auto view = RustPlayerView::HomePaginationViewport{
			.height = _tabScroll->height(),
			.scrollTop = _tabScroll->scrollTop(),
			.scrollMax = _tabScroll->scrollTopMax(),
			.prefetchDistance = style::ConvertScale(240),
			.feedOpen = _tab == Tab::Home && !_homeSection && !homeDetailOpen(),
			.hasPages = !_homePages.empty(),
			.waitingToRetry = _homeMoreRetryTimer.isActive(),
		};
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		return RustPlayerView::mokagram_home_paginate(_homePagination, view, begin);
#else
		if (begin) {
			_homePagination.queued = false;
		}
		if (_homePagination.queued || _homePagination.loading
			|| view.waitingToRetry || !view.hasPages || !view.feedOpen
			|| view.height <= 0 || view.scrollMax - view.scrollTop > view.prefetchDistance) {
			return false;
		}
		_homePagination.queued = !begin;
		_homePagination.loading = begin;
		return true;
#endif
	}

	void scheduleHomeMoreIfNeeded() {
		if (advanceHomePagination(false)) {
			crl::on_main(this, [=] {
				if (advanceHomePagination(true)) {
					loadMoreHome();
				}
			});
		}
	}

	void loadMoreHome() {
		auto context = StreamContext();
		context.avoidPreviousArtists = false;
		for (const auto &page : _homePages) {
			context.avoid.insert(context.avoid.end(), page.tracks.begin(), page.tracks.end());
		}
		if (!context.avoid.empty()) {
			context.current = context.avoid.back();
		}
		BuildStream(std::move(context), 12, crl::guard(this, [=](std::vector<Track> tracks, QString note) {
			const auto hasTracks = !tracks.empty();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			const auto retry = RustPlayerView::mokagram_home_page_loaded(
				_homePagination, hasTracks);
#else
			_homePagination.loading = false;
			_homePagination.failures = hasTracks ? 0
				: std::min(_homePagination.failures + 1, 6);
			const auto retry = hasTracks ? 0 : (1000 << _homePagination.failures);
#endif
			if (retry) {
				_homeMoreRetryTimer.start(retry);
			} else {
				_homePages.push_back({ std::move(tracks), {}, {} });
				loadHomeAlbums(int(_homePages.size()) - 1);
			}
			if (_tab == Tab::Home && !_homeSection && !homeDetailOpen()) {
				rebuildTab();
			}
		}));
	}

	void addHomeDiscography() {
		if (_homeArtistAlbums.empty()) return;

		const auto s = [](int value) { return style::ConvertScale(value); };
		const auto hideYoutube = !_homeArtistProfile.id.startsWith(u"yt:"_q)
			&& Settings::Bool(u"player.hide_youtube_fallback"_q);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto kind = [](ReleaseKind release) {
			using Kind = RustPlayerView::HomeReleaseKind;
			switch (release) {
			case ReleaseKind::Album: return Kind::Album;
			case ReleaseKind::Single: return Kind::Single;
			case ReleaseKind::Ep: return Kind::Ep;
			case ReleaseKind::Compilation: return Kind::Compilation;
			case ReleaseKind::Unknown: return Kind::Other;
			}
			Unexpected("Release kind.");
		};
		auto items = std::vector<RustPlayerView::HomeRelease>();
		items.reserve(_homeArtistAlbums.size());
		for (const auto &release : _homeArtistAlbums) {
			items.push_back({ kind(release.releaseKind), release.id.startsWith(u"yt:"_q) });
		}
		auto indices = std::vector<size_t>(items.size());
		const auto count = RustPlayerView::mokagram_home_select_releases(
			items.data(), items.size(), _discographyFilter, hideYoutube, indices.data());
		auto releases = std::vector<Album>();
		releases.reserve(count);
		for (auto i = size_t(0); i != count; ++i) {
			releases.push_back(_homeArtistAlbums[indices[i]]);
		}
#else
		auto releases = _homeArtistAlbums;
		std::erase_if(releases, [&](const Album &release) {
			if (hideYoutube && release.id.startsWith(u"yt:"_q)) {
				return true;
			}
			switch (_discographyFilter) {
			case DiscographyFilter::All: return false;
			case DiscographyFilter::Albums:
				return release.releaseKind != ReleaseKind::Album
					&& release.releaseKind != ReleaseKind::Compilation;
			case DiscographyFilter::SinglesAndEps:
				return release.releaseKind != ReleaseKind::Single
					&& release.releaseKind != ReleaseKind::Ep;
			}
			Unexpected("Discography filter.");
		});
#endif
		constexpr auto kPreviewCount = size_t(6);
		const auto generation = _homeAlbumGeneration;
		auto toggle = Fn<void()>();
		if (releases.size() > kPreviewCount) {
			toggle = [=] {
				crl::on_main(this, [=] {
					if (_tab == Tab::Home && generation == _homeAlbumGeneration) {
						_discographyExpanded = !_discographyExpanded;
						rebuildTab();
					}
				});
			};
		}
		_tabList->add(object_ptr<HomeDiscographyBar>(
			_tabList,
			_discographyFilter,
			_discographyExpanded,
			[=](DiscographyFilter filter) {
				if (_discographyFilter == filter) return;
				crl::on_main(this, [=] {
					if (_tab == Tab::Home && generation == _homeAlbumGeneration) {
						_discographyFilter = filter;
						_discographyExpanded = false;
						*_discographyOffset = 0;
						rebuildTab();
					}
				});
			},
			std::move(toggle)), QMargins(s(14), s(20), s(14), s(8)));
		if (releases.empty()) {
			_tabList->add(object_ptr<Ui::FlatLabel>(
				_tabList, PlaylistText("В этой категории нет релизов"), st::boxLabel),
				QMargins(s(14), s(8), s(14), s(8)));
			return;
		}

		if (!_discographyExpanded && releases.size() > kPreviewCount) {
			releases.resize(kPreviewCount);
		}
		_tabList->add(object_ptr<HomeMixedGrid>(
			_tabList, _controller, std::vector<Track>(), releases,
			crl::guard(this, [=](Album album) { openHomeAlbum(std::move(album)); }),
			nullptr, _discographyExpanded, _discographyOffset));
	}

	[[nodiscard]] QString followedArtistsKey() const {
		return u"music.followed.%1"_q.arg(_controller->session().uniqueId());
	}

	[[nodiscard]] QJsonObject followedArtists() const {
		return QJsonDocument::fromJson(Settings::String(followedArtistsKey()).toUtf8()).object();
	}

	void addLatestArtistRelease() {
		const auto hideYouTube = !_homeArtistProfile.id.startsWith(u"yt:"_q)
			&& Settings::Bool(u"player.hide_youtube_fallback"_q);
		auto date = QString();
		auto latest = Album();
		for (const auto &album : _homeArtistAlbums) {
			if (hideYouTube && album.id.startsWith(u"yt:"_q)) continue;
			const auto when = album.releaseDate.isEmpty() && album.releaseYear
				? QString::number(album.releaseYear) : album.releaseDate;
			if (when > date) {
				date = when;
				latest = album;
			}
		}
		auto single = Track();
		if (date.isEmpty()) {
			for (const auto &track : _homeArtistTracks) {
				if (track.artistId == _homeArtistProfile.id && track.createdAt > single.createdAt) {
					single = track;
				}
			}
			if (single.id.isEmpty()) return;
			date = QDateTime::fromSecsSinceEpoch(single.createdAt).toUTC()
				.date().toString(Qt::ISODate);
		}
		const auto album = single.id.isEmpty();
		const auto kind = album ? HomeReleaseKindText(latest.releaseKind) : PlaylistText("Трек");
		const auto released = HomeReleaseDateText(date);
		const auto side = style::ConvertScale(BoxParts::kOuterSide);
		_tabList->add(object_ptr<HomeShelfHeader>(_tabList, PlaylistText("Последний релиз")));
		_tabList->add(object_ptr<HomeArtistSummaryCard>(_tabList,
			album ? latest.artworkUrl : single.artworkUrl,
			released.isEmpty() ? kind : kind + u" · "_q + released,
			album ? latest.title : single.title, PlaylistText("Открыть релиз"),
			crl::guard(this, [=] {
				if (album) openHomeAlbum(latest);
				else openHomeTrack(single);
			})),
			QMargins(side, 0, side, style::ConvertScale(8)));
	}

	void addArtistHighlights(const std::vector<Track> &popular) {
		const auto &artist = _homeArtistProfile;
		const auto heading = [&](const char *title) {
			_tabList->add(object_ptr<HomeShelfHeader>(_tabList, PlaylistText(title)));
		};
		const auto albums = [&](const char *title, const std::vector<Album> &items) {
			if (items.empty()) return;
			heading(title);
			_tabList->add(object_ptr<HomeMixedGrid>(_tabList, _controller,
				std::vector<Track>(), items, crl::guard(this, [=](Album album) {
					openHomeAlbum(std::move(album));
				}), nullptr, false, std::make_shared<int>(0)));
		};
		const auto songs = [&](const char *title, const std::vector<Track> &items, bool videos = false) {
			if (items.empty()) return;
			heading(title);
			_tabList->add(object_ptr<HomeMixedGrid>(_tabList, _controller, items,
				std::vector<Album>(), nullptr, crl::guard(this, [=](Track track) {
					if (videos) QDesktopServices::openUrl(QUrl(track.permalink));
					else openHomeTrack(std::move(track));
				}), false, std::make_shared<int>(0), std::vector<Track>(), nullptr, !videos));
		};

		static const auto remix = QRegularExpression(
			u"\\b(remix|rmx|cover|ремикс|кавер)\\b"_q,
			QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption);
		static const auto collab = QRegularExpression(
			u"\\b(feat|ft|featuring|при уч[а-я]*)\\b|\\s[&×]\\s"_q,
			QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption);
		auto featured = std::vector<Track>();
		auto remixes = std::vector<Track>();
		auto seen = std::set<QString>();
		auto genres = QStringList();
		const auto collect = [&](const Track &track, bool own) {
			if (!seen.insert(track.id).second) return;
			if (own && genres.size() < 5 && !track.genre.trimmed().isEmpty()
				&& !genres.contains(track.genre, Qt::CaseInsensitive)) genres << track.genre;
			const auto text = track.artist + u" "_q + track.title;
			if (remix.match(track.title).hasMatch()) {
				remixes.push_back(track);
			} else if (collab.match(text).hasMatch() || TrackArtistNames(track).size() > 1) {
				featured.push_back(track);
			}
		};
		for (const auto &track : popular) collect(track, true);
		for (const auto &track : _artistMatches) collect(track, false);
		songs("С участием артиста", featured);
		albums("На альбомах других исполнителей", _artistAppearances);
		if (artist.id.startsWith(u"yt:"_q) || !Settings::Bool(u"player.hide_youtube_fallback"_q)) {
			songs("Клипы", artist.videos, true);
		}
		albums("Плейлисты с исполнителем", _artistPlaylists);
		songs("Ремиксы и каверы", remixes);

		const auto side = style::ConvertScale(BoxParts::kOuterSide);
		const auto margins = QMargins(side, 0, side, style::ConvertScale(8));
		const auto photo = artist.bannerUrl.isEmpty() ? artist.avatarUrl : artist.bannerUrl;
		if (photo.isEmpty() && genres.empty() && artist.description.isEmpty()
			&& artist.permalink.isEmpty() && _artistLinks.empty()) return;
		heading("Об исполнителе");
		if (!photo.isEmpty()) {
			_tabList->add(object_ptr<HomeArtistSummaryCard>(_tabList, photo,
				genres.empty() ? PlaylistText("Фото") : genres.join(u" · "_q),
				artist.name, PlaylistText("Открыть"), crl::guard(this, [=] {
					const auto generation = _homeAlbumGeneration;
					LoadImage(photo, crl::guard(this, [=](QImage image) {
						if (generation != _homeAlbumGeneration || _tab != Tab::Home || image.isNull()) return;
						const auto source = QRect(mapFromGlobal(QCursor::pos()), QSize(style::ConvertScale(1), style::ConvertScale(1)));
						Ui::CreateChild<HomeCoverPreview>(this, std::move(image), source);
					}));
				})), margins);
		}
		auto paragraphs = QStringList();
		if (photo.isEmpty() && !genres.empty()) paragraphs << genres.join(u" · "_q);
		if (!artist.description.isEmpty()) paragraphs << artist.description;
		if (!artist.permalink.isEmpty()) paragraphs << artist.permalink;
		for (const auto &link : _artistLinks) {
			if (!artist.description.contains(link) && link != artist.permalink) paragraphs << link;
		}
		if (!paragraphs.empty()) {
			const auto bio = _tabList->add(object_ptr<Ui::FlatLabel>(_tabList, st::boxLabel), margins);
			bio->setSelectable(true);
			bio->setMarkedText(TextUtilities::ParseEntities(paragraphs.join(u"\n\n"_q), TextParseLinks));
		}
	}

	void setupArtistActions(HomeAlbumHeader *header, const std::vector<Track> &tracks) {
		const auto profile = _homeArtistProfile;
		auto stats = QStringList();
		if (!profile.subscribers.isEmpty()) {
			stats << (profile.id.startsWith(u"yt:"_q) ? profile.subscribers
				: PlaylistText("Подписчиков: %1").arg(QLocale().toString(profile.subscribers.toLongLong())));
		}
		auto plays = qint64(0);
		for (const auto &track : tracks) {
			if (track.artistId == profile.id) plays += track.playbackCount;
		}
		if (plays > 0) stats << PlaylistText("Прослушиваний: %1").arg(QLocale().toString(plays));
		header->setArtistDetails(stats.join(u" · "_q), profile.verified);
		const auto link = ArtistLink(profile);
		const auto controller = _controller;
		const auto name = profile.name;
		header->setArtistShare([=] {
			const auto player = QPointer<FullscreenPlayer>(this);
			Window::ShowChooseRecipientBox(controller, [=](not_null<Data::Thread*> thread) {
				const auto opened = controller->content()->shareUrl(thread, link, name);
				if (opened && player) player->close();
				return opened;
			});
		});
	}

	[[nodiscard]] QString searchHistoryKey(bool chats) const {
		return (chats ? u"music.search.chats.%1"_q : u"music.search.catalog.%1"_q)
			.arg(_controller->session().uniqueId());
	}

	[[nodiscard]] QStringList recentSearches() const {
		const auto json = Settings::String(searchHistoryKey(_searchChats)).toUtf8();
		auto result = QStringList();
		for (const auto &value : QJsonDocument::fromJson(json).array()) {
			if (value.isString() && !value.toString().isEmpty()) result.push_back(value.toString());
			if (result.size() == 5) break;
		}
		return result;
	}

	void rememberSearch(QString query) {
		query = query.trimmed();
		if (query.isEmpty()) return;
		auto list = recentSearches();
		if (!list.empty() && list.front() == query) return;
		list.removeIf([&](const QString &old) { return !old.compare(query, Qt::CaseInsensitive); });
		list.prepend(query);
		Settings::SetString(searchHistoryKey(_searchChats), QString::fromUtf8(
			QJsonDocument(QJsonArray::fromStringList(list.mid(0, 5))).toJson(QJsonDocument::Compact)));
	}

	void startSuggestedSearch(const QString &query) {
		rememberSearch(query);
		_searchField->setText(query);
		_searchField->setFocus();
		runSearch();
	}

	void setSearchChat(PeerData *peer) {
		_searchChat = peer ? peer->id : PeerId();
		_searchField->setPlaceholderText(peer
			? PlaylistText("Чат: %1").arg(peer->name())
			: PlaylistText("Поиск по чатам"));
		const auto action = PlaylistText(peer ? "Все чаты" : "Выбрать чат");
		_chooseSearchChat->setText(rpl::single(action));
		_chooseSearchChat->setToolTip(action);
		runSearch();
	}

	void addSearchSuggestions() {
		using Item = SearchSuggestionRow::Item;
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto side = s(BoxParts::kOuterSide);
		const auto margins = QMargins(side, 0, side, s(12));
		const auto addQuery = [&](const QString &query) -> Item {
			return { query, [=] { startSuggestedSearch(query); } };
		};
		const auto recent = recentSearches();
		if (!recent.empty()) {
			_tabList->add(object_ptr<HomeShelfHeader>(_tabList, PlaylistText("Недавние запросы"), [=] {
				Settings::Reset(searchHistoryKey(_searchChats));
				scheduleTabRebuild();
			}, PlaylistText("Очистить")));
			auto chips = std::vector<Item>();
			for (const auto &query : recent) chips.push_back(addQuery(query));
			_tabList->add(object_ptr<SearchSuggestionRow>(_tabList, std::move(chips), false), margins);
		}
		if (_searchChats) {
			addSuggestedChats();
			return;
		}

		const auto stickerWidth = s(172);
		const auto stickerHeight = stickerWidth * StickerHint::kVideoHeight / StickerHint::kVideoWidth;
		const auto area = _tabList->add(object_ptr<Ui::FixedHeightWidget>(_tabList, stickerHeight),
			QMargins(0, s(32), 0, s(8)));
		const auto hint = Ui::CreateChild<StickerHint>(area, &_controller->session(),
			[=](QPoint global) { _stickerHintMenu.show(this, this, _controller, global, kSearchHintStickerKey); },
			StickerHint::Mode::Fullscreen);
		area->widthValue() | rpl::on_next([=](int w) {
			const auto sw = std::min(w, stickerWidth);
			hint->setGeometry((w - sw) / 2, 0, sw, sw * StickerHint::kVideoHeight / StickerHint::kVideoWidth);
		}, hint->lifetime());
		hint->show();
		const auto track = PlayingTrack();
		if (!track.id.isEmpty() && !track.artist.trimmed().isEmpty()) {
			const auto artist = track.artist.trimmed();
			_tabList->add(object_ptr<SearchSuggestionRow>(_tabList, std::vector<Item>{
				{ PlaylistText("Ещё от %1").arg(artist), [=] { startSuggestedSearch(artist); }, _cover },
			}, true), margins);
		}
	}

	void addSuggestedChats() {
		using Item = SearchSuggestionRow::Item;
		const auto side = style::ConvertScale(BoxParts::kOuterSide);
		const auto margins = QMargins(side, 0, side, style::ConvertScale(12));
		_tabList->add(object_ptr<HomeShelfHeader>(_tabList, PlaylistText("Чаты с музыкой")));
		if (!_recentChatLookup) {
			_recentChatLookup = std::make_unique<ChatMusicSearch>(&_controller->session(),
				crl::guard(this, [=](std::vector<Track> tracks, QString error) {
					_recentChatStatus = !error.isEmpty() ? error : PlaylistText("Недавних треков в чатах нет");
					_recentChatFailed = !error.isEmpty();
					_recentMusicChats.clear();
					for (const auto &track : tracks) {
						const auto &messages = QueueState().messages;
						const auto it = messages.find(track.id);
						if (it == messages.end() || ranges::contains(_recentMusicChats, it->second.peer)) continue;
						_recentMusicChats.push_back(it->second.peer);
						if (_recentMusicChats.size() == 5) break;
					}
					if (_tab == Tab::Search && _searchChats && !_searchChat
						&& _searchField->text().trimmed().isEmpty()) scheduleTabRebuild();
				}));
			_recentChatLookup->search(QString());
		}
		auto chips = std::vector<Item>();
		for (const auto id : _recentMusicChats) {
			const auto peer = _controller->session().data().peerLoaded(id);
			if (peer) chips.push_back({ peer->name(), [=] { setSearchChat(peer); }, {}, peer });
		}
		if (chips.empty()) {
			_tabList->add(object_ptr<Ui::FlatLabel>(_tabList,
				_recentChatStatus.isEmpty() ? PlaylistText("Ищу…") : _recentChatStatus, st::boxLabel), margins);
		}
		if (_recentChatFailed) chips.push_back({ PlaylistText("Повторить"), [=] {
			_recentChatLookup.reset();
			_recentChatStatus.clear();
			_recentChatFailed = false;
			scheduleTabRebuild();
		} });
		if (!chips.empty()) _tabList->add(object_ptr<SearchSuggestionRow>(_tabList, std::move(chips), false), margins);
	}

	void scheduleTabRebuild() {
		if (_tabRebuildPending) {
			return;
		}
		_tabRebuildPending = true;
		crl::on_main(this, [=] {
			if (std::exchange(_tabRebuildPending, false) && !_closing) {
				rebuildTab();
			}
		});
	}

	static void updateArtworkRange(Ui::ScrollArea *scroll, Ui::RpWidget *content) {
		if (scroll->isVisible()) {
			const auto top = scroll->scrollTop();
			const auto margin = style::ConvertScale(kArtworkViewportMargin);
			content->setVisibleTopBottom(top - margin, top + scroll->viewport()->height() + margin);
		}
	}

	void appendChatSearchRows(size_t from) {
		for (auto i = from; i < _searchTracks.size(); ++i) {
			const auto &track = _searchTracks[i];
			const auto index = CanPlayTrack(track) ? int(_chatSearchPlayable->size()) : -1;
			if (index >= 0) {
				_chatSearchPlayable->push_back(track);
			}
			const auto row = _chatSearchRows->add(object_ptr<Row>(
				_chatSearchRows, _controller, track, int(i), RowMode::Results,
				_chatSearchPlayable, index));
			setResultTrackLinks(row);
			if (!_rebuildingTab && row->isEnabled()) {
				_searchResultWidgets.push_back(row);
			}
		}
		QueueState().results = *_chatSearchPlayable;
		if (_chatSearch && _chatSearch->hasMore()) {
			if (!_chatSearchMore) {
				_chatSearchMore = _tabList->add(object_ptr<Ui::RoundButton>(
					_tabList, rpl::single(PlaylistText("Показать ещё")), st::defaultLightButton));
				_chatSearchMore->setClickedCallback([=] {
					if (_chatSearch && _chatSearch->hasMore()) {
						_chatSearchMore->setDisabled(true);
						_chatSearch->searchMore();
					}
				});
			}
			_chatSearchMore->setDisabled(false);
		} else {
			delete std::exchange(_chatSearchMore, nullptr);
		}
		if (!_rebuildingTab) {
			updateArtworkRange(_tabScroll, _tabContent);
		}
	}

	void loadWaveMascots() {
		if (_waveRequested) return;
		_waveRequested = true;
		_controller->session().api().request(MTPmessages_GetStickerSet(
			MTP_inputStickerSetShortName(MTP_string(u"mokoru"_q)), MTP_int(0)
		)).done(crl::guard(this, [this](const MTPmessages_StickerSet &set) {
			set.match([&](const MTPDmessages_stickerSet &pack) {
				auto docs = std::vector<DocumentData*>();
				for (const auto &raw : pack.vdocuments().v) {
					const auto doc = _controller->session().data().processDocument(raw);
					if (doc->sticker()) docs.push_back(doc);
					if (docs.size() == 5) break;
				}
				_waveMascots = std::move(docs);
			}, [](const auto &) {});
		})).fail(crl::guard(this, [this] { _waveRequested = false; })).send();
	}

	void scheduleHomeRecentRefresh() {
		if (!_homeRecentSection || _homeRecentRefreshPending) {
			return;
		}
		_homeRecentRefreshPending = true;
		Ui::PostponeCall(this, [=] {
			_homeRecentRefreshPending = false;
			if (!_closing && !_tabRebuildPending && _homeRecentSection) {
				const auto keep = _tabScroll->scrollTop();
				_rebuildingTab = true;
				refreshHomeRecentSection();
				_tabScroll->scrollToY(keep);
				_rebuildingTab = false;
				scheduleHomeMoreIfNeeded();
			}
		});
	}

	void refreshHomeRecentSection() {
		const auto section = _homeRecentSection;
		section->clear();
		const auto recent = RecentItems();
		if (recent.empty()) {
			section->resizeToWidth(_tabList->width());
			return;
		}
		section->add(object_ptr<HomeShelfHeader>(section, PlaylistText("Недавно")));
		section->add(object_ptr<HomeRecentGrid>(section, _controller, recent,
			crl::guard(this, [=](Album album) { openHomeAlbum(std::move(album)); }),
			crl::guard(this, [=](Track track) { openHomeTrack(std::move(track)); })));
		section->resizeToWidth(_tabList->width());
	}

	void rebuildTab() {
		if (_closing) return;
		if (_rebuildingTab) {
			scheduleTabRebuild();
			return;
		}
		_tabRebuildPending = false;
		_rebuildingTab = true;
		const auto rebuildingGuard = gsl::finally([&] { _rebuildingTab = false; });
		const auto keep = (_rebuiltTab == _tab) ? _tabScroll->scrollTop() : 0;
		_rebuiltTab = _tab;
		_libraryToolbar->toggle(_tab == Tab::Library, anim::type::instant);
		_searchResultWidgets.clear();
		_chatSearchRows = nullptr;
		_chatSearchMore = nullptr;
		_chatSearchPlayable.reset();
		_homeRecentSection = nullptr;
		const auto keepSidebar = _playlistScroll->scrollTop();
		_playlistList->clear();
		_listeningHeader = nullptr;
		_tabList->clear();
		_homeBack->setVisible(_tab == Tab::Home && homeDetailOpen());
		_tabNote.clear();
		updateMissingLyricsHint();
		if (_tab != Tab::Playlists) {
			_playlistsSticker = nullptr;
		}
		const auto searching = (_tab == Tab::Search);
		const auto emptySearch = searching && _searchField->text().trimmed().isEmpty()
			&& !(_searchChats && _searchChat);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		auto widgets = RustPlayerView::TabWidgets{};
		RustPlayerView::mokagram_fullscreen_tab(_tab, _searchChats, _searchFailed,
			_searchField->isVisible(), emptySearch, showsMissingLyrics(), widgets);
#else
		const auto widgets = RustPlayerView::TabWidgets{
			.search = searching,
			.chooseChat = searching && _searchChats,
			.filters = searching && !_searchChats,
			.retry = searching && _searchFailed,
			.focusSearch = searching && !_searchField->isVisible(),
			.hideHint = !emptySearch && !showsMissingLyrics(),
		};
#endif
		if (widgets.hideHint) {
			_stickerHintMenu.hide();
		}
		_searchField->setVisible(widgets.search);
		_sourceSwitch->setVisible(widgets.search);
		_chooseSearchChat->setVisible(widgets.chooseChat);
		for (auto i = 0; i != int(_searchFilters.size()); ++i) {
			_searchFilters[i]->setVisible(widgets.filters && _searchFilterAvailable[i]);
		}
		_searchRetry->setVisible(widgets.retry);
		if (widgets.focusSearch) {
			_searchField->setFocus();
		}
		const auto tr = [](const char *text) {
			return QString::fromUtf8(Mokagram::Lang::Tr(text));
		};
		const auto addRows = [&](const std::vector<Track> &tracks, RowMode mode = RowMode::Results, QString playlistId = {}, int visibleLimit = -1, Ui::VerticalLayout *parent = nullptr) {
			auto playable = std::make_shared<std::vector<Track>>();
			for (const auto &track : tracks) {
				if (CanPlayTrack(track)) {
					playable->push_back(track);
				}
			}
			const auto album = (mode == RowMode::AlbumTrack)
				? std::make_shared<Album>(_homeAlbum)
				: nullptr;
			if (_tab != Tab::Playlists && _tab != Tab::Now) QueueState().results = *playable;
			auto resultIndex = 0;
			const auto count = (visibleLimit < 0)
				? int(tracks.size()) : std::min(int(tracks.size()), visibleLimit);
			const auto list = AddMusicTrackList(parent ? parent : _tabList);
			const auto hiddenArtist = IsDetailTrackRow(mode)
				? QStringView(homeArtistOpen() ? _homeArtistProfile.name : _homeAlbum.artist).trimmed()
				: QStringView();
			for (auto i = 0; i != count; ++i) {
				const auto index = CanPlayTrack(tracks[i]) ? resultIndex++ : -1;
				const auto row = list->add(object_ptr<Row>(
					list,
					_controller,
					tracks[i],
					i,
					mode,
					playable,
					index,
					nullptr,
					playlistId,
					true,
					album));
				setResultTrackLinks(row, hiddenArtist);
			}
		};
		switch (_tab) {
		case Tab::Now: {
			if (_hasPlaybackTrack) break;
			auto recent = std::vector<Track>();
			for (auto &item : RecentItems()) {
				if (!item.isAlbum && CanPlayTrack(item.track)) {
					recent.push_back(std::move(item.track));
					if (recent.size() == 8) break;
				}
			}
			auto page = object_ptr<ListeningPage>(_tabList);
			_listeningHeader = page->header = new ListeningHeader(
				page.data(), recent, [=] { setTab(Tab::Search); }, [=] { update(); });
			if (!recent.empty()) {
				const auto history = page->history = new Ui::VerticalLayout(page.data());
				history->add(object_ptr<HomeShelfHeader>(history, PlaylistText("Недавно")));
				addRows(recent, RowMode::Results, {}, -1, history);
			}
			_tabList->add(std::move(page));
		} break;
		case Tab::Home: {
			const auto &queue = QueueState();
			const auto liked = LikedTracks();
			if (homeDetailOpen()) {
				const auto count = int(_homeAlbumTracks.size());
				const auto facts = (!homeArtistOpen() && !homeTrackOpen())
					? HomeReleaseFacts(
						_homeAlbum.releaseYear,
						std::max(count, _homeAlbum.trackCount),
						_homeAlbumTracks,
						_homeAlbumNote.isEmpty())
					: QString();
				const auto avatar = homeArtistOpen() ? QString()
					: (homeTrackOpen() && count > 0) ? _homeAlbumTracks.front().artistArtworkUrl
					: _homeReleaseArtistAvatar;
				auto openArtist = Fn<void()>();
				if (!homeArtistOpen() && (!_homeAlbum.artistId.isEmpty() || count > 0)) {
					openArtist = crl::guard(this, [=] {
						if (!_homeAlbum.artistId.isEmpty()) {
							showArtistProfile({
								_homeAlbum.artistId, _homeAlbum.artist, {}, {} });
							return;
						}
						const auto artistTrack = std::find_if(
							_homeAlbumTracks.begin(),
							_homeAlbumTracks.end(),
							[=](const Track &track) {
								return track.artist.trimmed().compare(
									_homeAlbum.artist.trimmed(), Qt::CaseInsensitive) == 0;
							});
						if (artistTrack != _homeAlbumTracks.end()) {
							chooseTrackArtist(*artistTrack);
						} else if (!_homeAlbumTracks.empty()) {
							chooseTrackArtist(_homeAlbumTracks.front());
						}
					});
				}
				// https://soundcloud.com/tyankahikka/ahegao
				const auto waffleTrack = homeTrackOpen() && count == 1
					&& _homeAlbumTracks.front().id == u"2413072539"_q
					? &_homeAlbumTracks.front()
					: nullptr;
				const auto albumHeader = _tabList->add(object_ptr<HomeAlbumHeader>(
					_tabList, _homeAlbum, facts, avatar, homeTrackOpen(),
					crl::guard(this, [=](QImage image, QRect source) {
						source.moveTopLeft(mapFromGlobal(source.topLeft()));
						Ui::CreateChild<HomeCoverPreview>(this, std::move(image), source);
					}), homeArtistOpen(), _homeArtistBannerUrl, std::move(openArtist),
					crl::guard(this, [=] {
						updateHomeArtistBar();
						_queuePanel->update();
						update();
					}), waffleTrack), QMargins(0, 0, 0, style::ConvertScale(8)));
				_homeAlbumHeader = albumHeader;
				if (!homeTrackOpen() && !homeArtistOpen()) InstallAlbumContextMenu(albumHeader, _controller, _homeAlbum);

				if (homeArtistOpen()) {
					const auto popular = HomeArtistPopular(
						_homeArtistTracks, _homeArtistYouTubeTracks);
					setupArtistActions(albumHeader, popular);
					addLatestArtistRelease();
					if (!popular.empty()) {
						_tabList->add(object_ptr<HomeShelfHeader>(_tabList, tr("Популярное")));
						const auto count = int(popular.size());
						const auto visibleCount = _homeArtistTracksExpanded
							? count
							: kArtistInitialVisibleTracks;
						addRows(popular, RowMode::DetailTrack, {}, visibleCount);
						if (visibleCount < count) {
							const auto side = style::ConvertScale(BoxParts::kOuterSide);
							const auto gap = style::ConvertScale(8);
							const auto generation = _homeAlbumGeneration;
							_tabList->add(object_ptr<HomeShelfAction>(
								_tabList,
								tr("Показать ещё"),
								tr("Популярное"),
								[=] {
									crl::on_main(this, [=] {
										if (_tab != Tab::Home || !homeArtistOpen()
											|| generation != _homeAlbumGeneration) return;
										_homeArtistTracksExpanded = true;
										rebuildTab();
									});
								}), QMargins(side, gap, side, gap), style::al_right);
						}
					}
					auto artistLikes = std::vector<Track>();
					const auto &artistId = _homeArtistProfile.id;
					const auto artistName = _homeArtistProfile.name.trimmed();
					for (const auto &track : liked) {
						const auto matches = (!artistId.isEmpty() && artistId == track.artistId)
							|| std::ranges::any_of(TrackArtistNames(track), [&](const QString &credit) {
								return credit.compare(artistName, Qt::CaseInsensitive) == 0;
							});
						if (matches) artistLikes.push_back(track);
					}
					auto likedReleases = std::vector<Album>();
					const auto playlists = Playlists();
					for (const auto &album : _homeArtistAlbums) {
						if (std::ranges::any_of(playlists, [&](const Playlist &playlist) {
							return playlist.remote && playlist.sourceId == album.id;
						})) {
							likedReleases.push_back(album);
						}
					}
					if (!artistLikes.empty() || !likedReleases.empty()) {
						auto counts = QStringList();
						if (!artistLikes.empty()) {
							counts.push_back(tr("Треков: %1").arg(artistLikes.size()));
						}
						if (!likedReleases.empty()) {
							counts.push_back(tr("Релизов: %1").arg(likedReleases.size()));
						}
						const auto s = [](int value) { return style::ConvertScale(value); };
						const auto generation = _homeAlbumGeneration;
						_tabList->add(object_ptr<HomeArtistSummaryCard>(
							_tabList,
							_homeAlbum.artworkUrl,
							counts.join(u" · "_q),
							tr("Вам нравится"),
							tr(_homeArtistLikesOpen ? "Свернуть" : "Показать все"),
							crl::guard(this, [=] {
								crl::on_main(this, [=] {
									if (_tab == Tab::Home && generation == _homeAlbumGeneration) {
										_homeArtistLikesOpen = !_homeArtistLikesOpen;
										rebuildTab();
									}
								});
							})), QMargins(s(14), s(20), s(14), s(8)));
						if (_homeArtistLikesOpen) {
							if (!artistLikes.empty()) addRows(artistLikes, RowMode::DetailTrack);
							if (!likedReleases.empty()) {
								_tabList->add(object_ptr<HomeMixedGrid>(
									_tabList, _controller, std::vector<Track>(), likedReleases,
									crl::guard(this, [=](Album album) { openHomeAlbum(std::move(album)); }),
									nullptr, true, nullptr));
							}
						}
					}
					addHomeDiscography();
					const auto similarArtists = HomeRecommendationArtists(
						_homeSimilarTracks, &_homeArtistProfile);
					if (!similarArtists.empty() || _homeSimilarLoading) {
						_tabList->add(object_ptr<HomeShelfHeader>(
							_tabList, tr("Поклонникам также нравится")));
						if (!similarArtists.empty()) {
							_tabList->add(object_ptr<HomeMixedGrid>(
								_tabList,
								_controller,
								std::vector<Track>(),
								std::vector<Album>(),
								crl::guard(this, [=](Album album) {
									openHomeAlbum(std::move(album));
								}),
								crl::guard(this, [=](Track track) {
									openHomeTrack(std::move(track));
								}),
								false,
								std::make_shared<int>(0),
								similarArtists,
								crl::guard(this, [=](Track track) {
									chooseTrackArtist(track);
								})));
						} else {
							_tabList->add(object_ptr<HomeLoadingView>(
								_tabList,
								tr("Ищу похожих исполнителей…")));
						}
					}
					addArtistHighlights(popular);
					break;
				}
				if (!_homeAlbumNote.isEmpty()) {
					if (_homeAlbumLoading) {
						_tabList->add(object_ptr<HomeLoadingView>(
							_tabList, _homeAlbumNote, HomeLoadingLayout::TrackList));
					} else {
						_tabList->add(object_ptr<HomeRetryView>(_tabList, _homeAlbumNote,
							crl::guard(this, [=] { loadHomeAlbum(); })));
					}
				} else if (!_homeAlbumTracks.empty()) {
					_tabList->add(object_ptr<HomeShelfHeader>(_tabList, tr("Треки")));
					addRows(_homeAlbumTracks, homeTrackOpen() ? RowMode::DetailTrack : RowMode::AlbumTrack);
				}
				if (!_homeArtistAlbums.empty() || !_homeArtistTracks.empty()) {
					_tabList->add(object_ptr<HomeShelfHeader>(
						_tabList, tr("Ещё от %1").arg(_homeAlbum.artist)));
					const auto &tracks = _homeArtistAlbums.empty()
						? _homeArtistTracks
						: std::vector<Track>();
					_tabList->add(object_ptr<HomeMixedGrid>(
						_tabList, _controller, tracks, _homeArtistAlbums,
						crl::guard(this, [=](Album album) { openHomeAlbum(std::move(album)); }),
						crl::guard(this, [=](Track track) { openHomeTrack(std::move(track)); }),
						false, std::make_shared<int>(0)));
				}
				// Не только автор: то же звучание у других исполнителей.
				if (!_homeSimilarTracks.empty() || _homeSimilarLoading) {
					if (!_homeSimilarTracks.empty()) {
						_tabList->add(object_ptr<HomeShelfHeader>(
							_tabList, tr("Похожее по звучанию")));
						_tabList->add(object_ptr<HomeMixedGrid>(
							_tabList, _controller, _homeSimilarTracks, std::vector<Album>(),
							crl::guard(this, [=](Album album) { openHomeAlbum(std::move(album)); }),
							crl::guard(this, [=](Track track) { openHomeTrack(std::move(track)); }),
							false, std::make_shared<int>(0)));
					} else {
						_tabList->add(object_ptr<HomeLoadingView>(
							_tabList, tr("Ищу похожее по звучанию…")));
					}
				}
				break;
			}
			const auto wrappedCard = [=](bool include) -> std::optional<HomeWrappedCard::Content> {
				if (!include) return std::nullopt;
				loadWaveMascots();
				auto open = crl::guard(this, [=] {
					if (!_homeSection) _homeFeedScroll = _tabScroll->scrollTop();
					rememberNavigation();
					_homeSection = kHomeWrappedSection;
					rebuildTab();
					_tabScroll->scrollToY(0);
				});
				return HomeWrappedCard::Content{ std::move(open), _waveMascots.value() };
			};
			if (_homeSection == kHomeWrappedSection) {
				_tabList->add(object_ptr<HomeSectionHeader>(_tabList,
					tr("mokaWrapped"), crl::guard(this, [=] {
						if (!_navigationBack.empty() && _navigationBack.back().tab == Tab::Home) {
							stepNavigation(true);
							return;
						}
						rememberNavigation();
						_homeSection = 0;
						rebuildTab();
						_tabScroll->scrollToY(_homeFeedScroll);
					})));
				const auto stories = _tabList->add(object_ptr<WrappedView>(
					_tabList, _controller, _tabScroll, crl::guard(this, [=] { close(); })));
				stories->setFocus();
				break;
			}
			loadHomeSoundCloudSections();
			if (_homeSection) {
				using Kind = HomeExpandedShelfKind;
				const auto shelf = HomeExpandedShelf(_homeSection, int(_homePages.size()));
				const auto title = (shelf.kind == Kind::Favorites) ? tr("Избранное")
					: (shelf.kind == Kind::Trending) ? tr("Trending")
					: (shelf.kind == Kind::Weekly) ? tr("Weekly Wave")
					: (shelf.kind == Kind::Daily) ? tr("Daily Drops")
					: tr("Для вас");
				_tabList->add(object_ptr<HomeSectionHeader>(
					_tabList, title, crl::guard(this, [=] {
						rememberNavigation();
						_homeSection = 0;
						rebuildTab();
						_tabScroll->scrollToY(_homeFeedScroll);
					})));
				const auto emptyTracks = std::vector<Track>();
				const auto page = (shelf.kind == Kind::RecommendationPage)
					? &_homePages[shelf.page] : nullptr;
				const auto &tracks = page ? page->tracks
					: (shelf.kind == Kind::Favorites) ? liked
					: (shelf.kind == Kind::Trending) ? _homeTrending
					: (shelf.kind == Kind::Weekly || shelf.kind == Kind::Daily) ? emptyTracks
					: queue.forYou;
				auto albums = page ? page->albums : std::vector<Album>();
				if (shelf.kind == Kind::Weekly && !_homeWeeklyWave.id.isEmpty()) {
					albums.push_back(_homeWeeklyWave);
				} else if (shelf.kind == Kind::Daily && !_homeDailyDrops.id.isEmpty()) {
					albums.push_back(_homeDailyDrops);
				}
				if (tracks.empty() && albums.empty()) {
					_tabList->add(object_ptr<Ui::FlatLabel>(_tabList,
						(shelf.kind == Kind::Favorites)
							? tr("Добавьте треки в избранное с помощью сердечка.")
							: tr("Нет доступной музыки в этой подборке."),
						st::boxLabel));
				} else {
					const auto offset = page ? page->shelfOffset
						: (shelf.kind == Kind::Favorites) ? _homeLikedOffset
						: (shelf.kind == Kind::Trending) ? _homeTrendingOffset
						: (shelf.kind == Kind::Weekly) ? _homeWeeklyWaveOffset
						: (shelf.kind == Kind::Daily) ? _homeDailyDropsOffset
						: std::shared_ptr<int>();
					_tabList->add(object_ptr<HomeMixedGrid>(_tabList, _controller,
						tracks, albums,
						crl::guard(this, [=](Album album) { openHomeAlbum(std::move(album)); }),
						crl::guard(this, [=](Track track) { openHomeTrack(std::move(track)); }),
						true, offset,
						shelf.includeArtists ? HomeRecommendationArtists(tracks) : std::vector<Track>(),
						crl::guard(this, [=](Track track) { chooseTrackArtist(track); }),
						shelf.playbackControls, wrappedCard(page && shelf.page == 0)));
				}
				break;
			}
			const auto section = [&](QString title, int id, const std::vector<Track> &tracks) {
				if (tracks.empty()) return;
				_tabList->add(object_ptr<HomeShelfHeader>(
					_tabList, title, crl::guard(this, [=] {
						_homeFeedScroll = _tabScroll->scrollTop();
						rememberNavigation();
						_homeSection = id;
						rebuildTab();
						_tabScroll->scrollToY(0);
					})));
				_tabList->add(object_ptr<HomeMixedGrid>(_tabList, _controller, tracks,
					std::vector<Album>(),
					crl::guard(this, [=](Album album) { openHomeAlbum(std::move(album)); }),
					crl::guard(this, [=](Track track) { openHomeTrack(std::move(track)); }),
					false, _homeLikedOffset));
			};
			const auto playlistSection = [&](
					QString title,
					int id,
					const Album &album,
					std::shared_ptr<int> offset) {
				if (album.id.isEmpty()) return;
				_tabList->add(object_ptr<HomeShelfHeader>(
					_tabList, std::move(title), crl::guard(this, [=] {
						_homeFeedScroll = _tabScroll->scrollTop();
						rememberNavigation();
						_homeSection = id;
						rebuildTab();
						_tabScroll->scrollToY(0);
					})));
				_tabList->add(object_ptr<HomeMixedGrid>(
					_tabList,
					_controller,
					std::vector<Track>(),
					std::vector<Album>{ album },
					crl::guard(this, [=](Album album) {
						openHomeAlbum(std::move(album));
					}),
					crl::guard(this, [=](Track track) {
						openHomeTrack(std::move(track));
					}),
					false,
					std::move(offset)));
			};
			using Feed = RustPlayerView::HomeFeedSection;
			auto emitSection = [&](Feed kind, size_t page) {
				switch (kind) {
				case Feed::Recent:
					_homeRecentSection = _tabList->add(object_ptr<Ui::VerticalLayout>(_tabList));
					refreshHomeRecentSection();
					loadWaveMascots();
					_tabList->add(object_ptr<HomeWave>(_tabList, _controller, _waveMascots.value()));
					break;
				case Feed::SoundCloudLoading:
					_tabList->add(object_ptr<HomeLoadingView>(
						_tabList, tr("Загружаю подборки SoundCloud…")));
					break;
				case Feed::Weekly:
					playlistSection(tr("Weekly Wave"), kHomeWeeklySection, _homeWeeklyWave, _homeWeeklyWaveOffset);
					break;
				case Feed::Trending:
					section(tr("Trending"), kHomeTrendingSection, _homeTrending);
					break;
				case Feed::Daily:
					playlistSection(tr("Daily Drops"), kHomeDailySection, _homeDailyDrops, _homeDailyDropsOffset);
					break;
				case Feed::SoundCloudRetry:
					_tabList->add(object_ptr<HomeRetryView>(
						_tabList,
						_homeSoundCloudError.isEmpty()
							? tr("Подборки SoundCloud недоступны.")
							: _homeSoundCloudError,
						crl::guard(this, [=] {
							resetHomeDiscover();
							_homeTrending.clear();
							_homeWeeklyWave = {};
							_homeDailyDrops = {};
							loadHomeSoundCloudSections();
						})));
					break;
				case Feed::SeedRecommendations:
					_homePages.push_back({ queue.forYou, {}, {} });
					crl::on_main(this, [=] { loadHomeAlbums(0); });
					break;
				case Feed::Recommendations: {
					const auto i = int(page);
					const auto &recommendations = _homePages[page];
					const auto title = i ? tr("Ещё для вас") : tr("Для вас");
					_tabList->add(object_ptr<HomeShelfHeader>(
						_tabList, title, crl::guard(this, [=] {
							_homeFeedScroll = _tabScroll->scrollTop();
							rememberNavigation();
							_homeSection = HomeRecommendationShelfId(i);
							rebuildTab();
							_tabScroll->scrollToY(0);
						})));
					_tabList->add(object_ptr<HomeMixedGrid>(_tabList, _controller,
						recommendations.tracks, recommendations.albums,
						crl::guard(this, [=](Album album) { openHomeAlbum(std::move(album)); }),
						crl::guard(this, [=](Track track) { openHomeTrack(std::move(track)); }),
						false, recommendations.shelfOffset,
						HomeRecommendationArtists(recommendations.tracks),
						crl::guard(this, [=](Track track) { chooseTrackArtist(track); }),
						i == 0, wrappedCard(i == 0)));
				} break;
				case Feed::RecommendationLoading:
					_tabList->add(object_ptr<HomeLoadingView>(
						_tabList, tr("Подбираю музыку под ваш вкус…")));
					break;
				case Feed::LoadRecommendations:
					_homeLoading = true;
					crl::on_main(this, [=] {
						BuildForYou(30, crl::guard(this, [=](std::vector<Track> tracks, QString note) {
							auto &queue = QueueState();
							queue.forYou = std::move(tracks);
							queue.forYouNote = note;
							_homeLoading = false;
							_homeLoaded = true;
							if (_tab == Tab::Home) rebuildTab();
						}));
					});
					break;
				case Feed::RecommendationRetry: {
					_tabList->add(object_ptr<HomeShelfHeader>(_tabList, tr("Для вас")));
					_tabList->add(object_ptr<HomeMixedGrid>(_tabList, _controller,
						std::vector<Track>(), std::vector<Album>(), nullptr, nullptr,
						false, nullptr, std::vector<Track>(), nullptr, false, wrappedCard(true)));
					const auto message = queue.forYouNote.isEmpty()
						? tr("Добавьте треки в избранное, чтобы получить рекомендации.")
						: queue.forYouNote;
					_tabList->add(object_ptr<HomeRetryView>(_tabList, message, crl::guard(this, [=] {
						_homeLoaded = false;
						rebuildTab();
					})));
				} break;
				case Feed::Favorites:
					section(tr("Избранное"), kHomeFavoritesSection, liked);
					break;
				}
			};
			const auto feed = RustPlayerView::HomeFeedInput{
				.pages = _homePages.size(),
				.recent = true,
				.soundcloudLoading = _homeDiscover.pending != 0,
				.soundcloudLoaded = _homeDiscover.loaded,
				.weekly = !_homeWeeklyWave.id.isEmpty(),
				.trending = !_homeTrending.empty(),
				.hideTrending = Mokagram::Settings::Bool(u"player.hide_trending"_q),
				.daily = !_homeDailyDrops.id.isEmpty(),
				.cachedRecommendations = !queue.forYou.empty(),
				.recommendationsLoading = _homeLoading,
				.recommendationsLoaded = _homeLoaded,
				.favorites = !liked.empty(),
			};
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			RustPlayerView::mokagram_home_feed(
				feed, &emitSection, [](void *context, Feed kind, size_t page) {
					(*static_cast<decltype(emitSection)*>(context))(kind, page);
				});
#else
			if (feed.recent) emitSection(Feed::Recent, 0);
			if (feed.soundcloudLoading) emitSection(Feed::SoundCloudLoading, 0);
			if (feed.weekly) emitSection(Feed::Weekly, 0);
			if (feed.trending && !feed.hideTrending) emitSection(Feed::Trending, 0);
			if (feed.daily) emitSection(Feed::Daily, 0);
			if (feed.soundcloudLoaded && !feed.trending && !feed.weekly && !feed.daily) {
				emitSection(Feed::SoundCloudRetry, 0);
			}
			if (_homePages.empty() && feed.cachedRecommendations) {
				emitSection(Feed::SeedRecommendations, 0);
			}
			for (auto i = size_t(0); i != _homePages.size(); ++i) {
				emitSection(Feed::Recommendations, i);
				if (i == 0 && feed.favorites) emitSection(Feed::Favorites, 0);
			}
			if (_homePages.empty()) {
				if (feed.recommendationsLoaded) {
					emitSection(Feed::RecommendationRetry, 0);
				} else {
					emitSection(Feed::RecommendationLoading, 0);
					if (!feed.recommendationsLoading) emitSection(Feed::LoadRecommendations, 0);
				}
				if (feed.favorites) emitSection(Feed::Favorites, 0);
			}
#endif
		} break;
		case Tab::Search:
			if (emptySearch) {
				addSearchSuggestions();
				break;
			} else if (_searchPending) {
				const auto category = _searchChats
					? std::nullopt
					: std::make_optional(_searchCategory);
				const auto side = style::ConvertScale(BoxParts::kOuterSide);
				_tabList->add(object_ptr<SearchSkeleton>(_tabList, _tabScroll, category),
					QMargins(side, 0, side, 0));
			} else if (!_searchChats && !_catalogItems.empty()) {
				fillCatalogResults();
			} else if (_searchTracks.empty()) {
				_tabNote = _searchStatus.isEmpty()
					? tr("Введи название или исполнителя.")
					: _searchStatus;
			} else {
				_chatSearchRows = AddMusicTrackList(_tabList);
				_chatSearchPlayable = std::make_shared<std::vector<Track>>();
				appendChatSearchRows(0);
			}
			break;
		case Tab::Library: {
			const auto toolbar = _libraryToolbar->entity();
			const auto side = style::ConvertScale(BoxParts::kOuterSide);
			const auto margins = QMargins(side, 0, side, style::ConvertScale(8));
			if (toolbar->accountExpanded()) {
				_tabList->add(object_ptr<SoundCloudAccountBar>(
					_tabList,
					[=] { ShowSoundCloudLogin(nullptr); },
					[=] { Account::Logout(); }), margins);
			}
			auto liked = LikedTracks();
			const auto libraryEmpty = liked.empty();
			const auto saved = followedArtists();
			auto artists = std::vector<Track>();
			for (const auto &value : saved) {
				const auto item = value.toObject();
				auto artist = Track();
				artist.artist = item.value("name").toString();
				artist.artistId = item.value("id").toString();
				artist.artistArtworkUrl = item.value("avatar").toString();
				if (!artist.artist.isEmpty()) artists.push_back(std::move(artist));
			}
			if (!artists.empty()) {
				_tabList->add(object_ptr<HomeShelfHeader>(_tabList, tr("Подписки")));
				_tabList->add(object_ptr<HomeMixedGrid>(_tabList, _controller,
					std::vector<Track>(), std::vector<Album>(), nullptr, nullptr, artists.size() > 12,
					std::make_shared<int>(0), artists, crl::guard(this, [=](Track artist) {
						showArtistProfile({ artist.artistId, artist.artist, artist.artistArtworkUrl, {} });
					})));
				if (libraryEmpty) break;
			}
			toolbar->applyTo(liked);
			if (liked.empty()) {
				_tabList->add(object_ptr<Ui::FlatLabel>(_tabList,
					tr(libraryEmpty
						? "Пока пусто. Нажми сердечко у трека, и он появится здесь."
						: "Ничего не найдено"), st::boxLabel), margins);
			} else {
				addRows(liked);
			}
		} break;
		case Tab::Playlists: {
			const auto playlists = Playlists();
			auto found = std::ranges::find(playlists, _openedPlaylist, &Playlist::id);
			if (found == playlists.end()) {
				_openedPlaylist.clear();
				if (_playlistSplit) found = playlists.begin();
			}
			if (_playlistSplit || found == playlists.end()) {
				const auto list = _playlistSplit ? _playlistList : _tabList;
				list->add(object_ptr<HomeSectionHeader>(list, tr("Создать плейлист"), [=] {
					PlaylistNameBox(_controller, tr("Создать плейлист"), {}, crl::guard(this, [=](QString name) {
						rememberNavigation();
						_openedPlaylist = CreatePlaylist(name);
					}));
				}, true));
				list->add(object_ptr<SoundCloudAccountBar>(
					list,
					[=] { ShowSoundCloudLogin(nullptr); },
					[=] { Mokagram::Music::Account::Logout(); },
					true),
					QMargins(
						style::ConvertScale(12),
						style::ConvertScale(4),
						style::ConvertScale(12),
						style::ConvertScale(8)));
				const auto open = [=](QString id) {
					if (_openedPlaylist == id) return;
					rememberNavigation();
					_openedPlaylist = std::move(id);
					_tabScroll->scrollToY(0);
					scheduleTabRebuild();
				};
				for (const auto &playlist : playlists) {
					const auto selected = _playlistSplit
						&& found != playlists.end() && playlist.id == found->id;
					list->add(object_ptr<PlaylistRow>(list, _controller, playlist, selected, open));
				}
			}
			if (found != playlists.end()) {
				if (!_playlistSplit) {
					_tabList->add(object_ptr<HomeSectionHeader>(_tabList, tr("Плейлисты"), [=] {
						rememberNavigation();
						_openedPlaylist.clear();
						_tabScroll->scrollToY(0);
						scheduleTabRebuild();
					}));
				}
				_tabList->add(object_ptr<PlaylistPreviewHeader>(_tabList, *found));
				if (found->tracks.empty()) {
					const auto note = found->remote
						? tr("В этом плейлисте SoundCloud нет доступных треков.")
						: tr("Добавь треки через их контекстное меню.");
					_tabList->add(object_ptr<Ui::FlatLabel>(_tabList, note, st::boxLabel),
						QMargins(style::ConvertScale(16), 0, style::ConvertScale(16), 0));
				} else {
					addRows(found->tracks, RowMode::Results, found->remote ? QString() : found->id);
				}
			} else if (playlists.empty()) {
				const auto note = _playlistsSyncLoading
					? tr("Загружаю плейлисты SoundCloud…")
					: tr("Создай плейлист или добавь трек через контекстное меню.");
				_tabList->add(object_ptr<Ui::FlatLabel>(_tabList, note, st::boxLabel),
					QMargins(style::ConvertScale(16), style::ConvertScale(12), style::ConvertScale(16), 0));
			}
			if (_playlistSplit) {
				_playlistList->resizeToWidth(_playlistScroll->width());
				_playlistScroll->scrollToY(keepSidebar);
			}
		} break;
		case Tab::Count: Unexpected("Invalid music tab");
		}
		if (_tab == Tab::Search) {
			if (_tabScroll->y() != computeLayout().scrollTop) {
				relayout();
			}
			const auto registerResult = [&](QWidget *widget) {
				if (widget->isEnabled() && (dynamic_cast<Row*>(widget)
					|| dynamic_cast<CatalogEntityRow*>(widget))) {
					_searchResultWidgets.push_back(widget);
				}
			};
			for (auto i = 0; i != _tabList->count(); ++i) {
				const auto widget = _tabList->widgetAt(i).get();
				if (const auto group = dynamic_cast<MusicTrackList*>(widget)) {
					for (auto j = 0; j != group->count(); ++j) {
						registerResult(group->widgetAt(j));
					}
				} else {
					registerResult(widget);
				}
			}
		}
		_tabContent->resizeToWidth(_tabScroll->width());
		centerListeningPage();
		_tabScroll->scrollToY(keep);
		updateArtworkRange(_tabScroll, _tabContent);
		updateHomeArtistBar();
		_queuePanel->update();
		update();
		scheduleHomeMoreIfNeeded();
	}
	void refreshQueueViews() {
		if (_queuePanelOpen && !_queueHistory) {
			scheduleQueuePanelRefresh();
		}
	}

	void syncMissingLyricsQueue() {
		if (showsMissingLyrics()) {
			if (!_queuePanelOpen) {
				_lyricsOpenedQueue = true;
				setQueueHistory(false);
				setQueuePanelOpen(true, true);
			}
		} else if (_lyricsOpenedQueue) {
			_lyricsOpenedQueue = false;
			setQueuePanelOpen(false, true);
		}
	}

	[[nodiscard]] QString missingLyricsCaption() const {
		return QString::fromUtf8(Mokagram::Lang::Tr("ох черт для этой песни текста не нашлось"));
	}

	[[nodiscard]] QRect missingLyricsStickerGeometry(const Layout &layout) const {
		const auto area = layout.lyrics;
		const auto gap = style::ConvertScale(12);
		const auto captionWidth = std::max(1, area.width() - 2 * style::ConvertScale(10));
		const auto captionHeight = QFontMetrics(PlayerStyle::kTrackTitle.musicFont())
			.boundingRect(QRect(0, 0, captionWidth, 0), Qt::TextWordWrap, missingLyricsCaption())
			.height();
		const auto side = std::max(0, std::min({
			style::ConvertScale(StickerHint::kMissingLyricsMaxSize),
			area.width() / 2,
			area.height() - gap - captionHeight,
		}));
		return QRect(
			area.x() + (area.width() - side) / 2,
			area.y() + std::max(0, (area.height() - side - gap - captionHeight) / 2),
			side, side);
	}

	void updateMissingLyricsHint() {
		if (!showsMissingLyrics()) {
			if (_missingLyricsSticker) _missingLyricsSticker->hide();
			return;
		}
		if (!_missingLyricsSticker) {
			_missingLyricsSticker = base::make_unique_q<StickerHint>(
				this,
				&_controller->session(),
				[=](QPoint global) {
					_stickerHintMenu.show(
						this, this, _controller, global, kMissingLyricsStickerKey);
				},
				StickerHint::Mode::MissingLyrics);
		}
		_missingLyricsSticker->setGeometry(missingLyricsStickerGeometry(computeLayout()));
		_missingLyricsSticker->show();
	}

	void setQueueHistory(bool history) {
		if (_queueHistory == history) {
			return;
		}
		_queueHistory = history;
		_queueTabSlide.start(history ? 0. : 1., history ? 1. : 0., kFastSpatial);
		_queueTabBar->update();
		_queueTabs[0]->setActive(!history);
		_queueTabs[1]->setActive(history);
		const auto label = PlaylistText(history ? "Поиск в истории" : "Поиск в очереди");
		_queueSearch->setPlaceholder(rpl::single(label));
		_queueSearch->setAccessibleName(label);
		_queueScroll->scrollToY(0);
		refreshQueuePanel();
	}

	void scheduleQueuePanelRefresh() {
		if (std::exchange(_queuePanelRefreshPending, true)) {
			return;
		}
		Ui::PostponeCall(this, [=] {
			if (std::exchange(_queuePanelRefreshPending, false) && _queuePanelOpen) {
				refreshQueuePanel(true);
			}
		});
	}

	struct QueueAdvance {
		QPixmap outgoing;
		int consumed = 0;
		int nextTop = -1;
	};

	[[nodiscard]] QueueAdvance prepareQueueAdvance(
			const Track &playing,
			std::span<const Track> tracks,
			int first,
			int step) {
		const auto current = first - step;
		const auto scrollTop = _queueScroll->scrollTop();
		if (!PlayerMotionEnabled() || !_queuePanel->isVisible()
			|| !_queueNow->count() || _queueNow->geometry().bottom() < scrollTop
			|| current < 0 || current >= int(tracks.size())
			|| tracks[current].id != playing.id
			|| static_cast<Row*>(_queueNow->widgetAt(0).get())->isQueueTrack(playing.id, 0)) {
			return {};
		}
		const auto visibleBottom = scrollTop + _queueScroll->height();
		for (auto i = 0; i != _queueList->count(); ++i) {
			const auto row = static_cast<Row*>(_queueList->widgetAt(i).get());
			if (_queueList->y() + row->y() >= visibleBottom) {
				break;
			}
			if (!row->isQueueTrack(playing.id, current)) {
				continue;
			}
			auto result = QueueAdvance{ Ui::GrabWidget(_queueNow), i + 1 };
			if (result.consumed < _queueList->count()
				&& first >= 0 && first < int(tracks.size())) {
				const auto next = static_cast<Row*>(_queueList->widgetAt(result.consumed).get());
				if (next->isQueueTrack(tracks[first].id, first)) {
					result.nextTop = _queueList->y() + next->y();
				}
			}
			return result;
		}
		return {};
	}

	void applyQueueAdvance(double remaining) {
		_queueNow->setVerticalShift(0, qRound(_queueNow->height() * remaining));
		_queueContent->setVerticalShift(_queueListSlot, qRound(_queueAdvanceListShift * remaining));
	}

	void updateQueueAdvance() {
		applyQueueAdvance(1. - _queueAdvance.unitValue(1.));
		if (!_queueAdvance.animating()) {
			_queueAdvanceExit = QPixmap();
		}
		_queueNow->update();
	}

	void stopQueueAdvance() {
		if (!_queueAdvanceExit.isNull()) {
			_queueAdvance.stop();
			updateQueueAdvance();
		}
	}

	void refreshQueuePanel(bool animateAdvance = false) {
		_queuePanelRefreshPending = false;
		++_queueLayoutRevision;
		_queueReorder->cancel();
		const auto terms = _queueSearch->getLastText().simplified().split(' ', Qt::SkipEmptyParts);
		const auto playing = _queueHistory ? Track() : PlayingTrack();
		const auto hasCurrent = !playing.id.isEmpty();
		auto advance = QueueAdvance();
		if (_queueHistory) {
			stopQueueAdvance();
			auto recent = RecentItems();
			std::vector<Track> tracks;
			tracks.reserve(recent.size());
			for (auto &item : recent) {
				if (!item.isAlbum) {
					tracks.push_back(std::move(item.track));
				}
			}
			SyncQueueRows(_controller, _queueList, tracks, RowMode::QueueHistory, 0, 1, terms);
		} else {
			const auto [tracks, queued, current] = queueTracks(playing.id);
			const auto order = Core::App().settings().playerOrderMode();
			const auto step = (queued || order == Media::OrderMode::Reverse) ? 1 : -1;
			const auto queueIndex = QueueState().index;
			// Do not consume the selected row until playback actually starts.
			const auto first = queued ? current + 1 : (current < 0 ? -1 : current + step);
			if (animateAdvance && hasCurrent && terms.empty()) {
				advance = prepareQueueAdvance(playing, tracks, first, step);
			}
			const auto firstValid = first >= 0 && first < int(tracks.size());
			const auto keepAdvance = _queueAdvance.animating() && animateAdvance && terms.empty()
				&& _queueNow->count()
				&& static_cast<Row*>(_queueNow->widgetAt(0).get())->isQueueTrack(playing.id, 0)
				&& (firstValid
					? _queueList->count() && static_cast<Row*>(_queueList->widgetAt(0).get())
						->isQueueTrack(tracks[first].id, first)
					: !_queueList->count());
			if (keepAdvance) {
				applyQueueAdvance(0.);
			} else {
				stopQueueAdvance();
			}
			for (auto i = 0; i != advance.consumed; ++i) {
				delete _queueList->widgetAt(0).get();
			}
			SyncQueueRows(_controller, _queueList, tracks, queued ? RowMode::QueueUpcoming : RowMode::Context,
				first, step, terms);
			if (queued) {
				_queueUpcomingFirst = first;
				if (terms.empty() && current == queueIndex) {
					_queueReorder->start();
				}
			}
		}
		_queueNowLabel->toggle(hasCurrent, anim::type::instant);
		_queueNextLabel->toggle(!_queueHistory, anim::type::instant);
		SyncQueueRows(_controller, _queueNow, std::span(&playing, hasCurrent ? 1 : 0),
			RowMode::QueueCurrent, 0, 1, {});
		const auto empty = (_queueList->count() == 0);
		_queueEmpty->toggle(empty, anim::type::instant);
		if (empty) {
			_queueEmpty->entity()->setText(PlaylistText(!terms.empty() ? "Ничего не найдено"
				: _queueHistory ? "Нет недавно прослушанных треков" : "Нет следующих треков"));
		}
		_queueContent->resizeToWidth(_queueScroll->width());
		updateArtworkRange(_queueScroll, _queueContent);
		updateQueueEdgeFade(_queueScroll, _queueEdgeFade);
		if (!advance.outgoing.isNull()) {
			_queueAdvanceListShift = (advance.nextTop >= 0 && _queueList->count())
				? std::max(advance.nextTop - _queueList->y() - _queueList->widgetAt(0)->y(), 0)
				: 0;
			_queueAdvanceExit = std::move(advance.outgoing);
			_queueAdvance.start(0., 1., kEffects);
		}
		if (_queueAdvance.animating() || !_queueAdvanceExit.isNull()) {
			updateQueueAdvance();
		}
	}

	struct QueueViewData {
		const std::vector<Track> &tracks;
		bool queued;
		int current;
	};

	[[nodiscard]] QueueViewData queueTracks(const QString &playingId) {
		const auto &queue = QueueState();
		const auto index = queue.index;
		const auto lookup = [&](const std::vector<Track> &tracks) {
			const auto at = ranges::find(tracks, playingId, &Track::id);
			return (at != end(tracks)) ? int(at - begin(tracks)) : -1;
		};
		if (playingId.isEmpty() || (index >= 0 && index < int(queue.tracks.size())
			&& queue.tracks[index].id == playingId)) {
			return { queue.tracks, true, index };
		}
		if (const auto found = lookup(queue.tracks); found >= 0) {
			return { queue.tracks, true, found };
		}
		// Играет трек из чата: очередь это музыка того же чата.
		const auto current = Media::Player::instance()->current(AudioMsgId::Type::Song);
		const auto peer = current.contextId().peer;
		if (peer && peer != _contextPeer) {
			_contextPeer = peer;
			ContextTracks().clear();
			if (const auto session = queue.session.get()) {
				_context = std::make_unique<ChatMusicSearch>(
					session,
					crl::guard(this, [=](std::vector<Track> list, QString) {
						ContextTracks() = std::move(list);
						refreshQueueViews();
					}),
					peer);
				_context->search(QString());
			}
		}
		return { ContextTracks(), false, lookup(ContextTracks()) };
	}


	void paintEvent(QPaintEvent *e) override {
		auto p = QPainter(this);
		auto hq = PainterHighQualityEnabler(p);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		p.setClipRect(e->rect());
#endif
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto plainBackground = _plainAnim.unitValue(_tab == Tab::Now ? 0. : 1.);
		const auto paintBackground = [&](PaintOp op, double opacity = 0.) {
			switch (op) {
			case PaintOp::Backdrop: paintBackgroundPart(p, e->rect()); break;
			case PaintOp::ClearBackdrop: _preparedBackdrop = QImage(); break;
			case PaintOp::PlainBackdrop:
				p.setOpacity(opacity);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
				PaintViewSolid(p, e->rect(), st::boxBg->c);
#else
				p.fillRect(e->rect(), st::boxBg);
#endif
				p.setOpacity(1.);
				break;
			default: Unexpected("Unexpected player background paint command.");
			}
		};
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		RustPlayerView::mokagram_player_view_paint_background(
			plainBackground, ViewPaintSink(paintBackground));
#else
		paintBackground(plainBackground < 1. ? PaintOp::Backdrop : PaintOp::ClearBackdrop);
		if (plainBackground > 0.) {
			paintBackground(PaintOp::PlainBackdrop, plainBackground);
		}
#endif
		const auto layout = computeLayout();
		using RustPlayerView::CoverDamage;
		auto damage = CoverDamage::None;
		if (showListeningHeader()) {
			if (_listeningHeader) _listeningHeader->paintBackground(p, size());
		} else if (!_coverMorph.animating()) {
			const auto cover = expandedCoverRect(layout).toAlignedRect().intersected(rect());
			if (e->region().intersects(cover)) {
				// A partial repaint must reuse the cached video frame.
				damage = QRegion(cover).subtracted(e->region()).isEmpty()
					? CoverDamage::Full
					: CoverDamage::Partial;
			}
		}
		const auto home = (_tab == Tab::Home);
		const auto homeDetail = home && homeDetailOpen();
		const auto search = (_tab == Tab::Search);
		const auto scene = RustPlayerView::ScenePaint{
			.damage = damage,
			.home = home,
			.homeDetail = homeDetail,
			.now = (_tab == Tab::Now),
			.search = search,
			.barShown = layout.barShown,
			.coverColors = homeDetail && Mokagram::Settings::Bool(u"player.cover_colors"_q),
			.filterSkeleton = search && showCatalogFilterSkeleton(),
			.lyricsCaption = showsMissingLyrics() && _missingLyricsSticker,
			.tabNote = !_tabNote.isEmpty(),
			.searchCaption = false,
		};
		const auto paint = [&](PaintOp op, double = 0.) {
			switch (op) {
			case PaintOp::HomeGlow:
				PaintHomeSideGlow(p, size(), _tabScroll->geometry(),
					homeSideGlowColor(), IsLightMusicTheme(),
					_homeSideGlowPulsing ? _backgroundPulse : 0.);
				break;
			case PaintOp::FilterSkeleton: {
				auto color = st::windowSubTextFg->c;
				color.setAlphaF(0.18);
				p.setPen(Qt::NoPen);
				p.setBrush(color);
				p.save();
				p.setClipRect(layout.center, Qt::IntersectClip);
				const auto radius = MusicControlRadius(s(16));
				for (const auto chip : _searchFilters) {
					p.drawRoundedRect(chip->geometry(), radius, radius);
				}
				p.restore();
			} break;
			case PaintOp::Navigation: {
				const auto colors = navColors();
				const auto videoChrome = _tab == Tab::Now && !_clipVideoId.isEmpty()
					&& Appearance::UseMaterial3();
				if (videoChrome) {
					p.setPen(Qt::NoPen);
					p.setBrush(colors.track);
					p.drawRoundedRect(layout.nav, s(20), s(20));
				} else {
					PaintViewTabTrack(p, layout.nav, colors.track, s(20));
				}
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
				auto selection = RustPlayerView::Selection{};
				RustPlayerView::mokagram_player_view_nav_selection(
					FullscreenViewMetrics(),
					ViewRect(layout.nav),
					layout.verticalNav,
					int(_tab),
					_navSlide.value(double(int(_tab))),
					_navSlide.velocity(),
					kFastSpatial.stiffness,
					selection);
				const auto active = QRectF(selection.x, selection.y, selection.width, selection.height);
#else
				const auto inset = s(4);
				const auto segment = std::max(layout.nav.width() - 2 * inset, 0) / float64(layout.verticalNav ? 3 : _nav.size());
				const auto last = double(_nav.size() - 1);
				const auto at = layout.verticalNav
					? navColumn(int(_tab), 3)
					: std::clamp(_navSlide.value(double(int(_tab))), 0., last);
				const auto stretch = layout.verticalNav
					? 0.
					: segment * std::min(
						0.18 * std::min(std::abs(_navSlide.velocity()) / std::sqrt(kFastSpatial.stiffness), 1.),
						2. * std::min(at, last - at));
				const auto active = QRectF(
					layout.nav.x() + inset + segment * at - stretch / 2.,
					layout.nav.y() + inset + (layout.verticalNav ? s(40) * (int(_tab) / 3) : 0),
					segment + stretch,
					s(40) - 2 * inset);
#endif
				if (videoChrome) {
					p.setPen(Qt::NoPen);
					p.setBrush(colors.selected);
					p.drawRoundedRect(active, active.height() / 2., active.height() / 2.);
				} else {
					PaintViewTabSelection(p, active, colors.selected);
				}
			} break;
			case PaintOp::LyricsCaption: {
				const auto top = _missingLyricsSticker->y() + _missingLyricsSticker->height() + s(12);
				p.setFont(PlayerStyle::kTrackTitle.musicFont());
				p.setPen(MusicSecondaryColor());
				PlayerText::DrawLabel(p, QRect(layout.lyrics.x() + s(10), top,
					std::max(0, layout.lyrics.width() - 2 * s(10)),
					std::max(0, layout.lyrics.bottom() + 1 - top)),
					Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, missingLyricsCaption());
			} break;
			case PaintOp::TabNote: {
				p.setFont(PlayerStyle::kTrackArtist.musicFont());
				p.setPen(MusicSecondaryColor());
				const auto noteWidth = std::max(_tabScroll->width() - s(2 * BoxParts::kOuterSide), 0);
				PlayerText::DrawLabel(p,
					QRect(_tabScroll->x() + s(BoxParts::kOuterSide), layout.scrollTop + ((_tab == Tab::Playlists) ? s(64) : 0), noteWidth, s(80)),
					Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap,
					_tabNote);
			} break;
			case PaintOp::BarSurface:
				if (_tab != Tab::Now) paintPlaybackBarBackground(p, layout);
				break;
			case PaintOp::FullCover: paintFullscreenCover(p, layout, true); break;
			case PaintOp::PartialCover: paintFullscreenCover(p, layout, false); break;
			case PaintOp::BarDetails:
				if (_tab != Tab::Now) paintPlaybackBar(p, layout);
				break;
			default: Unexpected("Unexpected player scene paint command.");
			}
		};
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		RustPlayerView::mokagram_player_view_paint_scene(scene, ViewPaintSink(paint));
#else
		if (scene.coverColors) paint(PaintOp::HomeGlow);
		if (scene.filterSkeleton) paint(PaintOp::FilterSkeleton);
		paint(PaintOp::Navigation);
		if (scene.now && scene.lyricsCaption) paint(PaintOp::LyricsCaption);
		if (!scene.now && !scene.homeDetail) {
			if (scene.tabNote) paint(PaintOp::TabNote);
		}
		const auto bar = scene.barShown && !scene.home;
		if (bar) paint(PaintOp::BarSurface);
		if (damage == CoverDamage::Full) paint(PaintOp::FullCover);
		if (damage == CoverDamage::Partial) paint(PaintOp::PartialCover);
		if (bar) paint(PaintOp::BarDetails);
#endif
	}

	void paintFullscreenCover(
			QPainter &p,
			const Layout &layout,
			bool fullCover = true) {
		const auto s = [](int v) { return style::ConvertScale(v); };
		const auto fade = _infoFade.unitValue(1.);
		const auto flying = _coverMorph.animating();
		const auto expanded = flying ? _coverTransition.expanded() : 1.;
		const auto coverRect = flying ? _coverTransition.rect() : expandedCoverRect(layout);
		const auto radius = BoxParts::CardRadius()
			* (0.94 + 0.06 * _playAnim.value(_isPlaying ? 1. : 0.));
		std::optional<QPainterPath> rounded;
		const auto coverPath = [&]() -> const QPainterPath & {
			if (flying) {
				return _coverTransition.path();
			}
			if (!rounded) {
				rounded = coverRect.isEmpty()
					? QPainterPath()
					: Ui::SquirclePath(coverRect, radius, 0.);
			}
			return *rounded;
		};
		const auto refreshFrame = [&] {
			_spotifyPaletteFrame = motionFrame(_spotifyCanvas, layout.cover.size());
			_coverVideoFrame = _spotifyPaletteFrame;
			if (_coverVideoFrame.isNull()) {
				_coverVideoFrame = _canvas.frameForPaint();
			}
			if (_coverVideoFrame.isNull()) {
				_coverVideoFrame = motionFrame(_clipPreview, layout.cover.size());
				if (!_coverVideoFrame.isNull()) updateClipBackdrop(_coverVideoFrame);
			}
			if (_coverVideoFrame.isNull()) {
				_coverVideoFrame = motionFrame(_motionCover, layout.cover.size());
			}
		};
		const auto base = Appearance::UseMaterial3()
			? anim::color(QColor(0x32, 0x32, 0x32), QColor(0x23, 0x23, 0x25), expanded)
			: st::windowBgOver->c;
		const auto artwork = !coverRect.isEmpty();
		if (artwork && fade > 0. && expanded > 0. && fullCover) {
			refreshFrame();
		}
		bool raster = false;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (artwork && _coverVideoFrame.isNull() && !_cover.isNull()) {
			if (!flying && !_playAnim.animating()) {
				raster = _fullscreenCoverRaster.paint(
					p, coverRect, radius, 0., base, &_cover, expanded,
					fade < 1. ? &_coverWas : nullptr, fade);
			}
			if (!raster) {
				const auto size = coverRect.size();
				const auto layers = std::array{
					ViewCoverLayer(fade < 1. ? _coverWas.toImage() : QImage(), size, base, 1. - fade),
					ViewCoverLayer(fade > 0. ? _cover.toImage() : QImage(), size, base, fade),
					ViewCoverLayer(_coverVideoFrame, size, QColor(), fade * expanded),
				};
				raster = PaintViewRaster(p, coverRect, coverPath(), layers, expanded);
			}
		}
#endif
		const auto drawCover = [&](const QPixmap &pixmap, double opacity, bool canvas) {
			if (raster) {
				return;
			}
			p.save();
			p.setOpacity(opacity);
			p.setClipPath(coverPath(), Qt::IntersectClip);
			if (pixmap.isNull()) {
				p.fillRect(coverRect, base);
			} else {
				p.drawPixmap(coverRect, pixmap, CoverSourceRect(pixmap.size(), coverRect.size()));
			}
			if (canvas) {
				p.setOpacity(opacity * expanded);
				if (!_coverVideoFrame.isNull()) {
					p.drawImage(coverRect, _coverVideoFrame,
						CoverSourceRect(_coverVideoFrame.size(), coverRect.size()));
				} else if (pixmap.isNull()) {
					st::menuIconSoundOn.paintInCenter(p, coverRect.toAlignedRect(), QColor(0xa1, 0xa1, 0xa6));
				}
			}
			p.restore();
		};
		// Название и исполнитель; под курсором подчёркнуты и ведут на их страницы.
		using namespace PlayerStyle;
		const auto lines = metadataLines(layout.info, false);
		const auto drawInfo = [&](
				const QString &title,
				const QString &artist,
				double opacity,
				bool current) {
			p.setPen(QColor(255, 255, 255, int(255 * opacity)));
			paintMovingTitle(p, lines.title, title, false, current);
			const auto artistHover = current && _hover == InfoHover::Artist;
			const auto font = kTrackArtist.musicFont(artistHover);
			p.setFont(font);
			p.setPen(QColor(255, 255, 255, int((artistHover ? 255 : 210) * opacity)));
			PlayerText::DrawLabel(p,
				lines.artist,
				Qt::AlignLeft | Qt::AlignVCenter,
				QFontMetrics(font).elidedText(artist, Qt::ElideRight, lines.artist.width()));
		};
		const auto paint = [&](PaintOp op, double opacity = 0.) {
			switch (op) {
			case PaintOp::CoverPrevious: drawCover(_coverWas, opacity, false); break;
			case PaintOp::CoverCurrent: drawCover(_cover, opacity, false); break;
			case PaintOp::CoverCurrentWithCanvas: drawCover(_cover, opacity, true); break;
			case PaintOp::CoverShade: {
				p.save();
				p.setClipPath(coverPath(), Qt::IntersectClip);
				p.setOpacity(opacity);
				if (raster) break;
				auto shade = QLinearGradient(coverRect.topLeft(), coverRect.bottomLeft());
				shade.setColorAt(0., QColor(0, 0, 0, 20));
				shade.setColorAt(0.5, QColor(0, 0, 0, 0));
				shade.setColorAt(0.72, QColor(0, 0, 0, 80));
				shade.setColorAt(1., QColor(0, 0, 0, 230));
				p.fillRect(coverRect, shade);
			} break;
			case PaintOp::CoverLoading:
				p.translate(coverRect.topLeft());
				p.scale(coverRect.width() / layout.cover.width(), coverRect.height() / layout.cover.height());
				p.translate(-layout.cover.topLeft());
				_canvas.paintLoading(p, QRect(
					layout.cover.x() + s(24),
					layout.cover.y() + s(16),
					std::max(layout.cover.width() - s(48), 0),
					s(4)), _accent);
				break;
			case PaintOp::CoverPreviousText: drawInfo(_wasTitle, _wasArtist, opacity, false); break;
			case PaintOp::CoverCurrentText: drawInfo(_title, _artist, opacity, true); break;
			default: Unexpected("Unexpected cover paint command.");
			}
		};
		const auto metadata = !layout.cover.isEmpty();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		RustPlayerView::mokagram_player_view_paint_cover(
			fade, expanded, artwork, metadata, ViewPaintSink(paint));
#else
		if (artwork && fade < 1.) paint(PaintOp::CoverPrevious, 1. - fade);
		if (artwork && fade > 0.) {
			paint(expanded > 0. ? PaintOp::CoverCurrentWithCanvas : PaintOp::CoverCurrent, fade);
		}
		paint(PaintOp::CoverShade, expanded);
		if (metadata) {
			paint(PaintOp::CoverLoading);
			if (fade < 1.) paint(PaintOp::CoverPreviousText, 1. - fade);
			if (fade > 0.) paint(PaintOp::CoverCurrentText, fade);
		}
#endif
		p.restore();
	}


	void paintPlaybackBarBackground(QPainter &p, const Layout &layout) const {
		const auto rect = QRectF(layout.bar);
		if (showingClip()) {
			const auto radius = BoxParts::CardRadius();
			p.save();
			p.setClipRect(rect, Qt::IntersectClip);
			p.fillPath(Ui::SquirclePath(rect.adjusted(0, -radius, 0, 0),
				radius, PlaybackCornerSmoothing()), _playbackColors.surface);
			p.restore();
			return;
		}
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (_barSurfaceRaster.paint(p, rect, PlaybackBarRadius(),
				PlaybackCornerSmoothing(), _playbackColors.surface)) {
			return;
		}
#endif
		p.setPen(Qt::NoPen);
		p.fillPath(PlaybackBarPath(rect), _playbackColors.surface);
	}

	void paintPlaybackBar(QPainter &p, const Layout &layout, bool homeSurface = false) const {
		using namespace PlayerStyle;
		const auto fade = _infoFade.unitValue(1.);
		const auto paint = [&](PaintOp op, double opacity = 0.) {
			switch (op) {
			case PaintOp::BarSurface: paintPlaybackBarBackground(p, layout); break;
			case PaintOp::BarArtwork: {
				const auto rect = QRectF(layout.barCover);
				const auto radius = barCoverRadius(layout);
				const auto smoothing = PlaybackCornerSmoothing();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
				if (opacity >= 1. && _barCoverRaster.paint(
						p, rect, radius, smoothing, st::windowBgOver->c, &_cover)) {
					break;
				}
#endif
				const auto path = Ui::SquirclePath(rect, radius, smoothing);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
				const auto layers = std::array{
					ViewCoverLayer(opacity < 1. ? _coverWas.toImage() : QImage(), rect.size(),
						st::windowBgOver->c, 1. - opacity),
					ViewCoverLayer(opacity > 0. ? _cover.toImage() : QImage(), rect.size(),
						st::windowBgOver->c, opacity),
					ViewRasterLayer(),
				};
				if (PaintViewRaster(p, rect, path, layers)) break;
#endif
				p.save();
				p.setClipPath(path, Qt::IntersectClip);
				const auto draw = [&](const QPixmap &pixmap, double alpha) {
					p.setOpacity(alpha);
					if (pixmap.isNull()) {
						p.fillRect(layout.barCover, st::windowBgOver);
					} else {
						p.drawPixmap(QRectF(layout.barCover), pixmap,
							CoverSourceRect(pixmap.size(), layout.barCover.size()));
					}
				};
				draw(_coverWas, 1. - opacity);
				draw(_cover, opacity);
				p.restore();
			} break;
			case PaintOp::BarText: {
				const auto info = barInfoRect(layout);
				const auto lines = metadataLines(info, true);
				p.setPen(_playbackColors.onSurface);
				paintMovingTitle(p, lines.title, _title, true, true);
				const auto font = kCompactArtist.musicFont(_hover == InfoHover::BarArtist);
				p.setFont(font);
				p.setPen(_hover == InfoHover::BarArtist
					? _playbackColors.onSurface
					: _playbackColors.onSurfaceVariant);
				PlayerText::DrawLabel(p,
					lines.artist,
					Qt::AlignLeft | Qt::AlignVCenter,
					QFontMetrics(font).elidedText(_artist, Qt::ElideRight, lines.artist.width()));
			} break;
			case PaintOp::BarTimes:
				p.setFont(kTimeLabel.musicFont());
				p.setPen(_playbackColors.onSurfaceVariant);
				PlayerText::DrawLabel(p, layout.timeNow, Qt::AlignRight | Qt::AlignVCenter, _timeNow);
				PlayerText::DrawLabel(p, layout.timeTotal, Qt::AlignLeft | Qt::AlignVCenter, _timeTotal);
				break;
			default: Unexpected("Unexpected playback bar paint command.");
			}
		};
		const auto artwork = !layout.ultra && _tab != Tab::Now;
		const auto metadata = !layout.ultra && !layout.compact && layout.barInfo.width() > 0;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		RustPlayerView::mokagram_player_view_paint_bar(
			homeSurface, artwork, metadata, fade, ViewPaintSink(paint));
#else
		if (homeSurface) paint(PaintOp::BarSurface);
		if (artwork) paint(PaintOp::BarArtwork, fade);
		if (metadata) paint(PaintOp::BarText);
		paint(PaintOp::BarTimes);
#endif
	}

private:
	QImage motionFrame(Media::Clip::ReaderPointer &reader, QSize size) {
		if (!reader || !reader->ready() || size.isEmpty()) return {};
		const auto request = Media::Clip::FrameRequest{
			.frame = QSize(reader->width(), reader->height()).scaled(
				size, Qt::KeepAspectRatioByExpanding),
			.outer = size,
			.factor = style::DevicePixelRatio(),
		};
		if (!reader->started()) reader->start(request);
		const auto animate = _isPlaying && isVisible() && Mokagram::Perf::UserIsLooking()
			&& !PowerSaving::On(PowerSaving::kAnimations);
		return reader->current(request, animate ? crl::now() : 0);
	}

	void setMotion(Media::Clip::ReaderPointer &reader, const QString &path) {
		reader = nullptr;
		if (path.isEmpty()) return;
		const auto target = &reader;
		reader = Media::Clip::MakeReader(path, [=](Media::Clip::Notification) {
			if (*target && (*target)->state() == Media::Clip::State::Error) {
				QFile::remove(path);
				target->setBad();
			}
			if (_tab == Tab::Now) {
				update(computeLayout().cover);
			}
		});
	}

	QImage canvasBackgroundFrame() const {
		if (_canvasBackground.isNull()) return {};
		auto result = _canvasBackgroundFrom.copy();
		auto painter = QPainter(&result);
		painter.setOpacity(_canvasFade.unitValue(1.));
		painter.drawImage(result.rect(), _canvasBackground);
		return result;
	}

	void setCanvasPalette(QImage background, QColor accent) {
		repaintBackdrop();
		_canvasBackgroundFrom = _canvasBackground.isNull()
			? CoverBackgroundForPlayback() : canvasBackgroundFrame();
		if (_canvasBackgroundFrom.isNull()) {
			_canvasBackgroundFrom = QImage(QSize(32, 32), QImage::Format_ARGB32_Premultiplied);
			_canvasBackgroundFrom.fill(QColor(0x14, 0x14, 0x15));
		}
		_canvasBackground = std::move(background);
		_canvasAccentFrom = _accent;
		_canvasAccentTo = accent;
		_canvasFade.stop();
		_canvasFade.start(0., 1., kAmbientEffects);
		updateAmbientTimer();
		updatePlaybackBarColors();
	}

	void updatePlaybackBarColors(bool paletteChanged = false) {
		auto accent = QColor();
		const auto now = (_tab == Tab::Now);
		const auto video = hasClipPalette();
		if (now && Mokagram::Settings::Bool(u"player.cover_colors"_q)) {
			accent = video
				? _clipBarAccent
				: (_coverAccent.isValid() || _canvasBackground.isNull())
					? _coverAccent
					: anim::color(_canvasAccentFrom, _canvasAccentTo, _canvasFade.unitValue(1.));
		}
		if (!paletteChanged && _playbackBarAccent == accent && _playbackBarIsNow == now
			&& _playbackBarIsVideo == video) return;
		_playbackBarAccent = accent;
		_playbackBarIsNow = now;
		_playbackBarIsVideo = video;
		_playbackColors = MakePlaybackBarColors(accent, now, video);
		repaintPlaybackBar();
		for (const auto child : _playbackBar->children()) {
			if (const auto widget = qobject_cast<QWidget*>(child)) {
				widget->update();
			}
		}
	}

	void repaintPlaybackBar() {
		if (_tab == Tab::Home || _tab == Tab::Now) {
			_playbackBar->update();
		} else {
			update(_playbackBar->geometry());
		}
	}

	void updateCoveredContent() {
		if (!isVisible() || _closing || graphicsEffect()
			|| !testAttribute(Qt::WA_OpaquePaintEvent)) {
			_coveredContent.destroy();
			return;
		}
		// The covered chat can repaint on window deactivation even when the
		// player is idle. Stop its updates until the overlay is hidden or fades.
		const auto content = _controller->content().get();
		if (content->parentWidget() == parentWidget() && content->updatesEnabled()) {
			content->setUpdatesEnabled(false);
			_coveredContent.add([weak = QPointer<MainWidget>(content)] {
				if (weak) {
					weak->setUpdatesEnabled(true);
				}
			});
		}
	}

	void repaintBackdrop() {
		repaintBackdropLayers();
		_queuePanel->update();
	}

	void repaintBackdropLayers(bool repaintClipCorners = true) {
		_backdropDirty = true;
		updatePlaybackBarColors();
		auto damage = QRegion(rect());
		if (_view->isVisible()) {
			damage -= _view->geometry();
			_view->update();
		}
		if (_clipView->isVisible()) {
			damage -= _clipView->geometry();
			// The squircle extends sideways beyond the radius at the top edge.
			if (repaintClipCorners) {
				_clipView->update(0, 0, _clipView->width(), clipBackdropRadius());
			}
		}
		update(damage);
	}

	void repaintAnimatedBackdrop(crl::time now, bool finished = false) {
		const auto frame = now / (showingClip() ? kSeekFrameInterval : kBackdropFrameInterval);
		if (frame != _animatedBackdropFrame || finished) {
			_animatedBackdropFrame = frame;
			repaintBackdropLayers();
		}
	}

	void updateBackdropEnergy(double elapsed) {
		const auto state = Media::Player::instance()->getState(AudioMsgId::Type::Song);
		const auto &bands = state.visualizerLevels;
		const auto bass = state.waitingForData
			? 0.
			: 0.75 * bands[0] + 0.25 * bands[1];
		const auto accent = std::max(0., bass - _backgroundBass);
		_backgroundBass += (bass - _backgroundBass) * (1. - std::exp(-elapsed * 2.));
		const auto target = std::clamp(bass * 0.2 + accent * 2.5, 0., 1.);
		const auto release = std::exp(-elapsed * 7.);
		_backgroundPulse = std::max(target, _backgroundPulse * release);
	}

	void setBackdropFromFrame(const QImage &frame, QColor shade) {
		const auto sample = frame.scaled(32, 32, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
		auto background = Images::BlurLargeImage(
			sample.convertToFormat(QImage::Format_ARGB32_Premultiplied), 10);
		{
			auto painter = QPainter(&background);
			painter.fillRect(background.rect(), shade);
		}
		setCanvasPalette(std::move(background), ComputeAccent(sample));
	}

	[[nodiscard]] bool hasClipPalette() const {
		return _tab == Tab::Now && !_clipBackground.isNull()
			&& Mokagram::Settings::Bool(u"player.cover_colors"_q);
	}

	void updateBackdropPalette() {
		if (_tab != Tab::Now || showingClip() || hasClipPalette() || crl::now() < _canvasPaletteNext) {
			return;
		}
		_canvasPaletteNext = crl::now() + 3000;
		auto frame = _spotifyPaletteFrame;
		if (frame.isNull()) frame = _canvas.frame();
		if (!frame.isNull()) {
			setBackdropFromFrame(frame, QColor(0x14, 0x14, 0x15, 180));
		} else if (!_canvasBackground.isNull()) {
			setCanvasPalette(CoverBackgroundForPlayback(), CurrentCoverAccent());
		}
	}

	void updateClipBackdrop(const QImage &frame) {
		if (frame.isNull() || !Mokagram::Settings::Bool(u"player.cover_colors"_q)
			|| _clipFrameKey == frame.cacheKey()) {
			return;
		}
		const auto now = crl::now();
		// The palette follows a 420 ms envelope. Sample it independently of
		// video presentation, keeping the first frame and paused seeks immediate.
		if (_isPlaying && _clipFrameKey && now - _clipFrameAt < kClipPaletteInterval) {
			return;
		}
		_clipFrameKey = frame.cacheKey();
		const auto blend = _clipBackground.isNull() ? 1.
			: 1. - std::exp(-std::clamp(double(now - _clipFrameAt), 8., 100.) / 420.);
		_clipFrameAt = now;
		const auto sample = frame.scaled(32, 24, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
		const auto edge = [&](QRect rect) {
			return sample.copy(rect).scaled(1, 1, Qt::IgnoreAspectRatio,
				Qt::SmoothTransformation).pixelColor(0, 0);
		};
		const auto approach = [&](QColor previous, QColor next) {
			return previous.isValid() && blend < 1. ? anim::color(previous, next, blend) : next;
		};
		const auto accentBand = QRect(0, 12, 32, 12);
		auto accent = ComputeAccent(sample.copy(accentBand));
		if (!accent.isValid()) accent = edge(accentBand);
		_clipBarAccent = approach(_clipBarAccent, accent);
		_clipSideColors[0] = approach(_clipSideColors[0], edge(QRect(0, 0, 8, 24)));
		_clipSideColors[1] = approach(_clipSideColors[1], edge(QRect(24, 0, 8, 24)));
		auto background = Images::BlurLargeImage(
			sample.convertToFormat(QImage::Format_ARGB32_Premultiplied), 8);
		if (blend < 1.) {
			auto painter = QPainter(&_clipBackground);
			painter.setOpacity(blend);
			painter.drawImage(0, 0, background);
		} else {
			_clipBackground = std::move(background);
			updateAmbientTimer();
		}
		repaintBackdropLayers(!showingClip());
	}

	void paintBackgroundPart(QPainter &p, QRect area, QPoint origin = {}) {
		if (size().isEmpty() || area.isEmpty()) return;
		updateBackdropPalette();
		if (hasClipPalette()) {
			if (_backdropDirty || _clipRasterViewport != size() || _clipBackdropRaster.isNull()) {
				prepareBackdropRaster();
				_clipBackdropRaster = _backdropRaster.convertToFormat(QImage::Format_RGB32);
				_clipRasterViewport = size();
				_preparedBackdrop = QImage();
				_backdropDirty = false;
			}
			p.save();
			p.setClipRect(area, Qt::IntersectClip);
			p.setRenderHint(QPainter::SmoothPixmapTransform);
			p.drawImage(QRect(-origin, size()), _clipBackdropRaster);
			paintBackdropGrain(p, area, origin);
			p.restore();
			return;
		}
		const auto ratio = devicePixelRatioF();
		const auto pixels = QSize(
			int(std::ceil(width() * ratio)),
			int(std::ceil(height() * ratio)));
		if (_preparedBackdrop.size() != pixels
			|| _preparedBackdrop.devicePixelRatio() != ratio) {
			_preparedBackdrop = QImage(pixels, QImage::Format_RGB32);
			_preparedBackdrop.setDevicePixelRatio(ratio);
			_backdropDirty = true;
		}
		if (_preparedBackdrop.isNull()) {
			p.fillRect(area, MusicBackdropBase());
			return;
		}
		if (_backdropDirty) {
			prepareBackdrop();
			_backdropDirty = false;
		}
		p.save();
		p.setClipRect(area, Qt::IntersectClip);
		p.drawImage(-origin, _preparedBackdrop);
		p.restore();
	}

	void prepareBackdropRaster() {
		if (!_canvasBackground.isNull()) {
			const auto accent = anim::color(
				_canvasAccentFrom, _canvasAccentTo, _canvasFade.unitValue(1.));
			_accent = accent;
		}
		// Keep the blurred backdrop small, but retain colour precision while
		// compositing the gradients so dark transitions do not become steps.
		const auto extent = style::ConvertScale(256);
		const auto rasterSize = size().scaled(
			QSize(extent, extent), Qt::KeepAspectRatio);
		if (_backdropRaster.size() != rasterSize) {
			_backdropRaster = QImage(rasterSize, QImage::Format_RGBA64_Premultiplied);
		}
		_backdropRaster.fill(MusicBackdropBase());
		paintBackdrop(_backdropRaster);
		if (showingClip() && !_clipBackground.isNull()
			&& Mokagram::Settings::Bool(u"player.cover_colors"_q)) {
			paintClipSideGlow(_backdropRaster);
		}
	}

	void prepareBackdrop() {
		prepareBackdropRaster();
		auto p = QPainter(&_preparedBackdrop);
		p.setRenderHint(QPainter::SmoothPixmapTransform);
		const auto area = QRectF(QPointF(), _preparedBackdrop.deviceIndependentSize());
		p.drawImage(area, _backdropRaster);
		paintBackdropGrain(p, area);
	}

	void paintBackdropGrain(QPainter &p, QRectF area, QPoint origin = {}) const {
		if (!Appearance::UseMaterial3() || IsLightMusicTheme()) {
			return;
		}
		// Translucent black and white approximate SoftLight on the dark backdrop.
		static const auto grain = [] {
			const auto extent = style::ConvertScale(128);
			auto image = QImage(extent, extent, QImage::Format_ARGB32_Premultiplied);
			auto random = uint32_t(0x6d2b79f5);
			for (auto y = 0; y != extent; ++y) {
				const auto line = reinterpret_cast<QRgb*>(image.scanLine(y));
				for (auto x = 0; x != extent; ++x) {
					random ^= random << 13;
					random ^= random >> 17;
					random ^= random << 5;
					line[x] = (random & 1) ? qRgba(3, 3, 3, 3) : qRgba(0, 0, 0, 14);
				}
			}
			return QBrush(image);
		}();
		p.save();
		p.setBrushOrigin(-origin);
		p.fillRect(area, grain);
		p.restore();
	}

	void paintClipSideGlow(QImage &image) {
		auto p = QPainter(&image);
		p.scale(image.width() / double(width()), image.height() / double(height()));
		const auto stage = _clipView->geometry();
		const auto pulse = animatesBackdrop() && !PowerSaving::On(PowerSaving::kAnimations)
			&& QGuiApplication::applicationState() == Qt::ApplicationActive
			? _backgroundPulse : 0.;
		for (auto i = 0; i != 2; ++i) {
			const auto edge = (i == 0) ? stage.left() : stage.right();
			const auto gutter = (i == 0) ? edge : width() - edge;
			const auto center = QPointF(edge, stage.center().y());
			const auto radius = std::max(gutter * (1.45 + pulse * .85), stage.height() * .28);
			auto glow = QRadialGradient(center, radius);
			auto color = _clipSideColors[i];
			color.setAlpha(int(108 + pulse * 116));
			glow.setColorAt(0., color);
			color.setAlpha(int(55 + pulse * 60));
			glow.setColorAt(.55, color);
			color.setAlpha(0);
			glow.setColorAt(1., color);
			p.fillRect(rect(), glow);
		}
	}

	void paintBackdrop(QImage &image) {
		if (image.isNull()) {
			return;
		}
		const auto area = rect();
		const auto light = IsLightMusicTheme();
		const auto base = MusicBackdropBase();
		const auto pulse = animatesBackdrop()
			&& !PowerSaving::On(PowerSaving::kAnimations)
			&& QGuiApplication::applicationState() == Qt::ApplicationActive
			? _backgroundPulse
			: 0.;
		const auto colors = Mokagram::Settings::Bool(u"player.cover_colors"_q);
		const auto ambient = colors && _accent.isValid()
			&& Mokagram::Settings::Bool(u"player.dynamic_background"_q);
		const auto clipCanvas = hasClipPalette();
		const auto canvas = clipCanvas || !_canvasBackground.isNull();
		const auto canvasFrame = [&] { return clipCanvas ? _clipBackground : canvasBackgroundFrame(); };
		const auto cover = _accent.isValid() ? QRectF(computeLayout().cover) : QRectF();
		auto shade = light || !Appearance::UseMaterial3() ? base : QColor(0x10, 0x10, 0x12);
		shade.setAlpha(light ? 234 : 100);
		struct Glow {
			QPointF center;
			double radius = 0.;
			QColor color;
		};
		const auto ambientGlow = [&] {
			const auto phase = crl::now() / 14000.;
			auto color = _accent;
			color.setAlpha(light ? int(16 + 8 * pulse) : int(60 + 24 * pulse));
			return Glow{
				QPointF(width() * (0.5 + 0.25 * std::sin(phase)),
					height() * (0.5 + 0.25 * std::cos(phase * 0.7))),
				std::max(width(), height()) * 0.7,
				color,
			};
		};
		const auto coverGlow = [&] {
			auto color = _accent;
			color.setAlpha(light ? int(14 + 10 * pulse) : int(45 + 38 * pulse));
			return Glow{ cover.center(), std::max(cover.width(), cover.height()) * 0.8, color };
		};
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto source = colors ? (canvas ? canvasFrame() : _backdrop.frame()) : QImage();
		const auto layer = ViewRasterLayer{
			.image = source.convertToFormat(QImage::Format_ARGB32_Premultiplied),
			.source = source.rect(),
			.color = {},
			.opacity = 1.,
		};
		const auto glow = [](const Glow &value) {
			return RustPlayerView::RasterGlow{
				{ value.center.x(), value.center.y() }, value.radius, value.color.rgba(),
			};
		};
		if (RustPlayerView::mokagram_player_view_backdrop({
				.pixels = reinterpret_cast<std::uint16_t*>(image.bits()),
				.width = std::size_t(image.width()),
				.height = std::size_t(image.height()),
				.area = ViewSize(size()),
				.base = (colors && !canvas ? QColor(0x14, 0x14, 0x15) : base).rgba(),
				.shade = colors ? shade.rgba() : 0U,
				.ambient = ambient ? glow(ambientGlow()) : RustPlayerView::RasterGlow(),
				.cover = cover.isEmpty() ? RustPlayerView::RasterGlow() : glow(coverGlow()),
			}, ViewRasterSource(layer))) {
			return;
		}
#endif
		auto p = QPainter(&image);
		const auto hq = PainterHighQualityEnabler(p);
		p.scale(image.width() / double(width()), image.height() / double(height()));
		const auto paintGlow = [&](Glow value) {
			auto glow = QRadialGradient(value.center, value.radius);
			glow.setColorAt(0., value.color);
			value.color.setAlpha(0);
			glow.setColorAt(1., value.color);
			p.fillRect(area, glow);
		};
		const auto paint = [&](PaintOp op, double = 0.) {
			switch (op) {
			case PaintOp::BackdropArtwork: _backdrop.paint(p, area, area); break;
			case PaintOp::BackdropCanvas: p.drawImage(area, canvasFrame()); break;
			case PaintOp::BackdropShade: p.fillRect(area, shade); break;
			case PaintOp::BackdropAmbient: paintGlow(ambientGlow()); break;
			case PaintOp::BackdropSolid: p.fillRect(area, base); break;
			case PaintOp::BackdropCoverGlow: paintGlow(coverGlow()); break;
			default: Unexpected("Unexpected backdrop paint command.");
			}
		};
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		RustPlayerView::mokagram_player_view_paint_backdrop(
			colors, canvas, ambient, !cover.isEmpty(), ViewPaintSink(paint));
#else
		if (colors) {
			paint(canvas ? PaintOp::BackdropCanvas : PaintOp::BackdropArtwork);
			paint(PaintOp::BackdropShade);
			if (ambient) paint(PaintOp::BackdropAmbient);
		} else {
			paint(PaintOp::BackdropSolid);
		}
		if (!cover.isEmpty()) paint(PaintOp::BackdropCoverGlow);
#endif
	}

	[[nodiscard]] Media::Streaming::Instance *activeClip() const {
		return _clipFor
			? Media::Player::instance()->songVideo(_clipFor)
			: nullptr;
	}

	void layoutClip(const Layout &layout) {
		const auto buttonWidth = clipHeaderWidth();
		const auto video = showingClip() && !_closing;
		const auto top = clipTop(layout.nav);
		const auto stage = QRect(layout.bar.x(), top, layout.bar.width(),
			std::max(layout.bar.y() - top, 0));
		_clipView->setGeometry(stage);
		_clipView->setVisible(video && !stage.isEmpty());

		_clipToggle->setVisible(buttonWidth > 0);
		if (buttonWidth > 0) {
			if (Appearance::UseMaterial3()) {
				_clipToggle->setColors(navColors());
			}
			_clipToggle->setFullWidth(buttonWidth);
			_clipToggle->move(
				layout.collapse.x() - style::ConvertScale(PlayerStyle::kSpace8) - buttonWidth,
				layout.collapse.y() + (_collapse->height() - _clipToggle->height()) / 2);
			_clipToggle->raise();
		}
	}

	[[nodiscard]] int clipBackdropRadius() const {
		return std::min({ BoxParts::CardRadius(), _clipView->width() / 2, _clipView->height() });
	}

	// Opt-in local diagnostics. No per-frame log writes or identifying metadata.
	static void RecordClipPaintPerformance(
			crl::time now,
			bool shown,
			const std::array<qint64, 4> &stageUs) {
		struct Window {
			crl::time started = 0;
			crl::time last = 0;
			int paints = 0;
			int frames = 0;
			qint64 maxPaintUs = 0;
			std::array<qint64, 4> totals = {};
		};
		static auto window = Window();
		if (!window.paints || now - window.last > 2000) {
			window = Window{ .started = now };
		}
		window.last = now;
		++window.paints;
		window.frames += shown ? 1 : 0;
		auto total = qint64(0);
		for (auto i = std::size_t(0); i != stageUs.size(); ++i) {
			window.totals[i] += stageUs[i];
			total += stageUs[i];
		}
		window.maxPaintUs = std::max(window.maxPaintUs, total);
		if (now - window.started < 5000) {
			return;
		}
		LOG(("[moka-clip-perf] window_ms=%1 paints=%2 frames=%3 setup_avg_us=%4 frame_avg_us=%5 palette_avg_us=%6 draw_avg_us=%7 max_paint_us=%8")
			.arg(now - window.started).arg(window.paints).arg(window.frames)
			.arg(window.totals[0] / window.paints).arg(window.totals[1] / window.paints)
			.arg(window.totals[2] / window.paints).arg(window.totals[3] / window.paints)
			.arg(window.maxPaintUs));
		window = Window();
	}

	void setClipCaptions(const Lyrics &lyrics) {
		_clipCaptionLines.clear();
		if (lyrics.synced) {
			for (const auto &line : lyrics.lines) {
				if (line.timeMs >= 0 && !line.text.trimmed().isEmpty()) {
					_clipCaptionLines.push_back(line);
				}
			}
			std::ranges::stable_sort(_clipCaptionLines, {}, &LyricLine::timeMs);
		}
		_clipCaptionIndex = -1;
		if (showingClip()) _clipView->update();
	}

	void paintClipCaptions(QPainter &p, const QRect &video) {
		if (_clipCaptionLines.empty()) return;
		const auto position = _view->karaokePosition();
		const auto after = std::ranges::upper_bound(_clipCaptionLines, position, {}, &LyricLine::timeMs);
		if (after == _clipCaptionLines.begin()) return;
		const auto &line = *std::prev(after);
		if (line.untilMs > 0 && position >= line.untilMs) return;

		const auto s = [](int v) { return style::ConvertScale(v); };
		auto font = st::semiboldFont->f;
		font.setPixelSize(s(15));
		const auto maxWidth = std::min(s(760), video.width() - s(64));
		if (maxWidth <= 0 || video.height() < s(100)) return;
		const auto index = int(std::prev(after) - _clipCaptionLines.begin());
		if (index != _clipCaptionIndex || maxWidth != _clipCaptionWidth) {
			_clipCaptionIndex = index;
			_clipCaptionWidth = maxWidth;
			layoutClipCaptionWords(line, after == _clipCaptionLines.end()
				? line.timeMs + 2800 : after->timeMs, font, maxWidth);
		}

		const auto pageEnd = std::ranges::upper_bound(_clipCaptionWords, position, {}, &ClipCaptionWord::start);
		if (pageEnd == _clipCaptionWords.begin()) return;
		const auto page = std::prev(pageEnd)->page;
		const auto pageStart = std::ranges::lower_bound(_clipCaptionWords, page, {}, &ClipCaptionWord::page);
		const auto motion = !anim::Disabled() && !PowerSaving::On(PowerSaving::kAnimations);
		// StreamingText WordReveal: reproduce the motion curve in the Qt painter.
		static const auto reveal = [] {
			auto curve = QEasingCurve(QEasingCurve::BezierSpline);
			curve.addCubicBezierSegment(QPointF(.23, 1.), QPointF(.32, 1.), QPointF(1., 1.));
			return curve;
		}();
		const auto lineHeight = QFontMetrics(font).height() + s(4);
		auto rows = 0;
		auto visibleWidth = 0.;
		const auto appearance = [&](const ClipCaptionWord &word) {
			const auto t = std::clamp((position - word.start) / (motion ? 400. : 150.), 0., 1.);
			return motion ? reveal.valueForProgress(t) : t;
		};
		for (auto it = pageStart; it != pageEnd; ++it) {
			const auto &word = *it;
			const auto progress = appearance(word);
			if (progress <= 0.) continue;
			rows = word.row + 1;
			visibleWidth = std::max(visibleWidth, word.x + word.width * progress);
		}
		if (!rows) return;
		const auto padding = s(13);
		const auto width = visibleWidth + 2 * padding;
		const auto height = rows * lineHeight + s(12);
		const auto plate = QRectF(video.center().x() - width / 2.,
			video.y() + video.height() - height - s(28), width, height);
		p.save();
		PaintSeekPreviewPill(p, plate, .62);
		p.setClipRect(plate.adjusted(padding / 2., 0., -padding / 2., 0.), Qt::IntersectClip);
		p.setFont(font);
		for (auto it = pageStart; it != pageEnd; ++it) {
			const auto &word = *it;
			const auto progress = appearance(word);
			const auto textRect = QRectF(plate.x() + padding + word.x,
				plate.y() + s(6) + word.row * lineHeight + (motion ? (1. - progress) * s(6) : 0.),
				word.width + s(2), lineHeight);
			const auto draw = [&](double alpha) {
				auto ink = QColor(Qt::white);
				ink.setAlphaF(alpha);
				p.setPen(ink);
				PlayerText::DrawLabel(p, textRect, Qt::AlignLeft | Qt::AlignVCenter, word.text);
			};
			const auto sung = std::clamp(
				(position - word.start) / double(std::max(qint64(1), word.end - word.start)), 0., 1.);
			if (it == std::prev(pageEnd) && sung < 1.) {
				draw(.46 * progress);
				p.save();
				p.setClipRect(QRectF(textRect.topLeft(),
					QSizeF(textRect.width() * sung, textRect.height())), Qt::IntersectClip);
				draw(1.);
				p.restore();
			} else {
				draw(1.);
			}
		}
		p.restore();
	}

	void layoutClipCaptionWords(const LyricLine &line, qint64 next, const QFont &font, int limit) {
		static const auto token = QRegularExpression(u"\\S+"_q);
		auto it = token.globalMatch(line.text);
		const auto length = std::max(qint64(1), qint64(line.text.size()));
		const auto lineEnd = line.untilMs > line.timeMs
			? std::min(next, line.untilMs) : next - 150;
		const auto duration = std::clamp(lineEnd - line.timeMs, qint64(1), length * 85);
		const auto metrics = QFontMetrics(font);
		const auto space = metrics.horizontalAdvance(u' ');
		auto x = 0;
		auto row = 0;
		auto page = 0;
		_clipCaptionWords.clear();
		while (it.hasNext()) {
			const auto match = it.next();
			const auto text = match.captured();
			const auto width = metrics.horizontalAdvance(text);
			if (x > 0 && x + width > limit) {
				x = 0;
				if (++row == 2) {
					row = 0;
					++page;
				}
			}
			const auto timing = std::ranges::find_if(line.words, [&](const LyricWord &word) {
				return word.from <= match.capturedStart() && match.capturedStart() < word.to;
			});
			const auto timed = timing != line.words.end() && timing->startMs >= line.timeMs;
			auto start = timed ? timing->startMs : line.timeMs + duration * match.capturedStart() / length;
			if (!_clipCaptionWords.empty()) start = std::max(start, _clipCaptionWords.back().start);
			const auto end = timed && timing->endMs > start
				? timing->endMs : std::max(start + 1, line.timeMs + duration * match.capturedEnd() / length);
			_clipCaptionWords.push_back({ text, start, end, x, width, row, page });
			x += width + space;
		}
	}

	void paintClip(QPainter &p) {
		static const auto perfEnabled = (qEnvironmentVariableIntValue("MOKAGRAM_CLIP_PERF") == 1);
		auto perfTimer = QElapsedTimer();
		if (perfEnabled) {
			perfTimer.start();
		}
		const auto perfUs = [&] {
			return perfEnabled ? (perfTimer.nsecsElapsed() / 1000) : qint64(0);
		};
		const auto area = _clipView->rect();
		const auto radius = clipBackdropRadius();
		const auto hq = PainterHighQualityEnabler(p);
		const auto paintCorners = [&] {
			paintBackgroundPart(p, QRect(0, 0, area.width(), radius), _clipView->pos());
			const auto path = Ui::SquirclePath(QRectF(area).adjusted(0, 0, 0, radius),
				radius, PlaybackCornerSmoothing());
			p.setClipPath(path, Qt::IntersectClip);
		};
		const auto clip = activeClip();
		const auto source = _clipSize;
		const auto size = source.scaled(area.size(), Qt::KeepAspectRatio);
		if (!clip || !clip->ready() || size.isEmpty()) {
			paintCorners();
			p.fillRect(area, _playbackColors.surface);
			return;
		}
		// Combine the usual small enlargement with the decoder's YUV conversion.
		// Cap the worker output on high-DPI screens to bound the frame buffers.
		const auto limit = (source * 1.35).boundedTo(QSize(1920, 1080));
		const auto pixels = source.scaled(
			(size * style::DevicePixelRatio()).boundedTo(limit), Qt::KeepAspectRatio);
		const auto frameStart = perfUs();
		const auto info = clip->frameWithInfo({
			.resize = pixels,
			.outer = pixels,
		});
		const auto &frame = info.image;
		const auto frameReady = perfUs();
		const auto target = QRect(QPoint((area.width() - size.width()) / 2,
			(area.height() - size.height()) / 2), size);
		const auto newFrame = !frame.isNull() && (info.index < 0 || info.index != _clipPaintIndex);
		// The last displayed frame may have arrived between palette samples.
		// On pause, let the cache key check it even if the decoder index is unchanged.
		if (newFrame || (!_isPlaying && !frame.isNull())) {
			_clipPaintIndex = info.index;
			updateClipBackdrop(frame);
		}
		const auto backdropReady = perfUs();
		paintCorners();
		const auto surface = _playbackColors.surface;
		if (frame.isNull()) {
			p.fillRect(area, surface);
			return;
		}
		for (const auto &margin : QRegion(area).subtracted(target)) {
			p.fillRect(margin, surface);
		}
		p.drawImage(target, frame);
		const auto feather = std::min(style::ConvertScale(20), target.height() / 8);
		if (feather > 0) {
			const auto bottom = target.y() + target.height();
			auto fade = QLinearGradient(0, bottom - feather, 0, bottom);
			auto transparent = surface;
			transparent.setAlpha(0);
			fade.setColorAt(0., transparent);
			auto middle = surface;
			middle.setAlpha(96);
			fade.setColorAt(.5, middle);
			fade.setColorAt(1., surface);
			p.fillRect(QRect(target.x(), bottom - feather, target.width(), feather), fade);
		}
		paintClipCaptions(p, target);
		clip->markFrameShown();
		if (perfEnabled) {
			RecordClipPaintPerformance(crl::now(), newFrame, {
				frameStart,
				frameReady - frameStart,
				backdropReady - frameReady,
				perfUs() - backdropReady,
			});
		}
	}

	void cancelClipDownload() {
		_clipLoading = false;
		_clipToggle->setLoading(false);
		if (const auto cancel = std::exchange(_cancelClipDownload, {})) {
			cancel();
		}
	}

	void leaveClip() {
		cancelClipDownload();
		_clipView->hide();
		if (activeClip()) {
			Media::Player::instance()->switchSongVideo(_clipFor, {});
		}
	}

	[[nodiscard]] int clipMaxHeight() const {
		const auto display = screen();
		return display
			? std::clamp(qRound(display->size().height() * devicePixelRatioF()),
				1, kYouTubeMusicVideoMaxHeight)
			: kYouTubeMusicVideoMaxHeight;
	}

	void prepareClip() {
		const auto maxHeight = clipMaxHeight();
		if (std::exchange(_clipDownloadHeight, maxHeight) != maxHeight) {
			if (const auto cancel = std::exchange(_cancelClipDownload, {})) {
				cancel();
			}
			_clipPreview = nullptr;
			_clipPath.reset();
		}
		if (_clipPath || _cancelClipDownload) {
			return;
		}
		_cancelClipDownload = DownloadYouTubeMusicVideo(_clipVideoId, maxHeight,
			crl::guard(this, [=](YouTubeMusicVideo path) {
				_cancelClipDownload = nullptr;
				_clipPath = std::move(path);
				if (_clipPath) {
					const auto file = _clipPath;
					_clipPreview = Media::Clip::MakeReader(*file, [=](Media::Clip::Notification) {
						if (_tab == Tab::Now && !showingClip()) update(computeLayout().cover);
						if (_clipPath == file && _clipPreview
							&& _clipPreview->state() == Media::Clip::State::Error) {
							// This destroys the reader and its callback.
							_clipPreview.setBad();
						}
					});
					update(computeLayout().cover);
				}
				if (!std::exchange(_clipLoading, false)) {
					return;
				}
				_clipFailed = !_clipPath || !Media::Player::instance()->switchSongVideo(
					_clipFor, _clipPath);
				refresh();
			}));
	}

	void toggleClip() {
		if (_clipVideoId.isEmpty() || _closing || _tab != Tab::Now) {
			return;
		}
		const auto player = Media::Player::instance();
		_clipFailed = false;
		if (activeClip()) {
			player->switchSongVideo(_clipFor, {});
		} else if (_clipLoading) {
			cancelClipDownload();
		} else if (_clipPath && _clipDownloadHeight == clipMaxHeight()) {
			_clipFailed = !player->switchSongVideo(_clipFor, _clipPath);
		} else {
			_clipLoading = true;
			prepareClip();
		}
		refresh();
	}

	void refreshClip(const Track &track, const AudioMsgId &current) {
		const auto eligible = !track.id.isEmpty()
			&& !track.title.isEmpty() && !track.artist.isEmpty() && current.audio();
		const auto id = eligible ? AudioMsgId(current.audio(), current.contextId()) : AudioMsgId();
		const auto changed = (_clipFor != id);
		if (changed) {
			cancelClipDownload();
			_clipFor = id;
			++_clipLookupGeneration;
			_clipLookupStarted = false;
			_clipVideoId.clear();
			_clipPreview = nullptr;
			_clipPath.reset();
			_clipFailed = false;
		}
		const auto clip = activeClip();
		const auto state = Media::Player::instance()->getState(AudioMsgId::Type::Song);
		const auto stopped = Media::Player::IsStopped(state.state);
		const auto active = clip && !stopped;
		if (clip && clip->failed()) {
			_clipFailed = true;
			_clipPath.reset();
		}
		_clipToggle->setDisabled(stopped && !_clipLoading);
		const auto clipSize = !active ? QSize() : clip->info().video.size;
		const auto sizeChanged = std::exchange(_clipSize, clipSize) != clipSize;
		const auto modeChanged = std::exchange(_clipActive, active) != active;
		if (changed || modeChanged) {
			_clipFrameKey = 0;
			_clipPaintIndex = -1;
			if (changed) {
				_clipBarAccent = {};
				_clipBackground = {};
			}
			_canvasPaletteNext = 0;
			repaintBackdrop();
		}
		const auto label = PlaylistText(active ? "Аудио"
			: _clipFailed ? "Клип недоступен"
			: "Клип");
		const auto labelChanged = label != _clipLabel;
		if (labelChanged) {
			_clipLabel = label;
			_clipToggle->setText(rpl::single(label));
			_clipToggle->setAccessibleName(_clipToggle->accessibilityName());
			_clipToggle->setFullWidth(0);
			_clipHeaderNaturalWidth = _clipToggle->width();
		}
		_clipToggle->setLoading(_clipLoading);
		if (changed || labelChanged || modeChanged || (active && sizeChanged)) {
			relayout();
		}
		if (modeChanged) {
			updateMissingLyricsHint();
		}
		if (active && _tab == Tab::Now) {
			_clipView->update();
		}
		if (!stopped && _clipFor && !std::exchange(_clipLookupStarted, true)) {
			const auto generation = _clipLookupGeneration;
			FindYouTubeMusicVideo(track, crl::guard(this, [=](QString videoId) {
				if (_closing || generation != _clipLookupGeneration || videoId.isEmpty()) {
					return;
				}
				_clipVideoId = std::move(videoId);
				prepareClip();
				relayout();
			}));
		}
	}

	void refresh() {
		if (_closing) {
			return;
		}
		const auto instance = Media::Player::instance();
		const auto current = instance->current(AudioMsgId::Type::Song);
		const auto state = instance->getState(AudioMsgId::Type::Song);
		_refreshedSong = current;
		_refreshedSongState = state.state;
		_backdrop.refresh([=] { repaintBackdrop(); }, isVisible());
		const auto track = PlayingTrack();
		if (_canvasPaletteFor != track.id) {
			_canvasPaletteFor = track.id;
			_backgroundBass = _backgroundPulse = 0.;
			_canvasFade.stop();
			_canvasBackground = QImage();
			_canvasBackgroundFrom = QImage();
			_spotifyPaletteFrame = QImage();
			_canvasPaletteNext = 0;
			_coverAccent = {};
			_accent = {};
			updateAmbientTimer();
			repaintBackdrop();
		}
		setPlaybackBarShown(!track.id.isEmpty());
		refreshClip(track, current);
		if (track.id.isEmpty()) {
			if (_playbackArtworkFor && _tab == Tab::Search && !_searchChats && _searchField->text().trimmed().isEmpty()) {
				scheduleTabRebuild();
			}
			if (!_lyricsFor.isEmpty()) {
				_lyricsFor.clear();
				_lyricsAudio = {};
				++_lyricsRequest;
				setClipCaptions({});
				_view->setSyncProgress({});
			}
			_playbackArtworkFor = AudioMsgId();
			_playbackArtworkLifetime.destroy();
			_playbackArtworkMedia = nullptr;
			if (_isPlaying) repaintBackdrop();
			_isPlaying = false;
			_seek->setExpressive(true, false);
			_seek->setDuration(0);
			updateAmbientTimer();
			if (_cancelMotion) _cancelMotion();
			_cancelMotion = nullptr;
			_motionFor.clear();
			_motionCover = nullptr;
			_spotifyCanvas = nullptr;
			_canvas.refresh({}, {}, {}, false);
			_upcomingCanvas.refresh({}, {}, {}, false);
			_refreshedCanvasLoading = _canvas.loading();
			return;
		}
		if (_playbackArtworkFor != current) {
			_playbackArtworkFor = current;
			_playbackArtworkLifetime.destroy();
			_playbackArtworkMedia = nullptr;
			if (const auto document = current.audio(); document && !OwnsTrack(current)) {
				_playbackArtworkMedia = document->createMediaView();
				if (document->hasThumbnail() && !_playbackArtworkMedia->thumbnail()) {
					document->session().downloaderTaskFinished(
					) | rpl::on_next([=] {
						if (_playbackArtworkMedia && _playbackArtworkMedia->thumbnail()) {
							_playbackArtworkLifetime.destroy();
							refresh();
						}
					}, _playbackArtworkLifetime);
					_playbackArtworkMedia->thumbnailWanted(current.contextId());
				}
			}
			if (CoverForPlayback(current).isNull()) {
				details::LoadPlaybackArtwork(track);
			}
		}

		// Обложка могла догрузиться позже трека.
		const auto cover = CoverForPlayback(current);
		const auto coverKey = cover.cacheKey();
		const auto changed = (_title != track.title)
			|| (_artist != track.artist)
			|| (_coverKey != coverKey);
		if (changed) {
			const auto first = _title.isEmpty() && _artist.isEmpty() && _cover.isNull();
			if (!first) {
				_wasTitle = _title;
				_wasArtist = _artist;
				_coverWas = _cover;
				_infoFade.stop();
				_infoFade.start(0., 1., kSlowEffects);
			}
			if (_title != track.title) _titleElapsed = {};
			_title = track.title;
			_artist = track.artist;
			_coverKey = coverKey;
			constexpr auto kMaxCoverSize = 1280;
			_cover = QPixmap::fromImage(
				std::max(cover.width(), cover.height()) > kMaxCoverSize
					? cover.scaled(kMaxCoverSize, kMaxCoverSize,
						Qt::KeepAspectRatio, Qt::SmoothTransformation)
					: cover);
			if (_tab == Tab::Search && !_searchChats && _searchField->text().trimmed().isEmpty()) {
				scheduleTabRebuild();
			}
			_coverAccent = ComputeAccent(cover);
			if (_canvasBackground.isNull()) _accent = _coverAccent;
			updateAmbientTimer();
			updateCoverTitleScroll();
			if (_tab == Tab::Home || _tab == Tab::Now) {
				_playbackBar->update();
			}
			repaintBackdrop();
		}
		const auto playing = state.state == Media::Player::State::Playing
			|| state.state == Media::Player::State::Starting
			|| state.state == Media::Player::State::Resuming;
		const auto publicCanvas = Mokagram::Settings::Bool(u"player.public_canvas"_q);
		_canvas.refresh(
			publicCanvas && !_spotifyCanvas ? track.id : QString(),
			track.title, track.artist, playing && _tab == Tab::Now);
		const auto &queue = QueueState();
		const auto &settings = Core::App().settings();
		const auto next = queue.index + 1;
		if (publicCanvas && playing && _tab == Tab::Now && isVisible()
			&& !_canvas.loading() && !anim::Disabled()
			&& !PowerSaving::On(PowerSaving::kAnimations)
			&& QGuiApplication::applicationState() == Qt::ApplicationActive
			&& queue.index >= 0 && track.id == queue.currentId
			&& next < int(queue.tracks.size())
			&& settings.playerOrderMode() != Media::OrderMode::Shuffle
			&& settings.playerRepeatMode() != Media::RepeatMode::One) {
			const auto &upcoming = queue.tracks[next];
			_upcomingCanvas.refresh(upcoming.id, upcoming.title, upcoming.artist, false);
		} else {
			_upcomingCanvas.refresh({}, {}, {}, false);
		}
		if (_isPlaying != playing) {
			_isPlaying = playing;
			repaintBackdrop();
			updateAmbientTimer();
			_playAnim.start(playing ? 0. : 1., playing ? 1. : 0., kFastSpatial);
		}
		_play->setPlaying(playing);
		_seek->setExpressive(true, playing);
		if (_motionFor != track.id) {
			if (_cancelMotion) _cancelMotion();
			_motionFor = track.id;
			_motionCover = nullptr;
			_spotifyCanvas = nullptr;
			const auto id = track.id;
			_cancelMotion = FetchMotion(id, track.title, track.artist, track.durationMs,
				crl::guard(this, [=](MotionFiles files) {
					if (_motionFor != id) return;
					if (Mokagram::Settings::Bool(u"player.motion_covers"_q)) {
						setMotion(_motionCover, files.artwork);
					}
					if (Mokagram::Settings::Bool(u"player.spotify_canvas"_q)) {
						setMotion(_spotifyCanvas, files.canvas);
						if (_spotifyCanvas) _canvas.refresh({}, {}, {}, false);
					}
					update();
				}));
		}
		_heartOwn = !track.id.isEmpty();
		_heart->setVisible(_heartOwn);
		_heart->setLiked(IsLiked(track.id));
		_refreshedCanvasLoading = _canvas.loading();
		refreshPosition(state, playing);
		if (_queueFor != track.id) {
			_queueFor = track.id;
			refreshQueueViews();
		}
		const auto provider = Settings::Int(u"lyrics.provider"_q);
		if (_lyricsFor != track.id || _lyricsProvider != provider
			|| _lyricsAudio.audio() != current.audio()
			|| _lyricsAudio.contextId() != current.contextId()) {
			_lyricsFor = track.id;
			_lyricsProvider = provider;
			_lyricsAudio = current;
			const auto request = ++_lyricsRequest;
			setClipCaptions({});
			if (std::exchange(_lyricsMissing, false) && _tab == Tab::Now) {
				relayout();
				rebuildTab();
			}
			_view->setCommentsTrack(QString());
			ResolveCommentsTrack(track, crl::guard(this, [=](QString sc) {
				if (_lyricsRequest == request) _view->setCommentsTrack(sc);
			}));
			_view->setLoading(track.id);
			FetchPlaybackLyrics(track,
				crl::guard(this, [=](Lyrics lyrics) {
					if (_lyricsRequest == request) {
						_lyricsMissing = !lyrics.found || lyrics.lines.empty();
						setClipCaptions(lyrics);
						_view->setLyrics(std::move(lyrics));
						if (_tab == Tab::Now) {
							syncMissingLyricsQueue();
							relayout();
							rebuildTab();
						}
					}
				}),
				/*syncPlain=*/true,
				crl::guard(this, [=](LyricsSyncProgress progress) {
					if (_lyricsRequest == request) {
						_view->setSyncProgress(progress);
					}
				}));
		}
	}


	void refreshPosition(const Media::Player::TrackState &state, bool playing) {
		const auto frequency = std::max<int64>(state.frequency, 1);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		auto timing = RustPlayerView::CompactPlayback{};
		RustPlayerView::mokagram_player_seek_timing(
			state.position, state.length, state.frequency, timing);
		_seek->setProgress(timing.progress);
		_seek->setDuration(timing.durationMs);
#else
		_seek->setProgress(state.length > 0
			? state.position / float64(state.length)
			: 0.);
		_seek->setDuration(state.length * 1000 / frequency);
#endif
		const auto now = std::max<int64>(state.position / frequency, 0);
		const auto total = std::max<int64>(state.length / frequency, 0);
		const auto nowChanged = (_timeNowSeconds != now);
		const auto totalChanged = (_timeTotalSeconds != total);
		if (nowChanged || totalChanged) {
			const auto layout = computeLayout();
			auto dirty = QRegion();
			if (nowChanged) {
				_timeNowSeconds = now;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
				_timeNow = PlayerTimeLabel(timing.position);
#else
				_timeNow = FormatSeekTime(now);
#endif
				dirty += layout.timeNow;
			}
			if (totalChanged) {
				_timeTotalSeconds = total;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
				_timeTotal = PlayerTimeLabel(timing.length);
#else
				_timeTotal = FormatSeekTime(total);
#endif
				dirty += layout.timeTotal;
			}
			if (_tab == Tab::Home) {
				_playbackBar->update(dirty.translated(-_playbackBar->pos()));
			} else {
				update(dirty);
			}
		}
		const auto position = state.position * 1000 / frequency;
		const auto speed = state.id.changeablePlaybackSpeed()
			? Core::App().settings().audioPlaybackSpeed() : 1.;
		const auto advancing = playing && !state.waitingForData;
		_view->setPosition(position, advancing, speed);
	}

	const not_null<Window::SessionController*> _controller;
	const not_null<LyricsView*> _view;
	const not_null<Ui::ScrollArea*> _tabScroll;
	const not_null<Ui::RpWidget*> _queuePanel;
	const not_null<Ui::ScrollArea*> _queueScroll;
	QGraphicsOpacityEffect *_queueEdgeFade = nullptr;
	Ui::RpWidget *_queueTabBar = nullptr;
	std::array<NavItem*, 2> _queueTabs = {};
	PlayerSpring _queueTabSlide{ [this] { _queueTabBar->update(); } };
	Ui::InputField *_queueSearch = nullptr;
	Ui::VerticalLayout *_queueContent = nullptr;
	Ui::SlideWrap<Ui::FlatLabel> *_queueNowLabel = nullptr;
	Ui::VerticalLayout *_queueNow = nullptr;
	Ui::SlideWrap<Ui::FlatLabel> *_queueNextLabel = nullptr;
	Ui::VerticalLayout *_queueList = nullptr;
	Ui::SlideWrap<Ui::FlatLabel> *_queueEmpty = nullptr;
	int _queueListSlot = 0;
	int _queueAdvanceListShift = 0;
	QPixmap _queueAdvanceExit;
	PlayerSpring _queueAdvance{ [this] { updateQueueAdvance(); } };
	std::unique_ptr<Ui::VerticalLayoutReorder> _queueReorder;
	int _queueLayoutRevision = 0;
	int _queueUpcomingFirst = 0;
	bool _queuePanelRefreshPending = false;
	bool _queueHistory = false;
	bool _queuePanelOpen = false;
	QRect _queuePanelTarget;
	QVariantAnimation _queueSlide;
	double _queueProgress = 0.;
	PlaybackBarColors _playbackColors = MakePlaybackBarColors();
	QColor _playbackBarAccent;
	QColor _coverAccent;
	bool _playbackBarIsNow = false;
	bool _playbackBarIsVideo = false;
	const not_null<Ui::RpWidget*> _playbackBar;
	ListeningHeader *_listeningHeader = nullptr;
	bool _hasPlaybackTrack = false;
	PlayerSpring _barSlide{ [this] {
		layoutPlaybackBar(computeLayout());
		updateHomeArtistBar();
		if (!_barSlide.animating()) {
			updateCoverTitleScroll();
		}
	} };
	const not_null<SeekBar*> _seek;
	const not_null<RoundGlyph*> _heart;
	const not_null<RoundGlyph*> _collapse;
	NavItem *_homeBack = nullptr;
	base::unique_qptr<Ui::RpWidget> _homeBackOverlay;
	PlayerSpring _homeBackExit{ [this] {
		if (_homeBackExit.animating()) {
			_homeBackOverlay->update();
		} else {
			_homeBackOverlay.reset();
		}
	} };
	Ui::RpWidget *_homeArtistBar = nullptr;
	QGraphicsOpacityEffect *_tabScrollFade = nullptr;
	std::tuple<QSize, int, QRect, int, int, int, bool, QColor> _tabScrollFadeKey;
	Ui::RpWidget *_homeBarFade = nullptr;
	QImage _homeBarFadeImage;
	QGraphicsOpacityEffect *_homeArtistBarOpacity = nullptr;
	const not_null<RoundGlyph*> _filter;
	base::unique_qptr<Ui::PopupMenu> _filterMenu;
	const not_null<RoundGlyph*> _queueToggle;
	const not_null<VolumeControl*> _volume;
	const not_null<Ui::RpWidget*> _tabTransition;
	const not_null<Ui::RpWidget*> _coverOverlay;
	const not_null<Ui::RpWidget*> _clipView;
	const not_null<ClipHeaderButton*> _clipToggle;
	AudioMsgId _clipFor;
	uint64 _clipLookupGeneration = 0;
	bool _clipLookupStarted = false;
	QString _clipVideoId;
	int _clipDownloadHeight = 0;
	YouTubeMusicVideo _clipPath;
	QSize _clipSize;
	qint64 _clipFrameKey = 0;
	int _clipPaintIndex = -1;
	crl::time _clipFrameAt = 0;
	QSize _clipRasterViewport;
	QImage _clipBackdropRaster;
	QColor _clipBarAccent;
	std::array<QColor, 2> _clipSideColors;
	QImage _clipBackground;
	Media::Clip::ReaderPointer _clipPreview;
	QString _clipLabel;
	int _clipHeaderNaturalWidth = 0;
	Fn<void()> _cancelClipDownload;
	bool _clipLoading = false;
	bool _clipActive = false;
	bool _clipFailed = false;
	Ui::PaddingWrap<Ui::VerticalLayout> *_tabContent = nullptr;
	Ui::SlideWrap<LibraryToolbar> *_libraryToolbar = nullptr;
	Ui::VerticalLayout *_tabList = nullptr;
	Ui::ScrollArea *_playlistScroll = nullptr;
	Ui::VerticalLayout *_playlistList = nullptr;
	bool _playlistSplit = false;
	QPointer<HomeAlbumHeader> _homeAlbumHeader;
	std::array<NavItem*, int(Tab::Count)> _nav = {};
	PlayerSpring _navSlide{ [this] { update(computeLayout().nav); } };
	PlayerSpring _tabTransitionSlide{ [this] { updateTabTransition(); } };
	PlayerSpring _tabTransitionFade{ [this] { updateTabTransition(); } };
	QPixmap _tabTransitionWas;
	QPixmap _tabTransitionNow;
	int _tabTransitionDirection = 0;
	PlayerSpring _homeEntrance{ [this] {
		if (_homeEntrance.animating()) {
			if (const auto effect = qobject_cast<QGraphicsOpacityEffect*>(
					_tabScroll->graphicsEffect())) {
				effect->setOpacity(_homeEntrance.unitValue(1.));
			} else {
				// Mokagram: navigation can replace the effect before a queued frame.
				_homeEntrance.stop();
			}
		} else {
			_tabScroll->setGraphicsEffect(nullptr);
		}
	} };
	QLineEdit *_searchField = nullptr;
	SearchIndicator *_searchIndicator = nullptr;
	QWidget *_searchRetry = nullptr;
	bool _searchFailed = false;
	bool _searchPending = false;
	std::vector<QWidget*> _searchResultWidgets;
	Ui::RoundButton *_chooseSearchChat = nullptr;
	PeerId _searchChat;
	Segmented *_sourceSwitch = nullptr;
	std::array<QPushButton*, 5> _searchFilters = {};
	std::array<bool, 5> _searchFilterAvailable = {};
	SearchCategory _searchCategory = SearchCategory::All;
	std::vector<CatalogItem> _catalogItems;
	int _searchReturnScroll = 0;
	QTimer _searchTimer;
	std::unique_ptr<ChatMusicSearch> _chatSearch;
	MusicTrackList *_chatSearchRows = nullptr;
	Ui::RoundButton *_chatSearchMore = nullptr;
	std::shared_ptr<std::vector<Track>> _chatSearchPlayable;
	std::vector<Track> _searchTracks;
	QString _searchStatus;
	QString _completedQuery;
	std::unique_ptr<ChatMusicSearch> _recentChatLookup;
	std::vector<PeerId> _recentMusicChats;
	QString _recentChatStatus;
	bool _recentChatFailed = false;
	int _searchGen = 0;
	bool _searchChats = false;
	bool _lyricsMissing = false;
	bool _lyricsOpenedQueue = false;
	Tab _tab;
	std::vector<NavigationPage> _navigationBack;
	std::vector<NavigationPage> _navigationForward;
	bool _restoringNavigation = false;
	std::optional<Tab> _rebuiltTab;
	bool _librarySyncLoading = false;
	crl::time _librarySyncSucceeded = 0;
	bool _playlistsSyncLoading = false;
	crl::time _playlistsSyncSucceeded = 0;
	QString _tabNote;
	QString _openedPlaylist;
	bool _heartOwn = false;
	struct HomePage {
		std::vector<Track> tracks;
		QString artist;
		std::vector<Album> albums;
		std::shared_ptr<int> shelfOffset = std::make_shared<int>(0);
	};
	std::vector<HomePage> _homePages;
	std::vector<Track> _homeTrending;
	Album _homeWeeklyWave;
	Album _homeDailyDrops;
	std::shared_ptr<int> _homeWeeklyWaveOffset = std::make_shared<int>(0);
	std::shared_ptr<int> _homeTrendingOffset = std::make_shared<int>(0);
	std::shared_ptr<int> _homeDailyDropsOffset = std::make_shared<int>(0);
	QString _homeSoundCloudError;
	std::shared_ptr<int> _homeLikedOffset = std::make_shared<int>(0);
	std::set<QString> _homeArtists;
	std::set<QString> _homeAlbumIds;
	std::vector<Track> _homeAlbumTracks;
	std::vector<Track> _homeArtistTracks;
	std::vector<Track> _homeArtistYouTubeTracks;
	bool _homeArtistYouTubeDeferred = false;
	bool _homeArtistYouTubeLoading = false;
	bool _homeArtistTracksExpanded = false;
	std::vector<Album> _homeArtistAlbums;
	std::vector<Album> _artistAppearances;
	std::vector<Album> _artistPlaylists;
	std::vector<Track> _artistMatches;
	std::set<QString> _artistLookups;
	QStringList _artistLinks;
	QString _homeArtistBannerUrl;
	DiscographyFilter _discographyFilter = DiscographyFilter::All;
	std::shared_ptr<int> _discographyOffset = std::make_shared<int>(0);
	bool _discographyExpanded = false;
	// Похожее по звучанию: отдельный ряд от автора играющего трека.
	std::vector<Track> _homeSimilarTracks;
	bool _homeSimilarLoading = false;
	QColor _homeAccent;
	QColor _homeSideGlow = Qt::transparent;
	QColor _homeSideGlowFrom = Qt::transparent;
	Ui::Animations::Simple _homeSideGlowFade;
	Album _homeAlbum;
	Track _homeArtistSeed;
	ArtistInfo _homeArtistProfile;
	base::unique_qptr<Ui::PopupMenu> _trackArtistsMenu;
	int _artistLinkGeneration = 0;
	QString _homeAlbumNote;
	QString _homeReleaseArtistAvatar;
	QTimer _homeMoreRetryTimer;
	int _homeSection = 0;
	bool _waveRequested = false;
	rpl::variable<std::vector<DocumentData*>> _waveMascots;
	Ui::VerticalLayout *_homeRecentSection = nullptr;
	bool _homeRecentRefreshPending = false;
	int _homeFeedScroll = 0;
	RustPlayerView::HomeNavigation _homeNavigation = {};
	int _homeAlbumGeneration = 0;
	RustPlayerView::HomePagination _homePagination = {};
	bool _homeArtistLikesOpen = false;
	bool _homeAlbumLoading = false;
	bool _rebuildingTab = false;
	bool _switchingTab = false;
	bool _navigationQueued = false;
	std::optional<std::pair<Tab, bool>> _pendingTab;
	bool _tabRebuildPending = false;
	bool _homeLoading = false;
	bool _homeLoaded = false;
	RustPlayerView::HomeDiscover _homeDiscover = {};
	std::unique_ptr<ChatMusicSearch> _context;
	PeerId _contextPeer;
	QString _queueFor;
	const not_null<RoundGlyph*> _shuffle;
	const not_null<RoundGlyph*> _previous;
	const not_null<RoundGlyph*> _play;
	const not_null<RoundGlyph*> _next;
	const not_null<RoundGlyph*> _repeat;

	CoverBackground _backdrop;
	CanvasPlayer _canvas;
	CanvasPlayer _upcomingCanvas;
	QImage _canvasBackground;
	QImage _canvasBackgroundFrom;
	QColor _canvasAccentFrom;
	QColor _canvasAccentTo;
	PlayerSpring _canvasFade{ [this] {
		repaintAnimatedBackdrop(crl::now(), !_canvasFade.animating());
	} };
	QImage _spotifyPaletteFrame;
	QImage _coverVideoFrame;
	QString _canvasPaletteFor;
	crl::time _canvasPaletteNext = 0;
	QImage _preparedBackdrop;
	QImage _backdropRaster;
	bool _backdropDirty = true;
	double _backgroundBass = 0.;
	double _backgroundPulse = 0.;
	crl::time _animatedBackdropFrame = -1;
	[[nodiscard]] bool dynamicBackdropEnabled() const {
		return _isPlaying && _tab == Tab::Now && !anim::Disabled()
			&& Mokagram::Settings::Bool(u"player.dynamic_background"_q);
	}
	[[nodiscard]] bool animatesBackdrop() const {
		return dynamicBackdropEnabled()
			&& (hasClipPalette() || _accent.isValid() || (!_canvasBackground.isNull() && _canvasAccentTo.isValid()));
	}
	void updateAmbientTimer() {
		const auto active = !_closing && isVisible()
			&& QGuiApplication::applicationState() == Qt::ApplicationActive
			&& !PowerSaving::On(PowerSaving::kAnimations);
		const auto homePulse = active && _isPlaying && !anim::Disabled()
			&& _tab == Tab::Home && homeDetailOpen() && _homeSideGlow.alpha()
			&& HomeSideGlowWidth(width(), _tabScroll->geometry())
				> style::ConvertScale(kHomeSideGlowMin)
			&& Mokagram::Settings::Bool(u"player.cover_colors"_q)
			&& Mokagram::Settings::Bool(u"player.dynamic_background"_q);
		if (_homeSideGlowPulsing != homePulse) {
			_homeSideGlowPulsing = homePulse;
			_backgroundBass = _backgroundPulse = 0.;
			repaintHomeSideGlow();
		}
		const auto usesSpectrum = active && (animatesBackdrop() || homePulse);
		if (usesSpectrum && !_songVisualizer) {
			_songVisualizer = Media::Audio::SubscribeToSongVisualizer();
		} else if (!usesSpectrum) {
			_songVisualizer.destroy();
		}
		const auto wave = _seek->waveAnimating();
		const auto needed = usesSpectrum || (active && wave);
		const auto interval = (wave || homePulse || showingClip()) ? kSeekFrameInterval : kBackdropFrameInterval;
		if (needed && (!_ambientTimer.isActive() || _ambientTimer.interval() != interval)) {
			_ambientAt = crl::now();
			_ambientTimer.start(interval);
		} else if (!needed) {
			_ambientTimer.stop();
		}
	}
	bool _homeSideGlowPulsing = false;
	QTimer _ambientTimer;
	rpl::lifetime _songVisualizer;
	crl::time _ambientAt = 0;
	Media::Clip::ReaderPointer _motionCover;
	Media::Clip::ReaderPointer _playlistsSticker;
	base::unique_qptr<StickerHint> _missingLyricsSticker;
	HintStickerMenu _stickerHintMenu;
	Media::Clip::ReaderPointer _spotifyCanvas;
	QString _motionFor;
	Fn<void()> _cancelMotion;
	QColor _accent;
	rpl::lifetime _coveredContent;
	PlayerSpring _fade{ [this] {
		if (_fade.animating()) {
			if (const auto effect = qobject_cast<QGraphicsOpacityEffect*>(graphicsEffect())) {
				effect->setOpacity(_fade.unitValue(_closing ? 0. : 1.));
			}
		} else if (_closing) {
			hide();
			deleteLater();
		} else {
			setGraphicsEffect(nullptr);
			updateCoveredContent();
		}
	} };
	PlayerSpring _playAnim{ [this] { update(computeLayout().cover); } };
	PlayerSpring _coverMorph{ [this] { updateCoverTransition(); } };
	CoverTransition _coverTransition;
	bool _coverExpanding = false;
	PlayerSpring _plainAnim{ [this] {
		update();
		_playbackBar->update();
		_queuePanel->update();
		if (!_plainAnim.animating()) {
			if (_tab == Tab::Home) updateHomeArtistBar();
			updateCoverTitleScroll();
		}
	} };
	PlayerSpring _infoFade{ [this] {
		// Now Playing fades the artwork and its captions together. Its bar
		// shows the new title immediately and has no separate thumbnail.
		if (_tab == Tab::Now && !_coverMorph.animating() && !_plainAnim.animating()) {
			const auto layout = computeLayout();
			if (!layout.cover.isEmpty()) {
				update(layout.cover.united(expandedCoverRect(layout).toAlignedRect()));
			}
			return;
		}
		update();
		_playbackBar->update();
		_coverOverlay->update();
	} };
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	mutable PlayerSurfaceRaster _barSurfaceRaster;
	mutable PlayerSurfaceRaster _barCoverRaster;
	PlayerSurfaceRaster _fullscreenCoverRaster;
#endif
	QPixmap _cover;
	AudioMsgId _refreshedSong;
	Media::Player::State _refreshedSongState = Media::Player::State::Stopped;
	bool _refreshedCanvasLoading = false;
	AudioMsgId _playbackArtworkFor;
	std::shared_ptr<Data::DocumentMedia> _playbackArtworkMedia;
	rpl::lifetime _playbackArtworkLifetime;
	mutable std::array<MovingTitlePath, 2> _titlePaths;
	std::array<QRect, 2> _titleRects;
	Ui::Animations::Basic _coverTitleAnimation{ [this] { repaintMovingTitles(); } };
	std::array<crl::time, 2> _titleElapsed = {};
	mutable std::array<double, 2> _titleResumeAt = {};
	crl::time _titleTickAt = 0;
	bool _coverTitleMoves = false;
	bool _barTitleMoves = false;
	QPixmap _coverWas;
	qint64 _coverKey = 0;
	QString _title;
	QString _artist;
	QString _wasTitle;
	QString _wasArtist;
	int64 _timeNowSeconds = 0;
	int64 _timeTotalSeconds = 0;
	QString _timeNow = u"0:00"_q;
	QString _timeTotal = u"0:00"_q;
	std::vector<LyricLine> _clipCaptionLines;
	int _clipCaptionIndex = -1;
	struct ClipCaptionWord {
		QString text;
		qint64 start = 0;
		qint64 end = 0;
		int x = 0;
		int width = 0;
		int row = 0;
		int page = 0;
	};
	std::vector<ClipCaptionWord> _clipCaptionWords;
	int _clipCaptionWidth = 0;
	QString _lyricsFor;
	int _lyricsProvider = 0;
	AudioMsgId _lyricsAudio;
	uint64 _lyricsRequest = 0;
	bool _isPlaying = true;
	bool _closing = false;
	InfoHover _hover = InfoHover::None;

};

[[nodiscard]] QPointer<FullscreenPlayer> &FullscreenInstance() {
	static auto result = QPointer<FullscreenPlayer>();
	return result;
}

bool ToggleTrackLike(
		Track track,
		not_null<Window::SessionController*> controller,
		QWidget *source) {
	if (track.id.isEmpty()) {
		return false;
	}
	const auto fullscreen = FullscreenInstance();
	const auto inFullscreen = fullscreen
		&& fullscreen->canReuse(controller)
		&& source
		&& (source == fullscreen.data() || fullscreen->isAncestorOf(source));
	const auto parent = QPointer<QWidget>(inFullscreen
		? static_cast<QWidget*>(fullscreen.data())
		: controller->widget()->bodyWidget());
	const auto liked = !IsLiked(track.id);
	if (!SetLiked(track, liked)) {
		return false;
	} else if (!liked || !parent || !parent->isVisible()) {
		return true;
	}

	static auto lastToast = base::weak_ptr<Ui::Toast::Instance>();
	if (const auto previous = lastToast.get()) {
		previous->hide();
	}
	const auto s = [](int value) { return style::ConvertScale(value); };
	const auto undo = QString::fromUtf8(Mokagram::Lang::Tr("Отменить лайк"));
	const auto actionWidth = st::defaultLinkButton.font->width(undo);
	lastToast = Ui::Toast::Show(parent.data(), {
		.text = { QString::fromUtf8(Mokagram::Lang::Tr("Трек добавлен в избранное")) },
		.singleline = true,
		.iconLottie = u"toast/mokagram_track_liked"_q,
		.iconLottieSize = QSize(s(28), s(28)),
		.iconPadding = QMargins(s(12), s(8), s(10), s(8)),
		.padding = rpl::single(QMargins(0, 0, actionWidth + s(14), 0)),
		.st = &st::defaultToast,
		.attach = RectPart::Bottom,
		.addToAttachSide = inFullscreen ? fullscreen->likeToastOffset() : rpl::single(0),
		.acceptinput = true,
		.duration = crl::time(4000),
	});
	const auto toast = lastToast.get()->widget();
	const auto action = Ui::CreateChild<Ui::LinkButton>(toast, undo);
	action->setColorOverride(st::mediaviewTextLinkFg->c);
	action->setFocusPolicy(Qt::TabFocus);
	action->resizeToWidth(actionWidth);
	action->setClickedCallback([=] { SetLiked(track, false); });
	action->show();
	toast->sizeValue() | rpl::on_next([=](QSize size) {
		action->moveToRight(st::defaultToast.padding.right(),
			(size.height() - action->height()) / 2, size.width());
	}, toast->lifetime());
	LikesChanged() | rpl::on_next([id = track.id, weak = lastToast] {
		if (const auto active = weak.get(); active && !IsLiked(id)) {
			active->hide();
		}
	}, toast->lifetime());
	return true;
}

void ShowFullscreenPlayerAt(
		not_null<Window::SessionController*> controller,
		bool openHome,
		bool forceNow = false) {
	BindController(controller);
	auto &instance = FullscreenInstance();
	if (instance && !instance->canReuse(controller)) {
		instance->hide();
		instance->close();
		instance.clear();
	}
	if (!openHome && !instance && PlayingTrack().id.isEmpty()) {
		return;
	}
	// A desktop island can open this screen while the app is inactive or hidden.
	const auto window = controller->widget();
	window->activate();
	if (instance) {
		if (openHome) {
			instance->showHome();
		} else if (forceNow) {
			instance->showNow();
		}
		instance->show();
		instance->raise();
		instance->setFocus();
	} else {
		instance = Ui::CreateChild<FullscreenPlayer>(
			window->bodyWidget(),
			controller,
			openHome);
	}
	window->fixOrder();
}

} // namespace

void ShowFullscreenPlayer(not_null<Window::SessionController*> controller) {
	ShowFullscreenPlayerAt(controller, false);
}

void PlayTyankaHikkaFullscreen(not_null<Window::SessionController*> controller) {
	const auto id = u"2413072539"_q;
	BindController(controller);
	if (PlayingTrack().id == id) {
		ShowFullscreenPlayerAt(controller, false, true);
		return;
	}
	static auto opening = rpl::lifetime();
	opening.destroy();
	Media::Player::instance()->trackChanged(
	) | rpl::filter([id](AudioMsgId::Type type) {
		return type == AudioMsgId::Type::Song && PlayingTrack().id == id;
	}) | rpl::take(1) | rpl::on_next([
		weak = base::make_weak(controller.get())
	](AudioMsgId::Type) {
		if (const auto strong = weak.get()) {
			ShowFullscreenPlayerAt(strong, false, true);
		}
	}, opening);
	PlayAll({ Track{
		.id = id,
		.title = u"тянка хикка - АХЕГАО (prod. Aki)"_q,
		.artist = u"tyankahikka"_q,
		.permalink = u"https://soundcloud.com/tyankahikka/ahegao"_q,
	} });
}

void ShowFullscreenPlayerHome(not_null<Window::SessionController*> controller) {
	ShowFullscreenPlayerAt(controller, true);
}

bool OpenArtistLink(
		not_null<Window::SessionController*> controller,
		const QString &target) {
	const auto open = [weak = base::make_weak(controller.get())](ArtistInfo artist) {
		const auto window = weak.get();
		if (!window) return;
		if (artist.name.trimmed().isEmpty()) {
			window->showToast(PlaylistText("Не удалось открыть карточку исполнителя."));
			return;
		}
		ShowFullscreenPlayerAt(window, true);
		FullscreenInstance()->showLinkedArtist(std::move(artist));
	};
	// Earlier versions shared just the decimal SoundCloud ID.
	const auto soundCloud = target.startsWith(u"sc"_q) ? target.mid(2) : target;
	const auto id = soundCloud.toULongLong();
	if (id && QString::number(id) == soundCloud) {
		LoadArtistInfo(soundCloud, open);
		return true;
	}
	const auto youtube = target.startsWith(u"yt_"_q);
	if (!youtube && !target.startsWith(u"name_"_q)) return false;
	const auto hex = target.mid(youtube ? 3 : 5).toLatin1();
	if (hex.isEmpty() || hex.size() > 2048) return false;
	const auto decoded = QString::fromUtf8(QByteArray::fromHex(hex));
	if (decoded.toUtf8().toHex() != hex) return false;
	if (youtube) {
		LoadYouTubeMusicArtistInfo(u"yt:"_q + decoded, open);
	} else {
		if (decoded.trimmed().isEmpty() || std::ranges::any_of(decoded, [](QChar ch) {
			return ch.category() == QChar::Other_Control;
		})) return false;
		open(ArtistInfo{ .name = decoded });
	}
	return true;
}

void Presence::OpenTrack(
		not_null<Window::SessionController*> controller,
		Presence::Track track) {
	if (!track) {
		return;
	}
	if (!track.soundcloudId) {
		ShowMusicBox(controller, track.artist.isEmpty()
			? track.title
			: track.title + u' ' + track.artist);
		return;
	}
	BindController(controller);
	PlayAll({ Music::Track{
		.id = QString::number(track.soundcloudId),
		.title = std::move(track.title),
		.artist = std::move(track.artist),
	} });
	ShowPlayerBox(controller);
}

void DebugGrabFullscreen(const QString &path) {
	if (const auto widget = FullscreenInstance().data()) {
		widget->grab().save(path);
	}
}

QImage CoverForPlayback(const AudioMsgId &current) {
	const auto document = current.audio();
	if (!document) {
		return {};
	} else if (OwnsTrack(current)) {
		return CoverForDocument(document->id);
	} else if (auto hq = CoverForDocument(document->id); !hq.isNull()) {
		return hq;
	}
	if (const auto media = document->activeMediaView()) {
		if (const auto image = media->thumbnail()) {
			return image->original();
		} else if (const auto image = media->thumbnailInline()) {
			return image->original();
		}
	}
	return {};
}

QColor CurrentCoverAccent() {
	if (!Mokagram::Settings::Bool(u"player.cover_colors"_q)) {
		return QColor();
	}
	const auto current = Media::Player::instance()->current(AudioMsgId::Type::Song);
	if (!current.audio()) {
		return QColor();
	}
	static auto cachedKey = qint64();
	static auto cached = QColor();
	const auto cover = CoverForPlayback(current);
	if (cover.isNull()) {
		return QColor();
	}
	if (cachedKey != cover.cacheKey() || !cached.isValid()) {
		cachedKey = cover.cacheKey();
		cached = ComputeAccent(cover);
	}
	return cached;
}

bool OwnsTrack(const AudioMsgId &id) {
	return id.audio()
		&& (id.audio()->id & 0xFFFFFF0000000000ULL) == 0x4D4F4B0000000000ULL;
}

bool UsesQueue(const AudioMsgId &id) {
	const auto &queue = QueueState();
	if (queue.currentId.isEmpty() || !id.audio()
		|| &id.audio()->session() != queue.session.get()) {
		return false;
	}
	if (OwnsTrack(id)) {
		return !queue.currentId.startsWith(u"telegram:"_q)
			&& id.audio()->id == DocumentIdForTrack(queue.currentId);
	}
	const auto i = queue.messages.find(queue.currentId);
	return i != queue.messages.end()
		&& id.contextId() == i->second;
}

bool NextAvailable() {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
	return QueuePolicy::mokagram_queue_next_available(
		QueuePolicyState(QueueState()),
		QueuePolicyStreamEnabled);
#else
	const auto &queue = QueueState();
	const auto &settings = Core::App().settings();
	return !queue.tracks.empty()
		&& (queue.index + 1 < int(queue.tracks.size())
			|| (queue.radio && !queue.radio->exhausted)
			|| (!queue.radio && ((queue.isStream() && StreamEnabled())
				|| settings.playerRepeatMode() == Media::RepeatMode::All
				|| settings.playerOrderMode() == Media::OrderMode::Shuffle)));
#endif
}

bool PreviousAvailable() {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
	return QueuePolicy::mokagram_queue_previous_available(
		QueuePolicyState(QueueState()));
#else
	const auto &queue = QueueState();
	return !queue.tracks.empty()
		&& (queue.index > 0
			|| (!queue.radio && Core::App().settings().playerRepeatMode()
				== Media::RepeatMode::All));
#endif
}

[[nodiscard]] bool FeedbackAllowed() {
	const auto &queue = QueueState();
	return !queue.current.id.isEmpty()
		&& !IsTelegramTrack(queue.current)
		&& OwnsTrack(Media::Player::instance()->current(AudioMsgId::Type::Song));
}

// «Больше такого»: усиливает вкус и пересобирает предстоящие авто-треки.
void MoreLikeThis() {
	if (!FeedbackAllowed()) {
		return;
	}
	auto &queue = QueueState();
	BoostTrack(queue.current);
	if (queue.isStream() && StreamEnabled()) {
		DropUpcoming([](const Track &) { return true; }, queue.index + 1, true);
		queue.invalidateStream();
		RefillStream();
	}
	if (const auto controller = queue.controller.get()) {
		controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr("Учту: больше такого")));
	}
}

// «Не нравится автор»: в чёрный список, из очереди убираем, переключаем дальше.
void DislikeArtist() {
	if (!FeedbackAllowed()) {
		return;
	}
	auto &queue = QueueState();
	const auto track = queue.current;
	BlockArtist(track);
	DropUpcoming([=](const Track &t) {
		return IsArtistBlocked(t);
	}, queue.index, false);
	if (const auto controller = queue.controller.get()) {
		controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr("Автор скрыт: ")) + track.artist);
	}
	if (NextAvailable()) {
		Step(1);
	}
}

void Step(int delta) {
	auto &queue = QueueState();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
	ApplyQueueAdvance(queue, QueuePolicy::mokagram_queue_step(
		QueuePolicyState(queue),
		delta,
		QueuePolicyStreamEnabled,
		QueuePolicyRandomIndex));
#else
	const auto count = int(queue.tracks.size());
	if (!count) {
		return;
	}
	auto target = queue.index + delta;
	if (delta > 0 && (queue.radio || (queue.isStream() && StreamEnabled()))) {
		if (target >= count) {
			queue.waitForRefill(false);
			RefillStream();
			return;
		}
	} else if (delta > 0
		&& Core::App().settings().playerOrderMode()
			== Media::OrderMode::Shuffle
		&& count > 1) {
		target = queue.index;
		while (target == queue.index) {
			target = base::RandomIndex(count);
		}
	} else if (target >= count) {
		target = 0;
	} else if (target < 0) {
		if (queue.radio) {
			return;
		}
		target = count - 1;
	}
	PlayIndex(target);
#endif
}

rpl::producer<> QueueChanges() {
	return QueueState().changes.events();
}

bool CurrentTrackInfo(QString &title, QString &artist) {
	const auto current = Media::Player::instance()->current(AudioMsgId::Type::Song);
	if (!OwnsTrack(current)) {
		return false;
	}
	const auto track = PlayingTrack();
	title = track.title;
	artist = track.artist;
	return true;
}

// ---- Слушать вместе: хозяин пишет состояние плеера в комнату бота, гости его читают ----

struct Together {
	QString code;
	bool host = false;
	int lastVer = -1;
	QString lastKey;
	base::Timer timer;
	bool busy = false;
	int listeners = 0;
	int lastEvent = 0;
	bool eventsSeen = false;
	bool eventsBusy = false;
	int tickCount = 0;
	// За каким ключом трека мы идём и под каким id он играет у нас.
	QString followKey;
	QString followId;
	bool resolving = false;
	// Окно комнаты.
	std::shared_ptr<Ui::RpWindow> window;
	Ui::VerticalLayout *log = nullptr;
	Ui::ScrollArea *logScroll = nullptr;
	Ui::FlatLabel *people = nullptr;
	Ui::FlatLabel *title = nullptr;
};

[[nodiscard]] Together &TogetherState();
void TogetherLog(const QString &line);

constexpr auto kTogetherPollMs = 700;
constexpr auto kTogetherDriftMs = 700;
constexpr auto kShowTogetherInPlayer = false;

// Сообщает, когда число слушателей изменилось (первый раз молча).
void TogetherNoteListeners(int count) {
	auto &t = TogetherState();
	if (count <= 0 || count == t.listeners) {
		return;
	}
	const auto first = (t.listeners == 0);
	t.listeners = count;
	if (first) {
		return;
	}
	TogetherLog(QString::fromUtf8(Mokagram::Lang::Tr("Слушают вместе: "))
		+ QString::number(count));
}

[[nodiscard]] Together &TogetherState() {
	static auto result = Together();
	return result;
}

[[nodiscard]] bool TogetherActive() {
	return !TogetherState().code.isEmpty();
}

void TogetherStop() {
	auto &t = TogetherState();
	t.timer.cancel();
	t.code.clear();
	t.host = false;
	t.lastVer = -1;
	t.lastKey.clear();
	t.busy = false;
	t.listeners = 0;
	t.lastEvent = 0;
	t.eventsSeen = false;
	t.eventsBusy = false;
	t.tickCount = 0;
	t.followKey.clear();
	t.followId.clear();
	t.resolving = false;
	t.log = nullptr;
	t.logScroll = nullptr;
	t.people = nullptr;
	t.title = nullptr;
	if (const auto window = std::move(t.window)) {
		// Окно удаляем уже вне обработчика его кнопки.
		window->hide();
		crl::on_main([window] {});
	}
}

// Что сейчас играет у нас: ключ трека, позиция мс, играет ли. false: слать нечего.
[[nodiscard]] bool TogetherLocalState(QString &key, qint64 &position, bool &playing) {
	const auto &track = QueueState().current;
	if (track.id.isEmpty()) {
		return false;
	}
	const auto state = Media::Player::instance()->getState(AudioMsgId::Type::Song);
	if (IsTelegramTrack(track)) {
		// Файл из чата у других недоступен: передаём название, исполнителя и длительность.
		const auto meta = track.title.left(40).toUtf8() + '\x1f'
			+ track.artist.left(30).toUtf8() + '\x1f'
			+ QByteArray::number(track.durationMs);
		key = u"m:"_q + QString::fromLatin1(meta.toBase64(
			QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
	} else {
		key = track.id;
	}
	position = state.position * 1000 / std::max<int64>(state.frequency, 1);
	playing = !Media::Player::IsPausedOrPausing(state.state)
		&& !Media::Player::IsStoppedOrStopping(state.state);
	return true;
}

void TogetherHostTick() {
	auto &t = TogetherState();
	QString key;
	qint64 position = 0;
	bool playing = false;
	if (!TogetherActive() || !t.host || t.busy
		|| !TogetherLocalState(key, position, playing)) {
		return;
	}
	t.busy = true;
	const auto code = t.code;
	Mokagram::Bot::Ask(
		u"room:put:%1:%2|%3|%4"_q.arg(code).arg(key).arg(position).arg(playing ? 1 : 0),
		[=](Mokagram::Bot::Results results) {
			TogetherState().busy = false;
			if (!results.empty()) {
				TogetherNoteListeners(results.front().description.toInt());
			}
		},
		[=] { TogetherState().busy = false; });
}

void TogetherGuestApply(const QString &reply, qint64 roundTripMs) {
	auto &t = TogetherState();
	const auto parts = reply.split('|');
	if (parts.size() < 5) {
		return;
	}
	if (parts.size() > 5) {
		TogetherNoteListeners(parts[5].toInt());
	}
	const auto key = parts[1];
	auto position = parts[2].toLongLong();
	const auto playing = (parts[3] == u"1"_q);
	if (playing) {
		position += roundTripMs / 2;
	}
	auto &queue = QueueState();
	if (key.isEmpty() || key.startsWith(u"telegram:"_q)) {
		return;
	}
	const auto instance = Media::Player::instance();
	if (t.followKey != key) {
		// Другой трек: находим и запускаем у себя, подстроимся на следующем шаге.
		if (t.resolving) {
			return;
		}
		t.followKey = key;
		t.followId.clear();
		if (!key.startsWith(u"m:"_q)) {
			// Ключ комнаты превращается в id трека: берём только числа,
			// всё остальное могло прийти от чужого бота.
			const auto trackId = key.toULongLong();
			if (trackId == 0 || QString::number(trackId) != key) {
				return;
			}
			t.followId = key;
			auto track = Track();
			track.id = key;
			PlayAll({ track });
			return;
		}
		const auto meta = QByteArray::fromBase64(
			key.mid(2).toLatin1(),
			QByteArray::Base64UrlEncoding).split('\x1f');
		if (meta.size() < 3) {
			return;
		}
		const auto title = QString::fromUtf8(meta[0]);
		const auto artist = QString::fromUtf8(meta[1]);
		const auto duration = meta[2].toInt();
		t.resolving = true;
		const auto wanted = key;
		Search((artist + u" "_q + title).trimmed(), 0, [=](SearchResult result) {
			auto &t = TogetherState();
			t.resolving = false;
			if (t.followKey != wanted || !TogetherActive()) {
				return;
			}
			auto best = -1;
			auto bestDiff = 0;
			for (auto i = 0; i != int(result.tracks.size()); ++i) {
				const auto diff = std::abs(result.tracks[i].durationMs - duration);
				if (best < 0 || diff < bestDiff) {
					best = i;
					bestDiff = diff;
				}
			}
			if (best < 0) {
				TogetherLog(QString::fromUtf8(Mokagram::Lang::Tr("Не нашёл трек: "))
					+ artist + u" - "_q + title);
				return;
			}
			t.followId = result.tracks[best].id;
			PlayAll({ result.tracks[best] });
		});
		return;
	}
	if (t.followId.isEmpty() || queue.currentId != t.followId) {
		return;
	}
	const auto state = instance->getState(AudioMsgId::Type::Song);
	const auto ours = state.position * 1000 / std::max<int64>(state.frequency, 1);
	const auto weArePlaying = !Media::Player::IsPausedOrPausing(state.state)
		&& !Media::Player::IsStoppedOrStopping(state.state);
	if (playing && !weArePlaying && !Media::Player::IsStoppedOrStopping(state.state)) {
		instance->play(AudioMsgId::Type::Song);
	} else if (!playing && weArePlaying) {
		instance->pause(AudioMsgId::Type::Song);
	}
	// Расхождение больше порога: перематываем к позиции хозяина.
	if (state.length > 0 && std::abs(ours - position) > kTogetherDriftMs) {
		const auto total = state.length * 1000 / std::max<int64>(state.frequency, 1);
		if (total > 0) {
			instance->finishSeeking(
				AudioMsgId::Type::Song,
				std::clamp(position / float64(total), 0., 1.));
		}
	}
}

void TogetherGuestTick() {
	auto &t = TogetherState();
	if (!TogetherActive() || t.host || t.busy) {
		return;
	}
	t.busy = true;
	const auto code = t.code;
	const auto sentAt = crl::now();
	Mokagram::Bot::Ask(
		u"room:get:%1"_q.arg(code),
		[=](Mokagram::Bot::Results results) {
			auto &t = TogetherState();
			t.busy = false;
			if (!TogetherActive() || t.code != code) {
				return;
			}
			if (results.empty() || results.front().title == u"no"_q) {
				if (const auto controller = QueueState().controller.get()) {
					controller->showToast(QString::fromUtf8(
						Mokagram::Lang::Tr("Комната закрыта")));
				}
				TogetherStop();
				return;
			}
			TogetherGuestApply(results.front().title, crl::now() - sentAt);
		},
		[=] { TogetherState().busy = false; });
}

// События комнаты (реакции и сообщения): забираем новые раз в несколько опросов.
void TogetherPollEvents() {
	auto &t = TogetherState();
	if (!TogetherActive() || t.eventsBusy) {
		return;
	}
	t.eventsBusy = true;
	const auto code = t.code;
	Mokagram::Bot::Ask(
		u"room:ev:%1:%2"_q.arg(code).arg(t.lastEvent),
		[=](Mokagram::Bot::Results results) {
			auto &t = TogetherState();
			t.eventsBusy = false;
			if (!TogetherActive() || t.code != code) {
				return;
			}
			const auto show = t.eventsSeen;
			t.eventsSeen = true;
			for (const auto &item : results) {
				const auto parts = item.title.split('|');
				if (parts.size() < 4) {
					continue;
				}
				const auto id = parts[0].toInt();
				if (id <= t.lastEvent) {
					continue;
				}
				t.lastEvent = id;
				if (!show) {
					continue;
				}
				const auto body = parts.mid(3).join('|');
				const auto text = (parts[1] == u"r"_q)
					? parts[2] + u" "_q + body
					: parts[2] + u": "_q + body;
				TogetherLog(text);
			}
		},
		[=] { TogetherState().eventsBusy = false; });
}

void TogetherSay(
		not_null<Window::SessionController*> controller,
		const QString &kind,
		QString body) {
	body = body.simplified().left(120);
	if (!TogetherActive() || body.isEmpty()) {
		return;
	}
	Mokagram::Bot::Ask(
		u"room:say:%1:%2:%3"_q.arg(TogetherState().code).arg(kind).arg(body),
		[=](Mokagram::Bot::Results) {
			// Свои события приходят обратно через опрос, отдельно не показываем.
			TogetherPollEvents();
		},
		[=] {
			controller->showToast(QString::fromUtf8(
				Mokagram::Lang::Tr("Не удалось отправить")));
		});
}

void TogetherWho(not_null<Window::SessionController*> controller) {
	if (!TogetherActive()) {
		return;
	}
	const auto weak = base::make_weak(controller);
	Mokagram::Bot::Ask(u"room:who:%1"_q.arg(TogetherState().code), [=](Mokagram::Bot::Results results) {
		const auto strong = weak.get();
		if (!strong) {
			return;
		}
		auto names = QStringList();
		for (const auto &item : results) {
			if (item.title == u"none"_q) {
				continue;
			}
			names.push_back(item.title.startsWith('*')
				? item.title.mid(1)
					+ QString::fromUtf8(Mokagram::Lang::Tr(" (хозяин)"))
				: item.title);
		}
		strong->show(Ui::MakeInformBox(
			names.isEmpty()
				? QString::fromUtf8(Mokagram::Lang::Tr("В комнате пока никого не видно"))
				: names.join('\n')));
	}, [=] {
		if (const auto strong = weak.get()) {
			strong->showToast(QString::fromUtf8(
				Mokagram::Lang::Tr("Не удалось получить список")));
		}
	});
}

void TogetherChatBox(not_null<Window::SessionController*> controller) {
	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		box->setTitle(rpl::single(QString::fromUtf8(
			Mokagram::Lang::Tr("Сообщение в комнату"))));
		const auto input = box->addRow(object_ptr<Ui::InputField>(
			box,
			st::defaultInputField,
			rpl::single(QString::fromUtf8(Mokagram::Lang::Tr("Текст")))));
		box->setFocusCallback([=] { input->setFocusFast(); });
		const auto submit = [=] {
			TogetherSay(controller, u"m"_q, input->getLastText());
			box->closeBox();
		};
		input->submits() | rpl::on_next(submit, input->lifetime());
		box->addButton(
			rpl::single(QString::fromUtf8(Mokagram::Lang::Tr("Отправить"))),
			submit);
		box->addButton(
			rpl::single(QString::fromUtf8(Mokagram::Lang::Tr("Отмена"))),
			[=] { box->closeBox(); });
	}));
}

void TogetherLog(const QString &line) {
	auto &t = TogetherState();
	if (t.log && t.logScroll) {
		t.log->add(
			object_ptr<Ui::FlatLabel>(t.log, line, st::boxLabel),
			QMargins(
				style::ConvertScale(12),
				style::ConvertScale(4),
				style::ConvertScale(12),
				style::ConvertScale(4)));
		const auto scroll = t.logScroll;
		Ui::PostponeCall(scroll, [=] {
			scroll->scrollToY(scroll->scrollTopMax());
		});
		return;
	}
	if (const auto controller = QueueState().controller.get()) {
		controller->showToast(line);
	}
}

void TogetherRefreshPeople() {
	auto &t = TogetherState();
	if (!TogetherActive() || !t.people) {
		return;
	}
	Mokagram::Bot::Ask(u"room:who:%1"_q.arg(t.code), [](Mokagram::Bot::Results results) {
		auto &t = TogetherState();
		if (!t.people) {
			return;
		}
		auto names = QStringList();
		for (const auto &item : results) {
			if (item.title == u"none"_q) {
				continue;
			}
			names.push_back(item.title.startsWith('*')
				? item.title.mid(1)
					+ QString::fromUtf8(Mokagram::Lang::Tr(" (хозяин)"))
				: item.title);
		}
		t.people->setText(
			QString::fromUtf8(Mokagram::Lang::Tr("Слушают ("))
			+ QString::number(names.size()) + u"): "_q + names.join(u", "_q));
	});
}

void TogetherOpenWindow(not_null<Window::SessionController*> controller) {
	auto &t = TogetherState();
	if (!TogetherActive()) {
		return;
	}
	if (t.window) {
		t.window->showNormal();
		t.window->raise();
		t.window->activateWindow();
		return;
	}
	const auto s = [](int v) { return style::ConvertScale(v); };
	t.window = std::make_shared<Ui::RpWindow>();
	const auto window = t.window.get();
	window->setTitle(QString::fromUtf8(Mokagram::Lang::Tr("Комната ")) + t.code);
	window->setMinimumSize(QSize(s(340), s(480)));
	window->setGeometry(QRect(120, 120, s(380), s(580)));
	const auto body = window->body();
	body->paintRequest() | rpl::on_next([=](QRect clip) {
		QPainter(body).fillRect(clip, Appearance::UseMaterial3()
			? QColor(0x1c, 0x1c, 0x1c)
			: st::windowBg->c);
	}, body->lifetime());

	const auto head = Ui::CreateChild<Ui::FlatLabel>(
		body,
		QString::fromUtf8(Mokagram::Lang::Tr("Код комнаты: ")) + t.code,
		st::boxLabel);
	t.title = head;
	t.people = Ui::CreateChild<Ui::FlatLabel>(body, QString(), st::boxLabel);
	const auto scroll = Ui::CreateChild<Ui::ScrollArea>(body, st::defaultScrollArea);
	t.logScroll = scroll;
	t.log = scroll->setOwnedWidget(object_ptr<Ui::VerticalLayout>(scroll));
	const auto input = Ui::CreateChild<Ui::InputField>(
		body,
		st::defaultInputField,
		rpl::single(QString::fromUtf8(Mokagram::Lang::Tr("Сообщение"))));
	const auto send = Ui::CreateChild<Ui::RoundButton>(
		body,
		rpl::single(QString::fromUtf8(Mokagram::Lang::Tr("Отправить"))),
		st::defaultActiveButton);
	const auto copy = Ui::CreateChild<Ui::RoundButton>(
		body,
		rpl::single(QString::fromUtf8(Mokagram::Lang::Tr("Скопировать код"))),
		st::defaultLightButton);
	const auto leave = Ui::CreateChild<Ui::RoundButton>(
		body,
		rpl::single(QString::fromUtf8(Mokagram::Lang::Tr("Выйти"))),
		st::defaultLightButton);
	auto reactions = std::vector<Ui::RoundButton*>();
	for (const auto emoji : { "🔥", "❤️", "😂", "👏" }) {
		const auto text = QString::fromUtf8(emoji);
		const auto button = Ui::CreateChild<Ui::RoundButton>(
			body,
			rpl::single(text),
			st::defaultLightButton);
		button->setClickedCallback([=] {
			TogetherSay(controller, u"r"_q, text);
		});
		reactions.push_back(button);
	}
	const auto submit = [=] {
		TogetherSay(controller, u"m"_q, input->getLastText());
		input->setText(QString());
	};
	input->submits() | rpl::on_next(submit, input->lifetime());
	send->setClickedCallback(submit);
	copy->setClickedCallback([=] {
		QGuiApplication::clipboard()->setText(TogetherState().code);
		TogetherLog(QString::fromUtf8(Mokagram::Lang::Tr("Код скопирован")));
	});
	leave->setClickedCallback([=] {
		TogetherStop();
	});

	body->sizeValue() | rpl::on_next([=](QSize size) {
		const auto pad = s(14);
		const auto width = size.width() - 2 * pad;
		auto y = pad;
		head->resizeToWidth(width);
		head->moveToLeft(pad, y);
		y += head->height() + s(6);
		TogetherState().people->resizeToWidth(width);
		TogetherState().people->moveToLeft(pad, y);
		y += TogetherState().people->height() + s(10);
		const auto bottom = s(44) * 3 + s(24);
		scroll->setGeometry(pad, y, width, std::max(size.height() - y - bottom, s(80)));
		scroll->updateBars();
		auto by = size.height() - pad - s(40);
		// Нижний ряд: копировать код и выйти.
		copy->moveToLeft(pad, by);
		leave->moveToRight(pad, by, size.width());
		by -= s(44);
		// Поле ввода и «Отправить».
		send->moveToRight(pad, by, size.width());
		input->resizeToWidth(width - send->width() - s(8));
		input->moveToLeft(pad, by + s(2));
		by -= s(44);
		// Ряд реакций.
		auto x = pad;
		for (const auto button : reactions) {
			button->moveToLeft(x, by);
			x += button->width() + s(6);
		}
		TogetherState().log->resizeToWidth(width);
	}, body->lifetime());

	window->show();
	TogetherRefreshPeople();
}

void TogetherStart(not_null<Window::SessionController*> controller, QString code, bool host) {
	BindController(controller);
	Subscribe();
	TogetherStop();
	auto &t = TogetherState();
	t.code = code;
	t.host = host;
	t.timer.setCallback([] {
		auto &t = TogetherState();
		if (++t.tickCount % 3 == 0) {
			TogetherPollEvents();
		}
		if (t.tickCount % 9 == 0) {
			TogetherRefreshPeople();
		}
		if (TogetherState().host) {
			TogetherHostTick();
		} else {
			TogetherGuestTick();
		}
	});
	t.timer.callEach(kTogetherPollMs);
	if (host) {
		TogetherHostTick();
	} else {
		TogetherGuestTick();
	}
	TogetherOpenWindow(controller);
}

void TogetherCreate(not_null<Window::SessionController*> controller) {
	const auto weak = base::make_weak(controller);
	Mokagram::Bot::Ask(u"room:new"_q, [=](Mokagram::Bot::Results results) {
		const auto strong = weak.get();
		if (!strong || results.empty() || results.front().title.size() != 6) {
			if (strong) {
				strong->showToast(QString::fromUtf8(
					Mokagram::Lang::Tr("Не удалось создать комнату")));
			}
			return;
		}
		const auto code = results.front().title;
		TogetherStart(strong, code, true);
		QGuiApplication::clipboard()->setText(code);
		strong->showToast(QString::fromUtf8(
			Mokagram::Lang::Tr("Код комнаты скопирован: ")) + code);
	}, [=] {
		if (const auto strong = weak.get()) {
			strong->showToast(QString::fromUtf8(
				Mokagram::Lang::Tr("Не удалось создать комнату")));
		}
	});
}

void TogetherJoinBox(not_null<Window::SessionController*> controller) {
	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		box->setTitle(rpl::single(QString::fromUtf8(
			Mokagram::Lang::Tr("Войти в комнату"))));
		const auto input = box->addRow(object_ptr<Ui::InputField>(
			box,
			st::defaultInputField,
			rpl::single(QString::fromUtf8(Mokagram::Lang::Tr("Код комнаты")))));
		box->setFocusCallback([=] { input->setFocusFast(); });
		const auto submit = [=] {
			const auto code = input->getLastText().trimmed().toUpper();
			if (code.size() != 6) {
				input->showError();
				return;
			}
			TogetherStart(controller, code, false);
			box->closeBox();
		};
		input->submits() | rpl::on_next(submit, input->lifetime());
		box->addButton(
			rpl::single(QString::fromUtf8(Mokagram::Lang::Tr("Войти"))),
			submit);
		box->addButton(
			rpl::single(QString::fromUtf8(Mokagram::Lang::Tr("Отмена"))),
			[=] { box->closeBox(); });
	}));
}

void AddTogetherActions(
		not_null<Ui::PopupMenu*> menu,
		not_null<Window::SessionController*> controller,
		bool compact = false) {
	if (!kShowTogetherInPlayer) {
		return;
	}
	if (!menu->empty()) {
		menu->addSeparator();
	}
	const auto add = [&](const QString &text, Fn<void()> callback, const style::icon *icon) {
		AddMusicPopupAction(menu, text, std::move(callback), icon, compact);
	};
	if (TogetherActive()) {
		const auto code = TogetherState().code;
		const auto listeners = TogetherState().listeners;
		add(QString::fromUtf8(Mokagram::Lang::Tr("Окно комнаты")), [=] {
			TogetherOpenWindow(controller);
		}, &st::menuIconChats);
		add(QString::fromUtf8(Mokagram::Lang::Tr("Скопировать код комнаты ")) + code, [=] {
			QGuiApplication::clipboard()->setText(code);
			controller->showToast(QString::fromUtf8(
				Mokagram::Lang::Tr("Код скопирован")));
		}, &st::menuIconLink);
		for (const auto emoji : { "🔥", "❤️", "😂", "👏" }) {
			const auto text = QString::fromUtf8(emoji);
			add(QString::fromUtf8(Mokagram::Lang::Tr("Реакция ")) + text, [=] {
				TogetherSay(controller, u"r"_q, text);
			}, nullptr);
		}
		add(QString::fromUtf8(Mokagram::Lang::Tr("Написать в комнату")), [=] {
			TogetherChatBox(controller);
		}, &st::menuIconChats);
		add(QString::fromUtf8(Mokagram::Lang::Tr("Кто в комнате")), [=] {
			TogetherWho(controller);
		}, &st::menuIconProfile);
		add(QString::fromUtf8(Mokagram::Lang::Tr("Выйти из комнаты"))
			+ (listeners > 0
				? QString::fromUtf8(Mokagram::Lang::Tr(" (слушают: "))
					+ QString::number(listeners) + u")"_q
				: QString()), [=] {
			TogetherStop();
			controller->showToast(QString::fromUtf8(
				Mokagram::Lang::Tr("Вы вышли из комнаты")));
		}, &st::menuIconDelete);
		return;
	}
	add(QString::fromUtf8(Mokagram::Lang::Tr("Слушать вместе: создать комнату")), [=] {
		TogetherCreate(controller);
	}, &st::menuIconAdd);
	add(QString::fromUtf8(Mokagram::Lang::Tr("Слушать вместе: войти по коду")), [=] {
		TogetherJoinBox(controller);
	}, &st::menuIconProfile);
}

static void ShowCurrentTrackMenuImpl(
		not_null<Window::SessionController*> controller,
		QPoint globalPosition,
		QWidget *parent,
		bool islandMenu,
		bool compact) {
	BindController(controller);
	const auto track = PlayingTrack();
	QueueState().controller = base::make_weak(controller);
	static auto menu = base::unique_qptr<Ui::PopupMenu>();
	menu = base::make_unique_q<Ui::PopupMenu>(
		parent ? parent : controller->widget().get(),
		st::popupMenuWithIcons);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	if (compact) {
		menu->setBehavior(&CompactPopupBehavior());
	}
#endif
	if (islandMenu) {
		if (!track.id.isEmpty() && CanForwardTrack(track)) {
			menu->addAction(QString::fromUtf8(Mokagram::Lang::Tr("Переслать")), [=] {
				ForwardTrack(controller, track);
			}, &st::menuIconForward);
		}
		menu->addAction(QString::fromUtf8(Mokagram::Lang::Tr("Закрыть")), [] {
			Media::Player::instance()->stopAndClose();
		}, &st::menuIconCancel);
		menu->popup(globalPosition);
		return;
	}
	if (track.id.isEmpty() && !compact) {
		AddTogetherActions(menu.get(), controller);
		menu->popup(globalPosition);
		return;
	}
	const auto add = [&](const QString &text, Fn<void()> callback, const style::icon *icon) {
		AddMusicPopupAction(menu.get(), text, std::move(callback), icon, compact);
	};
	const auto instance = Media::Player::instance();
	const auto showPause = Media::Player::ShowPauseIcon(
		instance->getState(AudioMsgId::Type::Song).state);
	const auto addPlayPause = [&] {
		add(QString::fromUtf8(Mokagram::Lang::Tr("Пауза / играть")), [=] {
			instance->playPause(AudioMsgId::Type::Song);
		}, showPause ? &st::windowTaskbarThumbPause : &st::windowTaskbarThumbPlay);
	};
	const auto audioId = instance->current(AudioMsgId::Type::Song);
	const auto addSpeed = [&] {
		const auto currentSpeed = Core::App().settings().audioPlaybackSpeed();
		const auto speedText = [](double rate) {
			return QLocale().toString(rate, 'g', 3) + u"×"_q;
		};
		const auto title = PlaylistText("Скорость воспроизведения") + u" · "_q + speedText(currentSpeed);
		auto owned = std::unique_ptr<Ui::PopupMenu>();
		const auto submenu = [&]() -> not_null<Ui::PopupMenu*> {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (compact) {
				return AddCompactPopupSubmenu(menu.get(), title, &st::menuIconTimer);
			}
#endif
			owned = std::make_unique<Ui::PopupMenu>(menu.get(), st::popupMenuWithIcons);
			return owned.get();
		}();
		const auto addRate = [&](double rate, bool selected) {
			const auto action = AddMusicPopupAction(submenu, speedText(rate), [=] {
				Core::App().settings().setAudioPlaybackSpeed(rate);
				Core::App().saveSettingsDelayed();
				instance->updatePlaybackSpeed();
			}, selected ? &st::mediaPlayerMenuCheck : nullptr, compact);
			action->setCheckable(true);
			action->setChecked(selected);
		};
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (compact) {
			RustPlayerView::CompactSpeedChoice choices[7] = {};
			RustPlayerView::mokagram_compact_menu_speeds(currentSpeed, choices);
			for (const auto &choice : choices) {
				addRate(choice.rate, choice.selected);
			}
		} else
#endif
		{
			for (const auto rate : { 0.5, 0.75, 1., 1.25, 1.5, 1.75, 2. }) {
				addRate(rate, std::abs(rate - currentSpeed) < 0.001);
			}
		}
		if (Media::Audio::SupportsMusicPitchWithSpeed()) {
			const auto key = u"player.pitch_with_speed"_q;
			const auto enabled = Mokagram::Settings::Bool(key);
			submenu->addSeparator();
			const auto action = AddMusicPopupAction(submenu,
				PlaylistText("Менять высоту тона"), [=] {
					Mokagram::Settings::SetBool(key, !Mokagram::Settings::Bool(key));
					const auto type = AudioMsgId::Type::Song;
					const auto state = instance->getState(type);
					if (state.length <= 0 || Media::Player::IsStoppedOrStopping(state.state)
						|| Core::App().settings().audioPlaybackSpeed() == 1.) {
						return;
					}
					const auto progress = std::clamp(
						state.position / float64(state.length), 0., 1.);
					instance->startSeeking(type);
					if (Media::Player::IsPausedOrPausing(state.state)) {
						instance->updateSeeking(type, progress);
						instance->cancelSeeking(type);
					} else {
						instance->finishSeeking(type, progress);
					}
				}, enabled ? &st::mediaPlayerMenuCheck : &st::menuIconSoundSelect, compact);
			action->setCheckable(true);
			action->setChecked(enabled);
		}
		if (owned) {
			menu->addAction(title, std::move(owned), &st::menuIconTimer);
		}
	};
	const auto addRecording = [&](DocumentData *document) {
		auto entries = std::vector<std::pair<QString, QString>>();
		const auto addInfo = [&](const char *label, const QString &value) {
			if (!value.isEmpty()) {
				entries.emplace_back(PlaylistText(label) + u" · "_q + value, value);
			}
		};
		const auto format = QFileInfo(document->filename()).suffix().toUpper();
		const auto duration = track.durationMs > 0 ? track.durationMs : document->duration();
		addInfo("Формат", format.isEmpty() ? document->mimeString() : format);
		if (duration > 0) {
			addInfo("Длительность", Ui::FormatDurationText(duration / 1000));
		}
		if (document->size > 0) {
			addInfo("Размер", Ui::FormatSizeText(document->size));
			if (duration > 0) {
				const auto bitrate = qRound64(document->size * 8. / duration);
				addInfo("Средний битрейт",
					QString::fromUtf8(Mokagram::Lang::Tr("%1 кбит/с")).arg(bitrate));
			}
		}
		if (entries.empty()) {
			return;
		}
		const auto title = PlaylistText("Сведения о записи");
		auto owned = std::unique_ptr<Ui::PopupMenu>();
		const auto info = [&]() -> not_null<Ui::PopupMenu*> {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (compact) {
				return AddCompactPopupSubmenu(menu.get(), title, &st::menuIconInfo);
			}
#endif
			owned = std::make_unique<Ui::PopupMenu>(menu.get(), st::popupMenuWithIcons);
			return owned.get();
		}();
		for (const auto &[label, value] : entries) {
			AddMusicPopupAction(info, label, [value = value] {
				QGuiApplication::clipboard()->setText(value);
			}, nullptr, compact);
		}
		if (owned) {
			menu->addAction(title, std::move(owned), &st::menuIconInfo);
		}
	};
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	if (compact) {
		const auto hasTrack = !track.id.isEmpty();
		const auto queued = hasTrack && UsesQueue(audioId);
		const auto document = audioId.audio();
		AppendCompactMenu(false, {
			.hasTrack = hasTrack,
			.telegram = hasTrack && IsTelegramTrack(track),
			.forward = hasTrack && CanForwardTrack(track),
			.hasMessage = hasTrack && bool(TrackMessage(track)),
			.canChangeSpeed = hasTrack && audioId.changeablePlaybackSpeed(),
			.hasRecording = document != nullptr,
			.previous = queued && PreviousAvailable(),
			.next = queued && NextAvailable(),
		}, [&](CompactMenuItem item) {
			if (AppendCompactTrackMenuItem(menu.get(), controller, track, parent, item)) {
				return;
			}
			switch (item) {
			case CompactMenuItem::PlayPause: addPlayPause(); break;
			case CompactMenuItem::Speed: addSpeed(); break;
			case CompactMenuItem::Recording: addRecording(document); break;
			case CompactMenuItem::Previous:
				add(PlaylistText("Предыдущий"), [] { Step(-1); }, &st::menuIconAbove);
				break;
			case CompactMenuItem::Next:
				add(PlaylistText("Следующий"), [] { Step(1); }, &st::menuIconBelow);
				break;
			case CompactMenuItem::Separator: menu->addSeparator(); break;
			case CompactMenuItem::Search:
				add(PlaylistText("Поиск музыки"), [=] { ShowMusicBox(controller); }, &st::menuIconSearch);
				break;
			case CompactMenuItem::Queue:
				add(PlaylistText("Очередь"), [=] { ShowPlayerBox(controller); }, &st::menuIconChats);
				break;
			case CompactMenuItem::Together: AddTogetherActions(menu.get(), controller, true); break;
			default: break;
			}
		});
		menu->popup(globalPosition);
		return;
	}
#endif
	AddRadioAction(menu.get(), controller, track);
	AddToPlaylistMenu(menu.get(), controller, track);
	addPlayPause();
	if (audioId.changeablePlaybackSpeed()) {
		addSpeed();
	}
	if (const auto document = audioId.audio()) {
		addRecording(document);
	}
	if (UsesQueue(instance->current(AudioMsgId::Type::Song))
		&& PreviousAvailable()) {
		add(QString::fromUtf8(Mokagram::Lang::Tr("Предыдущий")), [] { Step(-1); }, &st::menuIconAbove);
	}
	if (UsesQueue(instance->current(AudioMsgId::Type::Song))
		&& NextAvailable()) {
		add(QString::fromUtf8(Mokagram::Lang::Tr("Следующий")), [] { Step(1); }, &st::menuIconBelow);
	}
	menu->addSeparator();
	add(IsLiked(track.id)
		? QString::fromUtf8(Mokagram::Lang::Tr("Убрать из избранного"))
		: QString::fromUtf8(Mokagram::Lang::Tr("В избранное")), [=] {
		ToggleTrackLike(track, controller, parent);
	}, &st::menuIconFave);
	if (!IsTelegramTrack(track)) {
		add(QString::fromUtf8(Mokagram::Lang::Tr("Скачать")), [=] { SaveToDisk(track); }, &st::menuIconDownload);
	}
	if (CanForwardTrack(track)) {
		add(QString::fromUtf8(Mokagram::Lang::Tr("Переслать")), [=] {
			ForwardTrack(controller, track);
		}, &st::menuIconForward);
	}
	if (TrackMessage(track)) {
		add(QString::fromUtf8(Mokagram::Lang::Tr("Показать в чате")), [=] {
			if (const auto message = TrackMessage(track)) {
				controller->showPeerHistory(message->history(), {}, message->id);
			}
		}, &st::menuIconChats);
	} else if (!IsTelegramTrack(track)) {
		add(QString::fromUtf8(Mokagram::Lang::Tr("Добавить в профиль")), [=] { AddToProfile(controller, track); }, &st::menuIconProfile);
		add(QString::fromUtf8(Mokagram::Lang::Tr("Копировать ссылку")), [=] {
			QGuiApplication::clipboard()->setText(track.permalink);
			controller->showToast(QString::fromUtf8(Mokagram::Lang::Tr("Ссылка скопирована")));
		}, &st::menuIconLink);
	}
	menu->addSeparator();
	add(QString::fromUtf8(Mokagram::Lang::Tr("Поиск музыки")), [=] { ShowMusicBox(controller); }, &st::menuIconSearch);
	add(QString::fromUtf8(Mokagram::Lang::Tr("Очередь")), [=] { ShowPlayerBox(controller); }, &st::menuIconChats);
	AddTogetherActions(menu.get(), controller);
	menu->popup(globalPosition);
}

void ShowCurrentTrackMenu(
		not_null<Window::SessionController*> controller,
		QPoint globalPosition,
		QWidget *parent,
		bool islandMenu) {
	ShowCurrentTrackMenuImpl(controller, globalPosition, parent, islandMenu, false);
}

namespace {

using BuildPlayerPage = Fn<void(
	not_null<Ui::VerticalLayout*>,
	not_null<Ui::VerticalLayout*>,
	Fn<void()>)>;

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
// The client text engine supplies glyphs and line breaks for the selected language.
class CompactClassicHeaderButton final : public Ui::IconButton {
public:
	CompactClassicHeaderButton(QWidget *parent, bool close)
	: Ui::IconButton(parent, HeaderStyle(close)) {
	}

protected:
	void paintEvent(QPaintEvent *) override {
		auto p = QPainter(this);
		const auto &button = st();
		paintRipple(p, button.rippleAreaPosition);
		const auto opacity = iconOverOpacity();
		const auto &over = button.iconOver.empty() ? button.icon : button.iconOver;
		const auto &icon = (opacity == 1.) ? over : button.icon;
		const auto position = QPoint((width() - icon.width()) / 2, (height() - icon.height()) / 2);
		const auto paint = [&](const style::icon &asset) {
			const auto ratio = devicePixelRatioF();
			auto image = QImage(size() * ratio, QImage::Format_ARGB32_Premultiplied);
			if (image.isNull()) {
				return;
			}
			image.setDevicePixelRatio(ratio);
			image.fill(Qt::transparent);
			{
				auto glyphs = QPainter(&image);
				asset.paint(glyphs, position, width());
			}
			PaintViewBitmap(p, rect(), image, 0.);
		};
		paint(icon);
		if (opacity > 0. && opacity < 1. && &over != &icon) {
			p.setOpacity(opacity);
			paint(over);
		}
	}

private:
	static const style::IconButton &HeaderStyle(bool close) {
		const auto compact = [](style::IconButton button) {
			const auto size = style::ConvertScale(Mokagram::Plugins::kMaterialHeaderButtonSize);
			button.width = button.height = size;
			button.iconPosition = QPoint(-1, -1);
			button.rippleAreaPosition = QPoint();
			button.rippleAreaSize = size;
			return button;
		};
		static const auto closeButton = compact(st::boxTitleClose);
		static const auto searchButton = compact(st::infoTopBarSearch);
		return close ? closeButton : searchButton;
	}
};

class CompactCaption final : public Ui::RpWidget {
public:
	CompactCaption(QWidget *parent, const QString &text, const style::FlatLabel &st)
	: Ui::RpWidget(parent)
	, _style(st)
	, _text(st.minWidth ? st.minWidth : Ui::kQFixedMax) {
		_text.setText(st.style, text, { TextParseMultiline, 0, 0, Qt::LayoutDirectionAuto });
		setNaturalWidth(_text.maxWidth());
		resizeToWidth(widthNoMargins(), true);
	}

	QMargins getMargins() const override {
		return _style.margin;
	}

	QAccessible::Role accessibilityRole() override {
		return QAccessible::Role::StaticText;
	}

	QString accessibilityName() override {
		return _text.toString();
	}

protected:
	int resizeGetHeight(int newWidth) override {
		_textWidth = newWidth;
		_textHeight = _text.countHeight(newWidth, false);
		_mask = {};
		return layout(newWidth + _style.margin.left() + _style.margin.right()).height;
	}

	void paintEvent(QPaintEvent *) override {
		const auto ratio = devicePixelRatioF();
		const auto pixels = size() * ratio;
		const auto color = _style.textFg->c;
		if (_mask.size() != pixels || _mask.devicePixelRatio() != ratio || _color != color) {
			_mask = QImage(pixels, QImage::Format_ARGB32_Premultiplied);
			if (_mask.isNull()) {
				return;
			}
			_mask.setDevicePixelRatio(ratio);
			_mask.fill(Qt::transparent);
			_color = color;
			const auto placement = layout(width());
			auto glyphs = QPainter(&_mask);
			glyphs.setPen(color);
			_text.draw(glyphs, {
				.position = { placement.textX, placement.textY },
				.availableWidth = _textWidth ? _textWidth : widthNoMargins(),
				.align = _style.align,
				.clip = rect(),
				.palette = &_style.palette,
				.spoiler = Ui::Text::DefaultSpoilerCache(),
				.now = crl::now(),
				.elisionHeight = placement.elisionHeight,
			});
		}
		auto p = QPainter(this);
		PaintViewCover(p, rect(), _mask, 0.);
	}

private:
	RustPlayerView::CompactCaptionLayout layout(int fullWidth) const {
		const auto align = (_style.align & Qt::AlignLeft) ? 0
			: (_style.align & Qt::AlignHCenter) ? 1 : 2;
		auto result = RustPlayerView::CompactCaptionLayout{};
		RustPlayerView::mokagram_compact_caption(
			{ fullWidth, height() }, { _textWidth, _textHeight },
			{ _textWidth && align == 2 ? _style.margin.right() : _style.margin.left(),
				_style.margin.top() },
			_style.maxHeight, _text.maxWidth(),
			std::max(_style.style.lineHeight, _style.style.font->height),
			std::uint8_t(align), result);
		return result;
	}

	const style::FlatLabel &_style;
	Ui::Text::String _text;
	int _textWidth = 0;
	int _textHeight = 0;
	QImage _mask;
	QColor _color;
};
#endif

void BuildCompactPlayer(
		not_null<Window::SessionController*> controller,
		not_null<Ui::VerticalLayout*> headerLayout,
		not_null<Ui::VerticalLayout*> content,
		Fn<void()> closePlayer,
		bool sidebar) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	if (sidebar) {
		headerLayout->setProperty(kRustCompactPlayerViewProperty, true);
		content->setProperty(kRustCompactPlayerViewProperty, true);
	}
#endif
	content->setFocusPolicy(Qt::TabFocus);
	const auto instance = Media::Player::instance();
	content->events(
	) | rpl::filter([=](not_null<QEvent*> e) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			return CompactContextActionFor(e) != RustPlayerView::CompactContextAction::Pass;
		}
#endif
		if (e->type() == QEvent::KeyPress) {
			const auto key = static_cast<QKeyEvent*>(e.get());
			return key->key() == Qt::Key_Menu
				|| (key->key() == Qt::Key_F10
					&& key->modifiers() == Qt::ShiftModifier);
		}
		return e->type() == QEvent::ContextMenu;
	}) | rpl::on_next([=](not_null<QEvent*> e) {
		e->accept();
		const auto menuPosition = [&] {
			const auto center = [&] { return content->mapToGlobal(content->rect().center()); };
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (sidebar) {
				return CompactContextActionFor(e) == RustPlayerView::CompactContextAction::Center
					? center()
					: static_cast<QContextMenuEvent*>(e.get())->globalPos();
			}
#endif
			if (e->type() == QEvent::KeyPress) {
				return center();
			}
			const auto event = static_cast<QContextMenuEvent*>(e.get());
			return event->reason() == QContextMenuEvent::Keyboard ? center() : event->globalPos();
		}();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		ShowCurrentTrackMenuImpl(controller, menuPosition, nullptr, false, sidebar);
#else
		ShowCurrentTrackMenu(controller, menuPosition);
#endif
	}, content->lifetime());

	// Смена трека: старая обложка с названием плавно растворяется в новой.
	struct InfoFade {
		Ui::Animations::Simple animation;
		QPixmap was;
		QPixmap last;
		crl::time titleStarted = crl::now();
		std::array<MovingTitlePath, 2> titlePaths;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		QImage squareCover;
		qint64 coverKey = 0;
#endif
	};
	const auto fade = content->lifetime().make_state<InfoFade>();
	using namespace PlayerStyle;
	const auto s = [](int value) { return style::ConvertScale(value); };
	const auto pad = s(kSpace16);
	const auto inset = sidebar ? pad : s(kSpace24);
	const auto titleStyle = sidebar ? kCompactTitle : kTrackTitle;
	const auto artistStyle = sidebar ? kCompactArtist : kTrackArtist;

	const auto header = headerLayout->add(
		object_ptr<Ui::RpWidget>(headerLayout),
		QMargins(pad, pad, pad, 0));
	header->resize(header->width(), s(40));
	const auto makeHeaderButton = [=](bool close, Fn<void()> callback)
			-> not_null<Ui::AbstractButton*> {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar && !Appearance::UseMaterial3()) {
			const auto button = Ui::CreateChild<CompactClassicHeaderButton>(header, close);
			button->setClickedCallback(std::move(callback));
			return button;
		}
		if (sidebar) {
			const auto button = Ui::CreateChild<Ui::AbstractButton>(header);
			const auto side = Mokagram::Plugins::kMaterialHeaderButtonSize;
			button->resize(side, side);
			button->setPointerCursor(true);
			button->setClickedCallback(std::move(callback));
			button->paintOn([=](QPainter &p) {
				using Icon = RustPlayerView::CompactIcon;
				PaintViewSolid(p, button->rect(), st::windowBg->c, side / 2., true);
				PaintCompactIcon(p, button->rect(), close ? Icon::Close : Icon::Search,
					st::windowFg->c);
			});
			return button;
		}
#endif
		return Mokagram::Plugins::MakeHeaderButton(header, close, std::move(callback));
	};
	const auto close = makeHeaderButton(true, closePlayer);
	const auto makeCaption = [=](
			QWidget *parent, const char *label, const style::FlatLabel &st)
			-> object_ptr<Ui::RpWidget> {
		const auto text = QString::fromUtf8(Mokagram::Lang::Tr(label));
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			return object_ptr<CompactCaption>(parent, text, st);
		}
#endif
		return object_ptr<Ui::FlatLabel>(parent, text, st);
	};
	const auto title = makeCaption(header, "Сейчас играет", st::boxTitle).release();
	const auto searchButton = makeHeaderButton(
		false,
		[=] {
			if (!sidebar) {
				closePlayer();
			}
			ShowMusicBox(controller);
		});
	const auto fullscreenButton = Ui::CreateChild<Ui::AbstractButton>(header);
	fullscreenButton->resize(searchButton->size());
	fullscreenButton->setPointerCursor(true);
	fullscreenButton->setFocusPolicy(Qt::TabFocus);
	const auto fullscreenLabel = tr::lng_shortcuts_media_fullscreen(tr::now);
	fullscreenButton->setToolTip(fullscreenLabel);
	fullscreenButton->setAccessibleName(fullscreenLabel);
	fullscreenButton->paintOn([=](QPainter &p) {
		auto hq = PainterHighQualityEnabler(p);
		const auto background = fullscreenButton->isOver() ? st::windowBgOver : st::windowBg;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			PaintViewSolid(p, fullscreenButton->rect(), background->c,
				fullscreenButton->height() / 2., true);
			PaintCompactStyleIcon(p, fullscreenButton->rect(),
				st::mediaviewFullScreenButton.icon, st::windowFg->c);
			return;
		} else
#endif
		{
			p.setPen(Qt::NoPen);
			p.setBrush(background);
			p.drawEllipse(fullscreenButton->rect());
		}
		st::mediaviewFullScreenButton.icon.paintInCenter(
			p, fullscreenButton->rect(), st::windowFg->c);
	});
	fullscreenButton->setClickedCallback([=] {
		if (!sidebar) {
			closePlayer();
		}
		const auto hasTrack = !PlayingTrack().id.isEmpty();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto openHome = sidebar
			? RustPlayerView::mokagram_compact_action(
				RustPlayerView::CompactCommand::Fullscreen, { .hasTrack = hasTrack })
					== RustPlayerView::CompactAction::FullscreenHome
			: !hasTrack;
#else
		const auto openHome = !hasTrack;
#endif
		if (openHome) {
			ShowFullscreenPlayerHome(controller);
		} else {
			ShowFullscreenPlayer(controller);
		}
	});
	header->widthValue(
	) | rpl::on_next([=](int width) {
		const auto buttonTop = (header->height() - close->height()) / 2;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			auto layout = RustPlayerView::CompactHeader{};
			RustPlayerView::mokagram_compact_header(
				{ width, header->height() }, ViewSize(close->size()),
				ViewSize(searchButton->size()), ViewSize(fullscreenButton->size()),
				s(kSpace4), s(kSpace8), layout);
			close->move(ViewPoint(layout.close));
			searchButton->move(ViewPoint(layout.search));
			fullscreenButton->move(ViewPoint(layout.fullscreen));
			title->resizeToNaturalWidth(layout.titleWidth);
			title->move(0, (header->height() - title->height()) / 2);
			return;
		}
#endif
		close->move(sidebar ? width - close->width() : 0, buttonTop);
		searchButton->move(
			width - searchButton->width() - (sidebar ? close->width() + s(kSpace4) : 0),
			(header->height() - searchButton->height()) / 2);
		fullscreenButton->move(
			searchButton->x() - s(kSpace4) - fullscreenButton->width(),
			(header->height() - fullscreenButton->height()) / 2);
		if (sidebar) {
			title->resizeToNaturalWidth(std::max(fullscreenButton->x() - s(kSpace8), 0));
		}
		title->move(sidebar ? 0 : (width - title->width()) / 2,
			(header->height() - title->height()) / 2);
	}, header->lifetime());

	// Обложка, название, исполнитель.
	const auto info = content->add(
		object_ptr<Ui::RpWidget>(content),
		QMargins(0, s(kSpace8), 0, 0));
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	const auto compactTrackLayout = [=](bool own = false, int artistWidth = 0) {
		auto layout = RustPlayerView::CompactTrack{};
		RustPlayerView::mokagram_compact_track(info->width(), {
			pad, s(kSpace2), s(kSpace8), s(kSpace12), s(88), s(32),
			titleStyle.lineHeight(), artistStyle.lineHeight(),
		}, own, artistWidth, layout);
		return layout;
	};
#endif
	const auto coverRect = [=] {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			return ViewRect(compactTrackLayout().cover);
		}
#endif
		const auto side = std::clamp(info->width() / (sidebar ? 4 : 3),
			0, s(sidebar ? 88 : 112));
		return QRect(pad, s(kSpace8), side, side);
	};
	const auto textLeft = [=] {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			return compactTrackLayout().title.x;
		}
#endif
		return coverRect().right() + 1 + s(sidebar ? kSpace12 : kSpace16);
	};
	const auto titleTop = [=] {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			return compactTrackLayout().title.y;
		}
#endif
		return coverRect().top() + s(kSpace8);
	};
	const auto actionTop = [=] {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			return compactTrackLayout().actions[0].y;
		}
#endif
		return titleTop() + titleStyle.lineHeight() + artistStyle.lineHeight()
			+ s(kSpace8);
	};
	const auto metadataWidth = [=] {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			return compactTrackLayout().title.width;
		}
#endif
		return std::max(info->width() - textLeft() - pad, 0);
	};
	const auto actionSize = [=] {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			return compactTrackLayout().actions[0].width;
		}
#endif
		return sidebar ? std::min(s(32), metadataWidth() / 4) : s(36);
	};
	info->widthValue(
	) | rpl::on_next([=](int width) {
		fade->animation.stop();
		fade->was = fade->last = QPixmap();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			info->resize(width, compactTrackLayout().height);
			return;
		}
#endif
		info->resize(width, std::max(
			coverRect().bottom() + 1,
			actionTop() + actionSize()) + s(kSpace8));
	}, info->lifetime());
	const auto paintTrackText = [=](
			QPainter &p, QRect rect, const QString &text, const QFont &font, int line) {
		p.setFont(font);
		if (!PlayerMotionEnabled()) {
			DrawMusicLabel(info, p, rect, Qt::AlignLeft | Qt::AlignVCenter,
				QFontMetrics(font).elidedText(text, Qt::ElideRight, rect.width()));
			return;
		}
		const auto elapsed = crl::now() - fade->titleStarted;
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (PlayerText::DrawScrollingLabel(p, rect, text, elapsed)) {
			return;
		}
#endif
		PaintMovingTitle(p, rect, text, font, elapsed,
			info->devicePixelRatioF(), fade->titlePaths[line]);
	};
	const auto paintInfo = [=](QPainter &p) {
		auto hq = PainterHighQualityEnabler(p);
		const auto art = coverRect();
		const auto current = instance->current(AudioMsgId::Type::Song);
		const auto cover = CoverForPlayback(current);
		const auto radius = MusicControlRadius(s(kSpace8));
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			if (fade->coverKey != cover.cacheKey()) {
				fade->coverKey = cover.cacheKey();
				auto crop = RustPlayerView::Rect{};
				RustPlayerView::mokagram_compact_cover_crop(ViewSize(cover.size()), crop);
				fade->squareCover = cover.isNull() || ViewRect(crop) == cover.rect()
					? cover
					: cover.copy(ViewRect(crop));
			}
			PaintMusicCover(info, p, art, fade->squareCover, radius, st::windowBgOver->c);
			if (cover.isNull()) {
				PaintCompactStyleIcon(p, art, st::menuIconSoundOn);
			}
		} else
#endif
		if (!cover.isNull()) {
			auto path = QPainterPath();
			path.addRoundedRect(art, radius, radius);
			p.save();
			p.setClipPath(path);
			const auto crop = std::min(cover.width(), cover.height());
			p.drawImage(art, cover, QRect(
				(cover.width() - crop) / 2,
				(cover.height() - crop) / 2,
				crop,
				crop));
			p.restore();
		} else {
			p.setPen(Qt::NoPen);
			p.setBrush(st::windowBgOver);
			PaintMusicRoundedRect(info, p, art, radius);
			st::menuIconSoundOn.paintInCenter(p, art);
		}
		const auto track = PlayingTrack();
		p.setPen(st::windowFg);
		paintTrackText(p,
			QRect(textLeft(), titleTop(), metadataWidth(), titleStyle.lineHeight()),
			track.title, titleStyle.musicFont(), 0);
	};
	info->paintOn([=](QPainter &p) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			const auto transitioning = fade->animation.animating() && !fade->was.isNull();
			const auto paint = [&](PaintOp op, double opacity) {
				if (op == PaintOp::CoverPrevious) {
					p.drawPixmap(0, 0, fade->was);
				} else {
					if (transitioning) {
						p.setOpacity(opacity);
					}
					paintInfo(p);
				}
			};
			RustPlayerView::mokagram_compact_paint_info(transitioning,
				fade->animation.value(1.), ViewPaintSink(paint));
			return;
		}
#endif
		if (fade->animation.animating() && !fade->was.isNull()) {
			p.drawPixmap(0, 0, fade->was);
			p.setOpacity(fade->animation.value(1.));
		}
		paintInfo(p);
	});
	const auto renderInfo = [=] {
		const auto ratio = style::DevicePixelRatio();
		auto result = QPixmap(info->size() * ratio);
		result.setDevicePixelRatio(ratio);
		result.fill(Qt::transparent);
		auto p = QPainter(&result);
		paintInfo(p);
		p.end();
		return result;
	};

	const auto artistButton = Ui::CreateChild<Ui::AbstractButton>(info);
	const auto artistHint = QString::fromUtf8(
		Mokagram::Lang::Tr("Найти исполнителя на SoundCloud"));
	artistButton->setToolTip(artistHint);
	artistButton->setAccessibleName(artistHint);
	artistButton->paintOn([=](QPainter &p) {
		const auto active = artistButton->isOver() || artistButton->isDown();
		const auto font = artistStyle.musicFont(active);
		p.setPen(active ? st::windowFg : st::windowSubTextFg);
		paintTrackText(p, artistButton->rect(), PlayingTrack().artist, font, 1);
	});
	const auto titleTimer = new QTimer(info);
	titleTimer->setTimerType(Qt::PreciseTimer);
	titleTimer->setInterval(16);
	QObject::connect(titleTimer, &QTimer::timeout, info, [=] {
		info->update(QRect(textLeft(), titleTop(), metadataWidth(), titleStyle.lineHeight()));
		artistButton->update();
	});
	const auto updateTitleAnimationFor = [=](const Track *current) {
		const auto width = metadataWidth();
		const auto canAnimate = info->isVisible() && width > 0 && PlayerMotionEnabled()
			&& QGuiApplication::applicationState() == Qt::ApplicationActive;
		const auto fetched = (canAnimate && !current) ? PlayingTrack() : Track();
		const auto &track = current ? *current : fetched;
		const auto titleWidth = canAnimate
			? QFontMetricsF(titleStyle.musicFont()).horizontalAdvance(track.title)
			: 0.;
		const auto artistWidth = canAnimate && titleWidth <= width
			? QFontMetricsF(artistStyle.musicFont()).horizontalAdvance(track.artist)
			: 0.;
		using TimerAction = RustPlayerView::CompactTimerAction;
		const auto active = titleTimer->isActive();
		const auto action = [&] {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (sidebar) {
				return RustPlayerView::mokagram_compact_title_timer(
					active, canAnimate, width, titleWidth, artistWidth);
			}
#endif
			const auto moves = canAnimate && (titleWidth > width || artistWidth > width);
			return moves && !active ? TimerAction::Start
				: !moves && active ? TimerAction::Stop : TimerAction::Keep;
		}();
		if (action == TimerAction::Start) {
			fade->titleStarted = crl::now();
			titleTimer->start();
		} else if (action == TimerAction::Stop) {
			titleTimer->stop();
			info->update();
			artistButton->update();
		}
	};
	const auto updateTitleAnimation = [=] { updateTitleAnimationFor(nullptr); };
	info->events() | rpl::filter([](not_null<QEvent*> event) {
		return event->type() == QEvent::Show || event->type() == QEvent::Hide;
	}) | rpl::on_next(updateTitleAnimation, info->lifetime());
	PowerSaving::Changes() | rpl::on_next(updateTitleAnimation, info->lifetime());
	QObject::connect(qApp, &QGuiApplication::applicationStateChanged, info, updateTitleAnimation);
	const auto updateArtistButtonFor = [=](const Track &track) {
		const auto textWidth = metadataWidth();
		const auto font = QFontMetrics(artistStyle.musicFont());
		const auto artistWidth = font.horizontalAdvance(track.artist);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			artistButton->setGeometry(ViewRect(compactTrackLayout(false, artistWidth).artist));
		} else
#endif
		{
			artistButton->setGeometry(
				textLeft(),
				titleTop() + titleStyle.lineHeight() + s(kSpace2),
				std::min(textWidth, artistWidth),
				artistStyle.lineHeight());
		}
		const auto hasArtist = !track.artist.trimmed().isEmpty();
		artistButton->setDisabled(!hasArtist);
		artistButton->setPointerCursor(hasArtist);
		artistButton->update();
		updateTitleAnimationFor(&track);
	};
	info->widthValue(
	) | rpl::on_next([=] { updateArtistButtonFor(PlayingTrack()); }, artistButton->lifetime());
	artistButton->setClickedCallback([=] {
		const auto artist = PlayingTrack().artist.trimmed();
		const auto hasArtist = !artist.isEmpty();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto search = sidebar
			? RustPlayerView::mokagram_compact_action(
				RustPlayerView::CompactCommand::Artist, { .hasArtist = hasArtist })
					== RustPlayerView::CompactAction::FindArtist
			: hasArtist;
#else
		const auto search = hasArtist;
#endif
		if (!search) {
			return;
		}
		QueueState().telegramSearch = false;
		QueueState().tab = 0;
		if (!sidebar) {
			closePlayer();
		}
		ShowMusicBox(controller, artist);
	});

	const auto heart = Ui::CreateChild<RoundGlyph>(info, Glyph::Add, actionSize());
	const auto more = Ui::CreateChild<RoundGlyph>(info, Glyph::More, actionSize());
	const auto block = Ui::CreateChild<RoundGlyph>(info, Glyph::Block, actionSize());
	more->setToolTip(QString::fromUtf8(Mokagram::Lang::Tr("Больше такого")));
	block->setToolTip(QString::fromUtf8(Mokagram::Lang::Tr("Не нравится автор")));
	more->setClickedCallback([=] { MoreLikeThis(); });
	block->setClickedCallback([=] { DislikeArtist(); });

	// Use the fullscreen player's playback controls and seek rendering.
	const auto colors = content->lifetime().make_state<PlaybackBarColors>(
		MakePlaybackBarColors({}, true));
	const auto controls = content->add(
		object_ptr<Ui::RpWidget>(content),
		QMargins(pad, s(kSpace8), pad, 0));
	controls->resize(controls->width(), s(52));
	const auto shuffle = Ui::CreateChild<RoundGlyph>(controls, Glyph::Shuffle, s(44));
	const auto previous = Ui::CreateChild<RoundGlyph>(controls, Glyph::Previous, s(52));
	const auto play = Ui::CreateChild<RoundGlyph>(controls, Glyph::Play, s(52));
	const auto next = Ui::CreateChild<RoundGlyph>(controls, Glyph::Next, s(52));
	const auto repeat = Ui::CreateChild<RoundGlyph>(controls, Glyph::Repeat, s(44));
	const auto buttons = std::array{ shuffle, previous, play, next, repeat };
	for (const auto button : buttons) {
		button->setPlaybackColors(*colors);
	}
	previous->setToolTip(QString::fromUtf8(Mokagram::Lang::Tr("Предыдущий")));
	play->setToolTip(QString::fromUtf8(Mokagram::Lang::Tr("Пауза / играть")));
	next->setToolTip(QString::fromUtf8(Mokagram::Lang::Tr("Следующий")));
	shuffle->setToolTip(QString::fromUtf8(Mokagram::Lang::Tr("Перемешать")));
	repeat->setToolTip(QString::fromUtf8(Mokagram::Lang::Tr("Повтор")));
	controls->widthValue(
	) | rpl::on_next([=](int width) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			const RustPlayerView::Size sizes[] = {
				ViewSize(shuffle->size()), ViewSize(previous->size()), ViewSize(play->size()),
				ViewSize(next->size()), ViewSize(repeat->size()),
			};
			RustPlayerView::Point positions[5] = {};
			RustPlayerView::mokagram_compact_transport({ width, controls->height() },
				s(54), sizes, positions);
			for (auto i = 0; i != int(buttons.size()); ++i) {
				buttons[i]->move(ViewPoint(positions[i]));
			}
			return;
		}
#endif
		const auto spacing = std::min(s(54), width / 5);
		for (auto i = 0; i != int(buttons.size()); ++i) {
			const auto button = buttons[i];
			button->move(
				width / 2 + (i - 2) * spacing - button->width() / 2,
				(controls->height() - button->height()) / 2);
		}
	}, controls->lifetime());

	const auto times = content->add(
		object_ptr<Ui::RpWidget>(content),
		QMargins(pad, 0, pad, s(kSpace8)));
	times->resize(times->width(), s(28));
	const auto seek = Ui::CreateChild<SeekBar>(times, colors);
	seek->setThin(true);
	seek->setExpressive(true, false);
	const auto position = std::make_shared<std::pair<QString, QString>>();
	times->paintOn([=](QPainter &p) {
		p.setFont(PlayerStyle::kTimeLabel.musicFont());
		p.setPen(colors->onSurface);
		DrawMusicLabel(times, p, times->rect(), Qt::AlignLeft | Qt::AlignVCenter, position->first);
		DrawMusicLabel(times, p, times->rect(), Qt::AlignRight | Qt::AlignVCenter, position->second);
	});
	const auto layoutSeek = [=] {
		const auto metrics = QFontMetrics(PlayerStyle::kTimeLabel.musicFont());
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			auto layout = RustPlayerView::Rect{};
			RustPlayerView::mokagram_compact_seek(ViewSize(times->size()),
				metrics.horizontalAdvance(position->first),
				metrics.horizontalAdvance(position->second), s(kSpace4), layout);
			seek->setGeometry(ViewRect(layout));
			return;
		}
#endif
		const auto left = metrics.horizontalAdvance(position->first) + s(kSpace4);
		const auto right = metrics.horizontalAdvance(position->second) + s(kSpace4);
		seek->setGeometry(left, 0,
			std::max(times->width() - left - right, 0), times->height());
	};
	times->widthValue() | rpl::on_next(layoutSeek, times->lifetime());
	const auto timer = new QTimer(seek);
	timer->setInterval(kSeekFrameInterval);
	QObject::connect(timer, &QTimer::timeout, seek, [=] {
		seek->advanceWave(kSeekFrameInterval / 1000.);
	});
	seek->waveAnimationChanges() | rpl::on_next([=](bool animated) {
		if (animated) {
			timer->start();
		} else {
			timer->stop();
		}
	}, seek->lifetime());
	shuffle->setClickedCallback([=] {
		auto &settings = Core::App().settings();
		settings.setPlayerOrderMode(
			settings.playerOrderMode() == Media::OrderMode::Shuffle
				? Media::OrderMode::Default
				: Media::OrderMode::Shuffle);
		Core::App().saveSettingsDelayed();
	});
	repeat->setClickedCallback([=] {
		CycleMusicRepeat(sidebar);
	});
	Core::App().settings().playerOrderModeValue(
	) | rpl::on_next([=] { shuffle->update(); }, shuffle->lifetime());
	Core::App().settings().playerRepeatModeValue(
	) | rpl::on_next([=] { repeat->update(); }, repeat->lifetime());

	const auto share = Ui::CreateChild<Ui::AbstractButton>(info);
	share->resize(actionSize(), actionSize());
	share->setPointerCursor(true);
	const auto shareHint = QString::fromUtf8(Mokagram::Lang::Tr("Переслать"));
	share->setToolTip(shareHint);
	share->setAccessibleName(shareHint);
	share->paintOn([=](QPainter &p) {
		auto hq = PainterHighQualityEnabler(p);
		if (share->isOver() || share->isDown()) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (sidebar) {
				PaintViewSolid(p, share->rect(), st::windowBgOver->c, share->height() / 2., true);
			} else
#endif
			{
				p.setPen(Qt::NoPen);
				p.setBrush(st::windowBgOver);
				p.drawEllipse(share->rect());
			}
		}
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			PaintCompactStyleIcon(p, share->rect(), st::menuIconForward);
			return;
		}
#endif
		st::menuIconForward.paintInCenter(p, share->rect());
	});
	const auto layoutActions = [=] {
		const auto own = OwnsTrack(instance->current(AudioMsgId::Type::Song));
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		if (sidebar) {
			const auto layout = compactTrackLayout(own);
			block->setGeometry(ViewRect(layout.actions[0]));
			more->setGeometry(ViewRect(layout.actions[1]));
			heart->setGeometry(ViewRect(layout.actions[2]));
			share->setGeometry(ViewRect(layout.actions[3]));
			return;
		}
#endif
		const auto left = textLeft();
		const auto top = actionTop();
		const auto side = actionSize();
		block->setGeometry(left, top, side, side);
		more->setGeometry(left + side, top, side, side);
		heart->setGeometry(left + (own ? 2 : 0) * side, top, side, side);
		share->setGeometry(left + (own ? 3 : 1) * side, top, side, side);
	};
	info->widthValue(
	) | rpl::on_next(layoutActions, share->lifetime());
	share->setClickedCallback([=] {
		const auto track = PlayingTrack();
		const auto hasTrack = !track.id.isEmpty();
		const auto canForward = hasTrack && CanForwardTrack(track);
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto forward = sidebar
			? RustPlayerView::mokagram_compact_action(
				RustPlayerView::CompactCommand::Share, {
					.hasTrack = hasTrack, .canForward = canForward,
				}) == RustPlayerView::CompactAction::Share
			: canForward;
#else
		const auto forward = canForward;
#endif
		if (forward) {
			ForwardTrack(controller, track);
		}
	});

	const auto step = [=](int delta) {
		StepMusicTransport(instance, delta, sidebar);
	};
	heart->setClickedCallback([=] {
		const auto track = PlayingTrack();
		const auto hasTrack = !track.id.isEmpty();
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		const auto allowFavorite = sidebar
			? RustPlayerView::mokagram_compact_action(
				RustPlayerView::CompactCommand::Favorite, { .hasTrack = hasTrack })
					== RustPlayerView::CompactAction::Favorite
			: hasTrack;
#else
		const auto allowFavorite = hasTrack;
#endif
		if (allowFavorite) {
			const auto liked = !IsLiked(track.id);
			if (ToggleTrackLike(track, controller, heart)) {
				heart->animateLike(liked);
			}
		}
	});
	previous->setClickedCallback([=] { step(-1); });
	next->setClickedCallback([=] { step(1); });
	play->setClickedCallback([=] {
		instance->playPause(AudioMsgId::Type::Song);
	});
	seek->sought(
	) | rpl::on_next([=](float64 progress) {
		instance->startSeeking(AudioMsgId::Type::Song);
		instance->finishSeeking(AudioMsgId::Type::Song, progress);
	}, seek->lifetime());

	struct State {
		AudioMsgId current;
		std::shared_ptr<Data::DocumentMedia> media;
		rpl::lifetime downloadLifetime;
		qint64 coverKey = 0;
		std::optional<std::pair<int64, int64>> seconds;
	};
	const auto playback = content->lifetime().make_state<State>();
	const auto refreshCover = [=](const AudioMsgId &current, bool trackChanged) {
		const auto coverKey = CoverForPlayback(current).cacheKey();
		if (trackChanged || playback->coverKey != coverKey) {
			playback->coverKey = coverKey;
			if (!fade->last.isNull()
				&& !PowerSaving::On(PowerSaving::kAnimations)) {
				fade->was = fade->last;
				fade->animation.start(
					[=] { info->update(); },
					0.,
					1.,
					kCoverFadeDuration,
					anim::easeOutCubic);
			}
			fade->last = renderInfo();
			info->update();
		}
	};
	const auto refreshMetadata = [=] {
		const auto current = instance->current(AudioMsgId::Type::Song);
		const auto trackChanged = playback->current != current;
		if (trackChanged) {
			fade->titleStarted = crl::now();
			playback->current = current;
			playback->downloadLifetime.destroy();
			playback->media = nullptr;
			const auto document = current.audio();
			if (document && !OwnsTrack(current)) {
				playback->media = document->createMediaView();
				document->session().downloaderTaskFinished(
				) | rpl::on_next([=] {
					refreshCover(playback->current, false);
				}, playback->downloadLifetime);
				playback->media->thumbnailWanted(current.contextId());
			}
		}
		refreshCover(current, trackChanged);
		const auto own = OwnsTrack(current);
		const auto track = PlayingTrack();
		updateArtistButtonFor(track);
		layoutActions();
		if (sidebar && info->toolTip() != track.title) {
			info->setToolTip(track.title);
		}
		share->setVisible(!track.id.isEmpty());
		share->setDisabled(!CanForwardTrack(track));
		heart->setVisible(!track.id.isEmpty());
		more->setVisible(own);
		block->setVisible(own);
		heart->setLiked(IsLiked(track.id));
	};
	const auto refreshPlayback = [=](const Media::Player::TrackState &state) {
		const auto frequency = std::max<int64>(state.frequency, 1);
		const auto seconds = std::pair(state.position / frequency, state.length / frequency);
		const auto labelsChanged = playback->seconds != seconds;
		const auto timing = [&] {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
			if (sidebar) {
				auto view = RustPlayerView::CompactPlayback{};
				RustPlayerView::mokagram_compact_playback(
					state.position, state.length, state.frequency, view);
				return std::tuple(view.progress, int64(view.durationMs),
					labelsChanged
						? std::pair(PlayerTimeLabel(view.position), PlayerTimeLabel(view.length))
						: *position);
			}
#endif
			const auto length = state.length;
			const auto fmt = [](int64 seconds) {
				return u"%1:%2"_q.arg(seconds / 60).arg(seconds % 60, 2, 10, QChar('0'));
			};
			return std::tuple(
				length > 0 ? state.position / float64(length) : 0.,
				length * 1000 / frequency,
				labelsChanged ? std::pair(fmt(seconds.first), fmt(seconds.second)) : *position);
		}();
		const auto &[progress, duration, text] = timing;
		seek->setProgress(progress);
		playback->seconds = seconds;
		if (labelsChanged) {
			*position = text;
			layoutSeek();
			times->update();
		}
		const auto playing = state.state == Media::Player::State::Playing
			|| state.state == Media::Player::State::Starting
			|| state.state == Media::Player::State::Resuming;
		play->setPlaying(playing);
		seek->setExpressive(true, playing);
		seek->setDuration(duration);
	};
	instance->updatedNotifier(
	) | rpl::filter([](const Media::Player::TrackState &state) {
		return state.id.type() == AudioMsgId::Type::Song;
	}) | rpl::on_next([=](const Media::Player::TrackState &state) {
		const auto current = instance->current(AudioMsgId::Type::Song);
		if (current != state.id) {
			return;
		}
		if (playback->current != current) {
			refreshMetadata();
		}
		refreshPlayback(state);
	}, content->lifetime());
	instance->tracksFinished(
	) | rpl::filter([=](AudioMsgId::Type type) {
		return type == AudioMsgId::Type::Song && !instance->current(type).audio();
	}) | rpl::on_next([=] {
		refreshMetadata();
		refreshPlayback(instance->getState(AudioMsgId::Type::Song));
	}, content->lifetime());
	QueueState().changes.events(
	) | rpl::on_next(refreshMetadata, content->lifetime());
	CoversChanged() | rpl::on_next(refreshMetadata, content->lifetime());
	LikesChanged() | rpl::on_next(refreshMetadata, content->lifetime());
	refreshMetadata();
	refreshPlayback(instance->getState(AudioMsgId::Type::Song));

	// Очередь: живой список, меняется при добавлении, перемещении и смене трека.
	content->add(
		makeCaption(content, "Очередь", st::defaultSubsectionTitle),
		QMargins(inset, s(kSpace8), inset, s(kSpace8)));
	const auto queueList = sidebar
		? content->add(object_ptr<CompactQueueList>(content),
			QMargins(s(kSpace8), 0, s(kSpace4), 0))
		: content->add(object_ptr<Ui::VerticalLayout>(content));
	const auto empty = content->add(
		makeCaption(content,
			"Очередь пуста. Найдите музыку и выберите «Играть следующим» или «В конец очереди» в меню трека.",
			st::boxLabel),
		QMargins(inset, s(kSpace4), inset, s(kSpace8)));
	const auto syncQueue = [=] {
		const auto &tracks = QueueState().tracks;
		empty->setVisible(tracks.empty());
		if (SyncQueueRows(controller, queueList, tracks, RowMode::Queue, 0, 1, {})) {
			auto previous = static_cast<QWidget*>(queueList);
			for (auto i = 0; i != queueList->count(); ++i) {
				const auto row = static_cast<Row*>(queueList->widgetAt(i).get());
				QWidget::setTabOrder(previous, row);
				const auto last = row->lastQueueFocusWidget();
				if (last != row) {
					QWidget::setTabOrder(row, last);
				}
				previous = last;
			}
		}
	};
	syncQueue();
	QueueState().changes.events(
	) | rpl::on_next(syncQueue, content->lifetime());
	Ui::AddSkip(content, 10);
}

class PlayerSection final : public Window::SectionWidget {
public:
	PlayerSection(
		QWidget *parent,
		not_null<Window::SessionController*> controller,
		const BuildPlayerPage &build,
			bool compact)
	: Window::SectionWidget(parent, controller)
	, _header(Ui::CreateChild<Ui::VerticalLayout>(this))
	, _scroll(Ui::CreateChild<Ui::ScrollArea>(this, st::defaultScrollArea))
	, _content(_scroll->setOwnedWidget(
		object_ptr<Ui::VerticalLayout>(_scroll))) {
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		setProperty(kRustPlayerViewProperty, true);
		if (compact) {
			_scroll->setBehavior(&CompactScrollBehavior());
		}
#endif
		build(_header, _content, [this] {
			_closeRequests.fire({});
		});
	}

	bool showInternal(
			not_null<Window::SectionMemento*>,
			const Window::SectionShow &) override {
		return false;
	}

	rpl::producer<> removeRequests() const override {
		return _closeRequests.events();
	}

	QRect floatPlayerAvailableRect() override {
		return QRect(mapToGlobal(QPoint()), size());
	}

	bool floatPlayerHandleWheelEvent(QEvent *) override {
		return false;
	}

protected:
	void doSetInnerFocus() override {
		_content->setFocus();
	}

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
	bool focusNextPrevChild(bool next) override {
		if (!UsesRustCompactPlayerView(_content)) {
			return Window::SectionWidget::focusNextPrevChild(next);
		}
		const auto focused = QApplication::focusWidget();
		auto widgets = std::vector<QWidget*>();
		auto eligible = std::vector<std::uint8_t>();
		auto current = std::optional<std::size_t>();
		// Follow the native chain across the panel boundary to preserve tab traversal
		// between the player, chat, and other columns.
		for (auto widget = nextInFocusChain(); widget != this; widget = widget->nextInFocusChain()) {
			if (widget == focused) {
				current = widgets.size();
			}
			widgets.push_back(widget);
			eligible.push_back(widget->window() == window()
				&& (widget->focusPolicy() & Qt::TabFocus) != 0
				&& !widget->focusProxy() && widget->isVisible() && widget->isEnabled());
		}
		const auto target = RustPlayerView::mokagram_player_view_focus(
			eligible.data(), eligible.size(), current.value_or(eligible.size()), next);
		if (target >= widgets.size() || widgets[target] == focused) {
			return Window::SectionWidget::focusNextPrevChild(next);
		}
		widgets[target]->setFocus(next ? Qt::TabFocusReason : Qt::BacktabFocusReason);
		return true;
	}
#endif

	void paintEvent(QPaintEvent *event) override {
		QPainter(this).fillRect(event->rect(), st::boxBg);
	}

	void resizeEvent(QResizeEvent *) override {
		_header->resizeToWidth(width());
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW
		auto scroll = RustPlayerView::Rect{};
		RustPlayerView::mokagram_compact_scroll(ViewSize(size()), _header->height(), scroll);
		_scroll->setGeometry(ViewRect(scroll));
#else
		const auto top = _header->height();
		_scroll->setGeometry(0, top, width(), std::max(height() - top, 0));
#endif
		_content->resizeToWidth(_scroll->width());
	}

private:
	const not_null<Ui::VerticalLayout*> _header;
	const not_null<Ui::ScrollArea*> _scroll;
	const not_null<Ui::VerticalLayout*> _content;
	rpl::event_stream<> _closeRequests;
};

class PlayerSectionMemento final : public Window::SectionMemento {
public:
	explicit PlayerSectionMemento(BuildPlayerPage build, bool compact = false)
	: _build(std::move(build))
	, _compact(compact) {
	}

	object_ptr<Window::SectionWidget> createWidget(
			QWidget *parent,
			not_null<Window::SessionController*> controller,
			Window::Column column,
			const QRect &geometry) override {
		if (column != Window::Column::Third) {
			return nullptr;
		}
		auto result = object_ptr<PlayerSection>(parent, controller, _build, _compact);
		result->setGeometry(geometry);
		return result;
	}
private:
	BuildPlayerPage _build;
	bool _compact;
};

} // namespace

void ShowPlayerBox(not_null<Window::SessionController*> controller) {
	BindController(controller);
	auto page = std::make_shared<PlayerSectionMemento>([=](
			not_null<Ui::VerticalLayout*> header,
			not_null<Ui::VerticalLayout*> content,
			Fn<void()> close) {
		BuildCompactPlayer(controller, header, content, std::move(close), true);
	}, true);
	if (controller->content()->showMusicSection(std::move(page))) {
		return;
	}
	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		Mokagram::Plugins::RoundedWindow(box);
		const auto content = box->verticalLayout();
		BuildCompactPlayer(controller, content, content, [=] {
			box->closeBox();
		}, false);
	}));
}

void DebugPlay(int index) {
	PlayFromResults(index);
}

void DebugPlayYouTube(
		not_null<Window::SessionController*> controller,
		const QString &videoId) {
	if (videoId.isEmpty()) {
		return;
	}
	BindController(controller);
	PlayAll({ Track{
		.id = u"yt:"_q + videoId,
		.title = u"YouTube Music"_q,
		.artist = u"Debug"_q,
		.videoId = videoId,
		.durationMs = 0,
		.unavailable = true,
	} });
}

void DebugLike(int index) {
	const auto &queue = QueueState();
	if (index >= 0 && index < int(queue.results.size())) {
		SetLiked(queue.results[index], !IsLiked(queue.results[index].id));
	}
}

void DebugTab(int tab) {
	QueueState().tab = tab;
	if (const auto controller = QueueState().controller.get()) {
		ShowMusicBox(controller);
	}
}

void DebugSaveTrack(int index) {
	const auto &queue = QueueState();
	if (index >= 0 && index < int(queue.tracks.size())) {
		SaveToDisk(queue.tracks[index]);
	}
}

namespace {

bool AddRecentlyPlayed(
		not_null<Ui::VerticalLayout*> list,
		not_null<Window::SessionController*> controller) {
	const auto margin = style::ConvertScale(16);
	auto count = 0;
	for (const auto &item : RecentItems()) {
		if (item.isAlbum || !CanPlayTrack(item.track)) {
			continue;
		}
		if (!count) {
			list->add(object_ptr<Ui::FlatLabel>(
				list, PlaylistText("Недавно слушал"), st::boxTitle),
				QMargins(margin, 0, margin, style::ConvertScale(4)));
		}
		list->add(object_ptr<Row>(
			list, controller, item.track, count, RowMode::QueueHistory));
		if (++count == 3) {
			break;
		}
	}
	return count != 0;
}

void ShowMusicBoxWith(
		not_null<Window::SessionController*> controller,
		const QString &initialQuery,
		bool albumsMode,
		const QString &albumsTrackId) {
	BindController(controller);
	if (albumsMode) {
		// Альбомы есть только у SoundCloud.
		QueueState().telegramSearch = false;
		QueueState().tab = 0;
	}
	const auto build = [=](
			not_null<Ui::VerticalLayout*> headerLayout,
			not_null<Ui::VerticalLayout*> content,
			Fn<void()> closePage,
			Ui::GenericBox *box) {
		const auto sidebar = !box;
		const auto scale = [](int value) { return style::ConvertScale(value); };
		const auto side = scale(16);

		// Шапка: закрыть слева, название по центру.
		const auto header = headerLayout->add(
			object_ptr<Ui::RpWidget>(headerLayout),
			QMargins(10, 10, 10, 0));
		header->resize(header->width(), 40);
		const auto close = Mokagram::Plugins::MakeHeaderButton(
			header,
			true,
			closePage);
		const auto title = Ui::CreateChild<Ui::FlatLabel>(
			header,
			QString::fromUtf8(Mokagram::Lang::Tr("Музыка")),
			st::boxTitle);
		const auto queueButton = Ui::CreateChild<Ui::RoundButton>(
			header,
			rpl::single(QString::fromUtf8(Mokagram::Lang::Tr("Очередь"))),
			st::defaultLightButton);
		queueButton->setClickedCallback([=] {
			if (!sidebar) {
				closePage();
			}
			ShowPlayerBox(controller);
		});
		header->widthValue(
		) | rpl::on_next([=](int width) {
			close->move(0, (header->height() - close->height()) / 2);
			title->move(
				(width - title->width()) / 2,
				(header->height() - title->height()) / 2);
			queueButton->move(
				width - queueButton->width(),
				(header->height() - queueButton->height()) / 2);
		}, header->lifetime());

		// The search field and its background share the same bounds.
		static const auto clear = style::owned_color(QColor(0, 0, 0, 0));
		static const auto fieldStyle = [] {
			auto result = st::defaultInputField;
			result.textBg = clear.color();
			result.textBgActive = clear.color();
			const auto pad = std::max(0, (44 - st::defaultInputField.style.font->height) / 2);
			result.textMargins = style::margins(0, pad, 0, pad);
			result.placeholderFgActive = st::windowSubTextFg;
			result.placeholderScale = 0.;
			result.placeholderShift = 0;
			result.placeholderFont = st::normalFont;
			if (Appearance::UseMaterial3()) {
				result.border = 0;
				result.borderActive = 0;
			} else {
				result.border = st::lineWidth;
			}
			result.heightMin = 44;
			return result;
		}();
		const auto searchWrap = content->add(
			object_ptr<Ui::RpWidget>(content),
			QMargins(16, 14, 16, 6));
		searchWrap->resize(searchWrap->width(), 44);
		searchWrap->paintOn([=](QPainter &p) {
			auto hq = PainterHighQualityEnabler(p);
			p.setPen(Qt::NoPen);
			p.setBrush(st::windowBg);
			const auto radius = MusicControlRadius(22);
			p.drawRoundedRect(searchWrap->rect(), radius, radius);
		});
		const auto input = Ui::CreateChild<Ui::InputField>(
			searchWrap,
			fieldStyle,
			rpl::single(QString::fromUtf8(Mokagram::Lang::Tr("Поиск на SoundCloud"))));
		searchWrap->widthValue(
		) | rpl::on_next([=](int width) {
			input->setGeometry(18, 0, width - 36, 44);
		}, searchWrap->lifetime());
		const auto sources = content->add(
			object_ptr<Ui::SlideWrap<SourceSwitch>>(
				content,
				object_ptr<SourceSwitch>(
					content,
					u"SoundCloud"_q,
					PlaylistText("Из чатов")),
				QMargins(side, scale(4), side, scale(4))));
		const auto sourceSwitch = sources->entity();
		sourceSwitch->resize(sourceSwitch->width(), scale(40));
		const auto chooseChatWrap = content->add(
			object_ptr<Ui::SlideWrap<Ui::RoundButton>>(
				content,
				object_ptr<Ui::RoundButton>(
					content,
					rpl::single(PlaylistText("Выбрать чат")),
					st::defaultLightButton),
				QMargins(side, 0, side, scale(4))),
			style::al_justify);
		const auto chooseChat = chooseChatWrap->entity();
		chooseChat->resize(chooseChat->width(), scale(36));
		chooseChatWrap->hide(anim::type::instant);

		const auto kinds = content->add(
			object_ptr<Ui::SlideWrap<SourceSwitch>>(
				content,
				object_ptr<SourceSwitch>(
					content,
					PlaylistText("Треки"),
					PlaylistText("Альбомы")),
				QMargins(side, scale(4), side, scale(4))));
		const auto kindSwitch = kinds->entity();
		kindSwitch->resize(kindSwitch->width(), scale(36));
		kinds->hide(anim::type::instant);
		struct AlbumsState {
			bool active = false;
			std::vector<Album> found;
			std::optional<Album> opened;
			std::vector<Track> openedTracks;
			QString lastQuery;
			QString trackId;
			int generation = 0;
		};
		const auto albums = content->lifetime().make_state<AlbumsState>();
		albums->active = albumsMode;
		albums->trackId = albumsTrackId;
		kindSwitch->setChats(albumsMode);
		kindSwitch->finishAnimating();

		// Вкладки: поиск, лайкнутые, подборка.
		const auto tabsWrap = content->add(
			object_ptr<Ui::SlideWrap<Ui::RpWidget>>(
				content,
				object_ptr<Ui::RpWidget>(content),
				QMargins(side, scale(4), side, scale(6))));
		const auto tabs = tabsWrap->entity();
		tabs->resize(tabs->width(), scale(36));
		// Дорожка и плашка как у переключателей выше: плашка едет к выбранной
		// вкладке и слегка вытягивается на ходу.
		struct TabsSlide {
			Ui::Animations::Simple animation;
			int index = 0;
			int from = 0;
		};
		const auto slide = content->lifetime().make_state<TabsSlide>();
		tabs->paintRequest(
		) | rpl::on_next([=](QRect) {
			auto p = QPainter(tabs);
			auto hq = PainterHighQualityEnabler(p);
			PaintMusicTabTrack(p, tabs->rect(), st::windowBgOver->c, tabs->height() / 2.);
			const auto margin = 4;
			const auto part = (tabs->width() - 2 * margin) / 3.;
			const auto at = slide->animation.value(slide->index);
			const auto distance = std::abs(slide->index - slide->from);
			const auto progress = distance
				? std::clamp(std::abs(at - slide->from) / distance, 0., 1.)
				: 1.;
			const auto moving = part * 0.18 * (1. - std::abs(2. * progress - 1.));
			const auto selected = QRectF(
				margin + part * at - moving / 2,
				margin,
				part + moving,
				tabs->height() - 2 * margin);
			PaintMusicTabSelection(p, selected, st::windowActiveTextFg->c);
		}, tabs->lifetime());
		const auto tabSearch = Ui::CreateChild<TabPill>(tabs, QString::fromUtf8(Mokagram::Lang::Tr("Поиск")));
		const auto tabLiked = Ui::CreateChild<TabPill>(tabs, QString::fromUtf8(Mokagram::Lang::Tr("Лайкнутые")));
		const auto tabForYou = Ui::CreateChild<TabPill>(tabs, QString::fromUtf8(Mokagram::Lang::Tr("Для вас")));
		tabs->widthValue(
		) | rpl::on_next([=](int width) {
			// Кнопки лежат ровно на сегментах плашки, чтобы подпись была по её центру.
			const auto part = (width - 8) / 3.;
			const auto at = [&](int i) { return 4 + int(base::SafeRound(part * i)); };
			tabSearch->setGeometry(
				at(0),
				0,
				at(1) - at(0),
				tabs->height());
			tabLiked->setGeometry(at(1), 0, at(2) - at(1), tabs->height());
			tabForYou->setGeometry(at(2), 0, at(3) - at(2), tabs->height());
		}, tabs->lifetime());

		const auto list = content->add(object_ptr<Ui::VerticalLayout>(content));
		Ui::AddSkip(content, 10);

		// Смена раздела: старое содержимое гаснет и уезжает в сторону,
		// новое проявляется и въезжает с другой стороны.
		struct Transition {
			Ui::Animations::Simple animation;
			QPixmap was;
			QPixmap now;
			int top = 0;
			int direction = 0;
			bool changing = false;
		};
		const auto transition = content->lifetime().make_state<Transition>();
		const auto overlay = Ui::CreateChild<Ui::RpWidget>(content);
		overlay->hide();
		const auto transitionRect = [=] {
			const auto bottom = list->y() + list->height();
			return QRect(
				0,
				transition->top,
				content->width(),
				std::max(bottom - transition->top, 1));
		};
		const auto tabsRect = [=] {
			return tabsWrap->isHidden()
				? QRect()
				: QRect(tabs->mapTo(content, QPoint()), tabs->size());
		};
		const auto grabNow = [=] {
			overlay->hide();
			const auto rect = transitionRect();
			transition->now = Ui::GrabWidget(content, rect);
			overlay->setGeometry(rect);
			// Вкладки живут поверх перехода, чтобы плашка ехала по-настоящему.
			overlay->setMask(QRegion(overlay->rect()).subtracted(
				QRegion(tabsRect().translated(-rect.topLeft()))));
			overlay->show();
			overlay->raise();
		};
		overlay->paintRequest(
		) | rpl::on_next([=] {
			auto p = QPainter(overlay);
			const auto progress = transition->animation.value(1.);
			const auto shift = 28. * transition->direction;
			p.fillRect(overlay->rect(), st::boxBg);
			p.setOpacity(1. - progress);
			p.drawPixmap(int(base::SafeRound(-shift * progress)), 0, transition->was);
			p.setOpacity(progress);
			p.drawPixmap(int(base::SafeRound(shift * (1. - progress))), 0, transition->now);
		}, overlay->lifetime());
		const auto animateChange = [=](int top, int direction, Fn<void()> change) {
			if (sidebar || transition->changing) {
				change();
				return;
			}
			overlay->hide();
			transition->top = top;
			auto was = Ui::GrabWidget(content, transitionRect());
			// Старые вкладки в снимке не нужны: они остаются живыми.
			{
				auto p = QPainter(&was);
				p.fillRect(
					tabsRect().translated(0, -top),
					st::boxBg);
			}
			transition->changing = true;
			change();
			transition->changing = false;
			transition->was = std::move(was);
			transition->direction = direction;
			grabNow();
			transition->animation.start([=] {
				overlay->update();
				if (!transition->animation.animating()) {
					overlay->hide();
					transition->was = transition->now = QPixmap();
				}
			}, 0., 1., kSwitchDuration, anim::easeOutCubic);
		};
		// Если список обновился прямо во время перехода, подменяем новый кадр.
		const auto refreshTransition = [=] {
			if (!transition->changing && transition->animation.animating()) {
				grabNow();
			}
		};
		const auto statusText = std::make_shared<QString>();
		const auto statusLoading = std::make_shared<bool>(false);
		const auto statusSticker = std::make_shared<bool>(false);
		const auto refreshForYou = std::make_shared<Fn<void()>>();
		struct SearchState {
			std::unique_ptr<ChatMusicSearch> chats;
			std::unique_ptr<ChatMusicSearch> extraChat;
			bool showQueries = false;
			bool showKinds = false;
			int generation = 0;
		};
		const auto searchState = content->lifetime().make_state<SearchState>();
		const auto runSearch = content->lifetime().make_state<Fn<void()>>();
		const auto typingTimer = content->lifetime().make_state<base::Timer>();

		const auto hintStickerMenu = content->lifetime().make_state<HintStickerMenu>();
		const auto showHintMenu = [=](QPoint global) {
			const auto outer = box
				? box->getDelegate()->outerContainer().data()
				: static_cast<QWidget*>(controller->content().get());
			if (outer) {
				hintStickerMenu->show(
					content, outer, controller, global, kSearchHintStickerKey);
			}
		};

		// Список: сверху строка действий (для подборки) и пояснение, дальше треки.
		const auto openAlbum = std::make_shared<Fn<void(Album)>>();
		const auto closeAlbum = std::make_shared<Fn<void()>>();
		const Fn<void()> fill = [=] {
			list->clear();
			const auto &queue = QueueState();
			const auto showKinds = queue.tab == 0 && !queue.telegramSearch
				&& (searchState->showKinds || albums->opened.has_value());
			kinds->toggle(showKinds, anim::type::instant);
			const auto albumsShown = albums->active
				&& queue.tab == 0
				&& !queue.telegramSearch;
			const auto album = (albumsShown && albums->opened)
				? std::make_shared<Album>(*albums->opened)
				: nullptr;
			auto albumTracks = std::shared_ptr<std::vector<Track>>();
			if (album) {
				albumTracks = std::make_shared<std::vector<Track>>();
				std::ranges::copy_if(
					albums->openedTracks,
					std::back_inserter(*albumTracks),
					CanPlayTrack);
				list->add(
					object_ptr<AlbumBar>(
						list,
						album->title,
						[=] { crl::on_main(content.get(), [=] { (*closeAlbum)(); }); },
						[=] {
							BindController(controller);
							PlayAll(*albumTracks, true, album);
						}),
					QMargins(10, 0, 16, 6));
			}
			if (queue.tab == 1 && !queue.telegramSearch) {
				list->add(
					object_ptr<SoundCloudAccountBar>(
						list,
						[=] {
							ShowSoundCloudLogin(nullptr);
						},
						[=] {
							Mokagram::Music::Account::Logout();
						}),
					QMargins(10, 4, 10, 10));
			}
			if (queue.tab == 2 && !queue.forYou.empty()) {
				list->add(
					object_ptr<PicksBar>(
						list,
						[=] { PlayAll(QueueState().forYou); },
						[=] {
							QueueState().forYou.clear();
							QueueState().results.clear();
							(*refreshForYou)();
						}),
					QMargins(16, 4, 16, 10));
			}
			if (*statusSticker) {
				if (searchState->showQueries && !queue.telegramSearch
					&& input->getLastText().trimmed().isEmpty() && !queue.recentQueries.empty()) {
					list->add(object_ptr<HomeShelfHeader>(
						list, PlaylistText("Недавние запросы")));
					auto suggestions = std::vector<SearchSuggestionRow::Item>();
					for (const auto &query : queue.recentQueries) {
						suggestions.push_back({ query, crl::guard(content.get(), [=] {
							input->setText(query);
							input->setFocusFast();
							(*runSearch)();
						}) });
					}
					list->add(object_ptr<SearchSuggestionRow>(
						list, std::move(suggestions), false),
						QMargins(side, 0, side, scale(12)));
				} else if (queue.telegramSearch || !input->getLastText().trimmed().isEmpty()
					|| !AddRecentlyPlayed(list, controller)) {
					list->add(object_ptr<StickerHint>(
						list, &controller->session(), showHintMenu));
				}
			} else if (!statusText->isEmpty() && *statusLoading) {
				list->add(object_ptr<LoadingView>(list, *statusText));
			} else if (!statusText->isEmpty()) {
				list->add(
					object_ptr<Ui::FlatLabel>(list, *statusText, st::boxLabel),
					QMargins(24, 8, 24, 8));
			}
			if (albumsShown && !albums->opened) {
				for (const auto &album : albums->found) {
					list->add(object_ptr<AlbumRow>(list, controller, album, [=] {
						crl::on_main(content.get(), [=] { (*openAlbum)(album); });
					}));
				}
			}
			auto albumIndex = 0;
			const auto &results = album ? albums->openedTracks : queue.results;
			for (auto i = 0; i != int(results.size()); ++i) {
				const auto &track = results[i];
				const auto index = (album && CanPlayTrack(track)) ? albumIndex++ : -1;
				list->add(object_ptr<Row>(
					list, controller, track, i, RowMode::Results,
					albumTracks, index, nullptr, QString(), true, album));
			}
			const auto activeChatSearch = queue.selectedChat
				? searchState->extraChat.get()
				: searchState->chats.get();
			if (queue.tab == 0 && queue.telegramSearch
				&& activeChatSearch && activeChatSearch->hasMore()) {
				const auto more = list->add(
					object_ptr<Ui::RoundButton>(
						list,
						rpl::single(QString::fromUtf8(Mokagram::Lang::Tr("Показать ещё"))),
						st::defaultLightButton),
					QMargins(24, 8, 24, 8));
				more->setClickedCallback([=] {
					const auto active = QueueState().selectedChat
						? searchState->extraChat.get()
						: searchState->chats.get();
					if (active) {
						active->searchMore();
					}
					more->setDisabled(true);
				});
			}
			refreshTransition();
		};
		const auto showStatus = [=](const QString &text, bool loading = false, bool sticker = false) {
			*statusText = text;
			*statusLoading = loading;
			*statusSticker = sticker;
			fill();
		};
		RecentChanged() | rpl::on_next([=] {
			if (*statusSticker && !QueueState().telegramSearch) {
				crl::on_main(content.get(), fill);
			}
		}, content->lifetime());
		const auto albumsTop = [=] {
			return tabs->y() + tabs->height();
		};
		*openAlbum = [=](Album album) {
			animateChange(albumsTop(), 1, [=] {
				++albums->generation;
				albums->opened = album;
				albums->openedTracks.clear();
				QueueState().results.clear();
				showStatus(QString::fromUtf8(Mokagram::Lang::Tr("Загружаю альбом…")), true);
			});
			const auto generation = albums->generation;
			AlbumTracks(album.id, crl::guard(content.get(), [=](std::vector<Track> tracks, QString error) {
				if (generation != albums->generation) {
					return;
				}
				for (auto &track : tracks) {
					if (track.artworkUrl.isEmpty()) {
						track.artworkUrl = album.artworkUrl;
					}
				}
				albums->openedTracks = std::move(tracks);
				auto &queue = QueueState();
				if (!albums->active || queue.tab != 0 || queue.telegramSearch) {
					return;
				}
				queue.results = albums->openedTracks;
				showStatus(!error.isEmpty()
					? error
					: albums->openedTracks.empty()
					? QString::fromUtf8(Mokagram::Lang::Tr("В альбоме нет доступных треков"))
					: QString());
			}));
		};
		*closeAlbum = [=] {
			animateChange(albumsTop(), -1, [=] {
				++albums->generation;
				albums->opened.reset();
				albums->openedTracks.clear();
				QueueState().results.clear();
				showStatus(albums->found.empty()
					? QString::fromUtf8(Mokagram::Lang::Tr("Альбомы не найдены"))
					: QString());
			});
		};
		const auto rememberQuery = [](const QString &query) {
			if (!query.isEmpty()) {
				auto &queries = QueueState().recentQueries;
				queries.removeAll(query);
				queries.prepend(query);
				while (queries.size() > 5) {
					queries.removeLast();
				}
			}
		};
		const auto searchAlbums = [=](const QString &query) {
			const auto generation = ++albums->generation;
			albums->lastQuery = query;
			albums->opened.reset();
			albums->openedTracks.clear();
			albums->found.clear();
			QueueState().results.clear();
			showStatus(QString::fromUtf8(Mokagram::Lang::Tr("Ищу альбомы…")), true);
			const auto finish = [=](
					const std::vector<Album> &first,
					const std::vector<Album> &rest,
					const QString &error) {
				if (generation != albums->generation) {
					return;
				}
				auto seen = base::flat_set<QString>();
				albums->found.clear();
				for (const auto list : { &first, &rest }) {
					for (const auto &album : *list) {
						if (seen.emplace(album.id).second) {
							albums->found.push_back(album);
						}
					}
				}
				if (!albums->active
					|| QueueState().tab != 0
					|| QueueState().telegramSearch) {
					return;
				}
				searchState->showKinds = true;
				if (!albums->found.empty()) {
					rememberQuery(query);
				}
				showStatus(!albums->found.empty()
					? QString()
					: !error.isEmpty()
					? error
					: QString::fromUtf8(Mokagram::Lang::Tr("Альбомы не найдены")));
			};
			const auto byQuery = [=](std::vector<Album> first) {
				if (query.isEmpty()) {
					finish(first, {}, QString());
					return;
				}
				SearchAlbums(query, 20, crl::guard(content.get(), [=](std::vector<Album> rest, QString error) {
					finish(first, rest, error);
				}));
			};
			// Альбомы с играющим треком первыми; только для запроса, с которым окно открыли.
			const auto trackId = std::exchange(albums->trackId, QString());
			if (!trackId.isEmpty()) {
				TrackAlbums(trackId, crl::guard(content.get(), byQuery));
			} else {
				byQuery({});
			}
		};
		searchState->chats = std::make_unique<ChatMusicSearch>(
			&controller->session(),
			[=](std::vector<Track> tracks, QString error) {
				auto &queue = QueueState();
				if (!queue.telegramSearch) {
					return;
				}
				queue.searchResults = std::move(tracks);
				if (queue.tab == 0) {
					queue.results = queue.searchResults;
					showStatus(!error.isEmpty()
						? error
						: queue.results.empty()
						? QString::fromUtf8(Mokagram::Lang::Tr("Ничего не найдено"))
						: QString());
				}
			});
		const auto buildForYou = [=] {
			showStatus(QString::fromUtf8(Mokagram::Lang::Tr("Подбираю музыку под ваш вкус…")), true);
			BuildForYou(30, crl::guard(content.get(), [=](std::vector<Track> tracks, QString note) {
				auto &queue = QueueState();
				queue.forYou = std::move(tracks);
				queue.forYouNote = note;
				if (queue.tab == 2) {
					queue.results = queue.forYou;
					showStatus(note);
					fill();
				}
			}));
		};
		*refreshForYou = buildForYou;
		const auto setTab = [=](int tab) {
			auto &queue = QueueState();
			if (queue.telegramSearch) {
				tab = 0;
			}
			queue.tab = tab;
			sources->toggle(tab == 0, anim::type::instant);
			chooseChatWrap->toggle(queue.telegramSearch, anim::type::instant);
			tabsWrap->toggle(!queue.telegramSearch, anim::type::instant);
			if (slide->index != tab) {
				slide->from = slide->index;
				slide->animation.start(
					[=] { tabs->update(); },
					slide->index,
					tab,
					kSwitchDuration,
					anim::easeOutCubic);
				slide->index = tab;
			}
			tabSearch->setActive(tab == 0);
			tabLiked->setActive(tab == 1);
			tabForYou->setActive(tab == 2);
			if (tab == 0 && !queue.telegramSearch && albums->active) {
				queue.results = albums->opened
					? albums->openedTracks
					: std::vector<Track>();
				showStatus(
					QString(),
					false,
					!albums->opened && albums->found.empty());
			} else if (tab == 0) {
				queue.results = queue.searchResults;
				showStatus(QString(), false, queue.searchResults.empty());
			} else if (tab == 1) {
				queue.results = LikedTracks();
				showStatus(queue.results.empty()
					? QString::fromUtf8(Mokagram::Lang::Tr("Пока пусто. Нажмите сердечко у трека, и он появится здесь."))
					: QString());
			} else {
				queue.results = queue.forYou;
				if (queue.forYou.empty()) {
					buildForYou();
				} else {
					showStatus(QString());
				}
			}
			fill();
		};
		const auto switchTab = [=](int tab) {
			const auto was = QueueState().tab;
			if (was == tab) {
				return;
			}
			animateChange(
				searchWrap->y() + searchWrap->height(),
				(tab > was) ? 1 : -1,
				[=] { setTab(tab); });
		};
		tabSearch->setClickedCallback([=] { switchTab(0); });
		tabLiked->setClickedCallback([=] { switchTab(1); });
		tabForYou->setClickedCallback([=] { switchTab(2); });
		LikesChanged(
		) | rpl::filter([=] {
			return QueueState().tab == 1;
		}) | rpl::on_next([=] {
			auto &queue = QueueState();
			queue.results = LikedTracks();
			showStatus(queue.results.empty()
				? QString::fromUtf8(Mokagram::Lang::Tr("Пока пусто. Нажмите сердечко у трека, и он появится здесь."))
				: QString());
			fill();
		}, content->lifetime());

		const auto search = [=] {
			typingTimer->cancel();
			const auto query = input->getLastText().trimmed();
			auto &queue = QueueState();
			if (albums->active && !queue.telegramSearch) {
				if (query.isEmpty() && albums->trackId.isEmpty()) {
					return;
				}
				if (queue.tab != 0) {
					switchTab(0);
				}
				searchAlbums(query);
				return;
			}
			if (query.isEmpty() && !queue.telegramSearch) {
				return;
			}
			if (queue.tab != 0) {
				switchTab(0);
			}
			const auto generation = ++searchState->generation;
			searchState->chats->cancel();
			queue.lastQuery = query;
			queue.searchResults.clear();
			queue.results.clear();
			showStatus(QString::fromUtf8(Mokagram::Lang::Tr("Ищу…")), true);
			if (queue.telegramSearch) {
				if (queue.selectedChat) {
					searchState->chats->cancel();
					searchState->extraChat = std::make_unique<ChatMusicSearch>(
						&controller->session(),
						[=](std::vector<Track> tracks, QString error) {
							auto &queue = QueueState();
							if (!queue.telegramSearch || queue.tab != 0) {
								return;
							}
							queue.searchResults = std::move(tracks);
							queue.results = queue.searchResults;
							showStatus(!error.isEmpty()
								? error
								: queue.results.empty()
								? QString::fromUtf8(Mokagram::Lang::Tr("Ничего не найдено"))
								: QString());
						},
						queue.selectedChat);
					searchState->extraChat->search(query);
				} else {
					searchState->chats->search(query);
				}
				return;
			}
			Search(query, 0, crl::guard(content.get(), [=](SearchResult result) {
				if (generation != searchState->generation) {
					return;
				}
				auto &queue = QueueState();
				queue.searchResults = std::move(result.tracks);
				searchState->showKinds = true;
				if (!queue.searchResults.empty()) {
					rememberQuery(query);
				}
				if (queue.tab == 0 && !albums->active && !queue.telegramSearch) {
					queue.results = queue.searchResults;
					showStatus(!result.error.isEmpty()
						? result.error
						: queue.results.empty()
						? QString::fromUtf8(Mokagram::Lang::Tr("Ничего не найдено"))
						: QString());
				}
			}));
		};
		*runSearch = search;
		chooseChat->setClickedCallback([=] {
			ShowMusicSourceBox(
				controller,
				[=, guard = QPointer<Ui::VerticalLayout>(content.get())](not_null<Data::Thread*> thread) {
					if (!guard) {
						return true;
					}
					QueueState().selectedChat = thread->owningHistory()->peer->id;
					const auto peer = controller->session().data().peer(QueueState().selectedChat);
					chooseChat->setText(rpl::single(
						QString::fromUtf8(Mokagram::Lang::Tr("Чат: %1"))
						.arg(peer->name())));
					if (*runSearch) {
						(*runSearch)();
					}
					return true;
				});
		});
		const auto updateSource = [=] {
			const auto chats = QueueState().telegramSearch;
			sourceSwitch->setChats(chats);
			if (QueueState().selectedChat) {
				if (const auto peer = controller->session().data().peer(QueueState().selectedChat)) {
					chooseChat->setText(rpl::single(
						QString::fromUtf8(Mokagram::Lang::Tr("Чат: %1"))
						.arg(peer->name())));
				}
			}
			input->setPlaceholder(rpl::single(input->getLastText().isEmpty()
				? QString::fromUtf8(Mokagram::Lang::Tr(chats
					? "Поиск музыки в чатах и группах"
					: albums->active
					? "Поиск альбомов на SoundCloud"
					: "Поиск на SoundCloud"))
				: QString()));
		};
		const auto setSource = [=](bool chats) {
			if (QueueState().telegramSearch == chats) {
				return;
			}
			++searchState->generation;
			searchState->chats->cancel();
			if (searchState->extraChat) {
				searchState->extraChat->cancel();
			}
			++albums->generation;
			searchState->showKinds = false;
			QueueState().telegramSearch = chats;
			QueueState().searchResults.clear();
			QueueState().results.clear();
			updateSource();
			setTab(0);
			search();
		};
		sourceSwitch->setChangedCallback([=](bool chats) {
			// Сам переключатель анимируется отдельно, переход идёт под ним.
			animateChange(
				sources->y() + sources->height(),
				chats ? 1 : -1,
				[=] { setSource(chats); });
		});
		kindSwitch->setChangedCallback([=](bool toAlbums) {
			animateChange(
				kinds->y() + kinds->height(),
				toAlbums ? 1 : -1,
				[=] {
					albums->active = toAlbums;
					kindSwitch->setChats(toAlbums);
					updateSource();
					const auto query = input->getLastText().trimmed();
					const auto last = toAlbums
						? albums->lastQuery
						: QueueState().lastQuery;
					if (!query.isEmpty() && query != last) {
						search();
					} else {
						setTab(0);
					}
				});
		});
		// Поиск по мере набора: запускаем после короткой паузы между буквами.
		typingTimer->setCallback([=] {
			if (input->getLastText().trimmed().size() >= 2) {
				search();
			}
		});
		base::install_event_filter(input->rawTextEdit()->viewport(), [=](not_null<QEvent*> e) {
			if (e->type() == QEvent::MouseButtonPress && !QueueState().telegramSearch
				&& input->getLastText().trimmed().isEmpty() && !QueueState().recentQueries.empty()) {
				searchState->showQueries = true;
				setTab(0);
			}
			return base::EventFilterResult::Continue;
		});
		input->changes() | rpl::on_next([=] {
			updateSource();
			auto &queue = QueueState();
			if (!queue.telegramSearch) {
				++searchState->generation;
				++albums->generation;
				searchState->showKinds = false;
				searchState->showQueries = input->getLastText().trimmed().isEmpty();
				if (searchState->showQueries) {
					albums->active = false;
					kindSwitch->setChats(false);
					updateSource();
				}
				queue.searchResults.clear();
				queue.lastQuery.clear();
				albums->lastQuery.clear();
				albums->found.clear();
				albums->opened.reset();
				albums->openedTracks.clear();
				if (queue.tab == 0) {
					queue.results.clear();
					showStatus(QString(), false, searchState->showQueries);
				}
			}
			typingTimer->callOnce(kTypingDelay);
		}, input->lifetime());
		input->submits() | rpl::on_next([=] {
			typingTimer->cancel();
			search();
		}, input->lifetime());
		input->setFocusFast();
		if (!initialQuery.isEmpty() || albumsMode) {
			input->setText(initialQuery);
			setTab(0);
			search();
		} else {
			if (!QueueState().telegramSearch) {
				QueueState().lastQuery.clear();
				QueueState().searchResults.clear();
			} else if (!QueueState().lastQuery.isEmpty()) {
				input->setText(QueueState().lastQuery);
			}
			setTab(QueueState().tab);
			if (QueueState().tab == 0 && QueueState().telegramSearch) {
				search();
			}
		}
		updateSource();
		sourceSwitch->finishAnimating();
	};
	auto page = std::make_shared<PlayerSectionMemento>([=](
			not_null<Ui::VerticalLayout*> header,
			not_null<Ui::VerticalLayout*> content,
			Fn<void()> close) {
		build(header, content, std::move(close), nullptr);
	});
	if (controller->content()->showMusicSection(std::move(page))) {
		return;
	}
	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		Mokagram::Plugins::RoundedWindow(box);
		const auto available = controller->content()->width() - style::ConvertScale(32);
		box->setWidth(std::clamp(available, 1, style::ConvertScale(392)));
		const auto header = box->setPinnedToTopContent(
			object_ptr<Ui::VerticalLayout>(box));
		const auto content = box->verticalLayout();
		build(header, content, [=] { box->closeBox(); }, box);
	}));
}

} // namespace

void ShowMusicBox(
		not_null<Window::SessionController*> controller,
		const QString &initialQuery) {
	ShowMusicBoxWith(controller, initialQuery, false, QString());
}

void ShowAlbumsBox(
		not_null<Window::SessionController*> controller,
		const QString &query,
		const QString &trackId) {
	ShowMusicBoxWith(controller, query, true, trackId);
}


// ---- Мост для панели плеера в баре Omarchy (Quickshell) ----
// Клиент держит локальный сокет $XDG_RUNTIME_DIR/mokagram/ctl.sock. Панель
// подключается, получает построчный JSON (состояние, тексты) и шлёт команды
// строками «play», «seek 12345», «volume 0.5» и т.д. Обложка лежит файлом.
namespace {

struct ShellBridge {
	QLocalServer *server = nullptr;
	std::vector<QLocalSocket*> clients;
	QTimer *timer = nullptr;
	QByteArray lastState;
	QString dir;
	QString coverPath;
	qint64 coverKey = 0;
	int coverSerial = 0;
	QString lyricsId;
	int lyricsProvider = -1;
	QByteArray lyricsLine;
	QByteArray lastLibrary;
	QString commentsId;
	QByteArray lastCommentsLine;
	qint64 sleepAt = 0;
	int libTick = 0;
	rpl::lifetime lifetime;
};

ShellBridge &Bridge() {
	static auto *bridge = new ShellBridge();
	return *bridge;
}

void BridgeSend(const QByteArray &line) {
	auto &b = Bridge();
	for (const auto client : b.clients) {
		client->write(line);
		client->write("\n");
	}
}

[[nodiscard]] QByteArray BridgeJson(const QJsonObject &object) {
	return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

void BridgeSendLyrics(const QString &id, const Lyrics &lyrics) {
	auto lines = QJsonArray();
	for (const auto &line : lyrics.lines) {
		auto row = QJsonArray{ double(line.timeMs), line.text };
		if (line.untilMs) {
			row.push_back(double(line.untilMs));
		}
		lines.push_back(std::move(row));
	}
	auto object = QJsonObject();
	object.insert(u"t"_q, u"lyrics"_q);
	object.insert(u"id"_q, id);
	object.insert(u"found"_q, lyrics.found);
	object.insert(u"synced"_q, lyrics.synced);
	object.insert(u"lines"_q, lines);
	auto &b = Bridge();
	b.lyricsLine = BridgeJson(object);
	BridgeSend(b.lyricsLine);
}

void BridgeWriteCover(const AudioMsgId &current, QJsonObject &state) {
	auto &b = Bridge();
	const auto cover = CoverForPlayback(current);
	if (cover.isNull()) {
		state.insert(u"cover"_q, QString());
		return;
	}
	if (cover.cacheKey() != b.coverKey || b.coverPath.isEmpty()) {
		const auto old = b.coverPath;
		b.coverKey = cover.cacheKey();
		b.coverPath = u"%1/cover-%2.jpg"_q.arg(b.dir).arg(++b.coverSerial);
		cover.save(b.coverPath, "JPG", 92);
		if (!old.isEmpty()) {
			QFile::remove(old);
		}
	}
	state.insert(u"cover"_q, b.coverPath);
}

void BridgePush(bool force = false) {
	auto &b = Bridge();
	// При выходе плеер телеги уничтожается раньше, чем гаснет таймер моста.
	if (b.clients.empty() || Core::Quitting()) {
		return;
	}
	const auto instance = Media::Player::instance();
	const auto type = AudioMsgId::Type::Song;
	const auto current = instance->current(type);
	const auto st = instance->getState(type);
	auto state = QJsonObject();
	state.insert(u"t"_q, u"state"_q);
	const auto &settings = Core::App().settings();
	state.insert(u"volume"_q, settings.songVolume());
	state.insert(u"shuffle"_q, settings.playerOrderMode() == Media::OrderMode::Shuffle);
	state.insert(u"repeat"_q, settings.playerRepeatMode() == Media::RepeatMode::One
		? u"one"_q
		: settings.playerRepeatMode() == Media::RepeatMode::All
		? u"all"_q
		: u"none"_q);
	if (!current.audio()) {
		state.insert(u"has"_q, false);
	} else {
		const auto track = PlayingTrack();
		const auto frequency = std::max<int64>(st.frequency, 1);
		const auto playing = (st.state == Media::Player::State::Playing)
			|| (st.state == Media::Player::State::Starting)
			|| (st.state == Media::Player::State::Resuming);
		const auto &queue = QueueState();
		const auto owns = OwnsTrack(current);
		state.insert(u"has"_q, true);
		state.insert(u"id"_q, track.id);
		state.insert(u"title"_q, track.title);
		state.insert(u"artist"_q, track.artist);
		state.insert(u"source"_q, IsTelegramTrack(track)
			? u"telegram"_q
			: u"soundcloud"_q);
		state.insert(u"playing"_q, playing);
		state.insert(u"posMs"_q, double(st.position * 1000 / frequency));
		state.insert(u"lenMs"_q, double(st.length > 0
			? st.length * 1000 / frequency
			: track.durationMs));
		state.insert(u"liked"_q, owns && IsLiked(track.id));
		state.insert(u"canLike"_q, owns);
		state.insert(u"canNext"_q, owns ? NextAvailable() : true);
		state.insert(u"canPrev"_q, owns ? PreviousAvailable() : true);
		state.insert(u"speed"_q, settings.audioPlaybackSpeed(true));
		state.insert(u"speedOk"_q, current.changeablePlaybackSpeed());
		state.insert(u"link"_q, !track.permalink.isEmpty());
		state.insert(u"sleepLeft"_q, b.sleepAt > 0
			? double(std::max<qint64>(0, (b.sleepAt - crl::now()) / 1000))
			: 0.);
		const auto &together = TogetherState();
		state.insert(u"together"_q, !together.code.isEmpty());
		state.insert(u"togetherHost"_q, together.host);
		state.insert(u"listeners"_q, together.listeners);
		const auto accent = CurrentCoverAccent();
		state.insert(u"accent"_q, accent.isValid() ? accent.name() : QString());
		BridgeWriteCover(current, state);
		auto list = QJsonArray();
		if (owns) {
			const auto count = int(queue.tracks.size());
			const auto from = std::max(0, queue.index - 2);
			for (auto i = from; i < std::min(count, from + 40); ++i) {
				auto row = QJsonObject();
				row.insert(u"i"_q, i);
				row.insert(u"title"_q, queue.tracks[i].title);
				row.insert(u"artist"_q, queue.tracks[i].artist);
				row.insert(u"current"_q, i == queue.index);
				list.push_back(row);
			}
		}
		state.insert(u"queue"_q, list);
		const auto changedTrack = b.lyricsId != track.id;
		const auto provider = Settings::Int(u"lyrics.provider"_q);
		if (changedTrack) {
			b.lyricsId = track.id;
			b.lastCommentsLine.clear();
			const auto id = track.id;
			if (!IsTelegramTrack(track)) {
				LoadTrackComments(id, QString(), [=](TrackCommentsPage page) {
					if (Bridge().lyricsId != id) {
						return;
					}
					auto list = QJsonArray();
					for (const auto &c : page.comments) {
						if (c.timestampMs < 0 || c.body.trimmed().isEmpty()) {
							continue;
						}
						list.push_back(QJsonArray{ double(c.timestampMs), c.author, c.body });
					}
					auto object = QJsonObject();
					object.insert(u"t"_q, u"comments"_q);
					object.insert(u"id"_q, id);
					object.insert(u"list"_q, list);
					Bridge().lastCommentsLine = BridgeJson(object);
					BridgeSend(Bridge().lastCommentsLine);
				});
			}
		}
		if (changedTrack || b.lyricsProvider != provider) {
			b.lyricsProvider = provider;
			b.lyricsLine.clear();
			const auto id = track.id;
			FetchPlaybackLyrics(track,
				[=](Lyrics lyrics) {
					if (Bridge().lyricsId == id && Bridge().lyricsProvider == provider) {
						BridgeSendLyrics(id, lyrics);
					}
				});
		}
	}
	const auto line = BridgeJson(state);
	if (force || line != b.lastState) {
		b.lastState = line;
		BridgeSend(line);
	}
}

[[nodiscard]] QJsonObject BridgeTrackJson(const Track &track) {
	auto row = QJsonObject();
	row.insert(u"title"_q, track.title);
	row.insert(u"artist"_q, track.artist);
	return row;
}

void BridgePushLibrary(bool force = false) {
	auto &b = Bridge();
	if (b.clients.empty()) {
		return;
	}
	auto liked = QJsonArray();
	auto count = 0;
	for (const auto &track : LikedTracks()) {
		if (++count > 150) {
			break;
		}
		liked.push_back(BridgeTrackJson(track));
	}
	auto lists = QJsonArray();
	for (const auto &playlist : Playlists()) {
		auto tracks = QJsonArray();
		auto n = 0;
		for (const auto &track : playlist.tracks) {
			if (++n > 150) {
				break;
			}
			tracks.push_back(BridgeTrackJson(track));
		}
		auto row = QJsonObject();
		row.insert(u"id"_q, playlist.id);
		row.insert(u"name"_q, playlist.name);
		row.insert(u"tracks"_q, tracks);
		lists.push_back(row);
	}
	auto object = QJsonObject();
	object.insert(u"t"_q, u"library"_q);
	object.insert(u"liked"_q, liked);
	object.insert(u"playlists"_q, lists);
	const auto line = BridgeJson(object);
	if (force || line != b.lastLibrary) {
		b.lastLibrary = line;
		BridgeSend(line);
	}
}

void BridgeCommand(const QString &line) {
	const auto parts = line.trimmed().split(QChar(' '), Qt::SkipEmptyParts);
	if (parts.isEmpty()) {
		return;
	}
	const auto cmd = parts[0];
	const auto arg = (parts.size() > 1) ? parts[1] : QString();
	const auto instance = Media::Player::instance();
	const auto type = AudioMsgId::Type::Song;
	const auto current = instance->current(type);
	auto &settings = Core::App().settings();
	if (cmd == u"toggle"_q) {
		instance->playPause(type);
	} else if (cmd == u"play"_q || cmd == u"pause"_q) {
		const auto st = instance->getState(type);
		const auto playing = (st.state == Media::Player::State::Playing)
			|| (st.state == Media::Player::State::Starting)
			|| (st.state == Media::Player::State::Resuming);
		if (playing == (cmd == u"pause"_q)) {
			instance->playPause(type);
		}
	} else if (cmd == u"next"_q || cmd == u"prev"_q) {
		const auto delta = (cmd == u"next"_q) ? 1 : -1;
		if (OwnsTrack(current)) {
			Step(delta);
		} else if (delta > 0) {
			instance->next(type);
		} else {
			instance->previous(type);
		}
	} else if (cmd == u"seek"_q) {
		const auto st = instance->getState(type);
		const auto lengthMs = st.length * 1000 / std::max<int64>(st.frequency, 1);
		if (lengthMs > 0) {
			instance->startSeeking(type);
			instance->finishSeeking(type, std::clamp(arg.toDouble() / double(lengthMs), 0., 1.));
		}
	} else if (cmd == u"volume"_q) {
		const auto value = std::clamp(arg.toDouble(), 0., 1.);
		settings.setSongVolume(value);
		Core::App().saveSettingsDelayed();
		Media::Player::mixer()->setSongVolume(value);
	} else if (cmd == u"shuffle"_q) {
		settings.setPlayerOrderMode(
			settings.playerOrderMode() == Media::OrderMode::Shuffle
				? Media::OrderMode::Default
				: Media::OrderMode::Shuffle);
		Core::App().saveSettingsDelayed();
	} else if (cmd == u"repeat"_q) {
		const auto mode = settings.playerRepeatMode();
		settings.setPlayerRepeatMode(mode == Media::RepeatMode::None
			? Media::RepeatMode::All
			: mode == Media::RepeatMode::All
			? Media::RepeatMode::One
			: Media::RepeatMode::None);
		Core::App().saveSettingsDelayed();
	} else if (cmd == u"like"_q) {
		const auto &queue = QueueState();
		if (OwnsTrack(current) && !queue.current.id.isEmpty()) {
			SetLiked(queue.current, !IsLiked(queue.current.id));
		}
	} else if (cmd == u"playindex"_q) {
		const auto index = arg.toInt();
		if (OwnsTrack(current) && index >= 0 && index < int(QueueState().tracks.size())) {
			PlayIndex(index);
		}
	} else if (cmd == u"speed"_q) {
		settings.setAudioPlaybackSpeed(std::clamp(arg.toDouble(), 0.5, 2.0));
		Core::App().saveSettingsDelayed();
		instance->updatePlaybackSpeed();
	} else if (cmd == u"sleep"_q) {
		const auto minutes = arg.toInt();
		Bridge().sleepAt = (minutes > 0) ? (crl::now() + minutes * 60 * 1000) : 0;
	} else if (cmd == u"playliked"_q) {
		auto &queue = QueueState();
		queue.setCustom(false);
		queue.results = LikedTracks();
		PlayFromResults(arg.toInt());
	} else if (cmd == u"playlist"_q && parts.size() > 2) {
		for (const auto &playlist : Playlists()) {
			if (playlist.id == arg) {
				auto &queue = QueueState();
				queue.setCustom(false);
				queue.results = playlist.tracks;
				PlayFromResults(parts[2].toInt());
				break;
			}
		}
	} else if (cmd == u"copylink"_q || cmd == u"openlink"_q) {
		const auto link = PlayingTrack().permalink;
		if (!link.isEmpty()) {
			if (cmd == u"copylink"_q) {
				QGuiApplication::clipboard()->setText(link);
			} else {
				QDesktopServices::openUrl(QUrl(link));
			}
		}
	} else if (cmd == u"forward"_q) {
		if (const auto window = Core::App().activePrimaryWindow()) {
			window->activate();
			if (const auto controller = window->sessionController()) {
				const auto track = PlayingTrack();
				if (!track.id.isEmpty()) {
					ForwardTrack(controller, track);
				}
			}
		}
	} else if (cmd == u"open"_q || cmd == u"fullscreen"_q) {
		if (const auto window = Core::App().activePrimaryWindow()) {
			window->activate();
			if (const auto controller = window->sessionController()) {
				if (cmd == u"fullscreen"_q) {
					ShowFullscreenPlayer(controller);
				} else {
					ShowPlayerBox(controller);
				}
			}
		}
	}
	BridgePush();
}

} // namespace

void StartShellBridge() {
	auto &b = Bridge();
	if (b.server) {
		return;
	}
	const auto runtime = qEnvironmentVariable("XDG_RUNTIME_DIR");
	if (runtime.isEmpty()) {
		return;
	}
	b.dir = runtime + u"/mokagram"_q;
	QDir().mkpath(b.dir);
	QFile::setPermissions(b.dir, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
	const auto path = b.dir + u"/ctl.sock"_q;
	QLocalServer::removeServer(path);
	b.server = new QLocalServer(qApp);
	b.server->setSocketOptions(QLocalServer::UserAccessOption);
	if (!b.server->listen(path)) {
		return;
	}
	QObject::connect(b.server, &QLocalServer::newConnection, [] {
		auto &b = Bridge();
		while (const auto client = b.server->nextPendingConnection()) {
			b.clients.push_back(client);
			const auto buffer = new QByteArray();
			QObject::connect(client, &QLocalSocket::readyRead, client, [=] {
				buffer->append(client->readAll());
				while (true) {
					const auto end = buffer->indexOf('\n');
					if (end < 0) {
						break;
					}
					const auto text = QString::fromUtf8(buffer->left(end));
					buffer->remove(0, end + 1);
					BridgeCommand(text);
				}
			});
			QObject::connect(client, &QLocalSocket::disconnected, client, [=] {
				auto &b = Bridge();
				b.clients.erase(std::remove(b.clients.begin(), b.clients.end(), client), b.clients.end());
				delete buffer;
				client->deleteLater();
			});
			b.lastState.clear();
			crl::on_main([] {
				BridgePush(true);
				BridgePushLibrary(true);
				const auto &b = Bridge();
				if (!b.lastCommentsLine.isEmpty()) {
					BridgeSend(b.lastCommentsLine);
				}
			});
			if (!b.lyricsLine.isEmpty()) {
				client->write(b.lyricsLine + "\n");
			}
		}
	});
	b.timer = new QTimer(qApp);
	b.timer->setInterval(250);
	// Плеер создаётся позже запуска моста: до этого его не трогаем.
	QObject::connect(b.timer, &QTimer::timeout, [] {
		if (Core::Quitting()) {
			return;
		}
		static const auto started = crl::now();
		if (crl::now() - started > 8000) {
			auto &b = Bridge();
			if (b.sleepAt > 0 && crl::now() >= b.sleepAt) {
				b.sleepAt = 0;
				const auto instance = Media::Player::instance();
				const auto st = instance->getState(AudioMsgId::Type::Song);
				if (st.state == Media::Player::State::Playing
					|| st.state == Media::Player::State::Starting
					|| st.state == Media::Player::State::Resuming) {
					instance->playPause(AudioMsgId::Type::Song);
				}
			}
			if (++b.libTick % 8 == 0) {
				BridgePushLibrary();
			}
			BridgePush();
		}
	});
	b.timer->start();

}

Track CurrentQueueTrack() {
	const auto current = Media::Player::instance()->current(AudioMsgId::Type::Song);
	const auto &queue = QueueState();
	return OwnsTrack(current) ? queue.current : Track();
}

Presence::Track CurrentProfileTrack(not_null<Main::Session*> session) {
	const auto &queue = QueueState();
	const auto state = Media::Player::instance()->getState(AudioMsgId::Type::Song);
	const auto &track = queue.current;
	if (state.state != Media::Player::State::Playing
		|| queue.session.get() != session.get()
		|| !OwnsTrack(state.id)
		|| &state.id.audio()->session() != session.get()
		|| state.id.audio()->id != DocumentIdForTrack(track.id)) {
		return {};
	}
	const auto album = CurrentAlbum(queue);
	return {
		.title = track.title,
		.artist = track.artist,
		.soundcloudId = track.id.toULongLong(),
		.artworkUrl = (album && !album->artworkUrl.isEmpty())
			? album->artworkUrl
			: track.artworkUrl,
		.albumTitle = album ? album->title : QString(),
	};
}

} // namespace Mokagram::Music
