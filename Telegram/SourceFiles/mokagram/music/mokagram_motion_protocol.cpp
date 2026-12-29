#include "mokagram/music/mokagram_motion.h"

#include <QtCore/QByteArrayView>
#include <QtCore/QRegularExpression>
#include <QtCore/QStringTokenizer>
#include <algorithm>
#include <cmath>
#include <limits>

namespace Mokagram::Music::MotionProtocol {
namespace {

[[nodiscard]] bool Https(const QUrl &url) {
	return url.isValid() && url.scheme() == u"https"_q
		&& !url.host().isEmpty() && url.userInfo().isEmpty();
}

[[nodiscard]] int HlsResolution(QStringView line) {
	constexpr auto key = QStringView(u"RESOLUTION=");
	const auto digit = [](QChar c) {
		return c >= u'0' && c <= u'9';
	};
	auto from = qsizetype(0);
	while ((from = line.indexOf(key, from)) >= 0) {
		from += key.size();
		auto split = from;
		while (split < line.size() && digit(line[split])) ++split;
		if (split == from || split >= line.size() || line[split] != u'x') {
			continue;
		}
		auto end = split + 1;
		while (end < line.size() && digit(line[end])) ++end;
		if (end != split + 1) {
			return std::max(
				line.sliced(from, split - from).toInt(),
				line.sliced(split + 1, end - split - 1).toInt());
		}
	}
	return 0;
}

[[nodiscard]] QString Normalize(QString value) {
	value = value.normalized(QString::NormalizationForm_KD).toCaseFolded();
	static const auto nonAlphanumeric = QRegularExpression(u"[^\\p{L}\\p{N}]"_q);
	value.remove(nonAlphanumeric);
	return value;
}

[[nodiscard]] qsizetype VarintSize(quint64 value) {
	auto size = qsizetype(1);
	while (value >= 128) {
		value >>= 7;
		++size;
	}
	return size;
}

void Varint(QByteArray &data, quint64 value) {
	while (value >= 128) {
		data.append(char((value & 127) | 128));
		value >>= 7;
	}
	data.append(char(value));
}

[[nodiscard]] bool ReadVarint(
		QByteArrayView data,
		qsizetype &position,
		quint64 &value) {
	value = 0;
	for (auto shift = 0; shift < 64 && position < data.size(); shift += 7) {
		const auto byte = quint8(data[position++]);
		if (shift == 63 && byte > 1) {
			return false;
		}
		value |= quint64(byte & 127) << shift;
		if (!(byte & 128)) {
			return true;
		}
	}
	return false;
}

[[nodiscard]] bool ReadField(
		QByteArrayView data,
		qsizetype &position,
		quint64 &field,
		QByteArrayView &bytes) {
	auto tag = quint64(0);
	if (!ReadVarint(data, position, tag) || !(tag >> 3)) {
		return false;
	}
	field = tag >> 3;
	bytes = {};
	auto length = quint64(0);
	switch (tag & 7) {
	case 0: return ReadVarint(data, position, length);
	case 1: length = 8; break;
	case 5: length = 4; break;
	case 2:
		if (!ReadVarint(data, position, length)) {
			return false;
		}
		break;
	default: return false;
	}
	if (length > quint64(data.size() - position)) {
		return false;
	}
	if ((tag & 7) == 2) {
		bytes = data.sliced(position, qsizetype(length));
	}
	position += qsizetype(length);
	return true;
}

} // namespace

MotionMetadata Metadata(QString title, QString artist, bool soundcloud) {
	static const auto decoration = QRegularExpression(
		uR"re(\s*[\(\[]\s*(?:official\s+(?:audio|video|music\s+video)|lyrics?(?:\s+video)?|visuali[sz]er|audio|hd|hq)\s*[\)\]]\s*)re"_q,
		QRegularExpression::CaseInsensitiveOption);
	title.replace(decoration, u" "_q);
	static const auto separator = QRegularExpression(u"\\s+[-–—]\\s+"_q);
	static const auto version = QRegularExpression(
		uR"re(^(?:live|remix|remaster(?:ed)?|slowed|sped\s*up|instrumental|acoustic|radio\s*edit)(?:\b|$))re"_q,
		QRegularExpression::CaseInsensitiveOption);
	const auto split = separator.match(title);
	if (split.hasMatch()) {
		const auto prefix = title.left(split.capturedStart()).trimmed();
		const auto suffix = title.mid(split.capturedEnd()).trimmed();
		if (!prefix.isEmpty() && !suffix.isEmpty()
			&& ((soundcloud && !version.match(suffix).hasMatch())
				|| Normalize(prefix) == Normalize(artist))) {
			title = suffix;
			artist = prefix;
		}
	}
	return { title.simplified(), artist.simplified() };
}

namespace {

[[nodiscard]] QString ComparableTitle(const QString &value) {
	static const auto featured = QRegularExpression(
		uR"re(\s*(?:[\(\[]\s*(?:feat\.?|ft\.?|featuring)\s+[^\)\]]*[\)\]]|(?:feat\.?|ft\.?|featuring)\s+.+)$)re"_q,
		QRegularExpression::CaseInsensitiveOption);
	auto result = Metadata(value, {}).title;
	result.remove(featured);
	return Normalize(result);
}

} // namespace

bool MatchesTitle(const QString &title, const QString &candidate) {
	const auto a = ComparableTitle(title);
	return !a.isEmpty() && a == ComparableTitle(candidate);
}

QUrl HlsVariant(const QUrl &base, const QByteArray &playlist) {
	const auto text = QString::fromUtf8(playlist);
	auto result = QUrl();
	auto best = std::numeric_limits<int>::max();
	auto previous = QStringView();
	for (const auto raw : QStringView(text).tokenize(u'\n')) {
		const auto line = previous;
		const auto uri = raw.trimmed();
		previous = uri;
		if (!line.startsWith(u"#EXT-X-STREAM-INF:")
			|| !line.contains(u"avc1")
			|| line.contains(u"VIDEO-RANGE=PQ")
			|| line.contains(u"VIDEO-RANGE=HLG")) {
			continue;
		}
		const auto size = HlsResolution(line);
		if (size <= 0 || size > 1920 || uri.startsWith(u'#')) {
			continue;
		}
		const auto score = size >= 640 ? size - 640 : 10000 - size;
		if (score < best) {
			const auto url = base.resolved(QUrl(uri.toString()));
			if (Https(url)) {
				best = score;
				result = url;
			}
		}
	}
	return result;
}

std::vector<MotionPart> HlsParts(const QUrl &base, const QByteArray &playlist) {
	auto result = std::vector<MotionPart>();
	auto previous = QUrl();
	auto previousMediaText = QStringView();
	auto previousMediaUrl = QUrl();
	auto nextOffset = qint64(0);
	auto rangeOffset = qint64(-1);
	auto rangeLength = qint64(-1);
	auto total = qint64(0);
	static const auto uri = QRegularExpression(u"URI=\"([^\"]+)\""_q);
	static const auto mapRange = QRegularExpression(u"BYTERANGE=\"(\\d+)(?:@(\\d+))?\""_q);
	const auto text = QString::fromUtf8(playlist);
	for (const auto raw : QStringView(text).tokenize(u'\n')) {
		const auto line = raw.trimmed();
		if (line.startsWith(u"#EXT-X-KEY:")
			&& !line.contains(u"METHOD=NONE")) {
			return {};
		}
		auto part = MotionPart();
		if (line.startsWith(u"#EXT-X-MAP:")) {
			const auto annotation = line.toString();
			const auto match = uri.match(annotation);
			if (!match.hasMatch()) {
				return {};
			}
			part.url = base.resolved(QUrl(match.captured(1)));
			const auto range = mapRange.match(annotation);
			if (range.hasMatch()) {
				auto valid = false;
				part.length = range.captured(1).toLongLong(&valid);
				if (!valid) return {};
				if (!range.captured(2).isEmpty()) {
					part.offset = range.captured(2).toLongLong(&valid);
					if (!valid) return {};
				}
			}
		} else if (line.startsWith(u"#EXT-X-BYTERANGE:")) {
			const auto range = line.mid(17);
			const auto separator = range.indexOf(u'@');
			auto ok = false;
			rangeLength = (separator < 0 ? range : range.first(separator)).toLongLong(&ok);
			if (!ok || rangeLength <= 0) {
				return {};
			}
			rangeOffset = -1;
			if (separator >= 0) {
				const auto tail = range.sliced(separator + 1);
				const auto extra = tail.indexOf(u'@');
				rangeOffset = (extra < 0 ? tail : tail.first(extra)).toLongLong(&ok);
			}
			if (!ok || rangeOffset < -1) {
				return {};
			}
			continue;
		} else if (!line.isEmpty() && !line.startsWith(u'#')) {
			// Byte-range playlists commonly use the same resource for every part.
			if (line != previousMediaText) {
				previousMediaText = line;
				previousMediaUrl = base.resolved(QUrl(line.toString()));
			}
			part.url = previousMediaUrl;
			part.length = rangeLength;
			part.offset = rangeOffset >= 0 ? rangeOffset
				: part.url == previous ? nextOffset : 0;
			rangeLength = rangeOffset = -1;
		} else {
			continue;
		}
		if (!Https(part.url) || part.offset < 0 || part.offset > 64 * 1024 * 1024
			|| part.length == 0 || part.length > 24 * 1024 * 1024
			|| result.size() >= 128) {
			return {};
		}
		total += std::max(qint64(0), part.length);
		if (total > 24 * 1024 * 1024) {
			return {};
		}
		previous = part.url;
		nextOffset = part.offset + std::max(qint64(0), part.length);
		result.push_back(std::move(part));
	}
	return result;
}

QByteArray CanvasRequest(const QString &trackUri) {
	const auto uri = trackUri.toUtf8();
	const auto innerSize = 1 + VarintSize(uri.size()) + uri.size();
	auto data = QByteArray();
	data.reserve(1 + VarintSize(innerSize) + innerSize);
	data.append(char(10));
	Varint(data, innerSize);
	data.append(char(10));
	Varint(data, uri.size());
	data.append(uri);
	return data;
}

QUrl CanvasUrl(const QByteArray &protobuf, const QString &trackUri) {
	const auto asciiTrack = std::all_of(trackUri.begin(), trackUri.end(), [](QChar c) {
		return c.unicode() < 0x80;
	});
	const auto trackBytes = asciiTrack ? trackUri.toLatin1() : QByteArray();
	const auto matchesTrack = [&](QByteArrayView uri) {
		if (asciiTrack) {
			if (uri == QByteArrayView(trackBytes)) {
				return true;
			}
			if (std::all_of(uri.begin(), uri.end(), [](char c) {
				return static_cast<unsigned char>(c) < 0x80;
			})) {
				return false;
			}
		}
		return QString::fromUtf8(uri) == trackUri;
	};
	auto position = qsizetype(0);
	const auto input = QByteArrayView(protobuf);
	while (position < input.size()) {
		auto field = quint64(0);
		auto bytes = QByteArrayView();
		if (!ReadField(input, position, field, bytes)) {
			return {};
		}
		if (field != 1 || bytes.isEmpty()) {
			continue;
		}
		auto inner = qsizetype(0);
		auto uri = QByteArrayView();
		auto url = QByteArrayView();
		while (inner < bytes.size()) {
			auto value = QByteArrayView();
			if (!ReadField(bytes, inner, field, value)) {
				return {};
			}
			if (field == 2) url = value;
			if (field == 5) uri = value;
		}
		if (matchesTrack(uri)) {
			const auto candidate = QUrl(QString::fromUtf8(url));
			if (Https(candidate)
				&& candidate.path().endsWith(u".mp4"_q, Qt::CaseInsensitive)) {
				return candidate;
			}
		}
	}
	return {};
}

TrackMatcher::TrackMatcher(const QString &title, const QString &artist, qint64 duration)
: _title(ComparableTitle(title))
, _artist(Normalize(artist))
, _duration(duration) {
}

bool TrackMatcher::matches(const QString &title, const QString &artist, qint64 duration) const {
	if (_duration <= 0 || duration <= 0 || std::abs(_duration - duration) > 5000
		|| _title.isEmpty() || _artist.isEmpty()) {
		return false;
	}
	const auto key = Normalize(artist);
	return !key.isEmpty()
		&& (_artist == key || (_artist.size() >= 4 && key.contains(_artist)))
		&& _title == ComparableTitle(title);
}

bool MatchesTrack(
		const QString &title,
		const QString &artist,
		qint64 duration,
		const QString &candidateTitle,
		const QString &candidateArtist,
		qint64 candidateDuration) {
	return TrackMatcher(title, artist, duration).matches(
		candidateTitle, candidateArtist, candidateDuration);
}

} // namespace Mokagram::Music::MotionProtocol
