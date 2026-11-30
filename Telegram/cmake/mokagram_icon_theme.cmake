# Apply the app's icon themes at the common Qt style mask renderer.
set(moka_icon_renderer "${CMAKE_CURRENT_SOURCE_DIR}/lib_ui/ui/style/style_core_icon.cpp")
set(moka_icon_theme_header "${CMAKE_CURRENT_SOURCE_DIR}/SourceFiles/mokagram/ui/mokagram_icon_theme.h")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${moka_icon_renderer}")

get_target_property(moka_ui_sources lib_ui SOURCES)
list(FIND moka_ui_sources "${moka_icon_renderer}" moka_renderer_index)
if (moka_renderer_index EQUAL -1)
    message(FATAL_ERROR "Cannot locate the shared icon renderer")
endif()
list(REMOVE_AT moka_ui_sources ${moka_renderer_index})
set_property(TARGET lib_ui PROPERTY SOURCES "${moka_ui_sources}")

file(READ "${moka_icon_renderer}" moka_icon_source)
string(FIND "${moka_icon_source}" "QImage CreateIconMask(" moka_mask_start)
string(FIND "${moka_icon_source}" "QImage ResolveIconMask(" moka_mask_end)
if (moka_mask_start EQUAL -1 OR moka_mask_end EQUAL -1)
    message(FATAL_ERROR "The shared icon renderer no longer exposes its mask loader")
endif()
string(REPLACE "QImage CreateIconMask(" "QImage CreateStockIconMask(" moka_icon_source "${moka_icon_source}")
set(moka_mask_hook [=[
[[nodiscard]] QImage CreateIconMask(
		not_null<const IconMask*> mask,
		int scale,
		bool ignoreDpr = false) {
	using namespace Mokagram::IconTheme;
	auto stock = CreateStockIconMask(mask, scale, ignoreDpr);
	const auto variant = Active();
	if (variant == IosTelegram || stock.isNull()) {
		return stock;
	}
	const auto bytes = QByteArray::fromRawData(
		reinterpret_cast<const char*>(mask->data()), mask->size());
	const auto canonical = bytes.startsWith("SVG:")
		? QImage()
		: CreateStockIconMask(mask, 100, true);
	const auto path = Lookup(bytes, canonical, variant);
	if (path.isEmpty()) {
		return stock;
	}
	const auto ratio = stock.devicePixelRatio();
	auto replacement = Render(
		path,
		stock.size(),
		ratio,
		int(ConvertScale(18, scale) * ratio));
	return replacement.isNull() ? std::move(stock) : std::move(replacement);
}

[[nodiscard]] QImage ResolveIconMask(
]=])
string(REPLACE "[[nodiscard]] QImage ResolveIconMask(" "${moka_mask_hook}" moka_icon_source "${moka_icon_source}")
string(PREPEND moka_icon_source "#include \"${moka_icon_theme_header}\"\n")
set(moka_icon_overlay "${CMAKE_CURRENT_BINARY_DIR}/mokagram/style_core_icon.cpp")
file(CONFIGURE OUTPUT "${moka_icon_overlay}" CONTENT "${moka_icon_source}" @ONLY)
target_sources(lib_ui PRIVATE "${moka_icon_overlay}")
