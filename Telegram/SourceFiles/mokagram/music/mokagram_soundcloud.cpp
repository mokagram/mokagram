// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
// mokagram-id: cfb896c6
#include "mokagram/music/mokagram_soundcloud.h"

#include "mokagram/lang/mokagram_lang.h"
#include "mokagram/music/mokagram_music_library.h"
#include "mokagram/music/mokagram_soundcloud_login.h"
#include "mokagram/music/mokagram_youtube_music.h"

#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
#include "mokagram/music/rust_audio_cache.h"
#endif

#include "core/application.h"
#include "rpl/event_stream.h"

#include <crl/crl.h>
#include <crl/crl_queue.h>

#include <QtCore/QCoreApplication>
#include <QtCore/QCryptographicHash>
#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QRegularExpression>
#include <QtCore/QSaveFile>
#include <QtCore/QStandardPaths>
#include <QtCore/QStringTokenizer>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <QtCore/QUrlQuery>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkRequest>
#include <QtNetwork/QNetworkProxy>

#include <map>
#include <memory>
#include <array>
#include <deque>
#include <list>
#include <set>
#include <algorithm>
#include <tuple>
#include <utility>
#include <vector>

namespace Mokagram::Music {
namespace {

constexpr auto kApi = "https://api-v2.soundcloud.com";
constexpr auto kPublicApi = "https://api.soundcloud.com";
constexpr auto kHome = "https://soundcloud.com/";
constexpr auto kPageSize = 20;
constexpr auto kMaxAudioBytes = 200 * 1024 * 1024; // предел на размер трека
constexpr auto kMaxImageBytes = 32 * 1024 * 1024;  // предел на размер обложки
constexpr auto kMaxHlsPlaylistBytes = 2 * 1024 * 1024;
constexpr auto kMaxHlsSegments = 512;              // предел числа сегментов HLS
constexpr auto kConcurrentHlsSegments = 3;
// Кэш обложек в памяти: LRU по числу и по размеру QImage, без полного clear().
constexpr auto kImageCacheCount = 200;
constexpr auto kImageCacheBytes = qint64(48) * 1024 * 1024; // ~200 обложек t500x500
constexpr auto kCoverCacheCount = 200;
constexpr auto kCoverCacheBytes = qint64(48) * 1024 * 1024;
constexpr auto kArtistInfoCacheCount = 256;

// Дисковый кэш треков: держим не больше kAudioCacheBytes и не больше kAudioCacheFiles
// файлов, удаляя самые давно использованные. mtime файла обновляется при каждом
// обращении, поэтому он же служит ключом LRU.
constexpr auto kAudioCacheBytes = qint64(1024) * 1024 * 1024;
constexpr auto kAudioCacheFiles = 400;
constexpr auto kUserAgent = "Mozilla/5.0 (X11; Linux x86_64; rv:128.0) Gecko/20100101 Firefox/128.0";
constexpr auto kMaxLikesPages = 50;   // предел страниц лайков при синхронизации
constexpr auto kMaxPlaylistPages = 50;
constexpr auto kMaxSyncedPlaylists = 200;
constexpr auto kMaxPushedLikes = 200; // за один проход отправляем не больше
constexpr auto kConcurrentImages = 6;

QNetworkAccessManager &Net(const QUrl &url) {
	// Optional local CONNECT proxy for API calls only. Media uses the default route.
	const auto host = url.host();
	if (host == u"api-v2.soundcloud.com"_q || host == u"api.soundcloud.com"_q) {
		static const auto api = []() -> QNetworkAccessManager* {
			auto file = QFile(cWorkingDir() + u"tdata/moka_soundcloud_proxy_port"_q);
			if (!file.open(QIODevice::ReadOnly)) return nullptr;
			const auto port = file.read(16).trimmed().toUShort();
			if (!port || !file.atEnd()) return nullptr;
			const auto result = new QNetworkAccessManager();
			result->setProxy(QNetworkProxy(
				QNetworkProxy::HttpProxy, u"127.0.0.1"_q, port));
			return result;
		}();
		if (api) return *api;
	}
	static auto manager = new QNetworkAccessManager();
	return *manager;
}

// Разрешаем только https на известных хостах: ответы API не должны уводить загрузку
// на file:// или чужой сервер. sndcdn.com и soundcloud.cloud — домены самого SoundCloud.
[[nodiscard]] bool SafeMediaUrl(const QUrl &url) {
	const auto host = url.host();
	return url.isValid()
		&& url.scheme() == u"https"_q
		&& url.userInfo().isEmpty()
		&& url.port(-1) == -1
		&& (host == u"api-v2.soundcloud.com"_q
			|| host == u"api.soundcloud.com"_q
			|| host == u"soundcloud.com"_q
			|| host.endsWith(u".sndcdn.com"_q)
			|| host.endsWith(u".soundcloud.cloud"_q)
			// Обложки треков YouTube Music.
			|| host.endsWith(u".ytimg.com"_q)
			|| host.endsWith(u".googleusercontent.com"_q));
}

// id трека — каноничное положительное число: всё остальное могло прийти из чужого ответа.
[[nodiscard]] bool ValidTrackId(const QString &id) {
	const auto number = id.toULongLong();
	return number != 0 && QString::number(number) == id;
}

[[nodiscard]] QString ResourceId(const QJsonObject &object, const QString &field) {
	const auto value = object.value(field);
	auto raw = value.toString();
	if (raw.isEmpty() && value.isDouble()) {
		raw = QString::number(value.toVariant().toLongLong());
	}
	if (raw.isEmpty() && field == u"id"_q) {
		raw = object.value("urn").toString();
	}
	static const auto pattern = QRegularExpression(u"(?:^|:)([0-9]+)$"_q);
	const auto match = pattern.match(raw);
	if (!match.hasMatch()) {
		return QString();
	}
	const auto number = match.capturedView(1).toULongLong();
	return number ? QString::number(number) : QString();
}

[[nodiscard]] QString ClientIdFile() {
	return CacheDir() + u"/client_id.txt"_q;
}

QString &ClientId() {
	static auto id = [] {
		auto file = QFile(ClientIdFile());
		return file.open(QIODevice::ReadOnly)
			? QString::fromUtf8(file.readAll()).trimmed()
			: QString();
	}();
	return id;
}

[[nodiscard]] QString SessionFile() {
	return CacheDir() + u"/session.json"_q;
}

[[nodiscard]] bool ValidSessionToken(const QString &token) {
	// oauth_token SoundCloud — JWT из трёх частей через точку. Иногда бывает
	// старый вид "2-293746-185937845-AbCd". Токен уходит в Authorization, поэтому
	// пускаем только безопасные символы и ограничиваем длину.
	if (token.isEmpty() || token.size() > 4096) {
		return false;
	}
	static const auto pattern = QRegularExpression(
		u"^([A-Za-z0-9_-]{10,}\\.[A-Za-z0-9_-]{10,}\\.[A-Za-z0-9_-]{10,}"
		u"|[0-9][0-9]*-[0-9]+-[0-9]+-[A-Za-z0-9_-]{6,})$"_q);
	return pattern.match(token).hasMatch();
}

// Токен входа; живёт в файле рядом с client_id, как и он.
QString &AccountToken() {
	static auto token = [] {
		auto file = QFile(SessionFile());
		if (!file.open(QIODevice::ReadOnly)) {
			return QString();
		}
		const auto object = QJsonDocument::fromJson(file.readAll()).object();
		const auto result = object.value("token").toString();
		return ValidSessionToken(result) ? result : QString();
	}();
	return token;
}

void SaveSessionFile(const QString &token, const QJsonObject &user) {
	QDir().mkpath(CacheDir());
	auto file = QFile(SessionFile());
	if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
		return;
	}
	file.write(QJsonDocument(QJsonObject{
		{ "token", token },
		{ "user", user },
	}).toJson(QJsonDocument::Compact));
}

void RemoveSessionFile() {
	QFile::remove(SessionFile());
}

QNetworkReply *Get(
		const QUrl &url,
		qint64 limit = 0,
		const QString &accessToken = QString(),
		int timeoutMs = 20000) {
	auto request = QNetworkRequest(url);
	request.setRawHeader("User-Agent", kUserAgent);
	if (!accessToken.isEmpty()) {
		request.setRawHeader(
			"Authorization",
			QByteArray("OAuth ") + accessToken.toUtf8());
	}
	request.setAttribute(
		QNetworkRequest::RedirectPolicyAttribute,
		QNetworkRequest::NoLessSafeRedirectPolicy);
	request.setTransferTimeout(timeoutMs);
	const auto reply = Net(url).get(request);
	if (limit > 0) {
		// Слишком большие ответы обрываем: readAll() не должен собирать гигабайты.
		reply->setReadBufferSize(limit + 1);
		QObject::connect(reply, &QNetworkReply::downloadProgress, reply,
			[=](qint64 received, qint64 total) {
				if (received > limit || total > limit) {
					reply->abort();
				}
			});
	}
	return reply;
}

// Ищет client_id в скриптах главной страницы (в последних скриптах он обычно есть).
void FetchClientId(Fn<void(QString)> done) {
	const auto home = Get(QUrl(QString::fromLatin1(kHome)));
	QObject::connect(home, &QNetworkReply::finished, [=] {
		const auto html = QString::fromUtf8(home->readAll());
		home->deleteLater();
		auto scripts = QStringList();
		auto match = QRegularExpression(
			uR"(https://a-v2\.sndcdn\.com/assets/[^"']+\.js)"_q
		).globalMatch(html);
		while (match.hasNext()) {
			scripts.push_back(match.next().captured());
		}
		if (scripts.isEmpty()) {
			done({});
			return;
		}
		std::reverse(scripts.begin(), scripts.end());
		const auto next = std::make_shared<Fn<void(int)>>();
		const auto weak = std::weak_ptr<Fn<void(int)>>(next);
		*next = [=](int index) {
			const auto next = weak.lock();
			if (!next) return;
			if (index >= scripts.size()) {
				done({});
				return;
			}
			// Ссылки на скрипты вытащены из HTML главной: проверяем перед загрузкой.
			if (!SafeMediaUrl(QUrl(scripts[index]))) {
				(*next)(index + 1);
				return;
			}
			const auto reply = Get(QUrl(scripts[index]));
			QObject::connect(reply, &QNetworkReply::finished, [=] {
				const auto text = QString::fromUtf8(reply->readAll());
				reply->deleteLater();
				const auto found = QRegularExpression(
					uR"(client_id["']?\s*[:=]\s*["']([A-Za-z0-9]{32})["'])"_q).match(text);
				if (found.hasMatch()) {
					done(found.captured(1));
				} else {
					(*next)(index + 1);
				}
			});
		};
		(*next)(0);
	});
}

void EnsureClientId(Fn<void(bool)> done, bool force = false) {
	if (!force && !ClientId().isEmpty()) {
		done(true);
		return;
	}
	// The cold/refresh path is shared by concurrent metadata and playback
	// requests. Fetch and store the new ID only once for this group.
	static auto waiters = std::vector<Fn<void(bool)>>();
	waiters.push_back(std::move(done));
	if (waiters.size() != 1) {
		return;
	}
	FetchClientId([](QString id) {
		const auto ok = !id.isEmpty();
		if (ok) {
			ClientId() = id;
			QDir().mkpath(CacheDir());
			auto file = QFile(ClientIdFile());
			if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
				file.write(id.toUtf8());
			}
		}
		const auto callbacks = std::exchange(waiters, {});
		for (const auto &callback : callbacks) {
			callback(ok);
		}
	});
}

// client_id нужен всегда: по нему API отдаёт список треков и поток.
// OAuth-токен аккаунта передаётся в заголовке Authorization.
void EnsureAnyClientId(Fn<void(bool)> done, bool force) {
	EnsureClientId(done, force);
}

[[nodiscard]] QString ApiErrorDetail(const QByteArray &data) {
	const auto root = QJsonDocument::fromJson(data).object();
	auto message = root.value("message").toString().trimmed();
	if (message.isEmpty()) {
		message = root.value("error_message").toString().trimmed();
	}
	if (message.isEmpty()) {
		const auto errors = root.value("errors").toArray();
		if (!errors.isEmpty()) {
			message = errors.first().toObject()
				.value("error_message").toString().trimmed();
		}
	}
	return message.left(200);
}

// GET с автоматическим обновлением client_id при 401/403 (один повтор).
void ApiGet(
		const QString &base,
		QUrlQuery query,
		Fn<void(QByteArray, QString)> done,
		bool retried = false,
		bool anonymous = false) {
	const auto officialApi = QUrl(base).host().toLower()
		== u"api.soundcloud.com"_q;
	const auto send = [=](bool ok) {
		if (!ok) {
			done({}, QString::fromUtf8(Mokagram::Lang::Tr("не удалось получить client_id SoundCloud")));
			return;
		}
		auto url = QUrl(base);
		auto copy = QUrlQuery(url);
		for (const auto &item : query.queryItems()) {
			copy.removeAllQueryItems(item.first);
			copy.addQueryItem(item.first, item.second);
		}
		if (officialApi) {
			copy.removeAllQueryItems(u"client_id"_q);
		} else if (!ClientId().isEmpty()) {
			copy.removeAllQueryItems(u"client_id"_q);
			copy.addQueryItem(u"client_id"_q, ClientId());
		}
		url.setQuery(copy);
		// SoundCloud moved access tokens to the Authorization header.
		const auto reply = Get(url, 0, anonymous ? QString() : AccountToken());
		QObject::connect(reply, &QNetworkReply::finished, [=] {
			const auto status = reply->attribute(
				QNetworkRequest::HttpStatusCodeAttribute).toInt();
			const auto error = reply->error();
			reply->deleteLater();
			if (status == 403
				&& reply->rawHeader("Server").toLower() == "cloudfront"
				&& reply->header(QNetworkRequest::ContentTypeHeader)
					.toString().startsWith(u"text/html"_q)) {
				done({}, u"SoundCloud: HTTP 403 (CloudFront)"_q);
				return;
			}
			// Токен входа протух: поиск и стрим работают и без него, поэтому
			// сразу повторяем без токена, а client_id трогаем только если и так отказ.
			if ((status == 401 || status == 403)
				&& !anonymous
				&& !officialApi
				&& !AccountToken().isEmpty()) {
				ApiGet(base, query, done, retried, true);
				return;
			}
			if ((status == 401 || status == 403)
				&& !retried
				&& !officialApi) {
				EnsureAnyClientId([=](bool refreshed) {
					if (!refreshed) {
						done({}, QString::fromUtf8(Mokagram::Lang::Tr("client_id SoundCloud устарел")));
						return;
					}
					ApiGet(base, query, done, true);
				}, true);
				return;
			}
			if (status == 401) {
				auto message = QString::fromUtf8(Mokagram::Lang::Tr(
					"SoundCloud отклонил токен авторизации (HTTP 401)."));
				const auto detail = ApiErrorDetail(reply->readAll());
				if (!detail.isEmpty()) message += u" "_q + detail;
				done({}, std::move(message));
				return;
			}
			if (status == 403) {
				auto message = QString::fromUtf8(Mokagram::Lang::Tr(
					"SoundCloud запретил запрос (HTTP 403)."));
				const auto detail = ApiErrorDetail(reply->readAll());
				if (!detail.isEmpty()) message += u" "_q + detail;
				done({}, std::move(message));
				return;
			}
			if (status == 429) {
				done({}, QString::fromUtf8(Mokagram::Lang::Tr(
					"SoundCloud временно ограничил запросы (HTTP 429). Попробуй позже.")));
				return;
			}
			if (error != QNetworkReply::NoError) {
				done({}, QString::fromUtf8(Mokagram::Lang::Tr("сеть: %1 (код %2)")).arg(
					reply->errorString()).arg(status));
				return;
			}
			done(reply->readAll(), QString());
		});
	};
	if (officialApi) {
		send(true);
	} else {
		EnsureAnyClientId(send, false);
	}
}

[[nodiscard]] int AacBitrate(const QJsonObject &transcoding) {
	static const auto pattern = QRegularExpression(u"^aac_([1-9][0-9]*)k(?:_|$)"_q);
	const auto preset = transcoding.value("preset").toString();
	const auto bitrate = pattern.match(preset).captured(1).toInt();
	if (bitrate > 0) {
		return bitrate;
	}
	const auto quality = transcoding.value("quality").toString();
	if (quality == u"hq"_q) {
		return 256;
	} else if (quality == u"sq"_q) {
		return 160;
	}
	return 96;
}

struct TrackStream {
	QString url;
	QString extension;
	bool hls = false;
	std::tuple<int, bool, bool> rank;
};

template <typename Callback>
void ForEachStream(const QJsonObject &object, Callback callback) {
	for (const auto &value : object.value("media").toObject()
			.value("transcodings").toArray()) {
		const auto item = value.toObject();
		if (item.value("snipped").toBool()) {
			continue; // Превью-обрезка.
		}
		const auto format = item.value("format").toObject();
		const auto protocol = format.value("protocol").toString();
		const auto mime = format.value("mime_type").toString().section(';', 0, 0);
		const auto hls = (protocol == u"hls"_q);
		const auto aac = hls && (mime == u"audio/mp4"_q);
		const auto mp3 = (hls || protocol == u"progressive"_q)
			&& (mime == u"audio/mpeg"_q);
		if (!aac && !mp3) {
			continue;
		}
		const auto url = item.value("url").toString();
		if (SafeMediaUrl(QUrl(url))) {
			callback(TrackStream{
				.url = url,
				.extension = aac ? u"m4a"_q : u"mp3"_q,
				.hls = hls,
				.rank = std::tuple(aac ? AacBitrate(item) : 128, aac, !hls),
			});
		}
	}
}

[[nodiscard]] std::vector<TrackStream> ParseStreams(const QJsonObject &object) {
	auto result = std::vector<TrackStream>();
	ForEachStream(object, [&](TrackStream stream) {
		result.push_back(std::move(stream));
	});
	std::stable_sort(result.begin(), result.end(), [](const TrackStream &a, const TrackStream &b) {
		return a.rank > b.rank;
	});
	return result;
}

[[nodiscard]] std::optional<TrackStream> BestStream(const QJsonObject &object) {
	auto best = std::optional<TrackStream>();
	ForEachStream(object, [&](TrackStream stream) {
		// The first variant wins a rank tie, just as in the stable sort.
		if (!best || stream.rank > best->rank) {
			best = std::move(stream);
		}
	});
	return best;
}

[[nodiscard]] Track ParseTrack(const QJsonObject &object) {
	auto result = Track();
	result.id = ResourceId(object, u"id"_q);
	result.title = object.value("title").toString();
	const auto user = object.value("user").toObject();
	result.uploaderName = user.value("username").toString().trimmed();
	result.artist = object.value("publisher_metadata").toObject()
		.value("artist").toString().trimmed();
	if (result.artist.isEmpty()) {
		result.artist = object.value("metadata_artist").toString().trimmed();
	}
	if (result.artist.isEmpty()) {
		result.artist = result.uploaderName;
	}
	result.artworkUrl = object.value("artwork_url").toString();
	if (result.artworkUrl.isEmpty()) {
		result.artworkUrl = user.value("avatar_url").toString();
	}
	result.permalink = object.value("permalink_url").toString();
	result.durationMs = object.value("duration").toInt();
	result.authorization = object.value("track_authorization").toString();
	result.artistId = ResourceId(user, u"id"_q);
	result.artistArtworkUrl = user.value("avatar_url").toString();
	result.genre = object.value("genre").toString().trimmed().toLower();
	result.playbackCount = object.value("playback_count").toVariant().toLongLong();
	result.likesCount = object.value("likes_count").toVariant().toLongLong();
	result.createdAt = QDateTime::fromString(
		object.value("created_at").toString(),
		Qt::ISODate).toSecsSinceEpoch();
	{
		// tag_list: слова через пробел, составные теги в кавычках.
		const auto raw = object.value("tag_list").toString();
		static const auto pattern = QRegularExpression(u"\"([^\"]+)\"|(\\S+)"_q);
		auto match = pattern.globalMatch(raw);
		while (result.tags.size() < 12 && match.hasNext()) {
			const auto m = match.next();
			const auto tag = (m.captured(1).isEmpty() ? m.captured(2) : m.captured(1)).toLower();
			if (!tag.isEmpty()) {
				result.tags.push_back(tag);
			}
		}
	}
	if (const auto stream = BestStream(object)) {
		result.transcodingUrl = stream->url;
		result.extension = stream->extension;
		result.hls = stream->hls;
	} else if (const auto full = object.value("full_duration").toInt(); full > 0) {
		// SoundCloud отдаёт длительность превью в duration для закрытых треков.
		result.durationMs = full;
	} else if (object.value("policy").toString() == u"SNIP"_q) {
		result.durationMs = 0;
	}
	return result;
}

[[nodiscard]] QString ArtistBannerUrl(const QJsonObject &object) {
	for (const auto &key : { "cover_url", "banner_url", "header_url" }) {
		const auto url = object.value(key).toString();
		if (SafeMediaUrl(QUrl(url))) {
			return url;
		}
	}
	const auto raw = object.value("visuals");
	const auto visuals = raw.isObject()
		? raw.toObject().value("visuals").toArray()
		: raw.toArray();
	auto result = QString();
	auto bestArea = -1;
	for (const auto &entry : visuals) {
		const auto visual = entry.toObject();
		auto url = visual.value("visual_url").toString();
		if (url.isEmpty()) {
			url = visual.value("url").toString();
		}
		if (!SafeMediaUrl(QUrl(url))) {
			continue;
		}
		const auto area = visual.value("width").toInt()
			* visual.value("height").toInt();
		if (area > bestArea) {
			result = std::move(url);
			bestArea = area;
		}
	}
	return result;
}

[[nodiscard]] ArtistInfo ParseArtistInfo(
		const QJsonObject &object,
		const QString &requestedId) {
	if (object.isEmpty()) {
		return {};
	}
	auto result = ArtistInfo();
	result.id = ResourceId(object, u"id"_q);
	if (result.id.isEmpty()) {
		result.id = requestedId;
	}
	result.name = object.value("username").toString();
	result.avatarUrl = object.value("avatar_url").toString();
	if (!SafeMediaUrl(QUrl(result.avatarUrl))) {
		result.avatarUrl.clear();
	}
	result.bannerUrl = ArtistBannerUrl(object);
	result.description = object.value("description").toString().trimmed();
	result.verified = object.value("verified").toBool();
	const auto followers = object.value("followers_count");
	if (followers.isDouble()) result.subscribers = QString::number(followers.toInteger());
	const auto link = QUrl(object.value("permalink_url").toString());
	if (link.scheme() == u"https"_q && link.host() == u"soundcloud.com"_q) {
		result.permalink = link.toString();
	}
	return result;
}

struct CachedArtistInfo {
	ArtistInfo info;
	std::list<QString>::iterator position;
};

[[nodiscard]] std::map<QString, CachedArtistInfo> &ArtistInfoCache() {
	static auto result = std::map<QString, CachedArtistInfo>();
	return result;
}
[[nodiscard]] std::list<QString> &ArtistInfoOrder() {
	static auto result = std::list<QString>();
	return result;
}
void TouchArtistInfo(const CachedArtistInfo &entry) {
	auto &order = ArtistInfoOrder();
	order.splice(order.end(), order, entry.position);
}
void InsertArtistInfo(const QString &id, ArtistInfo info) {
	auto &cache = ArtistInfoCache();
	if (const auto i = cache.find(id); i != cache.end()) {
		i->second.info = std::move(info);
		TouchArtistInfo(i->second);
		return;
	}
	auto &order = ArtistInfoOrder();
	const auto position = order.insert(order.end(), id);
	cache.emplace(id, CachedArtistInfo{ std::move(info), position });
	if (order.size() > kArtistInfoCacheCount) {
		cache.erase(order.front());
		order.pop_front();
	}
}

[[nodiscard]] std::map<QString, std::vector<Fn<void(ArtistInfo)>>> &PendingArtistInfo() {
	static auto result = std::map<QString, std::vector<Fn<void(ArtistInfo)>>>();
	return result;
}

[[nodiscard]] QString CachePath(const Track &track) {
	// id попадает в путь к файлу: нечисловой id не пропускаем.
	if (!ValidTrackId(track.id)) {
		return QString();
	}
	// Разные варианты потока могут иметь одинаковое расширение.
	const auto stream = QUrl(track.transcodingUrl).toEncoded(
		QUrl::RemoveQuery | QUrl::RemoveFragment);
	const auto key = QCryptographicHash::hash(stream, QCryptographicHash::Sha256)
		.toHex()
		.left(16);
	return CacheDir() + '/' + track.id + '.'
		+ QString::fromLatin1(key) + '.' + track.extension;
}

[[nodiscard]] QString LegacyAudioPath(const QString &id) {
	const auto prefix = CacheDir() + '/' + id + '.';
	for (const auto &extension : { u"m4a"_q, u"mp3"_q }) {
		const auto file = QFileInfo(prefix + extension);
		if (file.isFile() && file.size() > 0) {
			return file.filePath();
		}
	}
	return {};
}

crl::queue &AudioCacheWorker() {
	static const auto result = new crl::queue();
	return *result;
}

// Worker-owned leases keep files alive until their main-thread consumers run.
std::map<QString, int> &PendingAudioFiles() {
	static auto result = std::map<QString, int>();
	return result;
}

bool &AudioCacheNeedsTrim() {
	static auto result = false;
	return result;
}

void TrimAudioCache(const QString &protectPath);

void PostAudioFileResult(QString path, QString error, AudioFileDone done) {
	if (!path.isEmpty()) ++PendingAudioFiles()[path];
	crl::on_main([path = std::move(path), error = std::move(error),
			done = std::move(done)] {
		done(path, error);
		if (!path.isEmpty()) {
			AudioCacheWorker().async([path] {
				auto &pending = PendingAudioFiles();
				const auto i = pending.find(path);
				if (--i->second == 0) pending.erase(i);
				if (pending.empty() && AudioCacheNeedsTrim()) {
					TrimAudioCache(path);
				}
			});
		}
	});
}

// Отмечаем file как недавно использованный: mtime служит ключом LRU.
void TouchCacheFile(const QString &path) {
	QFile file(path);
	if (file.open(QIODevice::ReadWrite)) {
		file.setFileTime(QDateTime::currentDateTime(), QFileDevice::FileModificationTime);
	}
}

// Держим кэш в пределах квоты, удаляя самые давно использованные треки.
// QDir::Time ставит новые файлы первыми, поэтому сверх квоты удаляются старые.
// protectPath (только что скачанный трек) всегда остаётся.
void TrimAudioCache(const QString &protectPath) {
	const auto dir = QDir(CacheDir());
	const auto files = dir.entryInfoList(
		{ u"*.m4a"_q, u"*.mp3"_q, u"yt-*.webm"_q }, QDir::Files, QDir::Time);
	const auto protectedFile = [&](const QString &path) {
		return path == protectPath || PendingAudioFiles().contains(path);
	};
#ifdef MOKAGRAM_EXPERIMENTAL_RUST_PLAYER
	auto entries = std::vector<RustAudioCacheEntry>();
	entries.reserve(files.size());
	for (const auto &file : files) {
		entries.push_back({
			file.size(),
			std::uint8_t(protectedFile(file.absoluteFilePath())),
			0,
		});
	}
	AudioCacheNeedsTrim() = mokagram_rust_trim_audio_cache(
		entries.data(),
		entries.size(),
		kAudioCacheBytes,
		kAudioCacheFiles) != 0;
	auto entry = entries.cbegin();
	for (const auto &file : files) {
		if ((entry++)->shouldDelete) {
			QFile::remove(file.absoluteFilePath());
		}
	}
#else
	auto total = qint64(0);
	auto count = 0;
	for (const auto &file : files) {
		if (protectedFile(file.absoluteFilePath())) {
			total += file.size();
			++count;
		}
	}
	AudioCacheNeedsTrim() = total > kAudioCacheBytes || count > kAudioCacheFiles;
	for (const auto &file : files) {
		if (protectedFile(file.absoluteFilePath())) {
			continue;
		}
		if (count < kAudioCacheFiles
			&& total + file.size() <= kAudioCacheBytes) {
			++count;
			total += file.size();
			continue;
		}
		QFile::remove(file.absoluteFilePath());
	}
#endif
}

constexpr auto kProgressiveAudioChunk = 256 * 1024;

struct ProgressiveAudioDownload {
	QNetworkReply *reply = nullptr;
	QString path;
	AudioFileDone done;
	qint64 bytes = 0;
	bool writing = false;
	// Only touched by AudioCacheWorker; finalized there on every path.
	std::unique_ptr<QSaveFile> file;
};

enum class ProgressiveAudioResult {
	Complete,
	NetworkError,
	WriteError,
};

void FinishProgressiveAudio(
		const std::shared_ptr<ProgressiveAudioDownload> &job,
		ProgressiveAudioResult result) {
	auto done = std::exchange(job->done, {});
	if (result != ProgressiveAudioResult::Complete && !job->reply->isFinished()) {
		job->reply->abort();
	}
	job->reply->deleteLater();
	AudioCacheWorker().async([job, result, done = std::move(done)] {
		auto file = std::move(job->file);
		if (result == ProgressiveAudioResult::Complete && file && file->commit()) {
			PostAudioFileResult(job->path, {}, done);
			return;
		}
		file.reset();
		const auto error = (result == ProgressiveAudioResult::NetworkError)
			? Mokagram::Lang::Tr("сбой загрузки трека")
			: Mokagram::Lang::Tr("не удалось записать файл");
		PostAudioFileResult({}, QString::fromUtf8(error), done);
	});
}

void PumpProgressiveAudio(const std::shared_ptr<ProgressiveAudioDownload> &job) {
	if (!job->done || job->writing) {
		return;
	}
	const auto reply = job->reply;
	if (reply->error() != QNetworkReply::NoError) {
		FinishProgressiveAudio(job, ProgressiveAudioResult::NetworkError);
		return;
	}
	if (!reply->bytesAvailable()) {
		if (reply->isFinished()) {
			FinishProgressiveAudio(job, job->bytes
				? ProgressiveAudioResult::Complete
				: ProgressiveAudioResult::NetworkError);
		}
		return;
	}
	auto chunk = reply->read(kProgressiveAudioChunk);
	if (chunk.isEmpty() || chunk.size() > kMaxAudioBytes - job->bytes) {
		FinishProgressiveAudio(job, ProgressiveAudioResult::NetworkError);
		return;
	}
	job->bytes += chunk.size();
	job->writing = true;
	// Leave at most one write in flight. The reply stops reading while the
	// worker is busy and its small unread buffer is full.
	AudioCacheWorker().async([job, chunk = std::move(chunk)] {
		if (!job->file) {
			QDir().mkpath(QFileInfo(job->path).absolutePath());
			auto file = std::make_unique<QSaveFile>(job->path);
			if (file->open(QIODevice::WriteOnly)) {
				job->file = std::move(file);
			}
		}
		const auto written = job->file
			&& (job->file->write(chunk) == chunk.size());
		crl::on_main([job, written] {
			job->writing = false;
			if (written) {
				PumpProgressiveAudio(job);
			} else {
				FinishProgressiveAudio(job, ProgressiveAudioResult::WriteError);
			}
		});
	});
}

void DownloadProgressiveAudio(
		const QString &url,
		const QString &path,
		AudioFileDone done) {
	const auto reply = Get(QUrl(url), kMaxAudioBytes);
	reply->setReadBufferSize(kProgressiveAudioChunk);
	const auto job = std::make_shared<ProgressiveAudioDownload>();
	job->reply = reply;
	job->path = path;
	job->done = std::move(done);
	const auto pump = [job] { PumpProgressiveAudio(job); };
	QObject::connect(reply, &QNetworkReply::readyRead, reply, pump);
	QObject::connect(reply, &QNetworkReply::finished, reply, pump);
	pump();
}

struct HlsDownload {
	QString path;
	QStringList urls;
	Fn<void(const QString &, const QString &)> done;
	std::array<QByteArray, kConcurrentHlsSegments> parts;
	std::array<QNetworkReply*, kConcurrentHlsSegments> replies{};
	qsizetype next = 0;
	qsizetype written = 0;
	qint64 bytes = 0;
	bool writing = false;
	// Only touched by AudioCacheWorker; finalized there on every path.
	std::unique_ptr<QSaveFile> file;
};

enum class HlsResult {
	Complete,
	NetworkError,
	WriteError,
};

void FinishHls(
		const std::shared_ptr<HlsDownload> &job,
		HlsResult result) {
	auto done = std::exchange(job->done, {});
	for (auto &reply : job->replies) {
		if (const auto pending = std::exchange(reply, nullptr)) {
			pending->abort();
		}
	}
	AudioCacheWorker().async([job, result, done = std::move(done)] {
		auto file = std::move(job->file);
		if (result == HlsResult::Complete && file && file->commit()) {
			PostAudioFileResult(job->path, {}, done);
			return;
		}
		file.reset();
		const auto error = (result == HlsResult::NetworkError)
			? Mokagram::Lang::Tr("сбой загрузки сегмента")
			: Mokagram::Lang::Tr("не удалось записать файл");
		PostAudioFileResult({}, QString::fromUtf8(error), done);
	});
}

void PumpHls(const std::shared_ptr<HlsDownload> &job);

void DownloadHlsSegment(const std::shared_ptr<HlsDownload> &job) {
	const auto index = job->next++;
	const auto slot = index % kConcurrentHlsSegments;
	const auto reply = Get(QUrl(job->urls[index]), kMaxAudioBytes);
	job->replies[slot] = reply;
	QObject::connect(reply, &QNetworkReply::finished, reply, [=] {
		job->replies[slot] = nullptr;
		reply->deleteLater();
		if (!job->done) {
			return;
		}
		const auto available = reply->bytesAvailable();
		if (reply->error() != QNetworkReply::NoError
			|| available <= 0
			|| available > kMaxAudioBytes - job->bytes) {
			FinishHls(job, HlsResult::NetworkError);
			return;
		}
		auto part = reply->readAll();
		if (part.isEmpty() || part.size() > kMaxAudioBytes - job->bytes) {
			FinishHls(job, HlsResult::NetworkError);
			return;
		}
		job->bytes += part.size();
		job->parts[slot] = std::move(part);
		PumpHls(job);
	});
}

void PumpHls(const std::shared_ptr<HlsDownload> &job) {
	if (!job->done || job->writing) {
		return;
	}
	if (job->written == job->urls.size()) {
		FinishHls(job, HlsResult::Complete);
		return;
	}
	// Include pending writes in the window so a slow early segment or disk
	// cannot accumulate completed responses ahead of the write position.
	while (job->next < job->urls.size()
		&& job->next - job->written < kConcurrentHlsSegments) {
		DownloadHlsSegment(job);
	}
	auto parts = std::array<QByteArray, kConcurrentHlsSegments>();
	auto count = qsizetype(0);
	for (auto i = job->written; i < job->next; ++i) {
		auto &part = job->parts[i % kConcurrentHlsSegments];
		if (part.isEmpty()) {
			break;
		}
		parts[count++] = std::exchange(part, {});
	}
	if (!count) {
		return;
	}
	job->writing = true;
	AudioCacheWorker().async([job, parts = std::move(parts), count] {
		if (!job->file) {
			QDir().mkpath(QFileInfo(job->path).absolutePath());
			auto file = std::make_unique<QSaveFile>(job->path);
			if (file->open(QIODevice::WriteOnly)) {
				job->file = std::move(file);
			}
		}
		const auto written = job->file && std::all_of(
			parts.cbegin(),
			parts.cbegin() + count,
			[&](const QByteArray &part) {
				return job->file->write(part) == part.size();
			});
		crl::on_main([job, count, written] {
			job->writing = false;
			if (!job->done) {
				return;
			}
			if (written) {
				job->written += count;
				PumpHls(job);
			} else {
				FinishHls(job, HlsResult::WriteError);
			}
		});
	});
}

// Скачивает HLS: init-сегмент (EXT-X-MAP) и сегменты по порядку, склеивает в один файл.
void DownloadHls(
		const QString &playlistUrl,
		const QString &path,
		Fn<void(const QString &, const QString &)> done) {
	const auto reply = Get(QUrl(playlistUrl), kMaxHlsPlaylistBytes);
	QObject::connect(reply, &QNetworkReply::readyRead, reply, [=] {
		if (reply->bytesAvailable() > kMaxHlsPlaylistBytes) {
			reply->abort();
		}
	});
	QObject::connect(reply, &QNetworkReply::finished, [=] {
		const auto base = reply->url();
		const auto failed = (reply->error() != QNetworkReply::NoError)
			|| (reply->bytesAvailable() > kMaxHlsPlaylistBytes);
		reply->deleteLater();
		if (failed) {
			done({}, QString::fromUtf8(Mokagram::Lang::Tr("не загрузился плейлист")));
			return;
		}
		const auto text = QString::fromUtf8(reply->readAll());
		static const auto mapUri = QRegularExpression(u"URI=\"([^\"]+)\""_q);
		auto parts = QStringList();
		for (const auto raw : QStringView(text).tokenize(u'\n')) {
			const auto line = raw.trimmed();
			auto uri = QString();
			if (line.startsWith(u"#EXT-X-MAP:")) {
				const auto found = mapUri.match(line.toString());
				if (found.hasMatch()) {
					uri = found.captured(1);
				}
			} else if (!line.isEmpty() && !line.startsWith(u'#')) {
				uri = line.toString();
			}
			if (uri.isEmpty()) {
				continue;
			}
			if (parts.size() >= kMaxHlsSegments) {
				done({}, QString::fromUtf8(Mokagram::Lang::Tr("слишком большой плейлист")));
				return;
			}
			// Ссылки в плейлисте могли указать куда угодно: проверяем каждую.
			const auto part = base.resolved(QUrl(uri));
			if (!SafeMediaUrl(part)) {
				done({}, QString::fromUtf8(Mokagram::Lang::Tr("плейлист ведёт на чужой сервер")));
				return;
			}
			parts.push_back(part.toString());
		}
		if (parts.isEmpty()) {
			done({}, QString::fromUtf8(Mokagram::Lang::Tr("пустой плейлист")));
			return;
		}
		const auto job = std::make_shared<HlsDownload>();
		job->path = path;
		job->urls = std::move(parts);
		job->done = done;
		PumpHls(job);
	});
}

} // namespace

namespace {

using ImageQueue = std::list<QString>;

struct PendingImageRequest {
	std::vector<Fn<void(QImage)>> callbacks;
	std::optional<ImageQueue::iterator> queuedNormal;
};

[[nodiscard]] ImageQueue &QueuedImages() {
	static auto result = ImageQueue();
	return result;
}

[[nodiscard]] ImageQueue &QueuedPlaybackImages() {
	static auto result = ImageQueue();
	return result;
}

struct ImageLoadSlots {
	[[nodiscard]] bool canStart(bool playback) const {
		// Keep one slot available for the playing track even if browse requests
		// are all waiting on the network, image decoding, or a retry.
		return active < kConcurrentImages
			&& (playback || browsing < kConcurrentImages - 1);
	}

	void started(bool playback) {
		++active;
		if (!playback) ++browsing;
	}

	void finished(bool playback) {
		--active;
		if (!playback) --browsing;
	}

	int active = 0;
	int browsing = 0;
};

ImageLoadSlots &ActiveImageRequests() {
	static auto result = ImageLoadSlots();
	return result;
}

// Keep each entry's recency position so a hit does not scan or move the
// rest of the cache. Eviction still observes both count and byte limits.
template <typename Key>
class ArtworkCache final {
public:
	ArtworkCache(size_t maxCount, qint64 maxBytes)
	: _maxCount(maxCount)
	, _maxBytes(maxBytes) {
	}

	[[nodiscard]] QImage get(const Key &key) {
		const auto i = _items.find(key);
		if (i == _items.end()) {
			return QImage();
		}
		touch(i->second);
		return i->second.image;
	}

	void put(const Key &key, QImage image) {
		const auto [i, inserted] = _items.try_emplace(key);
		auto &entry = i->second;
		if (inserted) {
			entry.position = _order.insert(_order.end(), key);
		} else {
			touch(entry);
		}
		_bytes -= entry.image.sizeInBytes();
		entry.image = std::move(image);
		_bytes += entry.image.sizeInBytes();
		while (_items.size() > _maxCount || _bytes > _maxBytes) {
			const auto eldest = _items.find(_order.front());
			_bytes -= eldest->second.image.sizeInBytes();
			_items.erase(eldest);
			_order.pop_front();
		}
	}

private:
	struct Entry {
		QImage image;
		typename std::list<Key>::iterator position;
	};

	void touch(const Entry &entry) {
		_order.splice(_order.end(), _order, entry.position);
	}

	const size_t _maxCount;
	const qint64 _maxBytes;
	qint64 _bytes = 0;
	std::list<Key> _order;
	std::map<Key, Entry> _items;
};

[[nodiscard]] ArtworkCache<QString> &ImageCache() {
	static auto result = ArtworkCache<QString>(kImageCacheCount, kImageCacheBytes);
	return result;
}

[[nodiscard]] std::map<QString, PendingImageRequest> &PendingImages() {
	static auto result = std::map<QString, PendingImageRequest>();
	return result;
}

void StartQueuedImageLoads();

void FinishImageRequest(const QString &url, QImage image, bool playback) {
	if (!image.isNull()) {
		ImageCache().put(url, image);
	}
	ActiveImageRequests().finished(playback);
	auto callbacks = std::vector<Fn<void(QImage)>>();
	auto &pending = PendingImages();
	if (const auto i = pending.find(url); i != pending.end()) {
		callbacks = std::move(i->second.callbacks);
		pending.erase(i);
	}
	StartQueuedImageLoads();
	for (const auto &callback : callbacks) {
		callback(image);
	}
}

void LoadImageAttempt(const QString &url, int attempt, bool playback) {
	if (attempt == 0) ActiveImageRequests().started(playback);
	const auto reply = Get(QUrl(url), kMaxImageBytes, QString(), 5000);
	QObject::connect(reply, &QNetworkReply::finished, [=] {
		auto bytes = reply->readAll();
		reply->deleteLater();
		// A slot covers the network request, decoding and any delayed retry.
		crl::async([url, attempt, playback, bytes = std::move(bytes)] {
			auto image = QImage::fromData(bytes);
			crl::on_main([url, attempt, playback, image = std::move(image)]() mutable {
				if (image.isNull() && attempt == 0) {
					QTimer::singleShot(400, QCoreApplication::instance(), [url, playback] {
						LoadImageAttempt(url, 1, playback);
					});
					return;
				}
				FinishImageRequest(url, std::move(image), playback);
			});
		});
	});
}

void StartQueuedImageLoads() {
	auto &normal = QueuedImages();
	auto &playback = QueuedPlaybackImages();
	while (!normal.empty() || !playback.empty()) {
		const auto priority = !playback.empty();
		if (!ActiveImageRequests().canStart(priority)) {
			break;
		}
		auto &queue = priority ? playback : normal;
		auto url = std::move(queue.front());
		queue.pop_front();
		auto &pending = PendingImages();
		const auto i = pending.find(url);
		if (i == pending.end()) {
			continue;
		}
		i->second.queuedNormal.reset();
		LoadImageAttempt(url, 0, priority);
	}
}

void LoadImageWithPriority(const QString &url, Fn<void(QImage)> done, bool playback) {
	if (auto cached = ImageCache().get(url); !cached.isNull()) {
		done(std::move(cached));
		return;
	}
	if (url.isEmpty() || !SafeMediaUrl(QUrl(url))) {
		done(QImage());
		return;
	}
	const auto [i, inserted] = PendingImages().try_emplace(url);
	auto &request = i->second;
	request.callbacks.push_back(std::move(done));
	if (!inserted) {
		if (playback && request.queuedNormal) {
			auto &queue = QueuedPlaybackImages();
			queue.splice(queue.end(), QueuedImages(), *request.queuedNormal);
			request.queuedNormal.reset();
			StartQueuedImageLoads();
		}
		return;
	}
	if (playback) {
		QueuedPlaybackImages().push_back(url);
	} else {
		auto &queue = QueuedImages();
		request.queuedNormal = queue.insert(queue.end(), url);
	}
	StartQueuedImageLoads();
}

} // namespace

void LoadImage(const QString &url, Fn<void(QImage)> done) {
	LoadImageWithPriority(url, std::move(done), false);
}

void LoadPlaybackImage(const QString &url, Fn<void(QImage)> done) {
	LoadImageWithPriority(url, std::move(done), true);
}

namespace {
ArtworkCache<uint64> &Covers() {
	static auto result = ArtworkCache<uint64>(kCoverCacheCount, kCoverCacheBytes);
	return result;
}
} // namespace

QImage CoverForDocument(uint64 documentId) {
	return Covers().get(documentId);
}

namespace {
rpl::event_stream<> &CoversStream() {
	static auto result = rpl::event_stream<>();
	return result;
}
} // namespace

void SetCover(uint64 documentId, QImage image) {
	Covers().put(documentId, std::move(image));
	CoversStream().fire({});
}

rpl::producer<> CoversChanged() {
	return CoversStream().events();
}

uint64 DocumentIdForTrack(const QString &trackId) {
	constexpr auto kPrefix = 0x4D4F4B0000000000ULL;
	constexpr auto kIdMask = (1ULL << 40) - 1;
	auto id = trackId.toULongLong();
	if (!id && trackId.startsWith(u"yt:"_q)) {
		// У ролика YouTube Music нет числового SoundCloud id: берём
		// устойчивый хеш, чтобы документ и обложка были одни на трек.
		constexpr auto kHashOffset = 1469598103934665603ULL;
		auto hash = kHashOffset;
		const auto addByte = [&](uchar byte) {
			hash ^= byte;
			hash *= 1099511628211ULL;
		};
		// YouTube video IDs are ASCII. Avoid building a UTF-8 array for them,
		// but preserve the byte hash for other IDs accepted by this helper.
		for (const auto ch : QStringView(trackId)) {
			const auto code = ch.unicode();
			if (code > 0x7F) {
				hash = kHashOffset;
				for (const auto byte : trackId.toUtf8()) {
					addByte(uchar(byte));
				}
				break;
			}
			addByte(uchar(code));
		}
		id = hash & kIdMask;
	}
	if (id > kIdMask) {
		return 0;
	}
	return kPrefix | id;
}

namespace {

void CollectionRequest(
		const QString &path,
		QUrlQuery query,
		Fn<void(std::vector<Track>)> done,
		bool includeUnavailable = false) {
	ApiGet(
		QString::fromLatin1(kApi) + path,
		std::move(query),
		[=](QByteArray data, QString error) {
			auto result = std::vector<Track>();
			if (error.isEmpty()) {
				const auto root = QJsonDocument::fromJson(data).object();
				for (const auto &value : root.value("collection").toArray()) {
					auto track = ParseTrack(value.toObject());
					track.unavailable = track.transcodingUrl.isEmpty();
					if (!track.id.isEmpty() && (!track.unavailable
						|| (includeUnavailable && !track.title.isEmpty()))) {
						result.push_back(std::move(track));
					}
				}
			}
			done(std::move(result));
		});
}

[[nodiscard]] bool NextCollectionQuery(
		const QUrl &endpoint,
		const QJsonObject &root,
		std::set<QString> &visited,
		QUrlQuery &query) {
	const auto next = QUrl(root.value("next_href").toString(), QUrl::StrictMode);
	if (!next.isValid()
		|| next.scheme() != endpoint.scheme()
		|| next.host() != endpoint.host()
		|| next.path() != endpoint.path()
		|| next.port(-1) != -1
		|| !next.userInfo().isEmpty()
		|| next.hasFragment()) {
		return false;
	}
	auto items = QUrlQuery(next).queryItems();
	items.removeIf([](const auto &item) { return item.first == u"client_id"_q; });
	std::sort(items.begin(), items.end());
	query = QUrlQuery();
	query.setQueryItems(items);
	return !query.isEmpty() && visited.insert(query.toString()).second;
}

struct ArtistTracksRequest {
	std::set<QString> visited;
	std::set<QString> ids;
	std::vector<Track> tracks;
	Fn<void(std::vector<Track>)> done;
	bool includeUnavailable = false;
};

void LoadArtistTracksPage(
		const QUrl &endpoint,
		QUrlQuery query,
		const std::shared_ptr<ArtistTracksRequest> &request) {
	ApiGet(endpoint.toString(), std::move(query), [=](
			QByteArray data,
			QString error) {
		if (error.isEmpty()) {
			const auto root = QJsonDocument::fromJson(data).object();
			for (const auto &value : root.value("collection").toArray()) {
				auto track = ParseTrack(value.toObject());
				track.unavailable = track.transcodingUrl.isEmpty();
				if (ValidTrackId(track.id)
					&& (!track.unavailable
						|| (request->includeUnavailable && !track.title.isEmpty()))
					&& request->ids.insert(track.id).second) {
					request->tracks.push_back(std::move(track));
				}
			}
			auto nextQuery = QUrlQuery();
			if (NextCollectionQuery(endpoint, root, request->visited, nextQuery)) {
				LoadArtistTracksPage(endpoint, std::move(nextQuery), request);
				return;
			}
		}
		request->done(std::move(request->tracks));
	});
}

} // namespace

void Resolve(
		const Track &track,
		Fn<void(Track, const QString &error)> done) {
	// id попадает в URL запроса: нечисловой id мог бы подменить путь.
	if (!ValidTrackId(track.id)) {
		done(track, QString::fromUtf8(Mokagram::Lang::Tr("некорректный id трека")));
		return;
	}
	ApiGet(
		QString::fromLatin1(kApi) + u"/tracks/"_q + track.id,
		QUrlQuery(),
		[=](QByteArray data, QString error) {
			if (!error.isEmpty()) {
				done(track, LegacyAudioPath(track.id).isEmpty() ? error : QString());
				return;
			}
			auto fresh = ParseTrack(QJsonDocument::fromJson(data).object());
			if (fresh.transcodingUrl.isEmpty() && LegacyAudioPath(track.id).isEmpty()) {
				done(track, QString::fromUtf8(Mokagram::Lang::Tr("трек недоступен (закрыт или удалён)")));
				return;
			}
			done(std::move(fresh), QString());
		});
}

void Related(
		const QString &trackId,
		int limit,
		Fn<void(std::vector<Track>)> done) {
	auto q = QUrlQuery();
	q.addQueryItem(u"limit"_q, QString::number(limit));
	CollectionRequest(u"/tracks/"_q + trackId + u"/related"_q, q, std::move(done));
}

void LoadRelatedPage(
		const QString &trackId,
		const QString &cursor,
		Fn<void(RelatedPage)> done) {
	const auto endpoint = QString::fromLatin1(kApi)
		+ u"/tracks/"_q + trackId + u"/related"_q;
	const auto url = QUrl(cursor.isEmpty() ? endpoint : cursor);
	if (!trackId.toULongLong()
		|| url.scheme() != u"https"_q
		|| url.host() != QUrl(endpoint).host()
		|| url.path() != QUrl(endpoint).path()) {
		done({ {}, {}, u"Invalid radio source"_q });
		return;
	}
	auto query = QUrlQuery(url);
	query.removeAllQueryItems(u"client_id"_q);
	if (cursor.isEmpty()) {
		query.addQueryItem(u"limit"_q, u"50"_q);
		query.addQueryItem(u"linked_partitioning"_q, u"1"_q);
	}
	ApiGet(endpoint, std::move(query), [=](QByteArray data, QString error) {
		auto result = RelatedPage();
		result.error = error;
		if (error.isEmpty()) {
			const auto document = QJsonDocument::fromJson(data);
			const auto root = document.object();
			if (!document.isObject() || !root.value("collection").isArray()) {
				result.error = u"Invalid radio response"_q;
			} else {
				result.next = root.value("next_href").toString();
				for (const auto &value : root.value("collection").toArray()) {
					auto track = ParseTrack(value.toObject());
					if (track.id.toULongLong() && !track.transcodingUrl.isEmpty()) {
						result.tracks.push_back(std::move(track));
					}
				}
			}
		}
		done(std::move(result));
	});
}

void UserTracks(
		const QString &userId,
		int limit,
		Fn<void(std::vector<Track>)> done,
		bool includeUnavailable) {
	if (!ValidTrackId(userId)) {
		done({});
		return;
	}
	auto query = QUrlQuery();
	const auto path = u"/users/"_q + userId + u"/tracks"_q;
	if (limit > 0) {
		query.addQueryItem(u"limit"_q, QString::number(limit));
		CollectionRequest(path, std::move(query), std::move(done), includeUnavailable);
		return;
	}
	query.addQueryItem(u"limit"_q, u"200"_q);
	query.addQueryItem(u"linked_partitioning"_q, u"1"_q);
	const auto request = std::make_shared<ArtistTracksRequest>();
	request->visited.insert(query.toString());
	request->done = std::move(done);
	request->includeUnavailable = includeUnavailable;
	LoadArtistTracksPage(QUrl(QString::fromLatin1(kApi) + path),
		std::move(query), request);
}

void LoadArtistInfo(
		const QString &userId,
		Fn<void(ArtistInfo)> done,
		bool refresh) {
	if (!ValidTrackId(userId)) {
		done({});
		return;
	}
	if (const auto i = ArtistInfoCache().find(userId);
		!refresh && i != ArtistInfoCache().end()) {
		TouchArtistInfo(i->second);
		done(i->second.info);
		return;
	}
	auto &pending = PendingArtistInfo();
	if (const auto i = pending.find(userId); i != pending.end()) {
		i->second.push_back(std::move(done));
		return;
	}
	pending[userId].push_back(std::move(done));
	ApiGet(
		QString::fromLatin1(kApi) + u"/users/"_q + userId,
		QUrlQuery(),
		[=](QByteArray data, QString error) {
			auto info = error.isEmpty()
				? ParseArtistInfo(QJsonDocument::fromJson(data).object(), userId)
				: ArtistInfo();
			if (!info.id.isEmpty()) {
				InsertArtistInfo(userId, info);
			}
			auto callbacks = std::move(PendingArtistInfo()[userId]);
			PendingArtistInfo().erase(userId);
			for (const auto &callback : callbacks) {
				callback(info);
			}
		});
}

void LoadArtistLinks(const QString &userId, Fn<void(QStringList)> done) {
	if (!ValidTrackId(userId)) {
		done({});
		return;
	}
	ApiGet(QString::fromLatin1(kApi) + u"/users/"_q + userId + u"/web-profiles"_q,
		QUrlQuery(), [=](QByteArray data, QString error) {
			auto links = QStringList();
			if (error.isEmpty()) {
				const auto doc = QJsonDocument::fromJson(data);
				const auto profiles = doc.isArray()
					? doc.array() : doc.object().value("collection").toArray();
				for (const auto &item : profiles) {
					const auto url = QUrl(item.toObject().value("url").toString(), QUrl::StrictMode);
					if (url.scheme() != u"https"_q || !url.isValid()
						|| url.host().isEmpty() || !url.userInfo().isEmpty()) continue;
					if (!links.contains(url.toString())) links.push_back(url.toString());
					if (links.size() == 10) break;
				}
			}
			done(std::move(links));
		});
}

QStringList TrackArtistNames(const Track &track) {
	const auto credit = track.artist.trimmed();
	if (credit.isEmpty()) {
		return {};
	}
	if (!ValidTrackId(track.id) || credit.compare(track.uploaderName, Qt::CaseInsensitive) == 0) {
		return { credit };
	}
	static const auto separator = QRegularExpression(
		u"\\s*,\\s*|\\s+(?:feat\\.?|ft\\.?)\\s+"_q,
		QRegularExpression::CaseInsensitiveOption);
	auto result = QStringList();
	auto seen = std::set<QString>();
	for (const auto &part : credit.split(separator, Qt::SkipEmptyParts)) {
		const auto name = part.trimmed();
		if (!name.isEmpty() && seen.insert(name.toCaseFolded()).second) {
			result.push_back(name);
		}
	}
	return result.empty() ? QStringList{ credit } : result;
}

void ResolveTrackArtist(
		const Track &track,
		const QString &name,
		Fn<void(ArtistInfo)> done) {
	const auto normalize = [](QString value) {
		static const auto separators = QRegularExpression(u"[^\\p{L}\\p{N}]+"_q);
		return value.normalized(QString::NormalizationForm_C).toCaseFolded()
			.replace(u'ё', u'е').remove(separators);
	};
	const auto matches = [=, target = normalize(name)](const QString &candidate) {
		return !target.isEmpty() && normalize(candidate) == target;
	};
	const auto findByName = [=] {
		auto query = QUrlQuery();
		query.addQueryItem(u"q"_q, name);
		query.addQueryItem(u"limit"_q, QString::number(kPageSize));
		query.addQueryItem(u"linked_partitioning"_q, u"1"_q);
		ApiGet(QString::fromLatin1(kApi) + u"/search/users"_q, std::move(query), [=](
				QByteArray data,
				QString error) {
			auto best = ArtistInfo();
			auto bestRank = std::tuple(false, qint64(0), false);
			if (error.isEmpty()) {
				const auto collection = QJsonDocument::fromJson(data).object().value("collection").toArray();
				for (const auto &value : collection) {
					const auto object = value.toObject();
					if (!matches(object.value("username").toString())
						&& !matches(object.value("full_name").toString())) {
						continue;
					}
					auto artist = ParseArtistInfo(object, QString());
					const auto rank = std::tuple(
						object.value("verified").toBool(),
						object.value("followers_count").toVariant().toLongLong(),
						!artist.bannerUrl.isEmpty());
					if (!artist.id.isEmpty() && (best.id.isEmpty() || rank > bestRank)) {
						best = std::move(artist);
						bestRank = rank;
					}
				}
			}
			if (!best.id.isEmpty()) {
				done(std::move(best));
				return;
			}
			SearchCatalog(name, SearchCategory::All, [=](std::vector<CatalogItem> items, QString) {
				for (auto &item : items) {
					if (const auto artist = std::get_if<ArtistInfo>(&item);
						artist && matches(artist->name)) {
						done(std::move(*artist));
						return;
					}
				}
				done({});
			});
		});
	};
	if (!ValidTrackId(track.artistId)
		|| (!track.uploaderName.isEmpty() && !matches(track.uploaderName))) {
		findByName();
		return;
	}
	LoadArtistInfo(track.artistId, [=](ArtistInfo info) {
		if (info.id == track.artistId && matches(info.name)) {
			done(std::move(info));
		} else if (matches(track.uploaderName)) {
			// The track identifies its uploader even if the profile was renamed
			// or cannot be fetched. Artwork must never select a different id.
			done(info.id == track.artistId
				? std::move(info)
				: ArtistInfo{ track.artistId, track.uploaderName, track.artistArtworkUrl, {} });
		} else {
			findByName();
		}
	});
}

void SearchLimited(
		const QString &query,
		int limit,
		Fn<void(std::vector<Track>)> done) {
	auto q = QUrlQuery();
	q.addQueryItem(u"q"_q, query);
	q.addQueryItem(u"limit"_q, QString::number(limit));
	CollectionRequest(u"/search/tracks"_q, q, std::move(done));
}

namespace {

[[nodiscard]] QString AlbumArtworkKey(const QUrl &parsed) {
	const auto path = parsed.path();
	static const auto variant = QRegularExpression(
		u"-(?:large|original|small|tiny|badge|crop|mini|t[0-9]+x[0-9]+)\\.[^.]+$"_q);
	const auto match = variant.match(path);
	return match.hasMatch()
		? path.left(match.capturedStart())
		: parsed.adjusted(QUrl::RemoveQuery | QUrl::RemoveFragment).toString();
}

[[nodiscard]] bool IsAlbumBackdrop(
		const QString &url,
		const QString &primaryUrl,
		const QString &primaryKey) {
	if (url.isEmpty() || url == primaryUrl) {
		return false;
	}
	const auto parsed = QUrl(url);
	return SafeMediaUrl(parsed) && AlbumArtworkKey(parsed) != primaryKey;
}

[[nodiscard]] Album ParseAlbum(const QJsonObject &object) {
	auto result = Album();
	result.id = ResourceId(object, u"id"_q);
	result.title = object.value("title").toString();
	const auto user = object.value("user").toObject();
	result.artist = user.value("username").toString();
	result.artistId = ResourceId(user, u"id"_q);
	const auto tracks = object.value("tracks").toArray();
	result.artworkUrl = object.value("artwork_url").toString();
	if (result.artworkUrl.isEmpty() && !tracks.isEmpty()) {
		result.artworkUrl = tracks.first().toObject().value("artwork_url").toString();
	}
	if (result.artworkUrl.isEmpty()) {
		result.artworkUrl = user.value("avatar_url").toString();
	}
	result.trackCount = object.value("track_count").toInt();
	auto type = object.value("set_type").toString().trimmed().toLower();
	if (type.isEmpty()) {
		type = object.value("playlist_type").toString().trimmed().toLower();
	}
	if (type == u"single"_q) {
		result.releaseKind = ReleaseKind::Single;
	} else if (type == u"ep"_q) {
		result.releaseKind = ReleaseKind::Ep;
	} else if (type == u"compilation"_q) {
		result.releaseKind = ReleaseKind::Compilation;
	} else if (type == u"album"_q || (type.isEmpty() && object.value("is_album").toBool())) {
		result.releaseKind = ReleaseKind::Album;
	}
	result.releaseDate = object.value("release_date").toString().left(10);
	if (result.releaseDate.isEmpty()) result.releaseDate = object.value("created_at").toString().left(10);
	result.releaseYear = object.value("release_year").toInt();
	if (result.releaseYear <= 0) {
		const auto releaseDate = object.value("release_date").toString();
		result.releaseYear = releaseDate.left(4).toInt();
	}
	const auto primaryKey = AlbumArtworkKey(QUrl(result.artworkUrl));
	auto complete = tracks.size() >= result.trackCount;
	for (const auto &value : tracks) {
		const auto track = value.toObject();
		const auto url = track.value("artwork_url").toString();
		if (IsAlbumBackdrop(url, result.artworkUrl, primaryKey)) {
			result.backdropArtworkUrl = url;
			return result;
		}
		complete = complete && track.contains("artwork_url");
	}
	if (complete) {
		result.backdropArtworkUrl = QString();
	}
	return result;
}

void AlbumsRequest(
		const QString &path,
		QUrlQuery query,
		Fn<void(std::vector<Album>, QString)> done) {
	ApiGet(
		QString::fromLatin1(kApi) + path,
		std::move(query),
		[=](QByteArray data, QString error) {
			auto result = std::vector<Album>();
			if (error.isEmpty()) {
				const auto root = QJsonDocument::fromJson(data).object();
				for (const auto &value : root.value("collection").toArray()) {
					auto album = ParseAlbum(value.toObject());
					if (ValidTrackId(album.id) && album.trackCount > 0) {
						result.push_back(std::move(album));
					}
				}
			}
			done(std::move(result), error);
		});
}

struct ArtistAlbumsRequest {
	QString userId;
	std::set<QString> visited;
	std::map<QString, size_t> ids;
	std::vector<Album> albums;
	Fn<void(std::vector<Album>)> done;
	bool supplementary = false;
};

void LoadArtistAlbumsPage(
		const QUrl &endpoint,
		QUrlQuery query,
		const std::shared_ptr<ArtistAlbumsRequest> &request) {
	ApiGet(endpoint.toString(), std::move(query), [=](
			QByteArray data,
			QString error) {
		if (error.isEmpty()) {
			const auto root = QJsonDocument::fromJson(data).object();
			for (const auto &value : root.value("collection").toArray()) {
				auto album = ParseAlbum(value.toObject());
				if (!ValidTrackId(album.id) || album.title.isEmpty()
					|| (request->supplementary && album.releaseKind == ReleaseKind::Unknown)) {
					continue;
				}
				const auto [entry, inserted] = request->ids.emplace(
					album.id, request->albums.size());
				if (inserted) {
					request->albums.push_back(std::move(album));
				} else if (auto &existing = request->albums[entry->second];
					existing.releaseKind == ReleaseKind::Unknown) {
					existing.releaseKind = album.releaseKind;
				}
			}
			auto nextQuery = QUrlQuery();
			if (NextCollectionQuery(endpoint, root, request->visited, nextQuery)) {
				LoadArtistAlbumsPage(endpoint, std::move(nextQuery), request);
				return;
			}
		}
		if (!request->supplementary) {
			// /albums may omit singles and EPs; /playlists also exposes those
			// native release sets. Unclassified curated playlists stay out.
			request->supplementary = true;
			auto query = QUrlQuery();
			query.addQueryItem(u"limit"_q, u"200"_q);
			query.addQueryItem(u"linked_partitioning"_q, u"1"_q);
			request->visited.clear();
			request->visited.insert(query.toString());
			const auto sets = QUrl(QString::fromLatin1(kApi)
				+ u"/users/"_q + request->userId + u"/playlists"_q);
			LoadArtistAlbumsPage(sets, std::move(query), request);
			return;
		}
		request->done(std::move(request->albums));
	});
}

// Подгружает треки по id пачками по 50 и дописывает в found.
void HydrateTracks(
		std::shared_ptr<std::map<QString, Track>> found,
		const QStringList &missing,
		qsizetype offset,
		Fn<void(QString)> done) {
	if (offset == missing.size()) {
		done(QString());
		return;
	}
	const auto chunk = missing.mid(offset, 50);
	const auto next = offset + chunk.size();
	auto q = QUrlQuery();
	q.addQueryItem(u"ids"_q, chunk.join(','));
	ApiGet(
		QString::fromLatin1(kApi) + u"/tracks"_q,
		q,
		[=](QByteArray data, QString error) {
			if (!error.isEmpty()) {
				done(error);
				return;
			}
			auto parseError = QJsonParseError();
			const auto json = QJsonDocument::fromJson(data, &parseError);
			if (parseError.error != QJsonParseError::NoError || !json.isArray()) {
				done(QString::fromUtf8(Mokagram::Lang::Tr("Не удалось загрузить треки альбома. Попробуйте снова.")));
				return;
			}
			for (const auto &value : json.array()) {
				auto track = ParseTrack(value.toObject());
				if (track.id.toULongLong() && !track.title.isEmpty()) {
					track.unavailable = track.transcodingUrl.isEmpty();
					(*found)[track.id] = std::move(track);
				}
			}
			HydrateTracks(found, missing, next, done);
		});
}

} // namespace

void SearchCatalog(
		const QString &query,
		SearchCategory category,
		Fn<void(std::vector<CatalogItem>, QString)> done) {
	auto path = u"/search"_q;
	switch (category) {
	case SearchCategory::All: break;
	case SearchCategory::Tracks: path += u"/tracks"_q; break;
	case SearchCategory::Playlists: path += u"/playlists_without_albums"_q; break;
	case SearchCategory::Albums: path += u"/albums"_q; break;
	case SearchCategory::Artists: path += u"/users"_q; break;
	}
	auto q = QUrlQuery();
	q.addQueryItem(u"q"_q, query);
	q.addQueryItem(u"limit"_q, QString::number(kPageSize));
	q.addQueryItem(u"linked_partitioning"_q, u"1"_q);
	ApiGet(QString::fromLatin1(kApi) + path, std::move(q), [=](
			QByteArray data,
			QString error) {
		auto items = std::vector<CatalogItem>();
		if (error.isEmpty()) {
			const auto collection = QJsonDocument::fromJson(data).object().value("collection");
			if (!collection.isArray()) {
				error = QString::fromUtf8(Mokagram::Lang::Tr("Не удалось загрузить результаты поиска SoundCloud."));
			} else {
				auto seen = std::set<std::pair<QString, QString>>();
				for (const auto &value : collection.toArray()) {
					const auto object = value.toObject();
					const auto kind = object.value("kind").toString();
					const auto id = ResourceId(object, u"id"_q);
					if (id.isEmpty() || !seen.emplace(kind, id).second) {
						continue;
					}
					if (kind == u"track"_q) {
						auto track = ParseTrack(object);
						if (!track.title.isEmpty() && !track.transcodingUrl.isEmpty()) {
							items.push_back(std::move(track));
						}
					} else if (kind == u"playlist"_q || kind == u"album"_q) {
						auto album = ParseAlbum(object);
						album.id = id;
						if (kind == u"album"_q || category == SearchCategory::Albums) {
							if (album.releaseKind == ReleaseKind::Unknown) {
								album.releaseKind = ReleaseKind::Album;
							}
						}
						if (!album.title.isEmpty() && album.trackCount > 0) {
							items.push_back(std::move(album));
						}
					} else if (kind == u"user"_q) {
						auto artist = ParseArtistInfo(object, id);
						if (!artist.name.isEmpty()) {
							items.push_back(std::move(artist));
						}
					}
				}
			}
		}
		if (category != SearchCategory::All || !error.isEmpty()) {
			done(std::move(items), std::move(error));
			return;
		}
		struct SupplementalResults {
			std::vector<CatalogItem> items;
			std::array<std::vector<CatalogItem>, 2> sets;
			int pending = 0;
		};
		const auto hasSet = [&](bool playlist) {
			return std::ranges::any_of(items, [=](const CatalogItem &item) {
				const auto album = std::get_if<Album>(&item);
				return album && (album->releaseKind == ReleaseKind::Unknown) == playlist;
			});
		};
		const auto missingPlaylist = !hasSet(true);
		const auto missingAlbum = !hasSet(false);
		if (!missingPlaylist && !missingAlbum) {
			done(std::move(items), {});
			return;
		}
		// Общая выдача может полностью состоять из треков и профилей.
		// Добавляем верхние результаты из отсутствующих категорий.
		const auto state = std::make_shared<SupplementalResults>();
		state->items = std::move(items);
		state->pending = int(missingPlaylist) + int(missingAlbum);
		const auto request = [=](SearchCategory kind, int index) {
			SearchCatalog(query, kind, [=](std::vector<CatalogItem> sets, QString) {
				state->sets[index] = std::move(sets);
				if (--state->pending != 0) {
					return;
				}
				auto position = std::min(size_t(2), state->items.size());
				for (auto i = 0; i != 2; ++i) {
					for (auto &list : state->sets) {
						if (i < int(list.size())) {
							state->items.insert(
								state->items.begin() + position++,
								std::move(list[i]));
						}
					}
				}
				done(std::move(state->items), {});
			});
		};
		if (missingPlaylist) {
			request(SearchCategory::Playlists, 0);
		}
		if (missingAlbum) {
			request(SearchCategory::Albums, 1);
		}
	});
}

void SearchAlbums(
		const QString &query,
		int limit,
		Fn<void(std::vector<Album>, QString error)> done) {
	auto q = QUrlQuery();
	q.addQueryItem(u"q"_q, query);
	q.addQueryItem(u"limit"_q, QString::number(limit));
	AlbumsRequest(u"/search/albums"_q, q, std::move(done));
}

void LoadArtistAlbums(
		const QString &userId,
		Fn<void(std::vector<Album>)> done) {
	if (!ValidTrackId(userId)) {
		done({});
		return;
	}
	const auto endpoint = QUrl(QString::fromLatin1(kApi)
		+ u"/users/"_q + userId + u"/albums"_q);
	auto query = QUrlQuery();
	query.addQueryItem(u"limit"_q, u"200"_q);
	query.addQueryItem(u"linked_partitioning"_q, u"1"_q);
	const auto request = std::make_shared<ArtistAlbumsRequest>();
	request->userId = userId;
	request->visited.insert(query.toString());
	request->done = std::move(done);
	LoadArtistAlbumsPage(endpoint, std::move(query), request);
}

void LoadDiscoverPlaylists(Fn<void(std::vector<Album>, QString error)> done) {
	auto q = QUrlQuery();
	q.addQueryItem(u"limit"_q, u"50"_q);
	q.addQueryItem(u"linked_partitioning"_q, u"1"_q);
	AlbumsRequest(u"/playlists/discovery"_q, q, [=](
			std::vector<Album> discovery,
			QString discoveryError) {
		if (!Account::IsLoggedIn()) {
			done(std::move(discovery), std::move(discoveryError));
			return;
		}
		auto accountQuery = QUrlQuery();
		accountQuery.addQueryItem(u"show_tracks"_q, u"false"_q);
		accountQuery.addQueryItem(u"linked_partitioning"_q, u"true"_q);
		accountQuery.addQueryItem(u"limit"_q, u"50"_q);
		ApiGet(
			QString::fromLatin1(kPublicApi) + u"/me/playlists"_q,
			accountQuery,
			[=](QByteArray data, QString accountError) mutable {
				if (accountError.isEmpty()) {
					const auto document = QJsonDocument::fromJson(data);
					const auto collection = document.isArray()
						? document.array()
						: document.object().value("collection").toArray();
					for (const auto &value : collection) {
						auto album = ParseAlbum(value.toObject());
						if (album.id != u"0"_q
							&& album.trackCount > 0
							&& std::none_of(discovery.begin(), discovery.end(), [&](const Album &other) {
								return other.id == album.id;
							})) {
							discovery.push_back(std::move(album));
						}
					}
				}
				if (!discovery.empty()) {
					accountError.clear();
				} else if (!discoveryError.isEmpty()) {
					accountError = discoveryError;
				}
				done(std::move(discovery), std::move(accountError));
			});
	});
}

void LoadTrending(
		int limit,
		Fn<void(std::vector<Track>, QString error)> done) {
	auto q = QUrlQuery();
	q.addQueryItem(u"kind"_q, u"trending"_q);
	q.addQueryItem(u"genre"_q, u"soundcloud:genres:all-music"_q);
	q.addQueryItem(u"limit"_q, QString::number(std::clamp(limit, 1, 50)));
	ApiGet(
		QString::fromLatin1(kApi) + u"/charts"_q,
		q,
		[=](QByteArray data, QString error) {
			auto tracks = std::vector<Track>();
			if (error.isEmpty()) {
				const auto document = QJsonDocument::fromJson(data);
				if (!document.isObject()) {
					error = QString::fromUtf8(Mokagram::Lang::Tr(
						"SoundCloud вернул некорректный чарт."));
				} else {
					for (const auto &value : document.object()
							.value("collection").toArray()) {
						const auto item = value.toObject();
						const auto object = item.value("track").isObject()
							? item.value("track").toObject()
							: item;
						auto track = ParseTrack(object);
						if (!track.id.isEmpty() && !track.transcodingUrl.isEmpty()) {
							tracks.push_back(std::move(track));
						}
					}
				}
			}
			done(std::move(tracks), std::move(error));
		});
}

void TrackAlbums(
		const QString &trackId,
		Fn<void(std::vector<Album>)> done) {
	auto q = QUrlQuery();
	q.addQueryItem(u"limit"_q, u"10"_q);
	AlbumsRequest(
		u"/tracks/"_q + trackId + u"/albums"_q,
		q,
		[=](std::vector<Album> albums, QString) { done(std::move(albums)); });
}

void TrackPlaylists(
		const QString &trackId,
		Fn<void(std::vector<Album>)> done) {
	auto q = QUrlQuery();
	q.addQueryItem(u"limit"_q, u"10"_q);
	AlbumsRequest(
		u"/tracks/"_q + trackId + u"/playlists"_q,
		q,
		[=](std::vector<Album> albums, QString) { done(std::move(albums)); });
}

void AlbumTracks(
		const QString &albumId,
		Fn<void(std::vector<Track>, QString error)> done) {
	if (albumId.startsWith(u"yt:"_q)) {
		LoadYouTubeMusicAlbum(albumId, std::move(done));
		return;
	}
	ApiGet(
		QString::fromLatin1(kApi) + u"/playlists/"_q + albumId,
		QUrlQuery(),
		[=](QByteArray data, QString error) {
			if (!error.isEmpty()) {
				done({}, error);
				return;
			}
			auto parseError = QJsonParseError();
			const auto json = QJsonDocument::fromJson(data, &parseError);
			if (parseError.error != QJsonParseError::NoError
				|| !json.isObject()
				|| !json.object().value("tracks").isArray()) {
				done({}, QString::fromUtf8(Mokagram::Lang::Tr("Не удалось загрузить треки альбома. Попробуйте снова.")));
				return;
			}
			const auto root = json.object();
			auto order = QStringList();
			auto missing = QStringList();
			const auto found = std::make_shared<std::map<QString, Track>>();
			for (const auto &value : root.value("tracks").toArray()) {
				const auto object = value.toObject();
				const auto id = QString::number(
					object.value("id").toVariant().toLongLong());
				order.push_back(id);
				if (id == u"0"_q) {
					continue;
				}
				if (object.value("title").toString().isEmpty()) {
					// The collection often contains ID-only stubs. Only the
					// presence of a stream matters until those rows are hydrated.
					if (!BestStream(object)) {
						missing.push_back(id);
					}
					continue;
				}
				auto track = ParseTrack(object);
				track.unavailable = track.transcodingUrl.isEmpty();
				if (track.unavailable) {
					missing.push_back(id);
				}
				(*found)[id] = std::move(track);
			}
			HydrateTracks(found, missing, 0, [=](QString error) {
				if (!error.isEmpty()) {
					done({}, error);
					return;
				}
				auto result = std::vector<Track>();
				for (const auto &id : order) {
					if (const auto i = found->find(id); i != found->end()) {
						result.push_back(i->second);
					}
				}
				done(std::move(result), QString());
			});
		});
}

void LoadAlbumBackdrop(const Album &album, Fn<void(QString)> done) {
	if (album.backdropArtworkUrl || !ValidTrackId(album.id)) {
		done(album.backdropArtworkUrl.value_or(QString()));
		return;
	}
	AlbumTracks(album.id, [=, primaryUrl = album.artworkUrl,
			primaryKey = AlbumArtworkKey(QUrl(album.artworkUrl))](
			std::vector<Track> tracks,
			QString error) {
		if (error.isEmpty()) {
			for (const auto &track : tracks) {
				if (track.artworkUrl != track.artistArtworkUrl
					&& IsAlbumBackdrop(track.artworkUrl, primaryUrl, primaryKey)) {
					done(track.artworkUrl);
					return;
				}
			}
		}
		done({});
	});
}

QString CacheDir() {
	return QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
		+ u"/mokagram_music"_q;
}

void LoadCachedAudio(
		const QString &key,
		const QString &cachedPath,
		Fn<void(AudioFileDone)> load,
		AudioFileDone done) {
	// Coalesce cache checks as well as downloads; all filesystem work is ordered.
	static auto loading = std::map<QString, std::vector<AudioFileDone>>();
	const auto [entry, started] = loading.try_emplace(key);
	entry->second.push_back(std::move(done));
	if (!started) return;
	const auto finish = [key](const QString &path, const QString &error) {
		const auto result = loading.extract(key);
		for (const auto &callback : result.mapped()) callback(path, error);
	};
	AudioCacheWorker().async([cachedPath, load = std::move(load), finish] {
		const auto cached = QFileInfo(cachedPath);
		if (cached.isFile() && cached.size() > 0) {
			TouchCacheFile(cachedPath);
			PostAudioFileResult(cachedPath, {}, finish);
			return;
		}
		crl::on_main([load, finish] {
			load([finish](const QString &path, const QString &error) {
				if (path.isEmpty() || !error.isEmpty()) {
					finish(path, error);
					return;
				}
				AudioCacheWorker().async([path, finish] {
					TouchCacheFile(path);
					// The lease keeps the new file alive while the UI starts playback.
					PostAudioFileResult(path, {}, finish);
					TrimAudioCache(path);
				});
			});
		});
	});
}

void Search(
		const QString &query,
		int offset,
		Fn<void(SearchResult)> done) {
	auto q = QUrlQuery();
	q.addQueryItem(u"q"_q, query);
	q.addQueryItem(u"limit"_q, QString::number(kPageSize));
	q.addQueryItem(u"offset"_q, QString::number(offset));
	ApiGet(
		QString::fromLatin1(kApi) + u"/search/tracks"_q,
		q,
		[=](QByteArray data, QString error) {
			auto result = SearchResult();
			if (!error.isEmpty()) {
				result.error = error;
				done(std::move(result));
				return;
			}
			const auto root = QJsonDocument::fromJson(data).object();
			for (const auto &value : root.value("collection").toArray()) {
				auto track = ParseTrack(value.toObject());
				if (!track.transcodingUrl.isEmpty()) {
					result.tracks.push_back(std::move(track));
				}
			}
			if (!root.value("next_href").toString().isEmpty()) {
				result.nextOffset = offset + kPageSize;
			}
			done(std::move(result));
		});
}

namespace {

void DownloadStream(const Track &track, AudioFileDone done) {
	const auto path = CachePath(track);
	const auto cached = QFileInfo(path);
	if (cached.isFile() && cached.size() > 0) {
		done(path, QString());
		return;
	}
	auto q = QUrlQuery();
	if (!track.authorization.isEmpty()) {
		q.addQueryItem(u"track_authorization"_q, track.authorization);
	}
	// Ссылка на транскодинг пришла из ответа API: проверяем перед загрузкой.
	if (!SafeMediaUrl(QUrl(track.transcodingUrl))) {
		done({}, QString::fromUtf8(Mokagram::Lang::Tr("сервер вернул недопустимую ссылку")));
		return;
	}
	ApiGet(track.transcodingUrl, q, [=](QByteArray data, QString error) {
		if (!error.isEmpty()) {
			done({}, error);
			return;
		}
		const auto url = QJsonDocument::fromJson(data).object()
			.value("url").toString();
		if (url.isEmpty()) {
			done({}, QString::fromUtf8(Mokagram::Lang::Tr("нет ссылки на поток")));
			return;
		}
		if (!SafeMediaUrl(QUrl(url))) {
			done({}, QString::fromUtf8(Mokagram::Lang::Tr("сервер вернул недопустимую ссылку")));
			return;
		}
		if (track.hls) {
			DownloadHls(url, path, done);
			return;
		}
		DownloadProgressiveAudio(url, path, done);
	});
}

void TryDownloadStreams(
		const Track &track,
		const std::shared_ptr<std::vector<TrackStream>> &streams,
		size_t index,
		const QString &firstError,
		AudioFileDone done) {
	if (index == streams->size()) {
		const auto path = LegacyAudioPath(track.id);
		if (!path.isEmpty()) {
			done(path, QString());
			return;
		}
		done({}, firstError);
		return;
	}
	const auto &stream = (*streams)[index];
	auto candidate = track;
	candidate.transcodingUrl = stream.url;
	candidate.extension = stream.extension;
	candidate.hls = stream.hls;
	DownloadStream(candidate, [=](const QString &path, const QString &error) {
		if (error.isEmpty()) {
			done(path, error);
		} else {
			TryDownloadStreams(track, streams, index + 1, firstError, done);
		}
	});
}

} // namespace

void Download(const Track &track, AudioFileDone done) {
	const auto path = CachePath(track);
	if (path.isEmpty()) {
		done({}, QString::fromUtf8(Mokagram::Lang::Tr("некорректный id трека")));
		return;
	}
	const auto cached = track.transcodingUrl.isEmpty() ? LegacyAudioPath(track.id) : path;
	LoadCachedAudio(path, cached, [=](AudioFileDone finish) {
		DownloadStream(track, [=](const QString &result, const QString &firstError) {
			if (firstError.isEmpty()) {
				finish(result, firstError);
				return;
			}
			ApiGet(QString::fromLatin1(kApi) + u"/tracks/"_q + track.id,
				QUrlQuery(),
				[=](QByteArray data, QString error) {
					const auto fresh = QJsonDocument::fromJson(data).object();
					auto streams = error.isEmpty()
						? ParseStreams(fresh)
						: std::vector<TrackStream>();
					auto refreshed = track;
					refreshed.authorization = fresh.value("track_authorization").toString();
					if (refreshed.authorization == track.authorization) {
						std::erase_if(streams, [&](const TrackStream &stream) {
							return stream.url == track.transcodingUrl;
						});
					}
					TryDownloadStreams(refreshed,
						std::make_shared<std::vector<TrackStream>>(std::move(streams)),
						0,
						firstError,
						finish);
				});
		});
	}, std::move(done));
}

namespace {

TrackComment ParseTrackComment(const QJsonObject &object) {
	const auto user = object.value("user").toObject();
	auto result = TrackComment();
	result.id = ResourceId(object, u"id"_q);
	result.author = user.value("username").toString();
	result.avatarUrl = user.value("avatar_url").toString();
	if (!SafeMediaUrl(QUrl(result.avatarUrl))) {
		result.avatarUrl.clear();
	}
	result.body = object.value("body").toString();
	const auto timestamp = object.value("timestamp");
	if (timestamp.isDouble()) {
		result.timestampMs = timestamp.toVariant().toLongLong();
	}
	return result;
}

} // namespace

void LoadTrackComments(
		const QString &trackId,
		const QString &cursor,
		Fn<void(TrackCommentsPage)> done) {
	const auto path = u"/tracks/"_q + trackId + u"/comments"_q;
	auto url = cursor.isEmpty()
		? QUrl(QString::fromLatin1(kApi) + path) : QUrl(cursor);
	if (!ValidTrackId(trackId) || !SafeMediaUrl(url)
		|| (url.host() != u"api-v2.soundcloud.com"_q
			&& url.host() != u"api.soundcloud.com"_q)
		|| url.path() != path) {
		done({ .error = QString::fromUtf8(Mokagram::Lang::Tr("некорректная ссылка SoundCloud")) });
		return;
	}
	auto query = QUrlQuery();
	if (cursor.isEmpty()) {
		query.addQueryItem(u"limit"_q, u"200"_q);
		if (url.host() == u"api-v2.soundcloud.com"_q) {
			// API сайта требует явных параметров списка комментариев.
			query.addQueryItem(u"sort"_q, u"track-timestamp"_q);
			query.addQueryItem(u"offset"_q, u"0"_q);
			query.addQueryItem(u"threaded"_q, u"0"_q);
		} else {
			query.addQueryItem(u"linked_partitioning"_q, u"true"_q);
		}
	}
	ApiGet(url.toString(), query, [=](QByteArray data, QString error) {
		auto result = TrackCommentsPage();
		if (!error.isEmpty()) {
			// QNetworkReply включает URL в errorString, он не нужен в интерфейсе.
			result.error = QString::fromUtf8(Mokagram::Lang::Tr("Не удалось загрузить комментарии"));
			const auto status = QRegularExpression(
				u"(?:HTTP |код )(\\d{3})"_q).match(error);
			if (status.hasMatch()) {
				result.error += u" (HTTP %1)"_q.arg(status.captured(1));
			}
		}
		if (result.error.isEmpty()) {
			auto parseError = QJsonParseError();
			const auto document = QJsonDocument::fromJson(data, &parseError);
			if (parseError.error != QJsonParseError::NoError
				|| (!document.isObject() && !document.isArray())) {
				result.error = QString::fromUtf8(Mokagram::Lang::Tr("Не удалось загрузить комментарии"));
			} else {
				const auto root = document.object();
				const auto list = document.isArray()
					? document.array() : root.value("collection").toArray();
				for (const auto &value : list) {
					auto comment = ParseTrackComment(value.toObject());
					if (!comment.id.isEmpty() && !comment.body.isEmpty()) {
						result.comments.push_back(std::move(comment));
					}
				}
				const auto next = QUrl(root.value("next_href").toString());
				if (SafeMediaUrl(next) && next.host() == url.host()
					&& next.path() == path && next != url) {
					result.next = next.toString();
				}
			}
		}
		done(std::move(result));
	});
}


namespace Account {
namespace {

rpl::event_stream<> &ChangesStream() {
	static auto result = rpl::event_stream<>();
	return result;
}

rpl::event_stream<QString> &LikeWriteErrorsStream() {
	static auto result = rpl::event_stream<QString>();
	return result;
}

QJsonObject &UserObject() {
	static auto result = []() -> QJsonObject {
		auto file = QFile(SessionFile());
		if (!file.open(QIODevice::ReadOnly)) {
			return {};
		}
		return QJsonDocument::fromJson(file.readAll()).object()
			.value("user").toObject();
	}();
	return result;
}

[[nodiscard]] Info ParseUser(const QJsonObject &object) {
	if (object.isEmpty()) {
		return {};
	}
	auto result = Info();
	result.id = ResourceId(object, u"id"_q);
	result.username = object.value("username").toString();
	result.avatarUrl = object.value("avatar_url").toString();
	if (result.avatarUrl.isEmpty()) {
		result.avatarUrl = object.value("permalink_url").toString();
	}
	return result;
}

void FetchUser(Fn<void(QString)> done) {
	const auto finish = [=](QByteArray data, QString error) {
		if (!error.isEmpty() || data.isEmpty()) {
			done(error.isEmpty()
				? u"SoundCloud вернул пустой профиль."_q
				: error);
			return;
		}
		const auto profile = QJsonDocument::fromJson(data).object();
		if (profile.isEmpty()) {
			done(u"SoundCloud вернул некорректный профиль."_q);
			return;
		}
		UserObject() = profile;
		done(QString());
	};
	ApiGet(QString::fromLatin1(kPublicApi) + u"/me"_q, QUrlQuery(),
		[=](QByteArray data, QString error) {
			if (error.contains(u"HTTP 403"_q)) {
				// Старые токены сайта иногда доступны только через его api-v2.
				ApiGet(QString::fromLatin1(kApi) + u"/me"_q, QUrlQuery(), finish);
			} else {
				finish(std::move(data), std::move(error));
			}
		});
}

[[nodiscard]] bool ValidApiUrl(const QString &url) {
	const auto parsed = QUrl(url);
	const auto host = parsed.host().toLower();
	return parsed.isValid()
		&& parsed.scheme() == u"https"_q
		&& parsed.userInfo().isEmpty()
		&& parsed.port(-1) == -1
		&& (host == u"api-v2.soundcloud.com"_q
			|| host == u"api.soundcloud.com"_q);
}

[[nodiscard]] QString LikesUrl(const QString &next) {
	if (!next.isEmpty()) {
		return ValidApiUrl(next) ? next : QString();
	}
	return QString::fromLatin1(kPublicApi) + u"/me/likes/tracks"_q;
}

struct SyncState {
	std::vector<Track> remote;
	std::set<QString> remoteIds;
	QString next;
	int pages = 0;
	int imported = 0;
	QString error;
	Fn<void(int, int, QString)> done;
};

struct PlaylistSyncEntry {
	RemotePlaylist playlist;
	QString resourceId;
	int trackCount = 0;
};

struct PlaylistCollectionPage {
	std::vector<PlaylistSyncEntry> playlists;
	QString next;
	QString error;
};

struct PlaylistSyncState {
	std::vector<PlaylistSyncEntry> playlists;
	std::vector<Track> likedTracks;
	std::set<QString> playlistIds;
	std::set<QString> likedTrackIds;
	QString userId;
	QString error;
	bool complete = true;
	bool likesComplete = true;
	bool refreshed = false;
	quint64 generation = 0;
};

struct PlaylistSyncControl {
	std::vector<Fn<void(int, int, QString)>> waiters;
	quint64 generation = 0;
	bool active = false;
};

PlaylistSyncControl &PlaylistSync() {
	static auto result = PlaylistSyncControl();
	return result;
}

void FinishPlaylistSync(quint64 generation, int playlists, int tracks, QString error) {
	auto &control = PlaylistSync();
	if (control.generation != generation) {
		return;
	}
	control.active = false;
	auto waiters = std::move(control.waiters);
	for (const auto &done : waiters) {
		if (done) done(playlists, tracks, error);
	}
}

void CancelPlaylistSync() {
	auto &control = PlaylistSync();
	if (!control.active) {
		return;
	}
	++control.generation;
	control.active = false;
	auto waiters = std::move(control.waiters);
	for (const auto &done : waiters) {
		if (done) done(0, 0, QString());
	}
}

void LoadPlaylistCollection(
		const QString &nextHref,
		bool liked,
		Fn<void(PlaylistCollectionPage)> done) {
	if (!nextHref.isEmpty() && !ValidApiUrl(nextHref)) {
		done({ .error = QString::fromUtf8(Mokagram::Lang::Tr(
			"некорректная ссылка SoundCloud")) });
		return;
	}
	const auto path = liked
		? u"/me/likes/playlists"_q
		: u"/me/playlists"_q;
	const auto url = nextHref.isEmpty()
		? QString::fromLatin1(kPublicApi) + path
		: nextHref;
	auto query = QUrlQuery();
	if (nextHref.isEmpty()) {
		query.addQueryItem(u"limit"_q, u"50"_q);
		query.addQueryItem(u"linked_partitioning"_q, u"true"_q);
	}
	const auto parse = [=](QByteArray data, QString error) {
		auto result = PlaylistCollectionPage();
		if (!error.isEmpty()) {
			result.error = error;
			done(std::move(result));
			return;
		}
		auto parseError = QJsonParseError();
		const auto json = QJsonDocument::fromJson(data, &parseError);
		if (parseError.error != QJsonParseError::NoError
			|| (!json.isObject() && !json.isArray())) {
			result.error = QString::fromUtf8(Mokagram::Lang::Tr(
				"SoundCloud вернул некорректный список плейлистов."));
			done(std::move(result));
			return;
		}
		const auto root = json.object();
		const auto values = json.isArray()
			? json.array()
			: root.value("collection").toArray();
		for (const auto &value : values) {
			auto object = value.toObject();
			if (object.contains(u"playlist"_q)) {
				object = object.value(u"playlist"_q).toObject();
			}
			const auto id = ResourceId(object, u"id"_q);
			const auto title = object.value(u"title"_q).toString().trimmed();
			if (id.isEmpty() || title.isEmpty()) {
				continue;
			}
			auto entry = PlaylistSyncEntry();
			entry.resourceId = id;
			entry.playlist.id = (liked ? u"liked-playlist:"_q : u"set:"_q) + id;
			entry.playlist.name = liked
				? QString::fromUtf8(Mokagram::Lang::Tr("Избранное: %1")).arg(title)
				: title;
			entry.trackCount = object.value(u"track_count"_q).toInt();
			for (const auto &trackValue : object.value(u"tracks"_q).toArray()) {
				auto track = ParseTrack(trackValue.toObject());
				if (!track.id.isEmpty() && !track.title.isEmpty()) {
					entry.playlist.tracks.push_back(std::move(track));
				}
			}
			entry.trackCount = std::max(
				entry.trackCount,
				int(entry.playlist.tracks.size()));
			result.playlists.push_back(std::move(entry));
		}
		const auto next = root.value(u"next_href"_q).toString();
		if (!next.isEmpty()) {
			if (ValidApiUrl(next)) {
				result.next = next;
			} else {
				result.error = QString::fromUtf8(Mokagram::Lang::Tr(
					"некорректная ссылка SoundCloud"));
			}
		}
		done(std::move(result));
	};
	ApiGet(url, query, [=](QByteArray data, QString error) {
		if (nextHref.isEmpty()
			&& error.contains(u"HTTP 403"_q)
			&& !User().id.isEmpty()) {
			const auto legacyPath = liked
				? u"/users/"_q + User().id + u"/likes/playlists"_q
				: u"/users/"_q + User().id + u"/playlists"_q;
			ApiGet(QString::fromLatin1(kApi) + legacyPath, QUrlQuery(), parse);
			return;
		}
		parse(std::move(data), std::move(error));
	});
}

void SetPlaylistSyncError(
		const std::shared_ptr<PlaylistSyncState> &state,
		const QString &error,
		bool likes = false) {
	if (state->error.isEmpty()
		|| (error.contains(u"HTTP 401"_q)
			&& !state->error.contains(u"HTTP 401"_q))) {
		state->error = error;
	}
	state->complete = false;
	if (likes) {
		state->likesComplete = false;
	}
}

void AppendPlaylistPage(
		const std::shared_ptr<PlaylistSyncState> &state,
		PlaylistCollectionPage page) {
	for (auto &entry : page.playlists) {
		if (state->playlistIds.contains(entry.resourceId)) {
			continue;
		}
		if (int(state->playlists.size()) >= kMaxSyncedPlaylists) {
			SetPlaylistSyncError(state, QString::fromUtf8(Mokagram::Lang::Tr(
				"Слишком много плейлистов для синхронизации.")));
			return;
		}
		state->playlistIds.insert(entry.resourceId);
		state->playlists.push_back(std::move(entry));
	}
}

void LoadPlaylistPages(
		const std::shared_ptr<PlaylistSyncState> &state,
		bool liked,
		Fn<void()> done) {
	const auto load = std::make_shared<Fn<void(QString, int)>>();
	const auto weak = std::weak_ptr<Fn<void(QString, int)>>(load);
	*load = [=](QString next, int pages) {
		const auto load = weak.lock();
		if (!load) return;
		if (pages >= kMaxPlaylistPages
			|| int(state->playlists.size()) >= kMaxSyncedPlaylists) {
			if (!next.isEmpty()
				|| int(state->playlists.size()) >= kMaxSyncedPlaylists) {
				SetPlaylistSyncError(state, QString::fromUtf8(Mokagram::Lang::Tr(
					"Список плейлистов обрезан по лимиту.")));
			}
			done();
			return;
		}
		LoadPlaylistCollection(next, liked, [=](PlaylistCollectionPage page) {
			if (!page.error.isEmpty()) {
				SetPlaylistSyncError(state, page.error);
				done();
				return;
			}
			const auto nextHref = page.next;
			AppendPlaylistPage(state, std::move(page));
			if (!nextHref.isEmpty()) {
				(*load)(nextHref, pages + 1);
			} else {
				done();
			}
		});
	};
	(*load)(QString(), 0);
}

void LoadLikedTrackPages(
		const std::shared_ptr<PlaylistSyncState> &state,
		Fn<void()> done) {
	const auto load = std::make_shared<Fn<void(QString, int)>>();
	const auto weak = std::weak_ptr<Fn<void(QString, int)>>(load);
	*load = [=](QString next, int pages) {
		const auto load = weak.lock();
		if (!load) return;
		if (pages >= kMaxLikesPages) {
			state->likesComplete = false;
			state->complete = false;
			state->error = state->error.isEmpty()
				? QString::fromUtf8(Mokagram::Lang::Tr(
					"Список лайков обрезан по лимиту."))
				: state->error;
			done();
			return;
		}
		LoadLikes(next, [=](LikesPage page) {
			if (!page.error.isEmpty()) {
				SetPlaylistSyncError(state, page.error, true);
				done();
				return;
			}
			for (auto &track : page.tracks) {
				if (!track.id.isEmpty()
					&& state->likedTrackIds.insert(track.id).second) {
					state->likedTracks.push_back(std::move(track));
				}
			}
			if (!page.next.isEmpty()) {
				(*load)(page.next, pages + 1);
			} else {
				done();
			}
		});
	};
	(*load)(QString(), 0);
}

void LoadPlaylistDetails(
		const std::shared_ptr<PlaylistSyncState> &state,
		Fn<void()> done) {
	const auto load = std::make_shared<Fn<void(int)>>();
	const auto weak = std::weak_ptr<Fn<void(int)>>(load);
	*load = [=](int index) {
		const auto load = weak.lock();
		if (!load) return;
		if (index >= int(state->playlists.size())) {
			done();
			return;
		}
		auto &entry = state->playlists[index];
		if (entry.trackCount <= int(entry.playlist.tracks.size())
			|| entry.resourceId.isEmpty()) {
			(*load)(index + 1);
			return;
		}
		AlbumTracks(entry.resourceId, [=](std::vector<Track> tracks, QString error) {
			if (!error.isEmpty()) {
				SetPlaylistSyncError(state, error);
				if (error.contains(u"HTTP 401"_q)) {
					done();
					return;
				}
			} else {
				state->playlists[index].playlist.tracks = std::move(tracks);
			}
			(*load)(index + 1);
		});
	};
	(*load)(0);
}

void BeginPlaylistSync(const std::shared_ptr<PlaylistSyncState> &state);

void FinishPlaylistSyncData(const std::shared_ptr<PlaylistSyncState> &state) {
	if (!IsLoggedIn() || User().id != state->userId) {
		FinishPlaylistSync(state->generation, 0, 0, QString());
		return;
	}
	if (!state->refreshed && state->error.contains(u"HTTP 401"_q)) {
		state->refreshed = true;
		RefreshSoundCloudToken([=](bool ok) {
			if (!ok || !IsLoggedIn() || User().id != state->userId) {
				FinishPlaylistSync(state->generation, 0, 0, state->error);
				return;
			}
			state->playlists.clear();
			state->likedTracks.clear();
			state->playlistIds.clear();
			state->likedTrackIds.clear();
			state->error.clear();
			state->complete = true;
			state->likesComplete = true;
			BeginPlaylistSync(state);
		});
		return;
	}

	auto remote = std::vector<RemotePlaylist>();
	remote.reserve(state->playlists.size() + (state->likesComplete ? 1 : 0));
	for (auto &entry : state->playlists) {
		remote.push_back(std::move(entry.playlist));
	}
	if (state->likesComplete) {
		auto likes = RemotePlaylist();
		likes.id = u"liked-tracks:"_q + state->userId;
		likes.name = QString::fromUtf8(Mokagram::Lang::Tr(
			"Понравившиеся треки SoundCloud"));
		likes.tracks = state->likedTracks;
		remote.push_back(std::move(likes));
	}
	const auto complete = state->complete && state->likesComplete;
	::Mokagram::Music::MergeRemotePlaylists(remote, complete);
	(void)::Mokagram::Music::MergeRemoteLikes(
		state->likedTracks,
		state->likesComplete);
	FinishPlaylistSync(
		state->generation,
		int(remote.size()),
		int(state->likedTracks.size()),
		state->error);
}

void BeginPlaylistSync(const std::shared_ptr<PlaylistSyncState> &state) {
	LoadPlaylistPages(state, false, [=] {
		if (state->error.contains(u"HTTP 401"_q)) {
			FinishPlaylistSyncData(state);
			return;
		}
		LoadPlaylistPages(state, true, [=] {
			if (state->error.contains(u"HTTP 401"_q)) {
				FinishPlaylistSyncData(state);
				return;
			}
			LoadLikedTrackPages(state, [=] {
				if (state->error.contains(u"HTTP 401"_q)) {
					FinishPlaylistSyncData(state);
					return;
				}
				LoadPlaylistDetails(state, [=] {
					FinishPlaylistSyncData(state);
				});
			});
		});
	});
}

} // namespace

bool IsLoggedIn() {
	return !AccountToken().isEmpty();
}

Info User() {
	return ParseUser(UserObject());
}

void Login(const QString &accessToken, Fn<void(QString)> done) {
	auto token = accessToken.trimmed();
	if (token.startsWith(u"TOKEN:"_q, Qt::CaseInsensitive)) {
		token = token.mid(6).trimmed();
	}
	if (!ValidSessionToken(token)) {
		done(u"Некорректный токен SoundCloud."_q);
		return;
	}
	const auto previousToken = AccountToken();
	const auto previousUser = UserObject();
	AccountToken() = token;
	UserObject() = QJsonObject();
	FetchUser([=](QString error) {
		if (!error.isEmpty()) {
			AccountToken() = previousToken;
			UserObject() = previousUser;
			if (previousToken.isEmpty()) {
				RemoveSessionFile();
			} else {
				SaveSessionFile(previousToken, previousUser);
			}
			ChangesStream().fire({});
			done(error);
			return;
		}
		SaveSessionFile(AccountToken(), UserObject());
		ChangesStream().fire({});
		done(QString());
	});
}

void Logout() {
	AccountToken().clear();
	UserObject() = QJsonObject();
	RemoveSessionFile();
	CancelPlaylistSync();
	ChangesStream().fire({});
	::Mokagram::Music::ClearRemoteLikes();
	::Mokagram::Music::ClearRemotePlaylists();
}

rpl::producer<> Changes() {
	return ChangesStream().events();
}

rpl::producer<QString> LikeWriteErrors() {
	return LikeWriteErrorsStream().events();
}

void LoadLikes(const QString &nextHref, Fn<void(LikesPage)> done) {
	if (!IsLoggedIn()) {
		done({ .error = QString::fromUtf8(Mokagram::Lang::Tr("нет аккаунта SoundCloud")) });
		return;
	}
	const auto url = LikesUrl(nextHref);
	if (url.isEmpty()) {
		done({ .error = QString::fromUtf8(Mokagram::Lang::Tr("некорректная ссылка SoundCloud")) });
		return;
	}
	auto query = QUrlQuery();
	if (nextHref.isEmpty()) {
		query.addQueryItem(u"limit"_q, u"200"_q);
		query.addQueryItem(u"linked_partitioning"_q, u"true"_q);
	}
	const auto parse = [=](QByteArray data, QString error) {
		auto result = LikesPage();
		if (!error.isEmpty()) {
			result.error = error;
			done(std::move(result));
			return;
		}
		auto parseError = QJsonParseError();
		const auto document = QJsonDocument::fromJson(data, &parseError);
		if (parseError.error != QJsonParseError::NoError
			|| !document.isObject()
			|| !document.object().value(u"collection"_q).isArray()) {
			result.error = QString::fromUtf8(Mokagram::Lang::Tr(
				"SoundCloud вернул некорректный список лайков."));
			done(std::move(result));
			return;
		}
		const auto root = document.object();
		for (const auto &value : root.value("collection").toArray()) {
			// Коллекция /likes — это лайки, а не треки: сам трек лежит в поле
			// "track". Плейлисты (kind like с "playlist") пропускаем.
			auto object = value.toObject();
			if (object.contains(u"track"_q)) {
				object = object.value(u"track"_q).toObject();
			}
			auto track = ParseTrack(object);
			if (!track.id.isEmpty() && !track.title.isEmpty()) {
				result.tracks.push_back(std::move(track));
			}
		}
		const auto next = root.value("next_href").toString();
		if (!next.isEmpty()) {
			if (ValidApiUrl(next)) {
				result.next = next;
			} else {
				result.error = QString::fromUtf8(Mokagram::Lang::Tr(
					"некорректная ссылка SoundCloud"));
			}
		}
		done(std::move(result));
	};
	ApiGet(url, query, [=](QByteArray data, QString error) {
		const auto info = User();
		if (error.contains(u"HTTP 403"_q)
			&& !info.id.isEmpty()
			&& QUrl(url).host() == u"api.soundcloud.com"_q) {
			// Для авторизации сайта пробуем его старый endpoint с найденным client_id.
			const auto legacy = QString::fromLatin1(kApi)
				+ u"/users/"_q + info.id + u"/likes"_q;
			ApiGet(legacy, QUrlQuery(), parse);
		} else {
			parse(std::move(data), std::move(error));
		}
	});
}

void SetTrackLiked(const QString &trackId, bool liked, bool refreshed) {
	if (!IsLoggedIn() || !ValidTrackId(trackId)) {
		return;
	}
	const auto failure = [=](
			int status,
			QNetworkReply::NetworkError networkError,
			QString networkMessage,
			QByteArray data) {
		if ((status == 401 || status == 403) && !refreshed) {
			// Сайт может отклонять устаревшую авторизацию и через 403.
			// Обновляем один раз, чтобы не зациклить запрещённый запрос.
			RefreshSoundCloudToken([=](bool ok) {
				if (ok) {
					SetTrackLiked(trackId, liked, true);
				} else {
					LikeWriteErrorsStream().fire(QString::fromUtf8(
						Mokagram::Lang::Tr("Вход в SoundCloud устарел: открой soundcloud.com в браузере и войди заново в mokaGram.")));
				}
			});
			return;
		}
		auto message = QString::fromUtf8(Mokagram::Lang::Tr(
			"SoundCloud не сохранил лайк"));
		if (status) {
			message += u" (HTTP "_q + QString::number(status) + u")"_q;
		} else if (networkError != QNetworkReply::NoError) {
			message += u": "_q + networkMessage;
		}
		const auto detail = ApiErrorDetail(data);
		if (!detail.isEmpty()) {
			message += u". "_q + detail;
		}
		LikeWriteErrorsStream().fire(std::move(message));
	};
	auto request = QNetworkRequest(QUrl(QString::fromLatin1(kPublicApi)
		+ u"/likes/tracks/soundcloud:tracks:"_q + trackId));
	request.setRawHeader("User-Agent", kUserAgent);
	request.setRawHeader(
		"Authorization",
		QByteArray("OAuth ") + AccountToken().toUtf8());
	// Заголовки запроса записи совпадают с запросами сайта.
	request.setRawHeader("Accept", "application/json, text/javascript, */*; q=0.01");
	request.setRawHeader("Accept-Language", "en-US,en;q=0.5");
	request.setRawHeader("Content-Type", "application/json");
	request.setRawHeader("Origin", "https://soundcloud.com");
	request.setRawHeader("Referer", "https://soundcloud.com/");
	request.setAttribute(
		QNetworkRequest::RedirectPolicyAttribute,
		QNetworkRequest::NoLessSafeRedirectPolicy);
	request.setTransferTimeout(20000);
	const auto reply = liked
		? Net(request.url()).post(request, QByteArray())
		: Net(request.url()).deleteResource(request);
	QObject::connect(reply, &QNetworkReply::finished, reply, [=] {
		const auto status = reply->attribute(
			QNetworkRequest::HttpStatusCodeAttribute).toInt();
		const auto networkError = reply->error();
		const auto networkMessage = reply->errorString();
		const auto data = reply->readAll();
		reply->deleteLater();
		if (status >= 200 && status < 300) {
			return;
		}
		const auto primaryStatus = status;
		const auto primaryNetworkError = networkError;
		const auto primaryNetworkMessage = networkMessage;
		const auto primaryData = data;
		const auto info = User();
		if (info.id.isEmpty()) {
			failure(primaryStatus, primaryNetworkError, primaryNetworkMessage, primaryData);
			return;
		}
		EnsureAnyClientId([=](bool ok) {
			if (!ok) {
				failure(primaryStatus, primaryNetworkError, primaryNetworkMessage, primaryData);
				return;
			}
			// api-v2 сайта: users/{id}/track_likes/{track}, PUT ставит лайк.
			auto url = QUrl(QString::fromLatin1(kApi)
				+ u"/users/"_q + info.id + u"/track_likes/"_q + trackId);
			auto query = QUrlQuery();
			query.addQueryItem(u"client_id"_q, ClientId());
			url.setQuery(query);
			auto legacyRequest = QNetworkRequest(url);
			legacyRequest.setRawHeader("User-Agent", kUserAgent);
			legacyRequest.setRawHeader(
				"Authorization",
				QByteArray("OAuth ") + AccountToken().toUtf8());
			legacyRequest.setRawHeader("Accept", "application/json, text/javascript, */*; q=0.01");
			legacyRequest.setRawHeader("Accept-Language", "en-US,en;q=0.5");
			legacyRequest.setRawHeader("Content-Type", "application/json");
			legacyRequest.setRawHeader("Origin", "https://soundcloud.com");
			legacyRequest.setRawHeader("Referer", "https://soundcloud.com/");
			legacyRequest.setTransferTimeout(20000);
			const auto legacyReply = liked
				? Net(legacyRequest.url()).put(legacyRequest, QByteArray())
				: Net(legacyRequest.url()).deleteResource(legacyRequest);
			QObject::connect(legacyReply, &QNetworkReply::finished, legacyReply, [=] {
				const auto legacyStatus = legacyReply->attribute(
					QNetworkRequest::HttpStatusCodeAttribute).toInt();
				const auto legacyError = legacyReply->error();
				const auto legacyMessage = legacyReply->errorString();
				const auto legacyData = legacyReply->readAll();
				legacyReply->deleteLater();
				if (legacyStatus >= 200 && legacyStatus < 300) {
					return;
				}
				failure(
					legacyStatus ? legacyStatus : primaryStatus,
					legacyError != QNetworkReply::NoError
						? legacyError
						: primaryNetworkError,
					legacyError != QNetworkReply::NoError
						? legacyMessage
						: primaryNetworkMessage,
					legacyData.isEmpty() ? primaryData : legacyData);
			});
		}, refreshed);
	});
}

void SyncLikes(
		Fn<void(int remote, int pushed, QString error)> done,
		bool refreshed) {
	auto state = std::make_shared<SyncState>();
	state->done = std::move(done);
	if (!IsLoggedIn()) {
		if (state->done) {
			state->done(0, 0, QString());
		}
		return;
	}
	const auto load = std::make_shared<Fn<void()>>();
	const auto weak = std::weak_ptr<Fn<void()>>(load);
	*load = [=] {
		const auto load = weak.lock();
		if (!load) return;
		// Лимит страниц: применяем собранное, не ждём бесконечности.
		++state->pages;
		LoadLikes(state->next, [=](LikesPage page) {
			if (!page.error.isEmpty()) {
				state->error = page.error;
				state->next.clear();
			} else {
				state->imported += ::Mokagram::Music::MergeRemoteLikes(
					page.tracks,
					false);
				for (auto &track : page.tracks) {
					if (state->remoteIds.insert(track.id).second) {
						state->remote.push_back(std::move(track));
					}
				}
				state->next = page.next;
			}
			if (!state->next.isEmpty() && state->pages < kMaxLikesPages) {
				(*load)();
				return;
			}
			if (!state->error.isEmpty()) {
				if (!refreshed && state->error.contains(u"HTTP 401"_q)) {
					// Токен входа живёт сутки: берём свежий из браузера.
					RefreshSoundCloudToken([=](bool ok) {
						if (ok) {
							SyncLikes(state->done, true);
						} else if (state->done) {
							state->done(0, 0, state->error);
						}
					});
					return;
				}
				if (state->done) {
					state->done(0, 0, state->error);
				}
				return;
			}
			// 1) Лайки из аккаунта в локальные, без повторного копирования.
			const auto complete = state->next.isEmpty();
			const auto imported = state->imported
				+ ::Mokagram::Music::MergeRemoteLikes(state->remote, complete);
			NotifyLikesChanged();
			// 2) Локальные лайки, которых нет в аккаунте, — в аккаунт.
			auto pushed = 0;
			for (const auto &track : LikedTracks()) {
				if (!complete) {
					break;
				}
				if (pushed >= kMaxPushedLikes) {
					break;
				}
				if (!ValidTrackId(track.id) || state->remoteIds.contains(track.id)) {
					continue;
				}
				SetTrackLiked(track.id, true);
				++pushed;
			}
			if (state->done) {
				state->done(imported, pushed, QString());
			}
		});
	};
	(*load)();
}

void SyncPlaylists(Fn<void(int playlists, int tracks, QString error)> done) {
	if (!IsLoggedIn()) {
		if (done) done(0, 0, QString());
		return;
	}
	auto &control = PlaylistSync();
	if (done) {
		control.waiters.push_back(std::move(done));
	}
	if (control.active) {
		return;
	}
	control.active = true;
	const auto state = std::make_shared<PlaylistSyncState>();
	state->generation = ++control.generation;
	state->userId = User().id;
	BeginPlaylistSync(state);
}

} // namespace Account

} // namespace Mokagram::Music
