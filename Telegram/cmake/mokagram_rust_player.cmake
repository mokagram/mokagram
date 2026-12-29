get_target_property(rust_player_arch Telegram OSX_ARCHITECTURES)
if (CMAKE_SYSTEM_NAME STREQUAL "Darwin" AND rust_player_arch STREQUAL "arm64")
    set(rust_player_default ON)
    set(rust_player_target aarch64-apple-darwin)
    set(rust_player_environment "MACOSX_DEPLOYMENT_TARGET=${CMAKE_OSX_DEPLOYMENT_TARGET}")
else()
    set(rust_player_default OFF)
    if (CMAKE_SYSTEM_NAME STREQUAL "Linux"
        AND CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64"
        AND NOT CMAKE_CROSSCOMPILING)
        set(rust_player_default ON)
        set(rust_player_target x86_64-unknown-linux-gnu)
    endif()
endif()

option(MOKAGRAM_EXPERIMENTAL_RUST_PLAYER "Use the Rust playback runtime for mokaGram music" ${rust_player_default})
option(MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW "Use the Rust fullscreen and compact music player view" ${rust_player_default})
if (NOT MOKAGRAM_EXPERIMENTAL_RUST_PLAYER AND NOT MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW)
    return()
endif()
if (NOT rust_player_target)
    message(FATAL_ERROR "The Rust player and its view require macOS arm64 or native Linux x86-64 (GNU libc)")
endif()

set(rust_player_toolchain "${libs_loc}/../ThirdParty/rust")
find_program(MOKAGRAM_RUSTC rustc HINTS "${rust_player_toolchain}/cargo/bin" REQUIRED)
get_filename_component(rust_player_rustc_bin "${MOKAGRAM_RUSTC}" DIRECTORY)
get_filename_component(rust_player_rustc_bin "${rust_player_rustc_bin}" REALPATH)
get_filename_component(rust_player_prepared_bin "${rust_player_toolchain}/cargo/bin" REALPATH)
if (rust_player_rustc_bin STREQUAL rust_player_prepared_bin)
    list(APPEND rust_player_environment
        "RUSTUP_HOME=${rust_player_toolchain}/rustup"
        "CARGO_HOME=${rust_player_toolchain}/cargo")
endif()

if (MOKAGRAM_EXPERIMENTAL_RUST_PLAYER_VIEW)
    include("${CMAKE_CURRENT_LIST_DIR}/mokagram_rust_player_view.cmake")
endif()
if (NOT MOKAGRAM_EXPERIMENTAL_RUST_PLAYER)
    return()
endif()

set(rust_player_dir ${src_loc}/mokagram/music)
set(rust_player_source ${rust_player_dir}/rust_player.rs)
set(rust_player_object ${CMAKE_CURRENT_BINARY_DIR}/mokagram_rust_player.o)
set(rust_player_archive ${CMAKE_CURRENT_BINARY_DIR}/libmokagram_rust_player.a)

# Link the native LTO object only, not the toolchain's bundled bitcode objects.
add_custom_command(
OUTPUT ${rust_player_archive}
    COMMAND ${CMAKE_COMMAND} -E env ${rust_player_environment}
        ${MOKAGRAM_RUSTC} --edition=2024 --target=${rust_player_target}
        --crate-type=staticlib --emit=obj -C opt-level=2 -C panic=abort -C lto=fat
        -o ${rust_player_object} ${rust_player_source}
    COMMAND ${CMAKE_AR} rcs ${rust_player_archive}.new ${rust_player_object}
    COMMAND ${CMAKE_COMMAND} -E rename ${rust_player_archive}.new ${rust_player_archive}
    DEPENDS
        ${rust_player_source}
        ${rust_player_dir}/rust_audio_cache.rs
        ${rust_player_dir}/rust_audio_runtime.rs
        ${rust_player_dir}/rust_lrc_scan.rs
        ${rust_player_dir}/rust_lyrics_match.rs
        ${rust_player_dir}/rust_queue_policy.rs
        ${rust_player_dir}/rust_recommendation_rank.rs
        ${rust_player_dir}/rust_timeline.rs
    BYPRODUCTS ${rust_player_object}
    VERBATIM
)
add_custom_target(mokagram_rust_player_build DEPENDS ${rust_player_archive})
add_library(mokagram_rust_player STATIC IMPORTED)
set_target_properties(mokagram_rust_player PROPERTIES IMPORTED_LOCATION ${rust_player_archive})
add_dependencies(mokagram_rust_player mokagram_rust_player_build)
target_link_libraries(Telegram PRIVATE mokagram_rust_player)
set_property(SOURCE
    ${src_loc}/media/audio/media_audio.cpp
    ${src_loc}/media/streaming/media_streaming_audio_track.cpp
    ${src_loc}/media/streaming/media_streaming_player.cpp
    ${rust_player_dir}/mokagram_lyrics.cpp
    ${rust_player_dir}/mokagram_lyrics_alignment.cpp
    ${rust_player_dir}/mokagram_music_library.cpp
    ${rust_player_dir}/mokagram_music_ui.cpp
    ${rust_player_dir}/mokagram_soundcloud.cpp
    APPEND PROPERTY COMPILE_DEFINITIONS MOKAGRAM_EXPERIMENTAL_RUST_PLAYER)
