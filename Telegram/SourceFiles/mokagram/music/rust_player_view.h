// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
#pragma once

#include <cstddef>
#include <cstdint>

namespace Mokagram::Music::RustPlayerView {

struct Point {
	std::int32_t x, y;
};

struct Size {
	std::int32_t width, height;
};

struct Rect {
	std::int32_t x, y, width, height;
};

struct CompactMargins {
	std::int32_t left, top, right, bottom;
};
struct CompactPopupPlacement {
	Point anchor;
	Rect screen;
	Size window;
	CompactMargins margins, extraPadding, shadow;
	std::int32_t topOffset, parentWidth;
	bool submenu, rtl, forceLeft, forceTop, forceRight, forceBottom;
};
struct CompactPopupPosition {
	Point point;
	bool rightOrigin, bottomOrigin;
};
enum class CompactPopupKey : std::uint8_t { Other, Escape, Back, Forward, Up, Down };
enum class CompactPopupKeyAction : std::uint8_t {
	Pass, Hide, HideFast, OpenChild, SelectPrevious, SelectNext,
};
struct CompactScrollThumb {
	std::int32_t offset, length;
	bool visible;
};
enum class CompactContextAction : std::uint8_t { Pass, Center, Pointer };

extern "C" {
void mokagram_compact_popup_position(const CompactPopupPlacement&, CompactPopupPosition&);
CompactPopupKeyAction mokagram_compact_popup_key(CompactPopupKey, bool submenu, bool selectedHasChild);
bool mokagram_compact_submenu_aim(Point pointer, Point apex, Point from, Point till);
void mokagram_compact_scroll_thumb(
	std::int32_t track, std::int32_t viewport, std::int32_t content, std::int32_t maximum,
	std::int32_t position, std::int32_t minimum, bool hidden, CompactScrollThumb&);
std::int32_t mokagram_compact_scroll_reveal(
	std::int32_t from, std::int32_t till, std::int32_t maximum, std::int32_t current, std::int32_t viewport);
std::int32_t mokagram_compact_scroll_drag(
	std::int32_t from, std::int32_t pointerDelta, std::int32_t maximum, std::int32_t travel);
CompactContextAction mokagram_compact_context_action(
	bool contextMouse, bool contextKeyboard, bool menuKey, bool f10, bool shiftOnly);
}

struct CompactCaptionLayout {
	std::int32_t textX, textY, height, elisionHeight;
};

extern "C" void mokagram_compact_caption(
	Size area, Size text, Point origin, std::int32_t maxHeight,
	std::int32_t naturalWidth, std::int32_t lineHeight, std::uint8_t align,
	CompactCaptionLayout &output);

struct CompactHeader {
	Point close, search, fullscreen;
	std::int32_t titleWidth;
};

struct CompactTrackMetrics {
	std::int32_t pad, space2, space8, space12;
	std::int32_t coverLimit, actionLimit, titleHeight, artistHeight;
};

struct CompactTrack {
	Rect cover, title, artist;
	Rect actions[4];
	std::int32_t height;
};

struct CompactRowMetrics {
	std::int32_t artSize, artInset, durationInset, durationWidth, heartSize;
	std::int32_t durationGap, textInset, heartGap, titleHeight, subtitleHeight;
};

struct CompactRow {
	Rect art, title, subtitle, heart, duration;
};

struct CompactTimeLabel {
	char ascii[22];
	std::uint8_t length;
};

struct CompactPlayback {
	double progress;
	std::int64_t durationMs;
	CompactTimeLabel position, length;
};

enum class CompactTimerAction : std::uint8_t {
	Keep, Start, Stop,
};

enum class CompactRepeat : std::uint8_t {
	None, All, One,
};

enum class CompactMenuItem : std::uint8_t {
	Radio, Playlist, Play, PlayPause, Speed, Recording, Previous, Next,
	Separator, Favorite, MoveUp, MoveDown, Remove, Download, Forward,
	Chat, Profile, CopyLink, Search, Queue, Together,
};

struct CompactMenuState {
	bool hasTrack, unavailable, telegram, forward, hasMessage;
	bool canChangeSpeed, hasRecording, previous, next;
};

struct CompactMenuSink {
	const void *context;
	void (*append)(const void *, CompactMenuItem);
};

struct CompactSpeedChoice {
	double rate;
	bool selected;
};

extern "C" void mokagram_compact_menu(bool row, CompactMenuState state, CompactMenuSink sink);
extern "C" void mokagram_compact_menu_speeds(double current, CompactSpeedChoice (&output)[7]);

struct CompactMenuItemPaint {
	Rect selection;
	Point icon;
	double radius;
	bool showBase, showSelection;
};

extern "C" void mokagram_compact_menu_item_paint(
	Size area, Point inset, std::int32_t radiusLimit, Point iconPosition,
	std::int32_t iconHeight, bool centerIcon, bool material, bool selected,
	bool translucent, CompactMenuItemPaint &output);

enum class CompactCommand : std::uint8_t {
	Fullscreen, Artist, Share, Favorite, Previous, Next,
};

enum class CompactAction : std::uint8_t {
	None, FullscreenHome, FullscreenTrack, FindArtist, Share, Favorite,
	QueuePrevious, QueueNext, PlayerPrevious, PlayerNext,
};

struct CompactTrackState {
	bool hasTrack, hasArtist, canForward, ownsTrack;
};

extern "C" {

CompactAction mokagram_compact_action(CompactCommand command, CompactTrackState track);
void mokagram_compact_scroll(Size area, std::int32_t headerHeight, Rect &output);
void mokagram_compact_playback(
	std::int64_t position, std::int64_t length, std::int64_t frequency,
	CompactPlayback &output);
void mokagram_player_seek_timing(
	std::int64_t position, std::int64_t length, std::int64_t frequency,
	CompactPlayback &output);
void mokagram_player_seek_label(std::int64_t seconds, CompactTimeLabel &output);
void mokagram_compact_equalizer(double phase, std::int32_t barWidth, double (&heights)[3]);
void mokagram_compact_cover_crop(Size image, Rect &output);
CompactTimerAction mokagram_compact_title_timer(
	bool active, bool canAnimate, std::int32_t width, double titleWidth, double artistWidth);
CompactRepeat mokagram_compact_next_repeat(bool isAll, bool isOne);
void mokagram_compact_header(
	Size area, Size close, Size search, Size fullscreen,
	std::int32_t gap, std::int32_t titleGap, CompactHeader &output);
void mokagram_compact_track(
	std::int32_t width, const CompactTrackMetrics &metrics,
	bool ownsTrack, std::int32_t artistWidth, CompactTrack &output);
void mokagram_compact_transport(
	Size area, std::int32_t spacingLimit, const Size (&buttons)[5], Point (&output)[5]);
void mokagram_compact_seek(
	Size area, std::int32_t startWidth, std::int32_t endWidth, std::int32_t gap, Rect &output);
void mokagram_compact_row(Size area, const CompactRowMetrics &metrics, CompactRow &output);

} // extern "C"

struct ResultRowLayout {
	Rect art, title, subtitle, heart, duration, menu;
};

enum class HomeGridKind : std::uint8_t { Recent, Expanded, Carousel };

struct HomeGridMetrics {
	std::int32_t side, gap, cardWidth, cardHeight, arrow;
};

struct HomeGridLayout {
	std::int32_t height;
	Size content;
	Rect previous, next;
};

extern "C" void mokagram_home_grid_layout(
	HomeGridKind kind,
	std::int32_t width,
	const HomeGridMetrics &metrics,
	Rect *cards,
	std::size_t count,
	HomeGridLayout &output);

struct HomeDiscographyMetrics {
	std::int32_t width, toggleNaturalWidth, rowHeight, titleGap, chipHeight, chipGap;
	std::int32_t chipWidths[3];
};

struct HomeDiscographyLayout {
	std::int32_t titleWidth, toggleWidth, height;
	Rect chips[3];
};

extern "C" void mokagram_home_discography_layout(
	const HomeDiscographyMetrics &metrics,
	HomeDiscographyLayout &output);

enum class HomeChipFill : std::uint8_t { Surface, Hover, Ripple };

struct HomeChoiceChipPaint {
	Rect shape;
	double selectionTint, stateTint;
	std::int32_t labelWidth;
	HomeChipFill legacyFill;
	bool focusRing, emphasizeLabel;
};

extern "C" void mokagram_home_choice_chip_paint(
	Size area, Point inset, std::int32_t labelPadding, bool material,
	bool selected, bool hovered, bool down, bool focused, HomeChoiceChipPaint &output);

struct HomeShelfActionPaint {
	Rect label;
	double shapeInset, materialAlpha;
	HomeChipFill legacyFill;
	bool focusRing, emphasizeLabel;
};

extern "C" void mokagram_home_shelf_action_paint(
	Size area, std::int32_t labelInset, std::int32_t stroke, bool material,
	bool hovered, bool down, bool focused, HomeShelfActionPaint &output);

struct HomeCarouselArrowPaint {
	double centerX, centerY, hover;
	bool mirrorGlyph;
};

extern "C" void mokagram_home_carousel_arrow_paint(
	Size area, bool forward, bool hovered, HomeCarouselArrowPaint &output);

struct HomeSectionHeaderLayout {
	Rect label, focus;
};

extern "C" void mokagram_home_section_header_layout(
	Size area, std::int32_t labelStart, std::int32_t labelReserve,
	std::int32_t focusInset, HomeSectionHeaderLayout &output);

enum class HomeSectionPress : std::uint8_t { Keep, Release, Press };

extern "C" HomeSectionPress mokagram_home_section_press(
	bool downChanged, bool down, bool pointer, bool wasPressed);

struct HomeRetryMetrics {
	std::int32_t side, bodyBottom, textSide, textTop, textBottom, messageBottom, actionHeight;
};

struct HomeRetryLayout {
	Rect body, message, action;
};

extern "C" std::int32_t mokagram_home_retry_wrap_width(
	std::int32_t width, std::int32_t wrapInset);
extern "C" void mokagram_home_retry_layout(
	Size area, const HomeRetryMetrics &metrics, HomeRetryLayout &output);

struct HomeCardPlayState {
	double shown;
	bool current, playing, loading;
};

enum class HomeCardPlayUpdate : std::uint8_t { Keep, Repaint, Relabel };
enum class HomeCardPlayLabel : std::uint8_t { Play, Pause, Loading };

struct HomeCardPlayPaint {
	double opacity;
	bool draw;
};

extern "C" HomeCardPlayUpdate mokagram_home_card_play_update(
	const HomeCardPlayState &before, const HomeCardPlayState &after);
extern "C" HomeCardPlayLabel mokagram_home_card_play_label(const HomeCardPlayState &state);
extern "C" void mokagram_home_card_play_paint(
	const HomeCardPlayState &state, bool focused, bool down, HomeCardPlayPaint &output);

struct HomeArtistLikesMetrics {
	Rect artwork;
	std::int32_t naturalActionWidth, compactReserve, artworkGap, actionInset, actionGap,
		actionTop, stackedActionTop, actionHeight, titleTop, titleHeight, countsTop, countsHeight;
};

struct HomeArtistLikesLayout {
	Rect artwork, title, counts, action;
};

extern "C" bool mokagram_home_artist_likes_compact(
	std::int32_t width, std::int32_t naturalActionWidth, std::int32_t compactReserve);
extern "C" void mokagram_home_artist_likes_layout(
	std::int32_t width, const HomeArtistLikesMetrics &metrics, HomeArtistLikesLayout &output);

struct HomeAlbumHeroMetrics {
	std::int32_t outerSide, gap4, gap6, gap8, gap12, gap16, gap20,
		artistCompactBelow, albumCompactBelow, bannerMin, bannerMax,
		artistArtCompact, artistArtRegular, albumArtMin, albumArtMax,
		artistTitleCompact, artistTitleRegular, albumTitleMin, albumTitleMax, titleFloor,
		artistLineCompact, artistLineRegular, metadataLine, metadataDouble,
		waffleStart, waffleCenterWidth, waffleMin, waffleMax;
};

struct HomeAlbumHeroPlan {
	std::int32_t width, side, cardWidth, inset, artSide, bannerHeight, waffleSide, titleSize;
	bool compact, artist;
};

struct HomeAlbumHeroText {
	std::int32_t titleHeight, titleWidth, kindHeight, authorWidth, factsWidth;
};

struct HomeAlbumHeroLayout {
	Rect card, banner, art, kind, title, author, separator, facts;
	Rect waffles[4];
	std::int32_t titleSize;
	bool inlineFacts;
};

extern "C" void mokagram_home_album_hero_plan(
	std::int32_t width, const HomeAlbumHeroMetrics &metrics,
	bool artist, bool banner, bool waffles, HomeAlbumHeroPlan &output);
extern "C" void mokagram_home_album_hero_layout(
	const HomeAlbumHeroPlan &plan, const HomeAlbumHeroMetrics &metrics,
	const HomeAlbumHeroText &text, HomeAlbumHeroLayout &output);

struct HomeLoadingHeader {
	Rect text, progress;
};

extern "C" void mokagram_home_loading_header(
	std::int32_t width, std::int32_t side, std::int32_t textHeight,
	std::int32_t progressTop, std::int32_t progressMax, std::int32_t progressHeight,
	HomeLoadingHeader &output);

struct HomeLoadingShelfMetrics {
	std::int32_t side, cardMax, artInset, top, detailsHeight, gap,
		titleTop, titleHeight, subtitleTop, subtitleHeight;
};

struct HomeLoadingShelfPlan {
	Rect card, artwork, title, subtitle;
	std::int32_t height, step, count;
};

extern "C" void mokagram_home_loading_shelf(
	std::int32_t width, const HomeLoadingShelfMetrics &metrics, HomeLoadingShelfPlan &output);

struct HomeLoadingTrackMetrics {
	std::int32_t side, top, pitch, leadWidth, leadingInset, textGap, durationInset,
		durationColumn, actionSize, trailingGap, textMax, numberWidth, shortHeight,
		shortHalf, textHeight, textHalf, timeWidth;
};

struct HomeLoadingTrackRow {
	Rect bounds, number, text, duration;
};

struct HomeLoadingTrackPlan {
	Rect panel;
	HomeLoadingTrackRow rows[3];
	std::int32_t height;
};

extern "C" void mokagram_home_loading_tracks(
	std::int32_t width, const HomeLoadingTrackMetrics &metrics, HomeLoadingTrackPlan &output);

enum class HomeCardKind : std::uint8_t { Track, Album, Artist };

struct HomeCardRef {
	HomeCardKind kind;
	std::size_t index;
};

struct HomeCardOrder {
	std::size_t tracks, albums, artists;
	std::uint64_t artistKey;
	bool canOpenArtist;
};

extern "C" std::size_t mokagram_home_card_order(
	const HomeCardOrder &input,
	HomeCardRef *cards,
	std::size_t capacity);

enum class HomeWheelPhase : std::uint8_t { Discrete, Begin, Update, End };
enum class HomeWheelAxis : std::uint8_t { Unlocked, Horizontal, Vertical };

struct HomeCarouselEdges {
	Rect left, right;
	bool previous, next;
};

extern "C" {
bool mokagram_home_wheel(
	HomeWheelAxis &axis,
	HomeWheelPhase phase,
	Point delta,
	bool shift,
	std::int32_t scrollLeft,
	std::int32_t &target);
void mokagram_home_carousel_edges(
	Size viewport,
	std::int32_t scrollLeft,
	std::int32_t scrollMax,
	std::int32_t gap,
	std::int32_t fadeLimit,
	HomeCarouselEdges &output);
std::int32_t mokagram_home_carousel_step(
	std::int32_t width,
	std::int32_t scrollLeft,
	std::int32_t scrollMax,
	bool forward);
} // extern "C"

struct HomePagination {
	std::int32_t failures;
	bool queued, loading;
};

struct HomePaginationViewport {
	std::int32_t height, scrollTop, scrollMax, prefetchDistance;
	bool feedOpen, hasPages, waitingToRetry;
};

extern "C" bool mokagram_home_paginate(
	HomePagination &state,
	const HomePaginationViewport &viewport,
	bool begin);
extern "C" std::int32_t mokagram_home_page_loaded(
	HomePagination &state,
	bool hasTracks);

enum class HomeFeedSection : std::uint8_t {
	Recent, SoundCloudLoading, Weekly, Trending, Daily, SoundCloudRetry,
	SeedRecommendations, Recommendations, RecommendationLoading,
	LoadRecommendations, RecommendationRetry, Favorites,
};

struct HomeFeedInput {
	std::size_t pages;
	bool recent, soundcloudLoading, soundcloudLoaded, weekly, trending;
	bool hideTrending, daily, cachedRecommendations, recommendationsLoading;
	bool recommendationsLoaded, favorites;
};

extern "C" void mokagram_home_feed(
	const HomeFeedInput &input,
	void *context,
	void (*append)(void *, HomeFeedSection, std::size_t));

enum class HomeExpandedShelfKind : std::uint8_t {
	ForYou = 0, Favorites = 2, Trending = 3, Weekly = 4, Daily = 5, RecommendationPage = 100,
};

struct HomeExpandedShelf {
	std::int32_t page;
	HomeExpandedShelfKind kind;
	bool includeArtists, playbackControls;
};

extern "C" std::int32_t mokagram_home_recommendation_shelf_id(std::int32_t page);
extern "C" void mokagram_home_expanded_shelf(
	std::int32_t section, std::int32_t pages, HomeExpandedShelf &output);

enum class HomeDiscoverSource : std::uint8_t { Playlists = 1, Trending = 2 };

struct HomeDiscover {
	std::uint64_t generation;
	std::uint8_t pending;
	bool loaded;
};

struct HomeDiscoverReply {
	bool accepted, storeError, finished, showEmptyError;
};

extern "C" {
void mokagram_home_discover_reset(HomeDiscover &state);
bool mokagram_home_discover_begin(HomeDiscover &state, bool feedOpen);
void mokagram_home_discover_reply(
	HomeDiscover &state,
	std::uint64_t generation,
	HomeDiscoverSource source,
	bool incomingError,
	bool currentError,
	bool hasResults,
	HomeDiscoverReply &output);
} // extern "C"

struct HomeCardMetrics {
	std::int32_t inset, gap, actionInset, actionSize, recentCover;
	std::int32_t recentTextGap, titleHeight, subtitleOffset, heartSize, heartReserve;
};

struct HomeCardScene {
	Rect artwork, play, title, subtitle, heart;
};

extern "C" void mokagram_home_card_scene(
	Size area, const HomeCardMetrics &metrics,
	bool recent, bool hasHeart, HomeCardScene &output);

struct HomeShelfHeader {
	Rect title, action;
};

enum class HomeRecentClick : std::uint8_t { Open, Play, TogglePlayback };

extern "C" {
void mokagram_home_shelf_header(
	Size area, std::int32_t side, std::int32_t gap, Size naturalAction,
	bool hasAction, HomeShelfHeader &output);
HomeRecentClick mokagram_home_recent_click(
	const Rect &action, Point pointer, bool album, bool current);
double mokagram_home_action_opacity(
	std::int32_t width, std::int32_t minimumWidth, double shown, bool playing);
} // extern "C"

enum class HomeMenuKind : std::uint8_t { RecentAlbum, RecentTrack, TrackCard };

enum class HomeMenuItem : std::uint8_t {
	Play, OpenAlbum, AlbumPlaylist, Radio, Favorite, Playlist, RemoveFromPlaylist,
	PlayNext, Enqueue, Forward, Chat, Download, Profile, CopyLink,
};

struct HomeMenuState {
	HomeMenuKind kind;
	bool unavailable, playable, inPlaylist, forward, telegram;
};

extern "C" void mokagram_home_menu(
	const HomeMenuState &state,
	const void *context,
	void (*append)(const void *, HomeMenuItem));

struct HomeArtistCandidate {
	std::size_t name;
	bool excluded;
};

extern "C" std::size_t mokagram_home_select_artists(
	const HomeArtistCandidate *candidates, std::size_t count,
	std::uint8_t *seen, std::size_t *output);

struct HomeCatalogTrack {
	std::size_t id, title, creditStart, creditCount;
	std::int64_t durationMs;
};

extern "C" void mokagram_home_merge_catalog(
	const HomeCatalogTrack *tracks, std::size_t count, std::size_t primaryCount,
	const std::size_t *credits, std::size_t creditCount, std::uint8_t *kept);

enum class DiscographyFilter : std::uint8_t { All, Albums, SinglesAndEps };
enum class HomeReleaseKind : std::uint8_t { Other, Album, Single, Ep, Compilation };
struct HomeRelease {
	HomeReleaseKind kind;
	bool youtube;
};

extern "C" std::size_t mokagram_home_select_releases(
	const HomeRelease *releases, std::size_t count,
	DiscographyFilter filter, bool hideYoutube, std::size_t *output);

enum class HomeDetail : std::uint8_t { Feed, Track, Album, Artist };
enum class HomeBackTarget : std::uint8_t { Feed, Artist, Search };

struct HomeNavigation {
	std::int32_t returnScroll, artistFeedScroll;
	HomeDetail detail;
	bool returnToArtist, backToSearch;
};

extern "C" {
void mokagram_home_nav_close(HomeNavigation &state, bool reset);
bool mokagram_home_nav_open(HomeNavigation &state, HomeDetail detail, std::int32_t scroll);
HomeBackTarget mokagram_home_nav_back(const HomeNavigation &state);
} // extern "C"

// Host style metrics in scaled widget pixels, not device pixels.
struct Metrics {
	std::int32_t space2, space4, space8, space12, space16, space24, space32;
	std::int32_t headerHeight, headerDoubleHeight, backWidth, navMinWidth, navMaxWidth;
	std::int32_t verticalNavWidth, detailNavWidth;
	std::int32_t barHeight, barMaxWidth, barCover, ultraWidth, compactWidth, barInfoMaxWidth;
	std::int32_t queueMinWidth, queueMaxWidth;
	std::int32_t wideCoverWidth, coverColumnMin, coverColumnMax;
	std::int32_t wideCoverMax, narrowCoverHeightMax, coverMin, coverInfoHeight;
	std::int32_t timeWidth, seekRowMaxWidth, volumeWidth, listMaxWidth;
};

struct LayoutInput {
	Size window;
	Size collapse, queue, heart;
	std::int32_t filterWidth, playHeight, seekHeight, volumeHeight;
	double queueProgress, barProgress;
	bool now, home, homeDetail, search, missingLyrics, hasTrack;
};
struct Layout {
	Rect nav, homeBack, center, bar, cover, info, lyrics, queuePanel;
	Rect barCover, barInfo, seek, timeNow, timeTotal, volume;
	Point heart, queue, collapse;
	std::int32_t controlsLeft, controlsWidth, controlsTop;
	std::int32_t contentBottom, scrollWidth, scrollBottom, bottomPadding;
	bool verticalNav, compact, ultra, barShown;
	bool secondaryControls, volumeVisible, lyricsVisible, pagesVisible;
};

struct Selection {
	double x, y, width, height;
};

struct HomeCoverPreviewMetrics {
	std::int32_t horizontalReserve, verticalReserve, sideLimit, verticalShift, labelGap, labelHeight;
};

struct HomeCoverPreviewGeometry {
	Selection target, label, movement;
};

enum class HomeCoverPreviewClose : std::uint8_t { Keep, Delete, Animate };

extern "C" void mokagram_home_cover_preview_geometry(
	Size area, Rect source, const HomeCoverPreviewMetrics &metrics, HomeCoverPreviewGeometry &output);
extern "C" bool mokagram_home_cover_preview_outside(const Selection &target, Point pointer);
extern "C" HomeCoverPreviewClose mokagram_home_cover_preview_close(bool closing, bool skipAnimation);

struct RasterPoint {
	double x, y;
};

struct RasterTarget {
	std::uint32_t *pixels;
	std::size_t width, height;
};

extern "C" bool mokagram_home_carousel_fade(
	const RasterTarget &target, std::uint32_t rgba, bool right);

enum class CompactIcon : std::uint8_t {
	Close, Search, More, Block, Heart, HeartFill,
};

extern "C" bool mokagram_compact_icon(
	const RasterTarget &target, CompactIcon icon, double ratio, std::uint32_t color);

struct TextMask {
	const std::uint32_t *white, *black;
	std::size_t width, height;
};

struct TextTone {
	double left, right, start, end;
};

struct TextMotion {
	double elapsedMs = 0., distance = 0., speed = 0., feather = 0.;
};

struct LyricOpacity {
	double sung, unsung, subtitle;
};

struct RasterLayer {
	const std::uint32_t *pixels;
	std::size_t width, height, stride;
	Selection source;
	std::uint32_t color;
	double opacity;
};

struct RasterGlow {
	RasterPoint center;
	double radius;
	std::uint32_t color;
};

struct RasterBackdrop {
	std::uint16_t *pixels;
	std::size_t width, height;
	Size area;
	std::uint32_t base, shade;
	RasterGlow ambient, cover;
};

enum class PlayerTab : std::uint8_t { Now, Home, Search, Library, Playlists, Count };

enum class WidgetEvent : std::uint8_t { Show, Hide, Close };
enum class WidgetOp : std::uint8_t {
	CoverContent, ShowCanvas, Refresh, UpdateTitle, UpdateTimer,
	BeginClose, LeaveClip, ReleaseContent, StopGlow, HideHint, StopBack,
	StopTimer, ReleaseVisualizer, StopTitle, HideCanvas, ReleaseMotion,
	ClearUpcoming, ClearBackdrop, FinishClose,
};
struct TabWidgets {
	bool search, chooseChat, filters, retry, focusSearch, hideHint;
};
struct PageMetrics {
	std::int32_t splitAt, maxWidth, sidebarMin, sidebarMax, gap;
	std::int32_t stackAt, fieldMax, buttonMax, inset, horizontalPadding;
	std::int32_t spacing, fieldHeight, rowGap, buttonHeight, rowStep;
};
struct PageWidgets {
	Rect page, sidebar, field, source, choose;
	bool split;
};

extern "C" void mokagram_fullscreen_event(
	WidgetEvent event, bool closing, void *context, void (*apply)(void*, WidgetOp));
extern "C" void mokagram_fullscreen_tab(
	PlayerTab tab, bool chats, bool failed, bool fieldVisible,
	bool emptySearch, bool missingLyrics, TabWidgets &output);
extern "C" void mokagram_fullscreen_pages(
	const PageMetrics &metrics, PlayerTab tab, Rect center,
	std::int32_t scrollWidth, std::int32_t top, std::int32_t bottom, PageWidgets &output);

struct TabTransition {
	std::int32_t direction;
	bool reverseCover, cancelCover, changeTab, animate, syncLibrary, syncPlaylists;
};

extern "C" void mokagram_player_tab_transition(
	PlayerTab from,
	PlayerTab to,
	bool coverMoving,
	bool motionEnabled,
	TabTransition &output);

enum class InputKey : std::uint8_t {
	Other, Space, E, Q, W, L, H, N, S, P, Escape, Down, Up, Enter,
};

enum class KeyAction : std::uint8_t {
	Pass, Consume, Play, Next, Previous, Queue, Favorite, Home, Now, Search, Playlists,
	ClearSearch, BlurSearch, FocusSearch, FocusResult, RunSearch, ActivateResult,
};

struct KeyboardInput {
	std::size_t resultIndex, resultCount;
	InputKey key;
	bool searching, searchField, textInput, modified, repeat, searchText, searchPending;
};

struct KeyDecision {
	std::size_t row;
	KeyAction action;
};

enum class InfoHover : std::uint8_t {
	None, Title, Artist, Cover, BarCover, BarTitle, BarArtist,
};

struct InfoHit {
	bool transition, barCover, barArtist, barInfo, coverTitle, coverArtist, cover;
	bool now, ultra, compact, barInfoHasWidth, barCoverWide, hasArtist, hasTitle;
};

struct Transport {
	Point shuffle, previous, play, next, repeat;
};

struct QueuePanel {
	Rect geometry, tabs, first, second;
	std::int32_t searchWidth, searchTop;
	bool shown;
};

struct Spring {
	double value = 0.;
	double velocity = 0.;
	double target = 0.;
	double decay = 0.;
	double oscillation = 0.;
};

// Rust emits these commands synchronously. Qt owns the paint stack and resources.
enum class PaintOp : std::uint8_t {
	Backdrop,
	ClearBackdrop,
	PlainBackdrop,
	HomeGlow,
	FilterSkeleton,
	Navigation,
	LyricsCaption,
	TabNote,
	SearchCaption,
	BarSurface,
	FullCover,
	PartialCover,
	BarDetails,
	CoverPrevious,
	CoverCurrent,
	CoverCurrentWithCanvas,
	CoverShade,
	CoverLoading,
	CoverPreviousText,
	CoverCurrentText,
	BarArtwork,
	BarText,
	BarTimes,
	QueueTrack,
	QueueSelection,
	QueueCard,
	QueueTint,
	BackdropArtwork,
	BackdropCanvas,
	BackdropShade,
	BackdropAmbient,
	BackdropSolid,
	BackdropCoverGlow,
};

struct PaintSink {
	const void *context;
	void (*emit)(const void *context, PaintOp op, double opacity);
};

enum class CoverDamage : std::uint8_t { None, Partial, Full };

struct ScenePaint {
	CoverDamage damage;
	bool home, homeDetail, now, search, barShown, coverColors;
	bool filterSkeleton, lyricsCaption, tabNote, searchCaption;
};

extern "C" {

void mokagram_player_view_result_row(
	Size row,
	std::int32_t artSize,
	std::int32_t durationWidth,
	bool telegram,
	ResultRowLayout &output);

void mokagram_player_view_layout(
	const Metrics &metrics,
	const LayoutInput &input,
	Layout &output);

void mokagram_player_view_nav_items(
	const Metrics &metrics,
	Rect nav,
	bool vertical,
	Rect (&items)[5]);

void mokagram_player_view_nav_selection(
	const Metrics &metrics,
	Rect nav,
	bool vertical,
	std::int32_t selected,
	double position,
	double velocity,
	double stiffness,
	Selection &output);

void mokagram_player_view_key(const KeyboardInput &input, KeyDecision &output);
InfoHover mokagram_player_view_info_hit(const InfoHit &input);
int mokagram_player_view_reveal_row(int current, int maximum, int viewport, int top, int height);
bool mokagram_player_view_raster(
	const RasterTarget &target,
	Selection rect,
	const RasterPoint *outline,
	std::size_t outlineCount,
	const RasterLayer (&layers)[3],
	double shade,
	bool evenOdd);
void mokagram_player_view_scroll_mask(
	std::uint32_t *pixels, std::size_t height, std::size_t depth, bool above, bool below);
bool mokagram_player_view_backdrop(const RasterBackdrop &target, const RasterLayer &artwork);
double mokagram_player_text_scroll_resume(const TextMotion &motion);
bool mokagram_player_text_paint(
	const RasterTarget &target,
	const TextMask &mask,
	std::uint32_t color,
	const TextTone &tone,
	const TextMotion &motion);
TextTone mokagram_player_text_lyric_tone(
	double position,
	std::int32_t from,
	std::int32_t to,
	double sung,
	double unsung,
	bool rtl);
LyricOpacity mokagram_player_text_lyric_opacity(
	bool synced,
	bool light,
	bool past,
	std::int32_t distance,
	double weight,
	double center,
	double height);
double mokagram_player_text_lyric_progress(
	std::int64_t at,
	std::int64_t start,
	std::int64_t duration,
	std::int32_t from,
	std::int32_t to,
	std::int32_t length);
std::size_t mokagram_player_view_focus(
	const std::uint8_t *eligible,
	std::size_t count,
	std::size_t current,
	bool forward);

void mokagram_player_view_transport(
	std::int32_t width,
	Point origin,
	bool ultra,
	const Size (&buttons)[5],
	std::int32_t minGap,
	std::int32_t maxGap,
	Transport &output);

void mokagram_player_view_queue_panel(
	const Metrics &metrics,
	Rect target,
	std::int32_t windowWidth,
	bool open,
	double progress,
	QueuePanel &output);

bool mokagram_player_view_spring_start(
	Spring &state,
	double from,
	double target,
	double damping,
	double stiffness,
	bool running);

bool mokagram_player_view_spring_tick(Spring &state, double seconds);

void mokagram_player_view_paint_background(double plain, PaintSink sink);
void mokagram_player_view_paint_scene(const ScenePaint &scene, PaintSink sink);
void mokagram_compact_paint_info(bool transition, double opacity, PaintSink sink);
void mokagram_player_view_paint_cover(
	double fade,
	double expanded,
	bool artwork,
	bool metadata,
	PaintSink sink);
void mokagram_player_view_paint_bar(
	bool homeSurface,
	bool artwork,
	bool metadata,
	double fade,
	PaintSink sink);
void mokagram_player_view_paint_queue_tabs(PaintSink sink);
void mokagram_player_view_paint_queue_card(bool tinted, PaintSink sink);
void mokagram_player_view_paint_backdrop(
	bool coverColors,
	bool canvas,
	bool ambient,
	bool coverGlow,
	PaintSink sink);

} // extern "C"
} // namespace Mokagram::Music::RustPlayerView
