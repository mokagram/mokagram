// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
// mokagram-id: 1a4e9630
// Mokagram: оформление, настраиваемое в «Кастомизации».
#include "mokagram/appearance/mokagram_appearance.h"
#include "mokagram/lang/mokagram_lang.h"

#include "mokagram/settings/mokagram_settings.h"
#include "mokagram/streamer/mokagram_streamer.h"
#include "mokagram/ui/mokagram_icon_theme.h"
#include "mokagram/music/mokagram_motion.h"
#include "mokagram/music/mokagram_music_presence.h"
#include "core/application.h"
#include "data/data_user.h"
#include "settings/sections/settings_chat.h"
#include "ui/mokagram_style.h"
#include "ui/widgets/chat_filters_tabs_slider.h"
#include "ui/style/style_core.h"
#include "ui/style/style_core_palette.h"
#include "styles/palette.h"

#include <vector>
#include <rpl/rpl.h>


namespace Mokagram::Appearance {
namespace {

namespace S = Settings;

constexpr auto kBubblesOn = "bubbles.enabled";
constexpr auto kOutColor = "bubbles.out_color";
constexpr auto kInColor = "bubbles.in_color";
constexpr auto kOutText = "bubbles.out_text";
constexpr auto kInText = "bubbles.in_text";
const auto kInterfaceStyle = u"look.interface_style"_q;
const auto kChatUsernamePrefix = u"look.chat_username."_q;
const auto kChatUsernamePeople = kChatUsernamePrefix + u"people";
const auto kChatUsernameBots = kChatUsernamePrefix + u"bots";
const auto kChatUsernameChannels = kChatUsernamePrefix + u"channels";
const auto kChatUsernameGroups = kChatUsernamePrefix + u"groups";

rpl::lifetime Lifetime;
bool Applying = false;

struct Slot {
	const char *name;
	style::color color;
	QColor original;
	QColor lastSet;
};

std::vector<Slot> &Slots() {
	static auto result = std::vector<Slot>{
		{ "msgOutBg", st::msgOutBg },
		{ "msgOutBgSelected", st::msgOutBgSelected },
		{ "msgOutShadow", st::msgOutShadow },
		{ "msgOutShadowSelected", st::msgOutShadowSelected },
		{ "msgInBg", st::msgInBg },
		{ "msgInBgSelected", st::msgInBgSelected },
		{ "msgInShadow", st::msgInShadow },
		{ "msgInShadowSelected", st::msgInShadowSelected },
		{ "historyTextOutFg", st::historyTextOutFg },
		{ "historyTextInFg", st::historyTextInFg },
	};
	return result;
}

[[nodiscard]] QColor Shifted(const QColor &color, int percent) {
	return color.lighter(100 + percent);
}

[[nodiscard]] QColor Shadow(const QColor &color) {
	auto result = color.darker(150);
	result.setAlpha(60);
	return result;
}

void Apply() {
	if (Applying) {
		return;
	}
	Applying = true;
	const auto on = S::Bool(kBubblesOn);
	const auto out = on ? ColorSetting(kOutColor) : QColor();
	const auto in = on ? ColorSetting(kInColor) : QColor();
	const auto outText = on ? ColorSetting(kOutText) : QColor();
	const auto inText = on ? ColorSetting(kInText) : QColor();
	const auto wanted = std::vector<QColor>{
		out.isValid() ? out : QColor(),
		out.isValid() ? Shifted(out, 12) : QColor(),
		out.isValid() ? Shadow(out) : QColor(),
		out.isValid() ? Shadow(Shifted(out, 12)) : QColor(),
		in.isValid() ? in : QColor(),
		in.isValid() ? Shifted(in, 12) : QColor(),
		in.isValid() ? Shadow(in) : QColor(),
		in.isValid() ? Shadow(Shifted(in, 12)) : QColor(),
		outText,
		inText,
	};
	auto &slots = Slots();
	auto changed = false;
	for (auto i = 0; i != int(slots.size()); ++i) {
		auto &slot = slots[i];
		const auto now = QColor(slot.color->c);
		// Цвет не наш: тема его перезаписала, это новый исходный цвет.
		if (!slot.lastSet.isValid() || now != slot.lastSet) {
			slot.original = now;
			slot.lastSet = QColor();
		}
		const auto target = wanted[i].isValid() ? wanted[i] : slot.original;
		if (target != now) {
			style::main_palette::setColor(
				QLatin1String(slot.name),
				uchar(target.red()),
				uchar(target.green()),
				uchar(target.blue()),
				uchar(target.alpha()));
			changed = true;
		}
		slot.lastSet = target;
	}
	if (changed) {
		style::NotifyPaletteChanged();
	}
	Applying = false;
}

} // namespace

QColor ColorSetting(const QString &key) {
	const auto text = S::String(key).trimmed();
	if (text.isEmpty()) {
		return QColor();
	}
	return QColor(text.startsWith('#') ? text : (u"#"_q + text));
}

int SelectionLimit() {
	return S::Bool(u"chats.select_3000"_q) ? 3000 : 100;
}

void InitInterfaceStyle() {
	Ui::MokagramStyle::SetMaterial3(S::Int(kInterfaceStyle) != 1);
}

bool UseMaterial3() {
	return Ui::MokagramStyle::UseMaterial3();
}

QString ChatListUsername(const PeerData &peer) {
	const auto username = peer.username();
	if (username.isEmpty()
		|| peer.isSelf()
		|| peer.isRepliesChat()
		|| peer.isVerifyCodes()
		|| Streamer::Active(Streamer::Field::Username)) {
		return {};
	}
	const auto user = peer.asUser();
	const auto &key = user
		? (user->isBot() ? kChatUsernameBots : kChatUsernamePeople)
		: peer.isBroadcast()
		? kChatUsernameChannels
		: kChatUsernameGroups;
	return S::Bool(key) ? u'@' + username : QString();
}

rpl::producer<> ChatListUsernameChanges() {
	return S::Changed() | rpl::filter([](const QString &key) {
		return key.startsWith(kChatUsernamePrefix);
	}) | rpl::to_empty;
}

void RegisterSettings() {
	auto folderHighlights = QStringList();
	for (const auto style : Ui::kChatsFiltersHighlights) {
		folderHighlights.push_back(Ui::ChatsFiltersHighlightLabel(style));
	}
	S::Register({
		.key = Ui::kChatsFiltersHighlightKey,
		.title = QString::fromUtf8(Lang::Tr("Выделение папок сверху")),
		.kind = S::Kind::Choice,
		.defaultValue = int(Ui::ChatsFiltersHighlight::Underline),
		.choices = std::move(folderHighlights),
		.hidden = true,
	});
	const auto iconThemeKey = u"look.icon_theme"_q;
	S::Register({
		.key = iconThemeKey,
		.section = QString::fromUtf8(Lang::Tr("Оформление")),
		.title = QString::fromUtf8(Lang::Tr("Иконки интерфейса")),
		.description = QString::fromUtf8(Lang::Tr("Стиль значков в чатах, меню и настройках.")),
		.kind = S::Kind::Choice,
		.defaultValue = int(IconTheme::IosTelegram),
		.choices = {
			u"iOSTelegram"_q,
			u"Material Symbols Sharp"_q,
			u"Lucide Rounded"_q,
		},
		.requiresRestart = true,
		.category = u"look"_q,
		.sectionIcon = u"palette"_q,
	});
	qputenv("MOKAGRAM_ICON_THEME", QByteArray::number(S::Int(iconThemeKey)));

	S::Register({
		.key = u"look.interface_font"_q,
		.section = QString::fromUtf8(Lang::Tr("Оформление")),
		.title = QString::fromUtf8(Lang::Tr("Шрифт интерфейса")),
		.description = QString::fromUtf8(Lang::Tr(
			"Шрифт меню, настроек и текста чатов меняется после перезапуска.")),
		.kind = S::Kind::String,
		.defaultValue = QString(),
		.category = u"look"_q,
		.sectionIcon = u"palette"_q,
		.action = [] {
			if (const auto window = Core::App().activeWindow()) {
				::Settings::ShowInterfaceFontBox(window);
			}
		},
	});
	S::Register({
		.key = kInterfaceStyle,
		.section = QString::fromUtf8(Lang::Tr("Оформление")),
		.title = QString::fromUtf8(Lang::Tr("Стиль интерфейса")),
		.description = QString::fromUtf8(Lang::Tr("Применяется после перезапуска.")),
		.kind = S::Kind::Choice,
		.defaultValue = 0,
		.choices = { u"Material 3"_q, u"Telegram Desktop"_q },
		.requiresRestart = true,
		.category = u"look"_q,
		.sectionIcon = u"hide"_q,
	});

	const auto usernames = QString::fromUtf8(Lang::Tr("Юзернеймы в списке чатов"));
	const auto usernameDescription = QString::fromUtf8(
		Lang::Tr("@username справа от имени"));
	const auto usernameEntry = [&](
			const QString &key,
			const char *title,
			const QString &icon) {
		S::Register({
			.key = key,
			.section = usernames,
			.title = QString::fromUtf8(Lang::Tr(title)),
			.description = usernameDescription,
			.kind = S::Kind::Bool,
			.defaultValue = false,
			.category = u"look"_q,
			.sectionIcon = u"username"_q,
			.icon = icon,
		});
	};
	usernameEntry(kChatUsernamePeople, "Люди", u"profile"_q);
	usernameEntry(kChatUsernameBots, "Боты", u"bot"_q);
	usernameEntry(kChatUsernameChannels, "Каналы", u"channel"_q);
	usernameEntry(kChatUsernameGroups, "Группы и форумы", u"groups"_q);

	const auto section = QString::fromUtf8(Mokagram::Lang::Tr("Пузыри сообщений"));
	const auto add = [&](S::Entry entry) {
		entry.section = section;
		entry.category = u"look"_q;
		entry.sectionIcon = u"hide"_q;
		S::Register(std::move(entry));
	};
	add({
		.key = u"bubbles.enabled"_q,
		.title = QString::fromUtf8(Mokagram::Lang::Tr("Свои цвета пузырьков")),
		.description = QString::fromUtf8(Mokagram::Lang::Tr("Выключено: пузырьки рисуются цветами темы.")),
		.kind = S::Kind::Bool,
		.defaultValue = false,
		.sectionNote = QString::fromUtf8(
			Mokagram::Lang::Tr("Цвет пишется как #RRGGBB. Пустое поле оставляет цвет темы.")),
	});
	const auto color = [&](const char *key, const char *title) {
		add({
			.key = QString::fromUtf8(key),
			.title = QString::fromUtf8(title),
			.kind = S::Kind::Color,
			.defaultValue = QString(),
			.dependsOn = u"bubbles.enabled"_q,
		});
	};
	color(kOutColor, Mokagram::Lang::Tr("Мои сообщения: фон"));
	color(kOutText, Mokagram::Lang::Tr("Мои сообщения: текст"));
	color(kInColor, Mokagram::Lang::Tr("Чужие сообщения: фон"));
	color(kInText, Mokagram::Lang::Tr("Чужие сообщения: текст"));

	{
		const auto chats = QString::fromUtf8(Mokagram::Lang::Tr("Сообщения"));
		const auto chatEntry = [&](S::Entry entry) {
			entry.section = chats;
			entry.category = u"chats"_q;
			entry.sectionIcon = u"chats"_q;
			S::Register(std::move(entry));
		};
		chatEntry({
			.key = u"chats.select_3000"_q,
			.title = QString::fromUtf8(Mokagram::Lang::Tr("Выделять до 3000 сообщений")),
			.description = QString::fromUtf8(Mokagram::Lang::Tr("Вместо ста. Удаление и пересылка сами делятся на части.")),
			.kind = S::Kind::Bool,
			.defaultValue = true,
		});
		chatEntry({
			.key = u"chats.edited_pencil"_q,
			.title = QString::fromUtf8(Mokagram::Lang::Tr("Короткая надпись «изм.»")),
			.description = QString::fromUtf8(Mokagram::Lang::Tr("У изменённого сообщения возле времени стоит «изм.» вместо «изменено».")),
			.kind = S::Kind::Bool,
			.defaultValue = true,
		});
	}
	const auto player = QString::fromUtf8(Mokagram::Lang::Tr("Плеер"));
	const auto playerEntry = [&](S::Entry entry) {
		entry.section = player;
		entry.category = u"look"_q;
		entry.sectionIcon = u"hide"_q;
		S::Register(std::move(entry));
	};
	playerEntry({
		.key = u"player.presentation"_q,
		.title = QString::fromUtf8(Mokagram::Lang::Tr("Вид плеера")),
		.description = QString::fromUtf8(Mokagram::Lang::Tr("Обычная панель сверху или Dynamic Island. На macOS островок находится под чёлкой, вне окна клиента.")),
		.kind = S::Kind::Choice,
		.defaultValue = 1,
		.choices = {
			QString::fromUtf8(Mokagram::Lang::Tr("Обычный плеер")),
			QString::fromUtf8(Mokagram::Lang::Tr("Dynamic Island")),
		},
	});
	playerEntry({
		.key = u"player.cover_colors"_q,
		.title = QString::fromUtf8(Mokagram::Lang::Tr("Цвета плеера из обложки")),
		.description = QString::fromUtf8(Mokagram::Lang::Tr("Фон полноэкранного плеера под цвет обложки и лёгкий оттенок на панели воспроизведения.")),
		.kind = S::Kind::Bool,
		.defaultValue = true,
	});
	playerEntry({
		.key = u"player.vinyl"_q,
		.title = QString::fromUtf8(Mokagram::Lang::Tr("Обложка в виде диска")),
		.description = QString::fromUtf8(Mokagram::Lang::Tr("В верхней панели плеера обложка круглая, как виниловый диск: крутится при воспроизведении и плавно останавливается на паузе.")),
		.kind = S::Kind::Bool,
		.defaultValue = false,
	});
	playerEntry({
		.key = u"player.autoplay_next"_q,
		.title = QString::fromUtf8(Mokagram::Lang::Tr("Автовоспроизведение следующего")),
		.description = QString::fromUtf8(Mokagram::Lang::Tr("После трека, голосового или кружка сам включается следующий.")),
		.kind = S::Kind::Bool,
		.defaultValue = true,
	});
	playerEntry({
		.key = u"music.smart_stream"_q,
		.title = QString::fromUtf8(Mokagram::Lang::Tr("Умный поток музыки")),
		.description = QString::fromUtf8(Mokagram::Lang::Tr("Подборка «Для вас» играет без конца: очередь сама пополняется под ваш вкус и текущее настроение, без повторов и пропущенного.")),
		.kind = S::Kind::Bool,
		.defaultValue = true,
	});
	playerEntry({
		.key = Music::Presence::kShowKey,
		.title = QString::fromUtf8(Lang::Tr("Показывать активность прослушивания")),
		.description = QString::fromUtf8(Lang::Tr("Передаёт @mokagent ID пользователей из открытого профиля, шапки чата, видимых строк списка чатов и видимых аватаров у сообщений, чтобы проверить активность прослушивания.")),
		.kind = S::Kind::Bool,
		.defaultValue = false,
	});
	playerEntry({
		.key = Music::Presence::kShareKey,
		.title = QString::fromUtf8(Lang::Tr("Показывать, что я слушаю")),
		.description = QString::fromUtf8(Lang::Tr("Для всех аккаунтов на этом устройстве. Название трека, исполнитель, название проигрываемого альбома и публичный идентификатор трека SoundCloud видны всем, кто запрашивает статус у @mokagent.")),
		.kind = S::Kind::Bool,
		.defaultValue = false,
	});
	playerEntry({
		.key = u"player.hide_trending"_q,
		.title = QString::fromUtf8(Mokagram::Lang::Tr("Скрыть Trending на главной")),
		.kind = S::Kind::Bool,
		.defaultValue = false,
	});
	playerEntry({
		.key = u"player.hide_youtube_fallback"_q,
		.title = QString::fromUtf8(Lang::Tr("Скрывать треки из YouTube Music")),
		.description = QString::fromUtf8(Lang::Tr("Для раздела «Популярное» на странице исполнителя.")),
		.kind = S::Kind::Bool,
		.defaultValue = false,
	});
	playerEntry({
		.key = u"music.hint_sticker"_q,
		.title = u"music.hint_sticker"_q,
		.kind = S::Kind::String,
		.defaultValue = QString(),
		.hidden = true,
	});
	playerEntry({
		.key = u"music.missing_lyrics_sticker"_q,
		.title = u"music.missing_lyrics_sticker"_q,
		.kind = S::Kind::String,
		.defaultValue = QString(),
		.hidden = true,
	});
	playerEntry({
		.key = u"lyrics.enabled"_q,
		.title = QString::fromUtf8(Mokagram::Lang::Tr("Текст песни")),
		.description = QString::fromUtf8(Mokagram::Lang::Tr("Панель со словами справа от чата, текущая строка подсвечивается. Включается кнопкой в панели плеера.")),
		.kind = S::Kind::Bool,
		.defaultValue = true,
		.hidden = true,
	});
	playerEntry({
		.key = u"lyrics.provider"_q,
		.title = QString::fromUtf8(Mokagram::Lang::Tr("Источник текста песни")),
		.kind = S::Kind::Choice,
		.defaultValue = 0,
		.choices = {
			QString::fromUtf8(Mokagram::Lang::Tr("Автоматический выбор")),
			u"LRCLIB"_q,
			u"LRCMux"_q,
			u"NetEase"_q,
			u"KuGou"_q,
			u"Genius"_q,
		},
	});
	playerEntry({
		.key = u"lyrics.offsets"_q,
		.title = u"lyrics.offsets"_q,
		.kind = S::Kind::String,
		.defaultValue = QString(),
		.hidden = true,
	});
	playerEntry({
		.key = u"lyrics.subtitle"_q,
		.title = QString::fromUtf8(Mokagram::Lang::Tr("Подстрочник песни")),
		.description = QString::fromUtf8(Mokagram::Lang::Tr("Показывается, когда источник прислал перевод или транслитерацию.")),
		.kind = S::Kind::Choice,
		.defaultValue = 0,
		.choices = {
			QString::fromUtf8(Mokagram::Lang::Tr("Только оригинал")),
			QString::fromUtf8(Mokagram::Lang::Tr("Перевод от источника")),
			QString::fromUtf8(Mokagram::Lang::Tr("Транслитерация")),
		},
	});
	playerEntry({
		.key = u"lyrics.plasma"_q,
		.title = QString::fromUtf8(Mokagram::Lang::Tr("Оттенок обложки за текстом")),
		.description = QString::fromUtf8(Mokagram::Lang::Tr("Лёгкий оттенок обложки на фоне текста песни.")),
		.kind = S::Kind::Bool,
		.defaultValue = true,
		.dependsOn = u"lyrics.enabled"_q,
	});
	playerEntry({
		.key = u"lyrics.comments"_q,
		.title = QString::fromUtf8(Mokagram::Lang::Tr("Комментарии SoundCloud")),
		.description = QString::fromUtf8(Mokagram::Lang::Tr("Аватарки справа от текущей строки, а без текста песни на полосе прогресса. Наведи, чтобы прочитать; колёсико переключает комментарии в группе.")),
		.kind = S::Kind::Bool,
		.defaultValue = true,
	});
	Music::RegisterMotionSettings();
}

void Start() {
	S::Changed(
	) | rpl::filter([](const QString &key) {
		return key.startsWith(u"bubbles."_q);
	}) | rpl::on_next([] {
		Apply();
	}, Lifetime);
	style::PaletteChanged(
	) | rpl::on_next([] {
		Apply();
	}, Lifetime);
	Apply();
}

} // namespace Mokagram::Appearance
