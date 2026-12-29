// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.
use core::ffi::c_void;

// Wire values match rust_player_view.h. The sink runs synchronously on the
// paint stack; Rust never owns a painter, an image, or a font.
#[derive(Clone, Copy)]
#[repr(u8)]
pub enum PaintOp {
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
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct PaintSink {
    context: *const c_void,
    emit: extern "C" fn(*const c_void, PaintOp, f64),
}

impl PaintSink {
    fn draw(self, op: PaintOp) {
        self.with_opacity(op, 0.);
    }

    fn with_opacity(self, op: PaintOp, opacity: f64) {
        (self.emit)(self.context, op, opacity);
    }
}

#[repr(u8)]
pub enum CoverDamage {
    None,
    Partial,
    Full,
}

#[repr(C)]
pub struct ScenePaint {
    damage: CoverDamage,
    home: bool,
    home_detail: bool,
    now: bool,
    search: bool,
    bar_shown: bool,
    cover_colors: bool,
    filter_skeleton: bool,
    lyrics_caption: bool,
    tab_note: bool,
    search_caption: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_paint_background(plain: f64, sink: PaintSink) {
    use PaintOp::*;
    sink.draw(if plain < 1. { Backdrop } else { ClearBackdrop });
    if plain > 0. {
        sink.with_opacity(PlainBackdrop, plain);
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_paint_scene(scene: &ScenePaint, sink: PaintSink) {
    use PaintOp::*;
    if scene.home_detail && scene.cover_colors {
        sink.draw(HomeGlow);
    }
    if scene.search && scene.filter_skeleton {
        sink.draw(FilterSkeleton);
    }
    sink.draw(Navigation);
    if scene.now && scene.lyrics_caption {
        sink.draw(LyricsCaption);
    }
    if !scene.now && !scene.home_detail {
        if scene.tab_note {
            sink.draw(TabNote);
        }
        if scene.search && scene.search_caption {
            sink.draw(SearchCaption);
        }
    }
    let parent_paints_bar = scene.bar_shown && !scene.home;
    if parent_paints_bar {
        sink.draw(BarSurface);
    }
    match scene.damage {
        CoverDamage::None => (),
        CoverDamage::Partial => sink.draw(PartialCover),
        CoverDamage::Full => sink.draw(FullCover),
    }
    if parent_paints_bar {
        sink.draw(BarDetails);
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_paint_info(transition: bool, opacity: f64, sink: PaintSink) {
    if transition {
        sink.draw(PaintOp::CoverPrevious);
        sink.with_opacity(PaintOp::CoverCurrent, opacity);
    } else {
        sink.draw(PaintOp::CoverCurrent);
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_paint_cover(
    fade: f64,
    expanded: f64,
    artwork: bool,
    metadata: bool,
    sink: PaintSink,
) {
    use PaintOp::*;
    let previous = 1. - fade;
    if artwork {
        if previous > 0. {
            sink.with_opacity(CoverPrevious, previous);
        }
        if fade > 0. {
            let current = if expanded > 0. {
                CoverCurrentWithCanvas
            } else {
                CoverCurrent
            };
            sink.with_opacity(current, fade);
        }
    }
    sink.with_opacity(CoverShade, expanded);
    if metadata {
        sink.draw(CoverLoading);
        if previous > 0. {
            sink.with_opacity(CoverPreviousText, previous);
        }
        if fade > 0. {
            sink.with_opacity(CoverCurrentText, fade);
        }
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_paint_bar(
    home_surface: bool,
    artwork: bool,
    metadata: bool,
    fade: f64,
    sink: PaintSink,
) {
    use PaintOp::*;
    if home_surface {
        sink.draw(BarSurface);
    }
    if artwork {
        sink.with_opacity(BarArtwork, fade);
    }
    if metadata {
        sink.draw(BarText);
    }
    sink.draw(BarTimes);
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_paint_queue_tabs(sink: PaintSink) {
    sink.draw(PaintOp::QueueTrack);
    sink.draw(PaintOp::QueueSelection);
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_paint_queue_card(tinted: bool, sink: PaintSink) {
    sink.draw(if tinted {
        PaintOp::QueueTint
    } else {
        PaintOp::QueueCard
    });
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_player_view_paint_backdrop(
    cover_colors: bool,
    canvas: bool,
    ambient: bool,
    cover_glow: bool,
    sink: PaintSink,
) {
    use PaintOp::*;
    if cover_colors {
        sink.draw(if canvas {
            BackdropCanvas
        } else {
            BackdropArtwork
        });
        sink.draw(BackdropShade);
        if ambient {
            sink.draw(BackdropAmbient);
        }
    } else {
        sink.draw(BackdropSolid);
    }
    if cover_glow {
        sink.draw(BackdropCoverGlow);
    }
}
