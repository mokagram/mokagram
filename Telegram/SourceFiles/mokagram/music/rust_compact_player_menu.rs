// This file is part of mokaGram, https://github.com/ecronxy/mokagram
// (c) 2026 @ecronx (https://t.me/ecronx). GPLv3 with the attribution term
// of MOKAGRAM_NOTICE.md (section 7(b)): keep this notice when copying.

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
#[repr(u8)]
pub enum Item {
    Radio,
    Playlist,
    Play,
    PlayPause,
    Speed,
    Recording,
    Previous,
    Next,
    Separator,
    Favorite,
    MoveUp,
    MoveDown,
    Remove,
    Download,
    Forward,
    Chat,
    Profile,
    CopyLink,
    Search,
    Queue,
    Together,
}

#[derive(Clone, Copy)]
#[repr(C)]
pub struct MenuState {
    has_track: bool,
    unavailable: bool,
    telegram: bool,
    forward: bool,
    has_message: bool,
    can_change_speed: bool,
    has_recording: bool,
    previous: bool,
    next: bool,
}

#[repr(C)]
pub struct MenuSink {
    context: *const core::ffi::c_void,
    append: extern "C" fn(*const core::ffi::c_void, Item),
}

fn current_menu(state: MenuState, mut add: impl FnMut(Item)) {
    use Item::*;
    if !state.has_track {
        add(Together);
        return;
    }
    add(Radio);
    add(Playlist);
    add(PlayPause);
    if state.can_change_speed {
        add(Speed);
    }
    if state.has_recording {
        add(Recording);
    }
    if state.previous {
        add(Previous);
    }
    if state.next {
        add(Next);
    }
    add(Separator);
    add(Favorite);
    if !state.telegram {
        add(Download);
    }
    if state.forward {
        add(Forward);
    }
    if state.has_message {
        add(Chat);
    } else if !state.telegram {
        add(Profile);
        add(CopyLink);
    }
    add(Separator);
    add(Search);
    add(Queue);
    add(Together);
}

fn row_menu(state: MenuState, mut add: impl FnMut(Item)) {
    use Item::*;
    if !state.unavailable {
        add(Radio);
    }
    add(Play);
    // Qt opens a queue row menu only for tracks that can be played.
    add(Favorite);
    add(Playlist);
    add(MoveUp);
    add(MoveDown);
    add(Remove);
    if state.unavailable {
        return;
    }
    if state.forward {
        add(Forward);
    }
    if state.telegram {
        add(Chat);
    } else {
        add(Download);
        add(Profile);
        add(CopyLink);
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_menu(row: bool, state: MenuState, sink: MenuSink) {
    let append = |item| (sink.append)(sink.context, item);
    if row {
        row_menu(state, append);
    } else {
        current_menu(state, append);
    }
}

#[repr(C)]
pub struct SpeedChoice {
    rate: f64,
    selected: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_menu_speeds(current: f64, output: &mut [SpeedChoice; 7]) {
    for (choice, rate) in output.iter_mut().zip([0.5, 0.75, 1., 1.25, 1.5, 1.75, 2.]) {
        *choice = SpeedChoice {
            rate,
            selected: (rate - current).abs() < 0.001,
        };
    }
}

#[repr(C)]
pub struct ItemPaint {
    selection: super::Rect,
    icon: super::Point,
    radius: f64,
    show_base: bool,
    show_selection: bool,
}

#[unsafe(no_mangle)]
pub extern "C" fn mokagram_compact_menu_item_paint(
    area: super::Size,
    inset: super::Point,
    radius_limit: i32,
    icon_position: super::Point,
    icon_height: i32,
    center_icon: bool,
    material: bool,
    selected: bool,
    translucent: bool,
    output: &mut ItemPaint,
) {
    let selection = if material {
        super::Rect::new(
            inset.x,
            inset.y,
            (area.width - 2 * inset.x).max(0),
            (area.height - 2 * inset.y).max(0),
        )
    } else {
        super::Rect::new(0, 0, area.width, area.height)
    };
    *output = ItemPaint {
        selection,
        icon: super::Point {
            x: icon_position.x,
            y: if center_icon {
                (area.height - icon_height) / 2
            } else {
                icon_position.y
            },
        },
        radius: if material {
            (f64::from(selection.height) / 2.).min(f64::from(radius_limit))
        } else {
            0.
        },
        show_base: !material && (!selected || translucent),
        show_selection: selected,
    };
}

#[cfg(test)]
mod tests {
    use super::*;
    use Item::*;

    fn track() -> MenuState {
        MenuState {
            has_track: true,
            unavailable: false,
            telegram: false,
            forward: false,
            has_message: false,
            can_change_speed: false,
            has_recording: false,
            previous: false,
            next: false,
        }
    }

    #[test]
    fn menu_selection_preserves_the_two_theme_styles() {
        let area = super::super::Size {
            width: 200,
            height: 32,
        };
        let inset = super::super::Point { x: 8, y: 2 };
        let icon = super::super::Point { x: 14, y: 4 };
        let mut layout = ItemPaint {
            selection: super::super::Rect::default(),
            icon,
            radius: 0.,
            show_base: false,
            show_selection: false,
        };
        mokagram_compact_menu_item_paint(
            area,
            inset,
            16,
            icon,
            20,
            true,
            true,
            true,
            true,
            &mut layout,
        );
        assert_eq!(
            (layout.selection.x, layout.selection.width, layout.radius),
            (8, 184, 14.)
        );
        assert_eq!(layout.icon.y, 6);
        assert!(layout.show_selection && !layout.show_base);

        mokagram_compact_menu_item_paint(
            area,
            inset,
            16,
            icon,
            20,
            false,
            false,
            true,
            true,
            &mut layout,
        );
        assert_eq!(
            (layout.selection.x, layout.selection.width, layout.radius),
            (0, 200, 0.)
        );
        assert_eq!(layout.icon.y, 4);
        assert!(layout.show_selection && layout.show_base);
    }

    #[test]
    fn current_track_menu_keeps_groups_and_telegram_actions() {
        let mut items = Vec::new();
        current_menu(
            MenuState {
                telegram: true,
                forward: true,
                has_message: true,
                can_change_speed: true,
                has_recording: true,
                previous: true,
                next: true,
                ..track()
            },
            |item| items.push(item),
        );
        assert_eq!(
            items,
            [
                Radio, Playlist, PlayPause, Speed, Recording, Previous, Next, Separator, Favorite,
                Forward, Chat, Separator, Search, Queue, Together,
            ]
        );
        items.clear();
        current_menu(
            MenuState {
                has_track: false,
                ..track()
            },
            |item| items.push(item),
        );
        assert_eq!(items, [Together]);
    }

    #[test]
    fn row_keeps_queue_actions_and_only_downloads_external_tracks() {
        let mut items = Vec::new();
        row_menu(track(), |item| items.push(item));
        assert_eq!(
            items,
            [
                Radio, Play, Favorite, Playlist, MoveUp, MoveDown, Remove, Download, Profile,
                CopyLink,
            ]
        );
        items.clear();
        row_menu(
            MenuState {
                telegram: true,
                forward: true,
                ..track()
            },
            |item| items.push(item),
        );
        assert_eq!(
            items,
            [
                Radio, Play, Favorite, Playlist, MoveUp, MoveDown, Remove, Forward, Chat
            ]
        );
    }
}
