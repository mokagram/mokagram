set(rust_view_dir ${src_loc}/mokagram/music)
set(rust_view_source ${rust_view_dir}/rust_player_view.rs)
set(rust_view_archive ${CMAKE_CURRENT_BINARY_DIR}/libmokagram_rust_player_view.a)

# Linux needs rustc to include its core functions in the view archive.
# Other platforms keep the object archive to avoid duplicate panic handlers
# from TinyASR and other Rust static libraries.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(rust_view_compile_commands
        COMMAND ${CMAKE_COMMAND} -E env ${rust_player_environment}
            ${MOKAGRAM_RUSTC} --edition=2024 --target=${rust_player_target}
            --crate-type=staticlib -C opt-level=2 -C panic=abort -C lto=fat
            -o ${rust_view_archive} ${rust_view_source})
    set(rust_view_byproducts)
else()
    set(rust_view_object ${CMAKE_CURRENT_BINARY_DIR}/mokagram_rust_player_view.o)
    set(rust_view_compile_commands
        COMMAND ${CMAKE_COMMAND} -E env ${rust_player_environment}
            ${MOKAGRAM_RUSTC} --edition=2024 --target=${rust_player_target}
            --crate-type=rlib --emit=obj -C opt-level=2 -C panic=abort
            -o ${rust_view_object} ${rust_view_source}
        COMMAND ${CMAKE_COMMAND} -E rm -f ${rust_view_archive}
        COMMAND ${CMAKE_AR} rcs ${rust_view_archive} ${rust_view_object})
    set(rust_view_byproducts BYPRODUCTS ${rust_view_object})
endif()

add_custom_command(
    OUTPUT ${rust_view_archive}
    ${rust_view_compile_commands}
    ${rust_view_byproducts}
    DEPENDS
        ${rust_view_source}
        ${rust_view_dir}/rust_button_widget.rs
        ${rust_view_dir}/rust_compact_player_host.rs
        ${rust_view_dir}/rust_compact_player_icons.rs
        ${rust_view_dir}/rust_compact_player_menu.rs
        ${rust_view_dir}/rust_compact_player_view.rs
        ${rust_view_dir}/rust_fullscreen_widget.rs
        ${rust_view_dir}/rust_home_view.rs
        ${rust_view_dir}/rust_island_view.rs
        ${rust_view_dir}/rust_karaoke_view.rs
        ${rust_view_dir}/rust_player_controls.rs
        ${rust_view_dir}/rust_player_view_input.rs
        ${rust_view_dir}/rust_player_view_paint.rs
        ${rust_view_dir}/rust_player_view_raster.rs
        ${rust_view_dir}/rust_player_view_text.rs
        ${rust_view_dir}/rust_seek_widget.rs
    VERBATIM
)
add_custom_target(mokagram_rust_player_view_build DEPENDS ${rust_view_archive})
add_library(mokagram_rust_player_view STATIC IMPORTED)
set_target_properties(mokagram_rust_player_view PROPERTIES IMPORTED_LOCATION ${rust_view_archive})
add_dependencies(Telegram mokagram_rust_player_view_build)
target_link_libraries(Telegram PRIVATE mokagram_rust_player_view)
set_property(SOURCE
    ${rust_view_dir}/mokagram_island.cpp
    ${rust_view_dir}/mokagram_lyrics_ui.cpp
    ${rust_view_dir}/mokagram_music_ui.cpp
    ${rust_view_dir}/mokagram_player_text.cpp
    APPEND PROPERTY COMPILE_DEFINITIONS MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW)
