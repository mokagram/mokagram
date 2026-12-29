// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.

use super::{Point, Rect, Size};

#[repr(C)]
pub struct Margins {
    left: i32,
    top: i32,
    right: i32,
    bottom: i32,
}

#[repr(C)]
pub struct PopupPlacement {
    anchor: Point,
    screen: Rect,
    window: Size,
    margins: Margins,
    extra_padding: Margins,
    shadow: Margins,
    top_offset: i32,
    parent_width: i32,
    submenu: bool,
    rtl: bool,
    force_left: bool,
    force_top: bool,
    force_right: bool,
    force_bottom: bool,
}

#[repr(C)]
pub struct PopupPosition {
    point: Point,
    right_origin: bool,
    bottom_origin: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_popup_position(
    request: &PopupPlacement,
    output: &mut PopupPosition,
) {
    let a = request;
    let m = &a.margins;
    let screen = a.screen;
    let bounded = screen.width != 0 || screen.height != 0;
    let width = a.window.width;
    let height = a.window.height;
    let right = screen.end_x();
    let bottom = screen.end_y();
    let mut x = a.anchor.x - (a.extra_padding.left - a.shadow.left).max(0);
    let mut y = a.anchor.y - a.top_offset;
    let mut right_origin = false;
    let mut bottom_origin = false;
    if a.rtl {
        let overflows = bounded && x - width < screen.x - m.left;
        if a.force_right || (overflows && !a.force_left) {
            if a.submenu
                && (!bounded || x + a.parent_width - m.left - m.right + width - m.right <= right)
            {
                x += a.parent_width - m.left - m.right;
            } else {
                x = screen.x - m.left;
            }
        } else {
            x -= width;
        }
    } else {
        let overflows = bounded && x + width - m.right > right;
        if a.force_right || (overflows && !a.force_left) {
            if a.submenu
                && (!bounded
                    || x - a.parent_width + m.left + m.right - width + m.right >= screen.x - m.left)
            {
                x += 2 * (m.left + m.right) - a.parent_width - width;
            } else {
                x = a.anchor.x - width + (a.extra_padding.right - a.shadow.right).max(0);
            }
            right_origin = true;
        }
    }
    let overflows = bounded && y + height - m.bottom > bottom;
    if a.force_bottom || (overflows && !a.force_top) {
        if a.submenu {
            y = bottom - height + m.bottom;
        } else {
            y = a.anchor.y - height + m.bottom;
            bottom_origin = true;
        }
    }
    if bounded {
        x = x.min(right + m.right - width).max(screen.x - m.left);
        y = y.min(bottom + m.bottom - height).max(screen.y - m.top);
    }
    *output = PopupPosition {
        point: Point { x, y },
        right_origin,
        bottom_origin,
    };
}

#[repr(u8)]
#[derive(Clone, Copy)]
pub enum PopupKey {
    Other,
    Escape,
    Back,
    Forward,
    Up,
    Down,
}

#[repr(u8)]
#[derive(Clone, Copy)]
pub enum PopupKeyAction {
    Pass,
    Hide,
    HideFast,
    OpenChild,
    SelectPrevious,
    SelectNext,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_popup_key(
    key: PopupKey,
    submenu: bool,
    selected_has_child: bool,
) -> PopupKeyAction {
    use PopupKeyAction as Action;
    match key {
        PopupKey::Escape if submenu => Action::HideFast,
        PopupKey::Escape => Action::Hide,
        PopupKey::Back if submenu => Action::HideFast,
        PopupKey::Forward if selected_has_child => Action::OpenChild,
        PopupKey::Up => Action::SelectPrevious,
        PopupKey::Down => Action::SelectNext,
        _ => Action::Pass,
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_submenu_aim(
    pointer: Point,
    apex: Point,
    from: Point,
    till: Point,
) -> bool {
    let side = |a: Point, b: Point, c: Point| {
        (i64::from(a.x) - i64::from(c.x)) * (i64::from(b.y) - i64::from(c.y))
            - (i64::from(b.x) - i64::from(c.x)) * (i64::from(a.y) - i64::from(c.y))
    };
    let sides = [
        side(pointer, apex, from),
        side(pointer, from, till),
        side(pointer, till, apex),
    ];
    !sides.iter().any(|&value| value < 0) || !sides.iter().any(|&value| value > 0)
}

#[repr(C)]
pub struct ScrollThumb {
    offset: i32,
    length: i32,
    visible: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_scroll_thumb(
    track: i32,
    viewport: i32,
    content: i32,
    maximum: i32,
    position: i32,
    minimum: i32,
    hidden: bool,
    output: &mut ScrollThumb,
) {
    let mut length = if content > 0 {
        (i64::from(track) * i64::from(viewport) / i64::from(content)) as i32
    } else {
        0
    };
    if hidden || length >= track || maximum <= 0 || track < minimum {
        *output = ScrollThumb {
            offset: 0,
            length: 0,
            visible: false,
        };
        return;
    }
    length = length.max(minimum);
    let travel = track - length;
    let offset = (i64::from(travel) * i64::from(position) / i64::from(maximum)) as i32;
    *output = ScrollThumb {
        offset: offset.min(travel),
        length,
        visible: true,
    };
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_scroll_reveal(
    from: i32,
    till: i32,
    maximum: i32,
    current: i32,
    viewport: i32,
) -> i32 {
    let from = from.clamp(0, maximum.max(0));
    if till < 0 || from < current {
        return from;
    }
    let till = till.max(from);
    if till <= current.saturating_add(viewport) {
        return current;
    }
    (till - viewport).min(from)
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_scroll_drag(
    from: i32,
    pointer_delta: i32,
    maximum: i32,
    travel: i32,
) -> i32 {
    let delta = if travel > 0 {
        i64::from(pointer_delta) * i64::from(maximum) / i64::from(travel)
    } else {
        0
    };
    (i64::from(from) + delta).clamp(0, i64::from(maximum.max(0))) as i32
}

#[repr(u8)]
#[derive(PartialEq, Eq, Debug)]
pub enum ContextAction {
    Pass,
    Center,
    Pointer,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_context_action(
    context_mouse: bool,
    context_keyboard: bool,
    menu_key: bool,
    f10: bool,
    shift_only: bool,
) -> ContextAction {
    if context_mouse {
        ContextAction::Pointer
    } else if context_keyboard || menu_key || (f10 && shift_only) {
        ContextAction::Center
    } else {
        ContextAction::Pass
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn scroll_geometry_and_drag_match_the_desktop_viewport() {
        let mut thumb = ScrollThumb {
            offset: 0,
            length: 0,
            visible: false,
        };
        mokagram_compact_scroll_thumb(494, 500, 3000, 2500, 1250, 20, false, &mut thumb);
        assert!(thumb.visible);
        assert_eq!((thumb.offset, thumb.length), (206, 82));
        assert_eq!(mokagram_compact_scroll_drag(10, -7, 2500, 418), 0);
        assert_eq!(mokagram_compact_scroll_drag(1250, 41, 2500, 418), 1495);
        assert_eq!(
            mokagram_compact_scroll_reveal(1270, 1330, 2500, 1250, 500),
            1250
        );
        assert_eq!(
            mokagram_compact_scroll_reveal(1740, 1810, 2500, 1250, 500),
            1310
        );
    }

    #[test]
    fn popup_flips_at_the_screen_edges_with_the_existing_origin() {
        let mut position = PopupPosition {
            point: Point { x: 0, y: 0 },
            right_origin: false,
            bottom_origin: false,
        };
        let request = PopupPlacement {
            anchor: Point { x: 990, y: 790 },
            screen: Rect::new(0, 0, 1000, 800),
            window: Size {
                width: 220,
                height: 200,
            },
            margins: Margins {
                left: 5,
                top: 5,
                right: 5,
                bottom: 5,
            },
            extra_padding: Margins {
                left: 0,
                top: 0,
                right: 0,
                bottom: 0,
            },
            shadow: Margins {
                left: 5,
                top: 5,
                right: 5,
                bottom: 5,
            },
            top_offset: 5,
            parent_width: 0,
            submenu: false,
            rtl: false,
            force_left: false,
            force_top: false,
            force_right: false,
            force_bottom: false,
        };
        mokagram_compact_popup_position(&request, &mut position);
        assert_eq!((position.point.x, position.point.y), (770, 595));
        assert!(position.right_origin && position.bottom_origin);
    }

    #[test]
    fn menu_shortcuts_use_the_keyboard_anchor_only_for_matching_modifiers() {
        assert_eq!(
            mokagram_compact_context_action(false, false, false, true, true),
            ContextAction::Center
        );
        assert_eq!(
            mokagram_compact_context_action(false, false, false, true, false),
            ContextAction::Pass
        );
        assert_eq!(
            mokagram_compact_context_action(true, false, false, false, false),
            ContextAction::Pointer
        );
    }
}
