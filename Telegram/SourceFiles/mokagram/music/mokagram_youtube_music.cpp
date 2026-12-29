// This file is part of mokaGram, https://github.com/mokagram/mokagram
// (c) 2026 mokaGram contributors. GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
#include "mokagram/music/mokagram_youtube_music.h"

#include "logs.h"
#include "mokagram/lang/mokagram_lang.h"
#include "mokagram/music/mokagram_soundcloud.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QCryptographicHash>
#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QDirIterator>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonParseError>
#include <QtCore/QPointer>
#include <QtCore/QProcess>
#include <QtCore/QRegularExpression>
#include <QtCore/QStandardPaths>
#include <QtCore/QTemporaryDir>
#include <QtCore/QSet>
#include <QtCore/QSettings>
#include <QtCore/QTimer>
#include <QtCore/QUrlQuery>
#include <QtGui/QImage>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <deque>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace Mokagram::Music {
namespace {

constexpr auto kOrigin = "https://music.youtube.com";
constexpr auto kSongFilter = "Eg-KAQwIARAAGAAgACgAMABqChAEEAMQCRAFEAo%3D";
constexpr auto kVideoFilter = "EgWKAQIQAWoMEA4QChADEAQQCRAF";
constexpr auto kVideoCacheDays = 7;
constexpr auto kVideoLimit = 200 * 1024 * 1024;
constexpr auto kResponseLimit = 4 * 1024 * 1024;
constexpr auto kAudioLimit = 100 * 1024 * 1024;
constexpr auto kAudioExtensions = { "m4a", "webm" };

struct CatalogConfig {
	QString key;
	QJsonObject client;
	qint64 expires = 0;
};

CatalogConfig &Config() {
	static auto config = CatalogConfig();
	return config;
}

void CatalogRequest(
		const QUrl &url,
		QJsonObject body,
		Fn<void(QByteArray)> done,
		Fn<void(QString)> failed = nullptr) {
	static const auto net = new QNetworkAccessManager(QCoreApplication::instance());
	auto request = QNetworkRequest(url);
	request.setRawHeader("User-Agent", "Mozilla/5.0 (X11; Linux x86_64; rv:128.0) Gecko/20100101 Firefox/128.0");
	request.setRawHeader("Accept-Language", "en-US,en;q=0.9");
	request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::UserVerifiedRedirectPolicy);
	request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
	request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
	request.setTransferTimeout(10000);
	const auto bootstrap = body.isEmpty();
	if (!bootstrap) {
		request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
		request.setRawHeader("Origin", kOrigin);
	}
	const auto reply = bootstrap
		? net->get(request)
		: net->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
	QObject::connect(reply, &QNetworkReply::redirected, reply, [=](const QUrl &target) {
		const auto host = target.host();
		if (target.scheme() == u"https"_q && target.port(443) == 443 && target.userInfo().isEmpty()
			&& (host == u"music.youtube.com"_q || (bootstrap && host == u"consent.youtube.com"_q))) {
			reply->redirectAllowed();
		} else {
			reply->abort();
		}
	});
	reply->setReadBufferSize(kResponseLimit + 1);
	QObject::connect(reply, &QNetworkReply::downloadProgress, reply, [=](qint64 received, qint64 total) {
		if (received > kResponseLimit || total > kResponseLimit) reply->abort();
	});
	QObject::connect(reply, &QNetworkReply::finished, reply, [=] {
		const auto error = reply->error();
		const auto message = reply->errorString();
		const auto data = error == QNetworkReply::NoError ? reply->readAll() : QByteArray();
		reply->deleteLater();
		if (failed && (error != QNetworkReply::NoError || data.size() > kResponseLimit)) {
			failed(error != QNetworkReply::NoError
				? u"YouTube Music: "_q + message
				: u"YouTube Music response exceeded the size limit."_q);
		} else {
			done(data.size() <= kResponseLimit ? data : QByteArray());
		}
	});
}

struct CatalogConfigWaiter {
	Fn<void(CatalogConfig)> done;
	Fn<void(QString)> failed;
};

std::vector<CatalogConfigWaiter> &PendingCatalogConfig() {
	static auto pending = std::vector<CatalogConfigWaiter>();
	return pending;
}

void CompleteCatalogConfig(CatalogConfig config, const QString &error = {}) {
	auto pending = std::exchange(PendingCatalogConfig(), {});
	for (const auto &waiter : pending) {
		if (!error.isEmpty() && waiter.failed) {
			waiter.failed(error);
		} else {
			waiter.done(config);
		}
	}
}

void LoadCatalogConfig(
		Fn<void(CatalogConfig)> done,
		Fn<void(QString)> failed = nullptr) {
	const auto now = QDateTime::currentSecsSinceEpoch();
	if (Config().expires > now) {
		done(Config());
		return;
	}
	auto &pending = PendingCatalogConfig();
	pending.push_back({ std::move(done), std::move(failed) });
	if (pending.size() != 1) return;
	CatalogRequest(QUrl(QString::fromLatin1(kOrigin) + u"/?hl=en"_q), {}, [=](QByteArray page) {
		const auto html = QString::fromUtf8(page);
		const auto field = [&](const QString &name) {
			return QRegularExpression(u"\"%1\"\\s*:\\s*\"([^\"]+)\""_q.arg(name))
				.match(html).captured(1);
		};
		const auto key = field(u"INNERTUBE_API_KEY"_q);
		const auto name = field(u"INNERTUBE_CLIENT_NAME"_q);
		const auto version = field(u"INNERTUBE_CLIENT_VERSION"_q);
		if (key.isEmpty() || name.isEmpty() || version.isEmpty()) {
			CompleteCatalogConfig({}, u"Could not parse YouTube Music client configuration."_q);
			return;
		}
		Config() = {
			.key = key,
			.client = QJsonObject{
				{ "clientName", name },
				{ "clientVersion", version },
				{ "visitorData", field(u"VISITOR_DATA"_q) },
				{ "hl", "en" },
			},
			.expires = now + 6 * 60 * 60,
		};
		CompleteCatalogConfig(Config());
	}, [](QString error) {
		CompleteCatalogConfig({}, error);
	});
}

[[nodiscard]] QString MatchText(QString text) {
	static const auto separators = QRegularExpression(u"[^\\p{L}\\p{N}]+"_q);
	return text.normalized(QString::NormalizationForm_KC).toCaseFolded().remove(separators);
}

[[nodiscard]] int ReadSeconds(const QString &value) {
	// Match the old h:mm:ss/m:ss grammar and its optional final newline.
	const auto end = value.size() - (value.endsWith(u'\n') ? 1 : 0);
	auto sections = 0;
	auto preceding = 0;
	auto digits = 0;
	auto number = 0;
	for (auto i = qsizetype(0); i < end; ++i) {
		const auto unit = value.at(i).unicode();
		if (unit == u':' && digits && sections < 2) {
			preceding = preceding * 60 + number;
			++sections;
			digits = number = 0;
		} else if (unit >= u'0' && unit <= u'9' && digits < 3) {
			number = number * 10 + (unit - u'0');
			++digits;
		} else {
			return 0;
		}
	}
	return (sections && digits == 2 && number < 60)
		? preceding * 60 + number
		: 0;
}

[[nodiscard]] qint64 ReadPlays(const QString &text) {
	// Каталог запрашивается с hl=en. Значение может быть округлено самим YouTube Music.
	static const auto pattern = QRegularExpression(
		u"^(?:(\\d+|\\d{1,3}(?:,\\d{3})+)"
		u"|(\\d+(?:\\.\\d+)?)([KMB]))\\s+plays?$"_q);
	const auto trimmed = QStringView(text).trimmed();
	// Most runs contain credits or a duration, not a playback count.
	if (!trimmed.endsWith(u"play") && !trimmed.endsWith(u"plays")) return 0;
	const auto match = pattern.matchView(trimmed);
	if (!match.hasMatch()) {
		return 0;
	}
	if (match.captured(3).isEmpty()) {
		return match.captured(1).remove(u',').toLongLong();
	}
	const auto suffix = match.captured(3).front();
	const auto multiplier = (suffix == u'B') ? 1e9 : (suffix == u'M') ? 1e6 : 1e3;
	const auto count = std::round(match.captured(2).toDouble() * multiplier);
	return (count < double(std::numeric_limits<qint64>::max())) ? qint64(count) : 0;
}

[[nodiscard]] QString WatchVideoType(const QJsonObject &watch) {
	return watch.value("watchEndpointMusicSupportedConfigs").toObject()
		.value("watchEndpointMusicConfig").toObject()
		.value("musicVideoType").toString();
}

[[nodiscard]] QString VideoType(const QJsonObject &object) {
	return WatchVideoType(object.value("navigationEndpoint").toObject()
		.value("watchEndpoint").toObject());
}

[[nodiscard]] QJsonObject PlayWatchEndpoint(const QJsonObject &row) {
	return row.value("overlay").toObject()
		.value("musicItemThumbnailOverlayRenderer").toObject()
		.value("content").toObject().value("musicPlayButtonRenderer").toObject()
		.value("playNavigationEndpoint").toObject().value("watchEndpoint").toObject();
}

[[nodiscard]] bool IsYouTubeIdChar(QChar ch) {
	const auto c = ch.unicode();
	return (c >= u'A' && c <= u'Z')
		|| (c >= u'a' && c <= u'z')
		|| (c >= u'0' && c <= u'9')
		|| c == u'_' || c == u'-';
}

[[nodiscard]] bool ValidVideoId(const QString &id) {
	// Preserve the regular expression's acceptance of one terminal LF.
	const auto size = id.size() - (id.endsWith(u'\n') ? 1 : 0);
	if (size != 11) return false;
	for (auto i = qsizetype(0); i != size; ++i) {
		if (!IsYouTubeIdChar(id.at(i))) return false;
	}
	return true;
}

[[nodiscard]] QString RowVideoId(const QJsonObject &row);
[[nodiscard]] QString NativeText(const QJsonObject &object);

// Keep word boundaries: a track named "3 бара" must not match "13 бара".
[[nodiscard]] QString ClipWords(QString text) {
	static const auto separators = QRegularExpression(u"[^\\p{L}\\p{N}]+"_q);
	return text.normalized(QString::NormalizationForm_KC).toCaseFolded()
		.replace(u'ё', u'е').replace(separators, u" "_q).trimmed();
}

[[nodiscard]] bool ContainsClipWords(const QString &text, const QString &phrase) {
	return !phrase.isEmpty() && (u' ' + text + u' ').contains(u' ' + phrase + u' ');
}

[[nodiscard]] bool AlternateClipTitle(const QString &name, const QString &title) {
	static const auto alternate = QRegularExpression(
		u"(?:^| )(lyrics?|lyric video|visuali[sz]er|reaction|reacts|instrumental|karaoke|"
		u"remix|cover|slowed|reverb|sp(?:ed|eed) up|nightcore|live|tour version|acoustic|"
		u"breakdown|fan made|audio only|official audio|snippet|teaser|"
		u"караоке|реакция|смотрит|разбор|инструментал|ремикс|кавер|текст песни|"
		u"официальное аудио|минус|концерт|акустическая версия|недо клип|"
		u"под песню|фан клип|тизер|пародия|неофициальн(?:ый|ое)|not official|unofficial)(?: |$)"_q);
	auto qualifiers = u' ' + ClipWords(name) + u' ';
	qualifiers.replace(u' ' + ClipWords(title) + u' ', u" "_q);
	return alternate.match(qualifiers).hasMatch();
}

[[nodiscard]] bool MatchesPrefixedVideoTitle(
		const QString &name,
		const QString &artist,
		const QString &title,
		const QStringList &artists) {
	for (auto i = qsizetype(1); i + 1 < name.size(); ++i) {
		const auto unit = name.at(i);
		if ((unit == u'-' || unit == u'\u2013' || unit == u'\u2014')
			&& name.at(i - 1).isSpace()
			&& name.at(i + 1).isSpace()
			&& MatchText(name.mid(i + 1)) == title) {
			const auto prefix = ClipWords(name.left(i));
			return MatchText(prefix) == artist || (!artists.empty()
				&& std::ranges::all_of(artists, [&](const QString &credit) {
					return ContainsClipWords(prefix, credit);
				}));
		}
	}
	return false;
}

struct Match {
	QString id;
	int delta = 13;
	QString prefixedId;
	int prefixedDelta = std::numeric_limits<int>::max();
};

void FindTrack(
		const QJsonValue &value,
		const QString &title,
		const QString &artist,
		int seconds,
		bool video,
		Match &best,
		const QString &rawTitle,
		const QStringList &videoArtists) {
	if (best.delta == 0) return;
	if (value.isArray()) {
		for (const auto &child : value.toArray()) {
			FindTrack(child, title, artist, seconds, video, best, rawTitle, videoArtists);
			if (best.delta == 0) return;
		}
		return;
	}
	if (!value.isObject()) return;
	const auto object = value.toObject();
	const auto row = object.value("musicResponsiveListItemRenderer").toObject();
	if (row.isEmpty()) {
		for (auto i = object.constBegin(); i != object.constEnd(); ++i) {
			FindTrack(i.value(), title, artist, seconds, video, best, rawTitle, videoArtists);
			if (best.delta == 0) return;
		}
		return;
	}
	auto id = video
		? RowVideoId(row)
		: row.value("playlistItemData").toObject().value("videoId").toString();
	const auto expectedType = video ? u"MUSIC_VIDEO_TYPE_OMV"_q : u"MUSIC_VIDEO_TYPE_ATV"_q;
	const auto linkedVideoType = u"MUSIC_VIDEO_TYPE_OFFICIAL_SOURCE_MUSIC"_q;
	const auto allowed = [&](const QString &t) {
		return t == expectedType || (video && t == linkedVideoType);
	};
	auto type = VideoType(row);
	if (video) {
		const auto watch = PlayWatchEndpoint(row);
		if (const auto playId = watch.value("videoId").toString(); !playId.isEmpty()) {
			id = playId;
		}
		if (const auto playType = WatchVideoType(watch); !playType.isEmpty()) {
			type = playType;
		}
		if (row.value("musicItemRendererDisplayPolicy").toString()
			== u"MUSIC_ITEM_RENDERER_DISPLAY_POLICY_GREY_OUT"_q) {
			return;
		}
	}
	if (!ValidVideoId(id) || (!type.isEmpty() && !allowed(type))) return;
	const auto columns = row.value("flexColumns").toArray();
	if (columns.size() < 2) return;
	const auto runs = [&](int index) {
		return columns.at(index).toObject().value("musicResponsiveListItemFlexColumnRenderer")
			.toObject().value("text").toObject().value("runs").toArray();
	};
	auto name = QString();
	for (const auto &entry : runs(0)) {
		const auto run = entry.toObject();
		const auto runType = VideoType(run);
		if (!runType.isEmpty() && !allowed(runType)) return;
		if (type.isEmpty()) type = runType;
		name += run.value("text").toString();
	}
	if (video) {
		if (!allowed(type) || AlternateClipTitle(name, rawTitle)) return;
		static const auto suffix = QRegularExpression(
			u"\\s*[\\[(]official (?:music )?video[\\])]\\s*$"_q,
			QRegularExpression::CaseInsensitiveOption);
		name.remove(suffix);
	}
	const auto prefixed = (MatchText(name) != title);
	if (prefixed && (!video || !MatchesPrefixedVideoTitle(name, artist, title, videoArtists))) {
		return;
	}
	auto credits = QStringList();
	auto firstCredit = QString();
	auto duration = 0;
	const auto readByline = [&](const QJsonArray &byline) {
		for (const auto &entry : byline) {
			const auto run = entry.toObject();
			const auto text = run.value("text").toString().trimmed();
			const auto channel = run.value("navigationEndpoint").toObject()
				.value("browseEndpoint").toObject().value("browseId").toString();
			if (channel.startsWith(u"UC"_q)) credits.push_back(text);
			if (const auto length = ReadSeconds(text)) {
				duration = length;
			} else if (firstCredit.isEmpty() && text != u"Song"_q && (!video || text != u"Video"_q)
				&& !MatchText(text).isEmpty()) {
				firstCredit = text;
			}
		}
	};
	readByline(runs(1));
	if (video && columns.size() > 2) {
		readByline(runs(2));
	}
	const auto orderedArtist = MatchText(credits.empty() ? firstCredit : credits.join(u", "_q));
	if (orderedArtist != artist) {
		if (!video) return;
		auto reported = credits.empty() ? QStringList{ firstCredit } : credits;
		for (auto &credit : reported) credit = ClipWords(std::move(credit));
		const auto sameArtists = !videoArtists.empty() && std::ranges::all_of(videoArtists,
			[&](const QString &credit) { return reported.contains(credit); });
		// Videos uploaded by a label can credit only the label in the
		// byline. An exact song title and all artists in the prefix is
		// sufficient for an asset YouTube Music classifies as an OMV.
		if (!sameArtists && !(prefixed && type == expectedType)) return;
	}
	if (video && !duration) {
		for (const auto &column : row.value("fixedColumns").toArray()) {
			const auto text = column.toObject()
				.value("musicResponsiveListItemFixedColumnRenderer").toObject()
				.value("text").toObject();
			if (const auto length = ReadSeconds(NativeText(text))) {
				duration = length;
				break;
			}
		}
	}
	if (seconds > 0 && duration == 0) return;
	const auto delta = seconds > 0 ? std::abs(duration - seconds) : 0;
	if (video) {
		// This type can also identify teasers and Shorts.
		if (type == linkedVideoType && (seconds <= 0 || duration < 60 || delta > 12)) return;
		if (type == expectedType && seconds > 0 && delta > (prefixed ? 35 : 20)) return;
	}
	if (prefixed) {
		// Prefer any unprefixed match over this optional title fallback.
		if (delta < best.prefixedDelta) {
			best.prefixedId = std::move(id);
			best.prefixedDelta = delta;
		}
	} else if (delta < best.delta) {
		best.id = std::move(id);
		best.delta = delta;
	}
}

[[nodiscard]] QString RowVideoId(const QJsonObject &row) {
	auto id = row.value("playlistItemData").toObject()
		.value("videoId").toString();
	if (ValidVideoId(id)) return id;
	id = row.value("navigationEndpoint").toObject()
		.value("watchEndpoint").toObject()
		.value("videoId").toString();
	return ValidVideoId(id) ? id : QString();
}

[[nodiscard]] QString LargestThumbnail(const QJsonArray &list) {
	auto result = QString();
	auto bestWidth = -1;
	for (const auto &value : list) {
		const auto thumb = value.toObject();
		const auto url = thumb.value("url").toString();
		const auto width = thumb.value("width").toInt();
		if (!url.isEmpty() && width >= bestWidth) {
			bestWidth = width;
			result = url;
		}
	}
	return result;
}

[[nodiscard]] Track CatalogTrack(const QString &id, QString thumbnail) {
	if (thumbnail.isEmpty()) {
		thumbnail = u"https://i.ytimg.com/vi/"_q + id + u"/hqdefault.jpg"_q;
	}
	auto track = Track();
	track.id = u"yt:"_q + id;
	track.videoId = id;
	track.artworkUrl = std::move(thumbnail);
	track.permalink = QString::fromLatin1(kOrigin) + u"/watch?v="_q + id;
	track.unavailable = true;
	return track;
}

[[nodiscard]] bool IsArtistBrowseId(const QString &id) {
	static const auto valid = QRegularExpression(u"^UC[A-Za-z0-9_-]{22}$"_q);
	return valid.match(id).hasMatch();
}

[[nodiscard]] bool IsAlbumBrowseId(const QString &id) {
	static const auto valid = QRegularExpression(u"^MPRE[A-Za-z0-9_-]+$"_q);
	return valid.match(id).hasMatch();
}

[[nodiscard]] QJsonObject BrowseEndpoint(const QJsonObject &object) {
	return object.value("navigationEndpoint").toObject().value("browseEndpoint").toObject();
}

[[nodiscard]] QString NativeText(const QJsonObject &object) {
	auto result = object.value("simpleText").toString();
	for (const auto &run : object.value("runs").toArray()) {
		result += run.toObject().value("text").toString();
	}
	return result.trimmed();
}

[[nodiscard]] QJsonArray FlexRuns(const QJsonArray &columns, int index) {
	return columns.at(index).toObject().value("musicResponsiveListItemFlexColumnRenderer")
		.toObject().value("text").toObject().value("runs").toArray();
}

void AppendNativeCredit(
		const QString &channel,
		const QString &text,
		QStringList &names,
		QString &id) {
	if (!IsArtistBrowseId(channel)) return;
	const auto name = text.trimmed();
	if (!name.isEmpty() && !names.contains(name)) {
		names.push_back(name);
	}
	if (id.isEmpty()) {
		id = u"yt:"_q + channel;
	}
}

void NativeCredits(const QJsonArray &runs, QString &name, QString &id) {
	auto names = QStringList();
	for (const auto &value : runs) {
		const auto run = value.toObject();
		const auto channel = BrowseEndpoint(run).value("browseId").toString();
		if (!channel.startsWith(u"UC"_q)) continue;
		AppendNativeCredit(channel, run.value("text").toString(), names, id);
	}
	if (!names.empty()) {
		name = names.join(u", "_q);
	}
}

[[nodiscard]] QString NativeThumbnail(const QJsonObject &row) {
	auto thumb = row.value("thumbnail").toObject();
	if (thumb.isEmpty()) thumb = row.value("thumbnailRenderer").toObject();
	if (thumb.contains("musicThumbnailRenderer")) {
		thumb = thumb.value("musicThumbnailRenderer").toObject().value("thumbnail").toObject();
	} else if (thumb.contains("croppedSquareThumbnailRenderer")) {
		thumb = thumb.value("croppedSquareThumbnailRenderer").toObject().value("thumbnail").toObject();
	}
	return LargestThumbnail(thumb.value("thumbnails").toArray());
}

void NativeRequest(
		const QString &method,
		QJsonObject body,
		const QString &continuation,
		Fn<void(QJsonObject, QString)> done) {
	LoadCatalogConfig([=](CatalogConfig config) mutable {
		auto url = QUrl(QString::fromLatin1(kOrigin) + u"/youtubei/v1/"_q + method);
		auto query = QUrlQuery();
		query.addQueryItem(u"alt"_q, u"json"_q);
		query.addQueryItem(u"key"_q, config.key);
		if (!continuation.isEmpty()) {
			query.addQueryItem(u"ctoken"_q, continuation);
			query.addQueryItem(u"continuation"_q, continuation);
			body.insert("continuation", continuation);
		}
		url.setQuery(query);
		body.insert("context", QJsonObject{ { "client", config.client } });
		CatalogRequest(url, std::move(body), [=](QByteArray data) {
			auto error = QJsonParseError();
			const auto document = QJsonDocument::fromJson(data, &error);
			if (error.error != QJsonParseError::NoError || !document.isObject()) {
				done({}, u"Could not parse YouTube Music response: "_q + error.errorString());
				return;
			}
			const auto response = document.object();
			if (response.contains("error")) {
				const auto message = response.value("error").toObject().value("message").toString();
				done({}, u"YouTube Music: "_q + message);
				return;
			}
			done(response, {});
		}, [=](QString error) {
			done({}, std::move(error));
		});
	}, [=](QString error) {
		done({}, std::move(error));
	});
}

enum class NativePageKind {
	Artist,
	Songs,
	Releases,
	Album,
};

struct NativePage {
	NativePageKind kind = NativePageKind::Artist;
	QString browseId;
	QString params;
	QString continuation;
	ReleaseKind releaseKind = ReleaseKind::Unknown;
};

// Only walk content-bearing branches, never menu commands, related-page links,
// radio buttons or reload/sort continuations.
struct NativeContentKey {
	QStringView name;
	bool continuation = false;
};

constexpr NativeContentKey kNativeContentKeys[] = {
	{ u"contents" }, { u"content" }, { u"tabs" }, { u"tabRenderer" },
	{ u"singleColumnBrowseResultsRenderer" }, { u"twoColumnBrowseResultsRenderer" },
	{ u"sectionListRenderer" }, { u"secondaryContents" }, { u"continuationContents" },
	{ u"sectionListContinuation", true }, { u"musicShelfContinuation", true },
	{ u"musicPlaylistShelfContinuation", true }, { u"gridContinuation", true },
	{ u"onResponseReceivedActions" }, { u"onResponseReceivedEndpoints" },
	{ u"appendContinuationItemsAction", true }, { u"continuationItems" },
};

[[nodiscard]] ReleaseKind NativeReleaseKind(const QString &text) {
	const auto value = text.trimmed().toCaseFolded();
	return (value == u"album"_q || value == u"albums"_q)
		? ReleaseKind::Album
		: (value == u"single"_q || value == u"singles"_q)
		? ReleaseKind::Single
		: (value == u"ep"_q || value == u"eps"_q)
		? ReleaseKind::Ep
		: (value == u"compilation"_q || value == u"compilations"_q)
		? ReleaseKind::Compilation
		: ReleaseKind::Unknown;
}

[[nodiscard]] QJsonObject NativeFindRenderer(const QJsonValue &value, const QString &key) {
	if (value.isArray()) {
		for (const auto &child : value.toArray()) {
			if (auto result = NativeFindRenderer(child, key); !result.isEmpty()) {
				return result;
			}
		}
	} else if (value.isObject()) {
		const auto object = value.toObject();
		if (const auto result = object.value(key).toObject(); !result.isEmpty()) {
			return result;
		}
		for (const auto branch : kNativeContentKeys) {
			if (auto result = NativeFindRenderer(object.value(branch.name), key); !result.isEmpty()) {
				return result;
			}
		}
	}
	return {};
}

void NativeArtistVideos(const QJsonValue &value, ArtistInfo &info) {
	if (value.isArray()) {
		for (const auto &child : value.toArray()) NativeArtistVideos(child, info);
		return;
	}
	if (!value.isObject()) return;
	const auto object = value.toObject();
	const auto shelf = object.value("musicCarouselShelfRenderer").toObject();
	const auto header = shelf.value("header").toObject()
		.value("musicCarouselShelfBasicHeaderRenderer").toObject();
	if (NativeText(header.value("title").toObject()).toCaseFolded() == u"videos"_q) {
		for (const auto &item : shelf.value("contents").toArray()) {
			const auto row = item.toObject().value("musicTwoRowItemRenderer").toObject();
			const auto id = RowVideoId(row);
			if (id.isEmpty()) continue;
			auto video = CatalogTrack(id, NativeThumbnail(row));
			video.artist = info.name;
			video.title = NativeText(row.value("title").toObject());
			video.permalink = u"https://www.youtube.com/watch?v="_q + id;
			if (!video.title.isEmpty()) info.videos.push_back(std::move(video));
		}
	}
	for (const auto branch : kNativeContentKeys) {
		const auto child = object.value(branch.name);
		if (!child.isUndefined()) NativeArtistVideos(child, info);
	}
}

[[nodiscard]] ArtistInfo NativeArtistInfo(const QJsonObject &response, const QString &id) {
	const auto header = response.value("header").toObject();
	auto artist = header.value("musicImmersiveHeaderRenderer").toObject();
	if (artist.isEmpty()) artist = header.value("musicVisualHeaderRenderer").toObject();
	auto info = ArtistInfo();
	info.name = NativeText(artist.value("title").toObject());
	if (info.name.isEmpty()) return {};
	info.id = u"yt:"_q + id;
	info.permalink = u"https://music.youtube.com/channel/"_q + id;
	info.description = NativeText(artist.value("description").toObject());
	const auto subscribe = artist.value("subscriptionButton").toObject()
		.value("subscribeButtonRenderer").toObject();
	info.subscribers = NativeText(subscribe.value("subscriberCountText").toObject());
	for (const auto &badge : artist.value("badges").toArray()) {
		const auto type = badge.toObject().value("metadataBadgeRenderer").toObject()
			.value("style").toString();
		if (type.startsWith(u"BADGE_STYLE_TYPE_VERIFIED"_q)) info.verified = true;
	}
	NativeArtistVideos(response.value("contents"), info);
	info.bannerUrl = NativeThumbnail(artist);
	info.avatarUrl = NativeThumbnail(QJsonObject{ { "thumbnail", artist.value("foregroundThumbnail") } });
	if (info.avatarUrl.isEmpty()) info.avatarUrl = info.bannerUrl;
	return info;
}

using NativeArtistPageDone = Fn<void(QJsonObject, ArtistInfo, QString)>;

struct NativeArtistCacheEntry {
	QJsonObject response;
	ArtistInfo info;
	qint64 expires = 0;
	std::vector<NativeArtistPageDone> pending;
};

auto &NativeArtistCache() {
	static auto cache = std::map<QString, NativeArtistCacheEntry>();
	return cache;
}

void TrimNativeArtistCache(const QString &keep) {
	constexpr auto kMaxCachedPages = 64;
	auto &cache = NativeArtistCache();
	if (cache.size() <= kMaxCachedPages) return;
	auto completed = std::count_if(cache.begin(), cache.end(), [](const auto &entry) {
		return entry.second.pending.empty();
	});
	while (completed > kMaxCachedPages) {
		auto oldest = cache.end();
		for (auto i = cache.begin(); i != cache.end(); ++i) {
			if (i->first == keep || !i->second.pending.empty()) continue;
			if (oldest == cache.end() || i->second.expires < oldest->second.expires) {
				oldest = i;
			}
		}
		if (oldest == cache.end()) return;
		cache.erase(oldest);
		--completed;
	}
}

void NativeArtistPage(const QString &id, NativeArtistPageDone done) {
	auto &entry = NativeArtistCache()[id];
	if (entry.expires > QDateTime::currentSecsSinceEpoch()) {
		done(entry.response, entry.info, {});
		return;
	}
	entry.pending.push_back(std::move(done));
	if (entry.pending.size() != 1) return;
	NativeRequest(u"browse"_q, QJsonObject{ { "browseId", id } }, {},
		[=](QJsonObject response, QString error) {
			auto info = ArtistInfo();
			if (error.isEmpty()) {
				info = NativeArtistInfo(response, id);
				if (info.id.isEmpty()) {
					error = u"Could not parse YouTube Music artist profile."_q;
				}
			}
			auto &cache = NativeArtistCache();
			const auto i = cache.find(id);
			auto pending = std::move(i->second.pending);
			if (error.isEmpty()) {
				i->second.pending.clear();
				i->second.response = response;
				i->second.info = info;
				i->second.expires = QDateTime::currentSecsSinceEpoch() + 300;
				TrimNativeArtistCache(id);
			} else {
				cache.erase(i);
			}
			// Snapshot metadata before callbacks: they may load and evict entries.
			for (const auto &callback : pending) callback(response, info, error);
		});
}

[[nodiscard]] ArtistInfo NativeSearchArtist(const QJsonValue &value, const QString &name) {
	if (value.isArray()) {
		for (const auto &child : value.toArray()) {
			if (auto info = NativeSearchArtist(child, name); !info.id.isEmpty()) return info;
		}
		return {};
	}
	const auto object = value.toObject();
	const auto row = object.value("musicResponsiveListItemRenderer").toObject();
	if (!row.isEmpty()) {
		const auto endpoint = BrowseEndpoint(row);
		const auto id = endpoint.value("browseId").toString();
		const auto type = endpoint.value("browseEndpointContextSupportedConfigs").toObject()
			.value("browseEndpointContextMusicConfig").toObject().value("pageType").toString();
		const auto title = NativeText(QJsonObject{ { "runs",
			FlexRuns(row.value("flexColumns").toArray(), 0) } });
		if (IsArtistBrowseId(id) && type == u"MUSIC_PAGE_TYPE_ARTIST"_q
			&& MatchText(title) == name) {
			auto info = ArtistInfo();
			info.id = u"yt:"_q + id;
			info.name = title;
			info.avatarUrl = NativeThumbnail(row);
			return info;
		}
		return {};
	}
	for (auto i = object.constBegin(); i != object.constEnd(); ++i) {
		if (auto info = NativeSearchArtist(i.value(), name); !info.id.isEmpty()) return info;
	}
	return {};
}

void NativeResolveArtist(
		const QString &name,
		const QString &continuation,
		std::shared_ptr<QSet<QString>> visited,
		Fn<void(ArtistInfo)> done) {
	NativeRequest(u"search"_q, QJsonObject{
		{ "query", name },
		{ "params", "EgWKAQIgAWoMEA4QChADEAQQCRAF" },
	}, continuation, [=](QJsonObject response, QString error) {
		if (!error.isEmpty()) {
			done({});
			return;
		}
		auto info = NativeSearchArtist(response, MatchText(name));
		if (!info.id.isEmpty()) {
			done(std::move(info));
			return;
		}
		auto shelf = NativeFindRenderer(response, u"musicShelfRenderer"_q);
		if (shelf.isEmpty()) {
			const auto tabs = response.value("contents").toObject().value("tabbedSearchResultsRenderer")
				.toObject().value("tabs").toArray();
			shelf = NativeFindRenderer(tabs, u"musicShelfRenderer"_q);
		}
		if (shelf.isEmpty()) shelf = response.value("continuationContents").toObject().value("musicShelfContinuation").toObject();
		const auto token = shelf.value("continuations").toArray().at(0).toObject()
			.value("nextContinuationData").toObject().value("continuation").toString();
		if (token.isEmpty() || visited->contains(token)) {
			done({});
			return;
		}
		visited->insert(token);
		NativeResolveArtist(name, token, visited, done);
	});
}

class NativeCatalogLoad final : public std::enable_shared_from_this<NativeCatalogLoad> {
public:
	QString artistId;
	QString artistName;
	QString albumArtwork;
	std::vector<Track> tracks;
	std::vector<Album> albums;
	Fn<void(std::vector<Track>, std::vector<Album>, QString)> done;

	void start(NativePage page) {
		_album = (page.kind == NativePageKind::Album);
		enqueue(std::move(page));
		next();
	}

private:
	std::deque<NativePage> _pending;
	QSet<QString> _pages;
	QSet<QString> _tracks;
	QSet<QString> _albums;
	QSet<QString> _requestedTokens;
	bool _album = false;
	QString _error;

	void enqueue(NativePage page) {
		const auto key = QString::number(int(page.kind)) + u':'
			+ page.browseId + u':' + page.params + u':' + page.continuation;
		if (_pages.contains(key)) {
			if (!page.continuation.isEmpty() && _requestedTokens.contains(page.continuation)) {
				_error = u"YouTube Music returned a repeated continuation."_q;
			}
			return;
		}
		_pages.insert(key);
		_pending.push_back(std::move(page));
	}

	void endpoint(const QJsonObject &object, NativePage page) {
		auto endpoint = BrowseEndpoint(object);
		if (endpoint.isEmpty()) {
			endpoint = object.value("browseEndpoint").toObject();
		}
		if (endpoint.isEmpty()) {
			return;
		}
		const auto id = endpoint.value("browseId").toString();
		const auto params = endpoint.value("params").toString();
		const auto sectionArtist = id.startsWith(u"MPAD"_q) ? id.mid(4) : id;
		static const auto playlist = QRegularExpression(u"^VL[A-Za-z0-9_-]+$"_q);
		if ((page.kind == NativePageKind::Songs && !playlist.match(id).hasMatch())
			|| (page.kind == NativePageKind::Releases
				&& (!IsArtistBrowseId(sectionArtist) || params.isEmpty()))) {
			_error = u"YouTube Music returned an invalid catalog browse endpoint."_q;
			return;
		}
		page.browseId = id;
		page.params = params;
		page.continuation.clear();
		enqueue(std::move(page));
	}

	void continuations(const QJsonObject &object, const NativePage &page) {
		for (const auto &value : object.value("continuations").toArray()) {
			const auto token = value.toObject().value("nextContinuationData").toObject()
				.value("continuation").toString();
			if (token.isEmpty()) {
				_error = u"Could not parse YouTube Music continuation."_q;
			} else {
				auto more = page;
				more.continuation = token;
				enqueue(std::move(more));
			}
		}
		const auto item = object.value("continuationItemRenderer").toObject();
		if (item.isEmpty()) {
			return;
		}
		const auto endpoint = item.value("continuationEndpoint").toObject();
		auto command = endpoint.value("continuationCommand").toObject();
		if (command.isEmpty()) {
			for (const auto &value : endpoint.value("commandExecutorCommand").toObject()
					.value("commands").toArray()) {
				const auto candidate = value.toObject().value("continuationCommand").toObject();
				if (candidate.value("request").toString() == u"CONTINUATION_REQUEST_TYPE_BROWSE"_q) {
					command = candidate;
					break;
				}
			}
		}
		const auto token = command.value("token").toString();
		if (token.isEmpty()) {
			_error = u"Could not parse YouTube Music continuation command."_q;
		} else {
			auto more = page;
			more.continuation = token;
			enqueue(std::move(more));
		}
	}

	void song(const QJsonObject &row) {
		const auto columns = row.value("flexColumns").toArray();
		auto id = RowVideoId(row);
		if (id.isEmpty()) {
			for (const auto &value : FlexRuns(columns, 0)) {
				id = RowVideoId(value.toObject());
				if (!id.isEmpty()) break;
			}
		}
		if (id.isEmpty()) {
			const auto play = row.value("overlay").toObject()
				.value("musicItemThumbnailOverlayRenderer").toObject().value("content").toObject()
				.value("musicPlayButtonRenderer").toObject();
			id = RowVideoId(QJsonObject{ { "navigationEndpoint", play.value("playNavigationEndpoint") } });
		}
		if (id.isEmpty()) {
			_error = u"Could not parse a YouTube Music song identity."_q;
			return;
		}
		if (_tracks.contains(id)) {
			return;
		}
		auto track = CatalogTrack(id,
			albumArtwork.isEmpty() ? NativeThumbnail(row) : albumArtwork);
		track.title = NativeText(QJsonObject{ { "runs", FlexRuns(columns, 0) } });
		for (auto i = 1; i < columns.size(); ++i) {
			const auto runs = FlexRuns(columns, i);
			NativeCredits(runs, track.artist, track.artistId);
			for (const auto &value : runs) {
				const auto text = value.toObject().value("text").toString();
				if (const auto seconds = ReadSeconds(text)) {
					track.durationMs = seconds * 1000;
				}
				if (const auto plays = ReadPlays(text)) track.playbackCount = plays;
			}
		}
		for (const auto &value : row.value("fixedColumns").toArray()) {
			const auto text = value.toObject().value("musicResponsiveListItemFixedColumnRenderer")
				.toObject().value("text").toObject();
			if (const auto seconds = ReadSeconds(NativeText(text))) track.durationMs = seconds * 1000;
		}
		if (track.title.isEmpty()) {
			_error = u"Could not parse a YouTube Music song title."_q;
			return;
		}
		if (track.artist.isEmpty()) track.artist = artistName;
		if (track.artistId.isEmpty()) track.artistId = artistId;
		track.uploaderName = track.artist;
		_tracks.insert(id);
		tracks.push_back(std::move(track));
	}

	void release(const QJsonObject &row, ReleaseKind kind) {
		const auto title = row.value("title").toObject();
		auto id = BrowseEndpoint(row).value("browseId").toString();
		for (const auto &value : title.value("runs").toArray()) {
			const auto candidate = BrowseEndpoint(value.toObject()).value("browseId").toString();
			if (!candidate.isEmpty()) id = candidate;
		}
		if (!IsAlbumBrowseId(id)) {
			_error = u"Could not parse a YouTube Music album browse identity."_q;
			return;
		}
		if (_albums.contains(id)) return;
		auto album = Album();
		album.id = u"yt:"_q + id;
		album.title = NativeText(title);
		album.artist = artistName;
		album.artistId = artistId;
		album.releaseKind = kind;
		album.artworkUrl = NativeThumbnail(row);
		album.backdropArtworkUrl = album.artworkUrl;
		for (const auto &value : row.value("subtitle").toObject().value("runs").toArray()) {
			const auto text = value.toObject().value("text").toString().trimmed();
			if (const auto parsed = NativeReleaseKind(text); parsed != ReleaseKind::Unknown) {
				album.releaseKind = parsed;
			}
			auto ok = false;
			const auto year = text.toInt(&ok);
			if (ok && year >= 1000 && year <= 9999) album.releaseYear = year;
		}
		NativeCredits(row.value("subtitle").toObject().value("runs").toArray(), album.artist, album.artistId);
		if (album.title.isEmpty()) {
			_error = u"Could not parse a YouTube Music release title."_q;
			return;
		}
		_albums.insert(id);
		albums.push_back(std::move(album));
	}

	void parse(const QJsonValue &value, const NativePage &page, bool &recognized) {
		if (value.isArray()) {
			for (const auto &child : value.toArray()) parse(child, page, recognized);
			return;
		}
		if (!value.isObject()) return;
		const auto object = value.toObject();
		continuations(object, page);
		for (const auto key : { "musicShelfRenderer", "musicPlaylistShelfRenderer",
				"musicCarouselShelfRenderer", "gridRenderer" }) {
			const auto shelf = object.value(key).toObject();
			if (shelf.isEmpty()) continue;
			auto section = page;
			if (page.kind == NativePageKind::Artist) {
				const auto carousel = shelf.value("header").toObject()
					.value("musicCarouselShelfBasicHeaderRenderer").toObject();
				auto title = shelf.value("title").toObject();
				if (title.isEmpty()) title = carousel.value("title").toObject();
				const auto name = NativeText(title).toCaseFolded();
				section.releaseKind = NativeReleaseKind(name);
				if (name == u"songs"_q) {
					section.kind = NativePageKind::Songs;
				} else if (section.releaseKind != ReleaseKind::Unknown || name == u"singles & eps"_q) {
					section.kind = NativePageKind::Releases;
				} else {
					continue;
				}
				endpoint(title, section);
				for (const auto &run : title.value("runs").toArray()) endpoint(run.toObject(), section);
				endpoint(shelf.value("bottomEndpoint").toObject(), section);
				endpoint(carousel.value("moreContentButton").toObject().value("buttonRenderer").toObject(), section);
			} else if (page.kind == NativePageKind::Album
				&& (QLatin1StringView(key) == u"musicCarouselShelfRenderer"_q
					|| QLatin1StringView(key) == u"gridRenderer"_q)) {
				continue;
			}
			if (!shelf.value("contents").isArray() && !shelf.value("items").isArray()) {
				_error = u"Could not parse YouTube Music catalog shelf."_q;
			}
			recognized = true;
			parse(shelf, section, recognized);
		}
		if (const auto row = object.value("musicResponsiveListItemRenderer").toObject(); !row.isEmpty()) {
			if (page.kind == NativePageKind::Songs || page.kind == NativePageKind::Album) {
				recognized = true;
				song(row);
			}
		}
		if (const auto row = object.value("musicTwoRowItemRenderer").toObject(); !row.isEmpty()) {
			if (page.kind == NativePageKind::Releases) {
				recognized = true;
				release(row, page.releaseKind);
			}
		}
		for (const auto branch : kNativeContentKeys) {
			const auto child = object.value(branch.name);
			if (child.isUndefined()) continue;
			if (branch.continuation) {
				recognized = true;
				const auto content = child.toObject();
				if (!content.value("contents").isArray()
					&& !content.value("items").isArray()
					&& !content.value("continuationItems").isArray()) {
					_error = u"Could not parse YouTube Music continuation contents."_q;
				}
			}
			parse(child, page, recognized);
		}
		if (const auto items = object.value(u"items"); !items.isUndefined()) {
			parse(items, page, recognized);
		}
	}

	void next() {
		if (!_error.isEmpty() || _pending.empty()) {
			if (_album && tracks.empty() && _error.isEmpty()) {
				_error = u"YouTube Music album contains no readable tracks."_q;
			}
			done(std::move(tracks), std::move(albums), std::move(_error));
			return;
		}
		auto page = std::move(_pending.front());
		_pending.pop_front();
		if (!page.continuation.isEmpty()) _requestedTokens.insert(page.continuation);
		auto body = QJsonObject{ { "browseId", page.browseId } };
		if (!page.params.isEmpty()) body.insert("params", page.params);
		const auto self = shared_from_this();
		auto completed = Fn<void(QJsonObject, ArtistInfo, QString)>(
			[self, page](QJsonObject response, ArtistInfo info, QString error) {
				if (!error.isEmpty()) {
					self->_error = std::move(error);
					self->next();
					return;
				}
				auto recognized = false;
				if (page.kind == NativePageKind::Artist && page.continuation.isEmpty()) {
					self->artistName = info.name;
					recognized = !info.id.isEmpty();
				} else if (page.kind == NativePageKind::Album && page.continuation.isEmpty()) {
					auto header = NativeFindRenderer(response.value("contents"), u"musicResponsiveHeaderRenderer"_q);
					if (header.isEmpty()) header = response.value("header").toObject().value("musicDetailHeaderRenderer").toObject();
					if (header.isEmpty()) {
						self->_error = u"Could not parse YouTube Music album header."_q;
					} else {
						NativeCredits(header.value("straplineTextOne").toObject().value("runs").toArray(),
							self->artistName, self->artistId);
						NativeCredits(header.value("subtitle").toObject().value("runs").toArray(),
							self->artistName, self->artistId);
						self->albumArtwork = NativeThumbnail(header);
					}
				}
				self->parse(response, page, recognized);
				if (!recognized && self->_error.isEmpty()) {
					self->_error = u"Could not parse YouTube Music catalog contents."_q;
				}
				self->next();
			});
		if (page.kind == NativePageKind::Artist && page.continuation.isEmpty()) {
			NativeArtistPage(page.browseId, std::move(completed));
		} else {
			NativeRequest(u"browse"_q, std::move(body), page.continuation,
				[completed = std::move(completed)](QJsonObject response, QString error) {
					completed(std::move(response), {}, std::move(error));
				});
		}
	}
};

[[nodiscard]] std::vector<Track> ParseRecommendations(const QJsonObject &response) {
	const auto tabs = response.value("contents").toObject()
		.value("singleColumnMusicWatchNextResultsRenderer").toObject()
		.value("tabbedRenderer").toObject()
		.value("watchNextTabbedResultsRenderer").toObject().value("tabs").toArray();
	const auto rows = tabs.at(0).toObject().value("tabRenderer").toObject()
		.value("content").toObject().value("musicQueueRenderer").toObject()
		.value("content").toObject().value("playlistPanelRenderer").toObject()
		.value("contents").toArray();
	auto result = std::vector<Track>();
	for (const auto &entry : rows) {
		auto item = entry.toObject();
		if (item.contains("playlistPanelVideoWrapperRenderer")) {
			item = item.value("playlistPanelVideoWrapperRenderer").toObject()
				.value("primaryRenderer").toObject();
		}
		const auto row = item.value("playlistPanelVideoRenderer").toObject();
		const auto id = row.value("videoId").toString();
		if (!ValidVideoId(id) || row.contains("unplayableText")) {
			continue;
		}
		const auto title = row.value("title").toObject()
			.value("runs").toArray().at(0).toObject().value("text").toString().trimmed();
		const auto byline = row.value("longBylineText").toObject().value("runs").toArray();
		auto credits = QStringList();
		auto nativeNames = QStringList();
		auto artistId = QString();
		for (const auto &entry : byline) {
			const auto run = entry.toObject();
			const auto channel = BrowseEndpoint(run).value("browseId").toString();
			if (!channel.startsWith(u"UC"_q)) continue;
			const auto text = run.value("text").toString();
			credits.push_back(text);
			AppendNativeCredit(channel, text, nativeNames, artistId);
		}
		const auto artist = credits.empty()
			? byline.at(0).toObject().value("text").toString().trimmed()
			: credits.join(u", "_q);
		if (title.isEmpty() || artist.isEmpty()) {
			continue;
		}
		auto track = CatalogTrack(id, LargestThumbnail(row.value("thumbnail").toObject()
			.value("thumbnails").toArray()));
		track.title = title;
		track.artist = nativeNames.empty() ? artist : nativeNames.join(u", "_q);
		track.artistId = std::move(artistId);
		track.uploaderName = artist;
		track.durationMs = ReadSeconds(row.value("lengthText").toObject()
			.value("runs").toArray().at(0).toObject().value("text").toString()) * 1000;
		result.push_back(std::move(track));
	}
	return result;
}

void SearchTrack(const Track &track, bool video, Fn<void(QString)> done) {
	LoadCatalogConfig([=](CatalogConfig config) {
		if (config.key.isEmpty()) {
			done({});
			return;
		}
		auto url = QUrl(QString::fromLatin1(kOrigin) + u"/youtubei/v1/search"_q);
		auto query = QUrlQuery();
		query.addQueryItem(u"alt"_q, u"json"_q);
		query.addQueryItem(u"key"_q, config.key);
		url.setQuery(query);
		CatalogRequest(url, QJsonObject{
			{ "context", QJsonObject{ { "client", config.client } } },
			{ "query", (track.artist + u' ' + track.title).simplified() },
			{ "params", QString::fromLatin1(video ? kVideoFilter : kSongFilter) },
		}, [=](QByteArray data) {
			if (data.isEmpty()) Config() = {};
			const auto contents = QJsonDocument::fromJson(data).object().value("contents");
			auto match = Match{ .delta = video ? std::numeric_limits<int>::max() : 13 };
			auto videoArtists = video ? TrackArtistNames(track) : QStringList();
			for (auto &credit : videoArtists) credit = ClipWords(std::move(credit));
			FindTrack(contents, MatchText(track.title), MatchText(track.artist),
				track.durationMs / 1000, video, match, track.title, videoArtists);
			done(match.id.isEmpty() ? match.prefixedId : match.id);
		});
	});
}

[[nodiscard]] QString FindTool(const QString &name) {
	const auto data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
	const auto scoped = QStandardPaths::findExecutable(name, {
		QCoreApplication::applicationDirPath(),
		data + u"/mokaGram/tools"_q,
	});
	if (!scoped.isEmpty()) return scoped;
	const auto onPath = QStandardPaths::findExecutable(name);
	if (!onPath.isEmpty()) return onPath;
#ifdef Q_OS_MAC
	return QStandardPaths::findExecutable(name, {
		u"/opt/homebrew/bin"_q, u"/usr/local/bin"_q, u"/opt/local/bin"_q,
	});
#else // Q_OS_MAC
	return {};
#endif // Q_OS_MAC
}

[[nodiscard]] QString CachedAudio(const QString &prefix) {
	for (const auto extension : kAudioExtensions) {
		const auto file = QFileInfo(prefix + QString::fromLatin1(extension));
		if (file.isFile() && file.size() > 0 && file.size() <= kAudioLimit) return file.filePath();
	}
	return {};
}

[[nodiscard]] QString ReadDownloadLogTail(QFile &log) {
	constexpr auto kCharacters = 2000;
	// Four UTF-8 bytes per character also leave room for a partial leading byte.
	constexpr auto kTailBytes = 4 * kCharacters;
	const auto size = log.size();
	if (size > kTailBytes && !log.seek(size - kTailBytes)) {
		return {};
	}
	return QString::fromUtf8(log.read(kTailBytes)).right(kCharacters);
}

[[nodiscard]] QString DownloadError() {
	return QString::fromUtf8(Lang::Tr("Не удалось воспроизвести трек из YouTube Music"));
}

QStringList DownloadArguments(
		const QString &id,
		QString format,
		QString output,
		const QString &ffmpeg = {},
		int maxFileSize = kAudioLimit) {
	auto args = QStringList{
		u"--ignore-config"_q, u"--no-plugin-dirs"_q, u"--no-playlist"_q,
		u"--no-progress"_q, u"--socket-timeout"_q, u"10"_q, u"--retries"_q, u"1"_q,
		u"--max-filesize"_q, QString::number(maxFileSize), u"--check-formats"_q,
		u"--format"_q, std::move(format),
		u"--output"_q, std::move(output),
	};
	for (const auto &runtime : { u"deno"_q, u"node"_q }) {
		const auto path = FindTool(runtime);
		if (!path.isEmpty()) args << u"--js-runtimes"_q << (runtime + u':' + path);
	}
	if (!ffmpeg.isEmpty()) {
		args << u"--ffmpeg-location"_q << ffmpeg << u"--merge-output-format"_q << u"mp4"_q;
	}
	args << (QString::fromLatin1(kOrigin) + u"/watch?v="_q + id);
	return args;
}

void DownloadSong(const QString &tool, const QString &id, const QString &cachePrefix, AudioFileDone done) {
	QDir().mkpath(CacheDir());
	const auto temp = std::make_shared<QTemporaryDir>(CacheDir() + u"/yt-XXXXXX"_q);
	if (!temp->isValid()) {
		done({}, DownloadError());
		return;
	}
	const auto process = new QProcess(QCoreApplication::instance());
	process->setStandardOutputFile(QProcess::nullDevice());
	process->setStandardErrorFile(temp->filePath(u"yt-dlp.log"_q));
	QObject::connect(process, &QProcess::errorOccurred, process, [=](QProcess::ProcessError error) {
		if (error == QProcess::FailedToStart) {
			LOG(("[yt] yt-dlp failed to start: %1").arg(process->errorString()));
			process->deleteLater();
			done({}, DownloadError());
		}
	});
	QObject::connect(process, &QProcess::finished, process, [=](int code, QProcess::ExitStatus status) {
		process->deleteLater();
		const auto file = code == 0 && status == QProcess::NormalExit
			? CachedAudio(temp->filePath(u"audio."_q))
			: QString();
		if (file.isEmpty()) {
			auto log = QFile(temp->filePath(u"yt-dlp.log"_q));
			if (log.open(QIODevice::ReadOnly)) {
				const auto text = ReadDownloadLogTail(log);
				LOG(("[yt] download failed %1 code %2 status %3: %4")
					.arg(id)
					.arg(code)
					.arg(status == QProcess::NormalExit ? 1 : 0)
					.arg(text));
			}
			done({}, DownloadError());
			return;
		}
		if (const auto cached = CachedAudio(cachePrefix); !cached.isEmpty()) {
			done(cached, {});
			return;
		}
		const auto path = cachePrefix + QFileInfo(file).suffix();
		const auto existing = QFileInfo(path);
		if (existing.isFile() && (existing.size() == 0 || existing.size() > kAudioLimit)) {
			QFile::remove(path);
		}
		const auto saved = QFile::rename(file, path) ? path : CachedAudio(cachePrefix);
		done(saved, saved.isEmpty() ? DownloadError() : QString());
	});
	QTimer::singleShot(60000, process, [=] { process->kill(); });
	process->start(tool, DownloadArguments(id,
		u"bestaudio[ext=m4a]/bestaudio[ext=webm]"_q,
		temp->filePath(u"audio.%(ext)s"_q)), QIODevice::ReadOnly);
}

} // namespace

void ResolveYouTubeMusicArtist(const QString &name, Fn<void(ArtistInfo)> done) {
	const auto query = name.trimmed();
	if (query.isEmpty()) {
		done({});
		return;
	}
	NativeResolveArtist(query, {}, std::make_shared<QSet<QString>>(), std::move(done));
}

void LoadYouTubeMusicArtistInfo(const QString &artistId, Fn<void(ArtistInfo)> done) {
	const auto id = artistId.startsWith(u"yt:"_q) ? artistId.mid(3) : QString();
	if (!IsArtistBrowseId(id)) {
		done({});
		return;
	}
	NativeArtistPage(id, [=](QJsonObject, ArtistInfo info, QString error) {
		done(error.isEmpty() ? std::move(info) : ArtistInfo());
	});
}

void LoadYouTubeMusicArtistCatalog(
		const QString &artistId,
		Fn<void(std::vector<Track>, std::vector<Album>, QString)> done) {
	const auto id = artistId.startsWith(u"yt:"_q) ? artistId.mid(3) : QString();
	if (!IsArtistBrowseId(id)) {
		done({}, {}, u"Invalid YouTube Music artist id."_q);
		return;
	}
	auto load = std::make_shared<NativeCatalogLoad>();
	load->artistId = artistId;
	load->done = std::move(done);
	load->start({ .kind = NativePageKind::Artist, .browseId = id });
}

void LoadYouTubeMusicAlbum(
		const QString &albumId,
		Fn<void(std::vector<Track>, QString)> done) {
	const auto id = albumId.startsWith(u"yt:"_q) ? albumId.mid(3) : QString();
	if (!IsAlbumBrowseId(id)) {
		done({}, u"Invalid YouTube Music album id."_q);
		return;
	}
	auto load = std::make_shared<NativeCatalogLoad>();
	load->done = [=](std::vector<Track> tracks, std::vector<Album>, QString error) {
		done(std::move(tracks), std::move(error));
	};
	load->start({ .kind = NativePageKind::Album, .browseId = id });
}

bool HasYouTubeMusicMetadata(const Track &track) {
	return (track.id.toULongLong() || !track.videoId.isEmpty())
		&& !MatchText(track.title).isEmpty()
		&& !MatchText(track.artist).isEmpty();
}

void LoadYouTubeMusicRecommendations(
		const QString &videoId,
		Fn<void(std::vector<Track>)> done) {
	LoadCatalogConfig([=](CatalogConfig config) {
		if (config.key.isEmpty()) {
			done({});
			return;
		}
		auto url = QUrl(QString::fromLatin1(kOrigin) + u"/youtubei/v1/next"_q);
		auto query = QUrlQuery();
		query.addQueryItem(u"alt"_q, u"json"_q);
		query.addQueryItem(u"key"_q, config.key);
		url.setQuery(query);
		CatalogRequest(url, QJsonObject{
			{ "context", QJsonObject{ { "client", config.client } } },
			{ "videoId", videoId },
			{ "playlistId", u"RDAMVM"_q + videoId },
			{ "params", "wAEB" },
			{ "enablePersistentPlaylistPanel", true },
			{ "isAudioOnly", true },
			{ "tunerSettingValue", "AUTOMIX_SETTING_NORMAL" },
		}, [=](QByteArray data) {
			if (data.isEmpty()) Config() = {};
			done(ParseRecommendations(QJsonDocument::fromJson(data).object()));
		});
	});
}

void DownloadYouTubeMusic(const Track &track, AudioFileDone done) {
	if (!HasYouTubeMusicMetadata(track)) {
		done({}, DownloadError());
		return;
	}
	const auto known = !track.videoId.isEmpty();
	const auto key = known
		? track.videoId
		: QString::number(track.id.toULongLong());
	const auto prefix = CacheDir() + (known ? u"/yt-v-"_q : u"/yt-"_q) + key + u'.';
	LoadCachedAudio(prefix, CachedAudio(prefix), [=](AudioFileDone finish) {
		const auto tool = FindTool(u"yt-dlp"_q);
		if (tool.isEmpty()) {
			LOG(("[yt] yt-dlp not found"));
			finish({}, QString::fromUtf8(Lang::Tr("Для воспроизведения из YouTube Music установите yt-dlp")));
			return;
		}
		if (known) {
			DownloadSong(tool, track.videoId, prefix, finish);
			return;
		}
		SearchTrack(track, false, [=](QString videoId) {
			if (videoId.isEmpty()) {
				finish({}, DownloadError());
				return;
			}
			DownloadSong(tool, videoId, prefix, finish);
		});
	}, std::move(done));
}

namespace {

[[nodiscard]] QString VideoCacheDir() {
	return CacheDir() + u"/youtube_clips"_q;
}

[[nodiscard]] QString VideoCacheFile(const QString &id, int maxHeight) {
	return VideoCacheDir() + u'/' + id + u'-' + QString::number(maxHeight) + u".mp4"_q;
}

void ExpireVideoCache() {
	const auto now = QDateTime::currentDateTimeUtc();
	static auto nextSweep = QDateTime();
	if (nextSweep.isValid() && now < nextSweep) return;
	nextSweep = now.addSecs(3600);
	const auto cutoff = now.addDays(-kVideoCacheDays);
	auto files = QDirIterator(
		VideoCacheDir(), { u"*.mp4"_q }, QDir::Files | QDir::NoSymLinks);
	while (files.hasNext()) {
		files.next();
		const auto file = files.fileInfo();
		if (file.lastModified() < cutoff) QFile::remove(file.absoluteFilePath());
	}
}

[[nodiscard]] YouTubeMusicVideo UseCachedVideo(const QString &path) {
	const auto info = QFileInfo(path);
	if (!info.isFile() || info.isSymLink() || info.size() <= 0 || info.size() > kVideoLimit) {
		return {};
	}
	const auto now = QDateTime::currentDateTimeUtc();
	if (info.lastModified() < now.addDays(-kVideoCacheDays)) {
		QFile::remove(path);
		return {};
	}
	auto file = QFile(path);
	if (file.open(QIODevice::ReadWrite)) {
		file.setFileTime(now, QFileDevice::FileModificationTime);
	}
	return std::make_shared<const QString>(path);
}

using ClipVideoDone = Fn<void(YouTubeMusicVideo)>;

struct ClipDownloadRequest {
	QPointer<QProcess> process;
	std::vector<std::shared_ptr<ClipVideoDone>> waiters;
};

auto &ClipDownloads() {
	static auto requests = std::map<QString, std::shared_ptr<ClipDownloadRequest>>();
	return requests;
}

void ForgetClipDownload(
		const QString &cachedPath,
		const std::shared_ptr<ClipDownloadRequest> &request) {
	auto &downloads = ClipDownloads();
	const auto i = downloads.find(cachedPath);
	if (i != downloads.end() && i->second == request) {
		downloads.erase(i);
	}
}

[[nodiscard]] bool HasClipWaiters(const ClipDownloadRequest &request) {
	return std::any_of(request.waiters.begin(), request.waiters.end(),
		[](const auto &waiter) { return bool(*waiter); });
}

void FinishClipDownload(
		const QString &cachedPath,
		const std::shared_ptr<ClipDownloadRequest> &request,
		const YouTubeMusicVideo &video) {
	ForgetClipDownload(cachedPath, request);
	request->process = nullptr;
	auto waiters = std::exchange(request->waiters, {});
	for (const auto &waiter : waiters) {
		auto done = std::exchange(*waiter, {});
		if (done) done(video);
	}
}

[[nodiscard]] Fn<void()> AddClipWaiter(
		const QString &cachedPath,
		std::shared_ptr<ClipDownloadRequest> request,
		ClipVideoDone done) {
	const auto waiter = std::make_shared<ClipVideoDone>(std::move(done));
	request->waiters.push_back(waiter);
	return [cachedPath, request = std::move(request), waiter] {
		if (!*waiter) return;
		*waiter = {};
		if (request->process && !HasClipWaiters(*request)) {
			ForgetClipDownload(cachedPath, request);
			request->process->kill();
		}
	};
}

enum class ClipFrames { Moving, Still, Unknown };
constexpr auto kClipPreviewBudgetMs = 900;
constexpr auto kClipSearchBudgetMs = 8000;

[[nodiscard]] ClipFrames ClassifyClipFrames(const std::array<QImage, 3> &frames) {
	auto samples = frames;
	for (auto &frame : samples) {
		if (frame.isNull()) continue;
		frame = frame.scaled(24, 18, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
			.convertToFormat(QImage::Format_RGB32);
	}
	const auto distance = [](const QImage &a, const QImage &b) {
		auto sum = 0;
		for (auto y = 0; y != a.height(); ++y) {
			const auto lhs = reinterpret_cast<const QRgb*>(a.constScanLine(y));
			const auto rhs = reinterpret_cast<const QRgb*>(b.constScanLine(y));
			for (auto x = 0; x != a.width(); ++x) {
				sum += std::abs(qRed(lhs[x]) - qRed(rhs[x]))
					+ std::abs(qGreen(lhs[x]) - qGreen(rhs[x]))
					+ std::abs(qBlue(lhs[x]) - qBlue(rhs[x]));
			}
		}
		return sum;
	};
	auto strongest = 0;
	auto present = 0;
	for (auto i = 0; i != 3; ++i) {
		if (samples[i].isNull()) continue;
		++present;
		for (auto j = 0; j != i; ++j) {
			if (!samples[j].isNull()) {
				strongest = std::max(strongest, distance(samples[i], samples[j]));
			}
		}
	}
	constexpr auto cells = 24 * 18 * 3;
	if (strongest >= 8 * cells) return ClipFrames::Moving;
	return (present == 3 && strongest <= 6 * cells)
		? ClipFrames::Still
		: ClipFrames::Unknown;
}

// The YouTube Music video flag is not conclusive: some audio uploads are
// labelled OMV. Three public previews can rule out a repeated cover image.
void CheckClipFrames(const QString &id, Fn<void(ClipFrames)> done) {
	if (!ValidVideoId(id) || id.size() != 11) {
		done(ClipFrames::Unknown);
		return;
	}
	static const auto net = new QNetworkAccessManager(QCoreApplication::instance());
	struct State {
		std::array<QImage, 3> frames;
		int pending = 3;
	};
	const auto state = std::make_shared<State>();
	for (auto i = 0; i != 3; ++i) {
		const auto url = QUrl(u"https://i.ytimg.com/vi/"_q + id + u'/'
			+ QString::number(i + 1) + u".jpg"_q);
		auto request = QNetworkRequest(url);
		request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
		request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
		request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
		request.setTransferTimeout(kClipPreviewBudgetMs);
		const auto reply = net->get(request);
		constexpr auto kMaxPreview = 128 * 1024;
		reply->setReadBufferSize(kMaxPreview + 1);
		QObject::connect(reply, &QNetworkReply::downloadProgress, reply, [=](qint64 received, qint64 total) {
			if (received > kMaxPreview || total > kMaxPreview) reply->abort();
		});
		QTimer::singleShot(kClipPreviewBudgetMs, reply, [=] { if (reply->isRunning()) reply->abort(); });
		QObject::connect(reply, &QNetworkReply::finished, reply, [=] {
			const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
			if (reply->error() == QNetworkReply::NoError && status == 200) {
				const auto bytes = reply->readAll();
				if (bytes.size() <= kMaxPreview) state->frames[i] = QImage::fromData(bytes, "JPG");
			}
			reply->deleteLater();
			if (--state->pending == 0) done(ClassifyClipFrames(state->frames));
		});
	}
}

[[nodiscard]] QString CreditedClipLink(const QString &description) {
	static const auto link = QRegularExpression(
		u"(?:смотреть клип|(?:watch|view) (?:the )?music video)\\s*:?\\s*"
		u"https://(?:youtu\\.be/|(?:www\\.)?youtube\\.com/watch\\?v=)"
		u"([A-Za-z0-9_-]{11})(?![A-Za-z0-9_-])"_q,
		QRegularExpression::CaseInsensitiveOption);
	return link.match(description.left(1200)).captured(1);
}

struct ClipMatch {
	QString id;
	int confidence = -1;
	int delta = std::numeric_limits<int>::max();
	bool hasVideoMetadata = true;
};

[[nodiscard]] std::vector<ClipMatch> RankYouTubeClips(const Track &track, const QByteArray &output) {
	const auto title = ClipWords(track.title);
	if (title.isEmpty()) return {};
	auto artists = TrackArtistNames(track);
	for (auto &artist : artists) artist = ClipWords(std::move(artist));
	if (artists.empty() || artists.front().isEmpty()) return {};
	static const auto video = QRegularExpression(
		u"(?:^| )(music video|official video|video clip|clip|клип|клипа|видеоклип|видеоклипа)(?: |$)"_q);
	static const auto official = QRegularExpression(
		u"(?:^| )(official (music )?video|официальный (видео)?клип)(?: |$)"_q);
	auto candidates = std::vector<ClipMatch>();
	auto referenced = QSet<QString>();
	// yt-dlp returns one JSON object per search expression.
	for (const auto &line : output.split('\n')) {
		const auto entries = QJsonDocument::fromJson(line).object().value("entries").toArray();
		for (const auto &entry : entries) {
			const auto row = entry.toObject();
			const auto id = row.value("id").toString();
			if (!ValidVideoId(id)) continue;
			const auto name = ClipWords(row.value("title").toString());
			if (!ContainsClipWords(name, title)) continue;
			auto channel = ClipWords(row.value("channel").toString());
			if (channel.isEmpty()) channel = ClipWords(row.value("uploader").toString());
			if (channel.endsWith(u" topic"_q)
				|| row.value("description").toString().startsWith(
					u"Provided to YouTube by "_q, Qt::CaseInsensitive)) {
				continue;
			}
			auto qualifiers = u' ' + name + u' ';
			qualifiers.replace(u' ' + title + u' ', u" "_q);
			if (AlternateClipTitle(name, title)) continue;
			const auto titleHasVideo = video.match(qualifiers).hasMatch();
			const auto descriptionHasOfficial = official.match(ClipWords(
				row.value("description").toString().section(u'\n', 0, 0))).hasMatch();
			const auto labeled = titleHasVideo || descriptionHasOfficial;
			const auto allCredited = std::ranges::all_of(artists, [&](const QString &credit) {
				return ContainsClipWords(name, credit) || ContainsClipWords(channel, credit);
			});
			if (!allCredited) continue;
			const auto knownLength = track.durationMs > 0;
			const auto seconds = row.value("duration").toInt();
			const auto delta = (knownLength && seconds > 0)
				? std::abs(seconds - track.durationMs / 1000)
				: std::numeric_limits<int>::max();
			const auto artistChannel = artists.contains(channel);
			if (artistChannel && row.value("channel_is_verified").toBool()) {
				const auto linked = CreditedClipLink(row.value("description").toString());
				if (ValidVideoId(linked) && linked != id) referenced.insert(linked);
			}
			// Narrative intros are common on the actual artist’s video.
			const auto tolerance = (labeled && artistChannel)
				? std::clamp(track.durationMs / 7000, 35, 60)
				: 35;
			if (knownLength && delta > tolerance) continue;
			// A bare title is only a candidate from the artist’s own
			// channel and near the audio length. It still needs motion.
			if (!labeled && (!artistChannel || delta > 8)) continue;
			if (!titleHasVideo && descriptionHasOfficial && !artistChannel) continue;
			const auto confidence = (artistChannel ? 3 : 0)
				+ (official.match(qualifiers).hasMatch() ? 2 : labeled ? 1 : 0);
			candidates.push_back({ id, confidence, delta, labeled });
		}
	}
	for (auto &candidate : candidates) {
		if (referenced.contains(candidate.id)) candidate.confidence += 4;
	}
	std::stable_sort(candidates.begin(), candidates.end(),
		[](const ClipMatch &a, const ClipMatch &b) {
			return (a.confidence != b.confidence)
				? (a.confidence > b.confidence)
				: (a.delta < b.delta);
		});
	auto seen = QSet<QString>();
	std::erase_if(candidates, [&](const ClipMatch &item) {
		if (seen.contains(item.id)) return true;
		seen.insert(item.id);
		return false;
	});
	return candidates;
}

// Try the three best candidates concurrently. A missing preview
// is not evidence that the video is a static cover.
void ChooseMovingClip(
		std::shared_ptr<const std::vector<ClipMatch>> candidates,
		Fn<void(QString)> done,
		Fn<void(const QString&, Fn<void(ClipFrames)>)> check = CheckClipFrames) {
	const auto count = std::min(int(candidates->size()), 3);
	if (!count) {
		done({});
		return;
	}
	struct Selection {
		std::array<std::optional<ClipFrames>, 3> results;
		int pending = 0;
		bool finished = false;
	};
	const auto selection = std::make_shared<Selection>();
	selection->pending = count;
	const auto finish = [=](QString id) {
		if (!std::exchange(selection->finished, true)) done(std::move(id));
	};
	for (auto i = 0; i != count && !selection->finished; ++i) {
		check((*candidates)[i].id, [=](ClipFrames verdict) {
			if (selection->finished) return;
			selection->results[i] = verdict;
			--selection->pending;
			// A later answer cannot overtake a better verified candidate.
			for (auto j = 0; j != count && selection->results[j]; ++j) {
				if (selection->results[j] == ClipFrames::Moving) {
					finish((*candidates)[j].id);
					return;
				}
			}
			if (selection->pending) return;
			for (auto j = 0; j != count; ++j) {
				if (selection->results[j] == ClipFrames::Unknown
					&& (*candidates)[j].hasVideoMetadata) {
					finish((*candidates)[j].id);
					return;
				}
			}
			finish({});
		});
	}
}

[[nodiscard]] QStringList YouTubeClipSearchArguments(const Track &track) {
	const auto query = (track.artist + u' ' + track.title).simplified();
	static const auto cyrillic = QRegularExpression(u"[\\x{0400}-\\x{052F}]"_q);
	const auto russian = cyrillic.match(query).hasMatch();
	auto result = QStringList{
		u"--ignore-config"_q, u"--no-plugin-dirs"_q, u"--flat-playlist"_q,
		u"--dump-single-json"_q, u"--ignore-errors"_q, u"--socket-timeout"_q,
		u"5"_q, u"--retries"_q, u"0"_q,
	};
	if (russian) {
		result.push_back(u"--extractor-args"_q);
		result.push_back(u"youtube:lang=ru"_q);
	}
	result.push_back(u"ytsearch8:"_q + query + u" music video"_q);
	result.push_back(u"ytsearch12:"_q + query);
	if (TrackArtistNames(track).size() >= 3) {
		result.push_back(u"ytsearch8:"_q + track.title.simplified() + u" music video"_q);
	} else if (russian) {
		result.push_back(u"ytsearch8:"_q + query + u" клип"_q);
	}
	return result;
}

void SearchYouTubeVideo(
		const Track &track,
		Fn<void(QString)> done,
		const QString &skipped = {}) {
	const auto tool = FindTool(u"yt-dlp"_q);
	if (tool.isEmpty()) {
		done({});
		return;
	}
	auto flags = YouTubeClipSearchArguments(track);
	auto queries = QStringList();
	while (!flags.empty() && flags.back().startsWith(u"ytsearch"_q)) {
		queries.push_front(flags.takeLast());
	}
	if (queries.empty()) {
		done({});
		return;
	}
	struct Search {
		std::vector<QByteArray> output;
		int pending = 0;
	};
	const auto state = std::make_shared<Search>();
	state->pending = queries.size();
	state->output.resize(queries.size());
	for (auto i = 0; i != queries.size(); ++i) {
		const auto process = new QProcess(QCoreApplication::instance());
		process->setStandardErrorFile(QProcess::nullDevice());
		const auto completed = std::make_shared<bool>(false);
		const auto finish = [=] {
			if (std::exchange(*completed, true)) return;
			state->output[i] = process->readAllStandardOutput();
			process->deleteLater();
			if (--state->pending) return;
			auto output = QByteArray();
			for (const auto &page : state->output) {
				output += page;
				if (!output.endsWith('\n')) output += '\n';
			}
			auto candidates = RankYouTubeClips(track, output);
			std::erase_if(candidates, [&](const ClipMatch &match) { return match.id == skipped; });
			ChooseMovingClip(std::make_shared<const std::vector<ClipMatch>>(
				std::move(candidates)), done);
		};
		QObject::connect(process, &QProcess::errorOccurred, process, [=](QProcess::ProcessError error) {
			if (error == QProcess::FailedToStart) finish();
		});
		QObject::connect(process, &QProcess::finished, process, finish);
		QTimer::singleShot(kClipSearchBudgetMs, process, [=] {
			if (process->state() != QProcess::NotRunning) {
				process->kill();
			}
		});
		process->start(tool, flags + QStringList{ queries[i] }, QIODevice::ReadOnly);
	}
}

} // namespace

void FindYouTubeMusicVideo(const Track &track, Fn<void(QString)> done) {
	const auto title = MatchText(track.title);
	const auto artist = MatchText(track.artist);
	if (title.isEmpty() || artist.isEmpty()) {
		done({});
		return;
	}
	// Preserve the known match for the existing track and all downloaded
	// clips from the original index. Neither path requires any network I/O.
	if ((title == u"династия"_q || title == u"dynasty"_q || title == u"dinastiya"_q)
		&& (artist.contains(u"villian"_q) || artist.contains(u"viilian"_q))
		&& artist.contains(u"madk1d"_q)) {
		done(u"J7NFL-eOxiQ"_q);
		return;
	}
	// The catalog credits are in Russian; the official upload uses English aliases.
	if ((title == u"malo20"_q || title == u"мало20"_q)
		&& artist.contains(u"madk1d"_q)
		&& (artist.contains(u"егоркрид"_q) || artist.contains(u"egorkrid"_q))) {
		done(u"tP3h0iP8OY8"_q);
		return;
	}
	const auto hash = QCryptographicHash::hash(
		(title + u':' + artist).toUtf8(), QCryptographicHash::Sha256);
	const auto key = QString::fromLatin1(hash.toHex());
	const auto dir = VideoCacheDir();
	const auto indexFile = dir + u"/matches.ini"_q;
	for (const auto &file : { indexFile, dir + u"/matches-v2.ini"_q }) {
		const auto known = QSettings(file, QSettings::IniFormat).value(key).toString();
		if (ValidVideoId(known) && (QFileInfo::exists(dir + u'/' + known + u".mp4"_q)
			|| !QDir(dir).entryList(
				{ known + u"-*.mp4"_q }, QDir::Files | QDir::NoSymLinks).isEmpty())) {
			done(known);
			return;
		}
	}
	const auto finish = [=](QString id) {
		if (ValidVideoId(id)) {
			QSettings(indexFile, QSettings::IniFormat).setValue(key, id);
		}
		done(std::move(id));
	};
	SearchTrack(track, true, [=](QString id) {
		if (id.isEmpty()) {
			SearchYouTubeVideo(track, finish);
			return;
		}
		CheckClipFrames(id, [=](ClipFrames frames) {
			if (frames != ClipFrames::Still) {
				finish(id);
			} else {
				SearchYouTubeVideo(track, finish, id);
			}
		});
	});
}

Fn<void()> DownloadYouTubeMusicVideo(
		const QString &videoId,
		int maxHeight,
		Fn<void(YouTubeMusicVideo)> done) {
	if (!ValidVideoId(videoId)) {
		done({});
		return {};
	}
	ExpireVideoCache();
	maxHeight = std::clamp(maxHeight, 1, kYouTubeMusicVideoMaxHeight);
	const auto cachedPath = VideoCacheFile(videoId, maxHeight);
	if (const auto cached = UseCachedVideo(cachedPath)) {
		done(cached);
		return {};
	}
	auto &downloads = ClipDownloads();
	if (const auto i = downloads.find(cachedPath); i != downloads.end()) {
		return AddClipWaiter(cachedPath, i->second, std::move(done));
	}
	const auto tool = FindTool(u"yt-dlp"_q);
	if (tool.isEmpty() || !QDir().mkpath(VideoCacheDir())) {
		done({});
		return {};
	}
	const auto ffmpeg = FindTool(u"ffmpeg"_q);
	const auto temp = std::make_shared<QTemporaryDir>(VideoCacheDir() + u"/.clip-XXXXXX"_q);
	if (!temp->isValid()) {
		done({});
		return {};
	}
	const auto path = temp->filePath(u"clip.mp4"_q);
	const auto process = new QProcess(QCoreApplication::instance());
	const auto request = std::make_shared<ClipDownloadRequest>();
	request->process = process;
	auto cancel = AddClipWaiter(cachedPath, request, std::move(done));
	downloads.emplace(cachedPath, request);
	process->setStandardOutputFile(QProcess::nullDevice());
	process->setStandardErrorFile(QProcess::nullDevice());
	QObject::connect(process, &QProcess::errorOccurred, process, [=](QProcess::ProcessError error) {
		if (error == QProcess::FailedToStart) {
			process->deleteLater();
			FinishClipDownload(cachedPath, request, {});
		}
	});
	QObject::connect(process, &QProcess::finished, process, [=](int code, QProcess::ExitStatus status) {
		process->deleteLater();
		if (!HasClipWaiters(*request) || status != QProcess::NormalExit || code != 0) {
			FinishClipDownload(cachedPath, request, {});
			return;
		}
		const auto size = QFileInfo(path).size();
		if (size <= 0 || size > kVideoLimit) {
			FinishClipDownload(cachedPath, request, {});
			return;
		}
		if (QFile::rename(path, cachedPath)) {
			FinishClipDownload(cachedPath, request, UseCachedVideo(cachedPath));
			return;
		}
		if (const auto cached = UseCachedVideo(cachedPath)) {
			FinishClipDownload(cachedPath, request, cached);
			return;
		}
		// Keep a usable temporary copy if the cache cannot be updated.
		const auto file = std::shared_ptr<const QString>(new QString(path), [temp](const QString *value) {
			delete value;
		});
		FinishClipDownload(cachedPath, request, file);
	});
	QTimer::singleShot(180000, process, [=] { process->kill(); });
	const auto filters = u"[ext=mp4][height<="_q + QString::number(maxHeight) + u']';
	const auto progressive = u'b' + filters;
	const auto format = ffmpeg.isEmpty()
		? progressive
		: u"bv*"_q + filters + u"+ba[ext=m4a]/"_q + progressive;
	auto arguments = DownloadArguments(videoId, format, path, ffmpeg, kVideoLimit);
	arguments.removeLast();
	arguments << u"--format-sort-force"_q << u"--format-sort"_q << u"height,vcodec:h264"_q
		<< (u"https://www.youtube.com/watch?v="_q + videoId);
	process->start(tool, arguments, QIODevice::ReadOnly);
	return cancel;
}

} // namespace Mokagram::Music
