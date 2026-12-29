// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.

use super::{Rect, rust_player_view_input::PlayerTab};
use core::ffi::c_void;

#[repr(u8)]
#[derive(Clone, Copy)]
pub enum WidgetEvent {
    Show,
    Hide,
    Close,
}

#[repr(u8)]
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum WidgetOp {
    CoverContent,
    ShowCanvas,
    Refresh,
    UpdateTitle,
    UpdateTimer,
    BeginClose,
    LeaveClip,
    ReleaseContent,
    StopGlow,
    HideHint,
    StopBack,
    StopTimer,
    ReleaseVisualizer,
    StopTitle,
    HideCanvas,
    ReleaseMotion,
    ClearUpcoming,
    ClearBackdrop,
    FinishClose,
}

fn dispatch(event: WidgetEvent, closing: bool, mut apply: impl FnMut(WidgetOp)) {
    use WidgetOp::*;
    match event {
        WidgetEvent::Show => {
            apply(CoverContent);
            apply(ShowCanvas);
            apply(Refresh);
            apply(UpdateTitle);
            apply(UpdateTimer);
        }
        WidgetEvent::Hide => {
            apply(LeaveClip);
            apply(ReleaseContent);
            apply(StopGlow);
            apply(HideHint);
            apply(StopTimer);
            apply(ReleaseVisualizer);
            apply(StopTitle);
            apply(HideCanvas);
            apply(ClearUpcoming);
            apply(ClearBackdrop);
        }
        WidgetEvent::Close if !closing => {
            // Mark closing before Qt can deliver nested notifications.
            apply(BeginClose);
            apply(LeaveClip);
            apply(ReleaseContent);
            apply(HideHint);
            apply(StopBack);
            apply(StopTimer);
            apply(ReleaseVisualizer);
            apply(ReleaseMotion);
            apply(ClearUpcoming);
            apply(FinishClose);
        }
        WidgetEvent::Close => {}
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_fullscreen_event(
    event: WidgetEvent,
    closing: bool,
    context: *mut c_void,
    apply: extern "C" fn(*mut c_void, WidgetOp),
) {
    dispatch(event, closing, |op| apply(context, op));
}

#[repr(C)]
#[derive(Default)]
pub struct TabWidgets {
    search: bool,
    choose_chat: bool,
    filters: bool,
    retry: bool,
    focus_search: bool,
    hide_hint: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_fullscreen_tab(
    tab: PlayerTab,
    chats: bool,
    failed: bool,
    field_visible: bool,
    empty_search: bool,
    missing_lyrics: bool,
    out: &mut TabWidgets,
) {
    let search = tab == PlayerTab::Search;
    *out = TabWidgets {
        search,
        choose_chat: search && chats,
        filters: search && !chats,
        retry: search && failed,
        focus_search: search && !field_visible,
        hide_hint: !empty_search && !missing_lyrics,
    };
}

#[repr(C)]
pub struct PageMetrics {
    split_at: i32,
    max_width: i32,
    sidebar_min: i32,
    sidebar_max: i32,
    gap: i32,
    stack_at: i32,
    field_max: i32,
    button_max: i32,
    inset: i32,
    horizontal_padding: i32,
    spacing: i32,
    field_height: i32,
    row_gap: i32,
    button_height: i32,
    row_step: i32,
}

#[repr(C)]
#[derive(Default)]
pub struct PageWidgets {
    page: Rect,
    sidebar: Rect,
    field: Rect,
    source: Rect,
    choose: Rect,
    split: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_fullscreen_pages(
    m: &PageMetrics,
    tab: PlayerTab,
    center: Rect,
    scroll_width: i32,
    top: i32,
    bottom: i32,
    out: &mut PageWidgets,
) {
    let split = tab == PlayerTab::Playlists && scroll_width >= m.split_at;
    let width = if split {
        scroll_width.min(m.max_width)
    } else {
        scroll_width
    };
    let left = center.x + (center.width - width) / 2;
    let height = (bottom - top).max(0);
    let sidebar = if split {
        (width / 3).max(m.sidebar_min).min(m.sidebar_max)
    } else {
        0
    };
    let offset = if split { sidebar + m.gap } else { 0 };
    let inner = (center.width - m.horizontal_padding).max(0);
    let field_width = inner.min(m.field_max);
    let x = center.x + m.inset;
    let y = center.y + m.spacing;
    let stacked = center.width < m.stack_at;
    let button = if stacked {
        inner
    } else {
        ((inner - m.spacing) / 2).max(0)
    }
    .min(m.button_max);
    let group_width = if stacked {
        button
    } else {
        2 * button + m.spacing
    };
    let group_x = x + (inner - group_width) / 2;
    let group_y = y + m.field_height + m.row_gap;
    let (dx, dy) = if stacked {
        (0, m.row_step)
    } else {
        (button + m.spacing, 0)
    };
    *out = PageWidgets {
        page: Rect::new(left + offset, top, width - offset, height),
        sidebar: Rect::new(left, top, sidebar, height),
        field: Rect::new(
            x + (inner - field_width) / 2,
            y,
            field_width,
            m.field_height,
        ),
        source: Rect::new(group_x, group_y, button, m.button_height),
        choose: Rect::new(group_x + dx, group_y + dy, button, m.button_height),
        split,
    };
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn closing_marks_widget_before_cleanup_and_ignores_reentry() {
        use WidgetOp::*;
        let mut ops = Vec::new();
        dispatch(WidgetEvent::Close, false, |op| ops.push(op));
        assert_eq!(ops.first(), Some(&BeginClose));
        assert_eq!(ops.last(), Some(&FinishClose));
        ops.clear();
        dispatch(WidgetEvent::Close, true, |op| ops.push(op));
        assert!(ops.is_empty());
        dispatch(WidgetEvent::Hide, true, |op| ops.push(op));
        assert!(ops.contains(&StopTimer) && ops.contains(&ReleaseVisualizer));
        assert!(!ops.contains(&FinishClose));
        ops.clear();
        dispatch(WidgetEvent::Show, false, |op| ops.push(op));
        assert_eq!(
            ops,
            [CoverContent, ShowCanvas, Refresh, UpdateTitle, UpdateTimer]
        );
    }

    #[test]
    fn search_only_takes_focus_on_entry() {
        let mut w = TabWidgets::default();
        mokagram_fullscreen_tab(PlayerTab::Search, false, false, false, true, false, &mut w);
        assert!(w.search && w.focus_search && w.filters && !w.hide_hint);
        mokagram_fullscreen_tab(PlayerTab::Search, true, true, true, false, false, &mut w);
        assert!(w.choose_chat && w.retry && !w.filters && !w.focus_search);
        mokagram_fullscreen_tab(PlayerTab::Now, true, true, false, false, true, &mut w);
        assert!(!w.search && !w.choose_chat && !w.retry && !w.hide_hint);
    }

    fn pages(tab: PlayerTab, width: i32, bottom: i32) -> PageWidgets {
        let m = PageMetrics {
            split_at: 800,
            max_width: 1320,
            sidebar_min: 260,
            sidebar_max: 360,
            gap: 16,
            stack_at: 500,
            field_max: 760,
            button_max: 240,
            inset: 10,
            horizontal_padding: 20,
            spacing: 8,
            field_height: 52,
            row_gap: 12,
            button_height: 40,
            row_step: 48,
        };
        let mut out = PageWidgets::default();
        mokagram_fullscreen_pages(
            &m,
            tab,
            Rect::new(30, 20, width, 600),
            width,
            80,
            bottom,
            &mut out,
        );
        out
    }

    #[test]
    fn playlists_split_only_at_threshold_and_center_wide_content() {
        assert!(!pages(PlayerTab::Playlists, 799, 600).split);
        let w = pages(PlayerTab::Playlists, 800, 600);
        assert!(w.split);
        assert_eq!((w.sidebar.width, w.page.x, w.page.width), (266, 312, 518));
        let w = pages(PlayerTab::Playlists, 1600, 60);
        assert_eq!((w.sidebar.x, w.sidebar.width, w.page.height), (170, 360, 0));
        assert!(!pages(PlayerTab::Library, 1600, 600).split);
    }

    #[test]
    fn chat_controls_stack_below_threshold() {
        let w = pages(PlayerTab::Search, 499, 600);
        assert_eq!((w.choose.x, w.choose.y), (w.source.x, w.source.y + 48));
        let w = pages(PlayerTab::Search, 500, 600);
        assert_eq!((w.choose.x, w.choose.y), (w.source.end_x() + 8, w.source.y));
        assert_eq!(pages(PlayerTab::Search, 10, 0).field.width, 0);
    }
}
