# Подключения модулей mokaGram к коду Telegram

Автоматический указатель прямых `#include` по текущему рабочему дереву. Номера строк могут измениться; это не полный граф вызовов и не означает, что все файлы изучены. Локальные незакоммиченные изменения включены.

Искать обратные вызовы, регистрации и сборку отдельно.


## appearance

- `Telegram/SourceFiles/boxes/add_contact_box.cpp`: `mokagram_appearance.h`:26
- `Telegram/SourceFiles/boxes/create_poll_box.cpp`: `mokagram_appearance.h`:55
- `Telegram/SourceFiles/boxes/delete_messages_box.cpp`: `mokagram_appearance.h`:25
- `Telegram/SourceFiles/boxes/edit_todo_list_box.cpp`: `mokagram_appearance.h`:32
- `Telegram/SourceFiles/boxes/filters/edit_filter_box.cpp`: `mokagram_appearance.h`:10
- `Telegram/SourceFiles/boxes/filters/edit_filter_chats_list.cpp`: `mokagram_appearance.h`:18
- `Telegram/SourceFiles/boxes/gift_premium_box.cpp`: `mokagram_appearance.h`:44
- `Telegram/SourceFiles/boxes/language_box.cpp`: `mokagram_appearance.h`:34
- `Telegram/SourceFiles/boxes/peer_list_box.cpp`: `mokagram_appearance.h`:25
- `Telegram/SourceFiles/boxes/peers/add_to_community_box.cpp`: `mokagram_appearance.h`:24
- `Telegram/SourceFiles/boxes/peers/edit_peer_color_box.cpp`: `mokagram_appearance.h`:50
- `Telegram/SourceFiles/boxes/peers/edit_peer_info_box.cpp`: `mokagram_appearance.h`:73
- `Telegram/SourceFiles/boxes/peers/edit_peer_permissions_box.cpp`: `mokagram_appearance.h`:25
- `Telegram/SourceFiles/boxes/report_messages_box.cpp`: `mokagram_appearance.h`:19
- `Telegram/SourceFiles/boxes/send_files_box.cpp`: `mokagram_appearance.h`:79
- `Telegram/SourceFiles/boxes/star_gift_cover_box.cpp`: `mokagram_appearance.h`:24
- `Telegram/SourceFiles/boxes/stickers_box.cpp`: `mokagram_appearance.h`:27
- `Telegram/SourceFiles/core/application.cpp`: `mokagram_appearance.h`:13
- `Telegram/SourceFiles/history/history_inner_widget.cpp`: `mokagram_appearance.h`:8
- `Telegram/SourceFiles/history/view/history_view_list_widget.cpp`: `mokagram_appearance.h`:8
- `Telegram/SourceFiles/history/view/history_view_top_bar_widget.cpp`: `mokagram_appearance.h`:9
- `Telegram/SourceFiles/history/view/history_view_translate_bar.cpp`: `mokagram_appearance.h`:9
- `Telegram/SourceFiles/info/info_content_widget.cpp`: `mokagram_appearance.h`:9
- `Telegram/SourceFiles/info/info_layer_widget.cpp`: `mokagram_appearance.h`:9
- `Telegram/SourceFiles/info/info_wrap_widget.cpp`: `mokagram_appearance.h`:9
- `Telegram/SourceFiles/info/media/info_media_buttons.cpp`: `mokagram_appearance.h`:9
- `Telegram/SourceFiles/info/profile/info_profile_actions.cpp`: `mokagram_appearance.h`:9
- `Telegram/SourceFiles/info/profile/info_profile_card_button.h`: `mokagram_appearance.h`:10
- `Telegram/SourceFiles/info/profile/info_profile_members.cpp`: `mokagram_appearance.h`:9
- `Telegram/SourceFiles/info/profile/info_profile_top_bar.cpp`: `mokagram_appearance.h`:78
- `Telegram/SourceFiles/info/profile/info_profile_top_bar_action_button.cpp`: `mokagram_appearance.h`:9
- `Telegram/SourceFiles/info/profile/tabs/info_profile_tabs_host.cpp`: `mokagram_appearance.h`:9
- `Telegram/SourceFiles/info/profile/tabs/info_profile_tabs_strip.cpp`: `mokagram_appearance.h`:9
- `Telegram/SourceFiles/info/stories/info_stories_inner_widget.cpp`: `mokagram_appearance.h`:32
- `Telegram/SourceFiles/settings/sections/settings_information.cpp`: `mokagram_appearance.h`:9
- `Telegram/SourceFiles/settings/sections/settings_main.cpp`: `mokagram_appearance.h`:105
- `Telegram/SourceFiles/settings/settings_builder.cpp`: `mokagram_appearance.h`:22
- `Telegram/SourceFiles/settings/settings_common.cpp`: `mokagram_appearance.h`:10
- `Telegram/SourceFiles/ui/boxes/peer_qr_box.cpp`: `mokagram_appearance.h`:32
- `Telegram/SourceFiles/ui/chat/pinned_bar.cpp`: `mokagram_appearance.h`:10
- `Telegram/SourceFiles/window/window_main_menu.cpp`: `mokagram_appearance.h`:10

## asr

- `Telegram/SourceFiles/history/view/media/history_view_document.cpp`: `mokagram_asr.h`:15

## avatar

- `Telegram/SourceFiles/core/application.cpp`: `mokagram_avatar_shape.h`:17
- `Telegram/SourceFiles/data/data_peer.cpp`: `mokagram_avatar_shape.h`:12
- `Telegram/SourceFiles/ui/userpic_view.cpp`: `mokagram_avatar_shape.h`:11

## commands

- `Telegram/SourceFiles/core/application.cpp`: `mokagram_commands.h`:18
- `Telegram/SourceFiles/history/history_widget.cpp`: `mokagram_commands.h`:103
- `Telegram/SourceFiles/settings/sections/settings_main.cpp`: `mokagram_commands.h`:11

## effects

- `Telegram/SourceFiles/boxes/delete_messages_box.cpp`: `mokagram_black_hole.h`:27
- `Telegram/SourceFiles/core/application.cpp`: `mokagram_effects.h`:14
- `Telegram/SourceFiles/history/history_inner_widget.cpp`: `mokagram_effects.h`:12, `mokagram_black_hole.h`:13
- `Telegram/SourceFiles/history/history_widget.cpp`: `mokagram_effects.h`:10, `mokagram_black_hole.h`:11
- `Telegram/SourceFiles/mainwindow.cpp`: `mokagram_effects.h`:9
- `Telegram/SourceFiles/window/section_widget.cpp`: `mokagram_effects.h`:9

## feed

- `Telegram/SourceFiles/window/window_main_menu.cpp`: `mokagram_feed.h`:22

## forward

- `Telegram/SourceFiles/apiwrap.cpp`: `mokagram_copy_forward.h`:9
- `Telegram/SourceFiles/boxes/share_box.cpp`: `mokagram_copy_forward.h`:9
- `Telegram/SourceFiles/core/application.cpp`: `mokagram_copy_forward.h`:27
- `Telegram/SourceFiles/data/data_peer.cpp`: `mokagram_copy_forward.h`:9
- `Telegram/SourceFiles/history/history_item.cpp`: `mokagram_copy_forward.h`:9

## ghost

- `Telegram/SourceFiles/api/api_send_progress.cpp`: `mokagram_ghost.h`:17
- `Telegram/SourceFiles/api/api_updates.cpp`: `mokagram_ghost.h`:11
- `Telegram/SourceFiles/apiwrap.cpp`: `mokagram_ghost.h`:129
- `Telegram/SourceFiles/core/application.cpp`: `mokagram_ghost.h`:30
- `Telegram/SourceFiles/data/data_histories.cpp`: `mokagram_ghost.h`:40
- `Telegram/SourceFiles/data/data_replies_list.cpp`: `mokagram_ghost.h`:27
- `Telegram/SourceFiles/data/data_stories.cpp`: `mokagram_ghost.h`:31
- `Telegram/SourceFiles/history/history_item.cpp`: `mokagram_ghost.h`:14
- `Telegram/SourceFiles/history/view/history_view_list_widget.cpp`: `mokagram_ghost.h`:83
- `Telegram/SourceFiles/menu/menu_mark_as_read.cpp`: `mokagram_ghost.h`:9
- `Telegram/SourceFiles/window/window_peer_menu.cpp`: `mokagram_ghost.h`:10

## history

- `Telegram/SourceFiles/apiwrap.cpp`: `mokagram_history.h`:130
- `Telegram/SourceFiles/core/application.cpp`: `mokagram_history.h`:25
- `Telegram/SourceFiles/data/data_media_types.cpp`: `mokagram_history.h`:10
- `Telegram/SourceFiles/data/data_session.cpp`: `mokagram_history.h`:10
- `Telegram/SourceFiles/dialogs/dialogs_inner_widget.cpp`: `mokagram_history.h`:12
- `Telegram/SourceFiles/history/history.cpp`: `mokagram_history.h`:12
- `Telegram/SourceFiles/history/history_inner_widget.cpp`: `mokagram_history.h`:16
- `Telegram/SourceFiles/history/history_item.cpp`: `mokagram_history.h`:13, `mokagram_history_filters.h`:16
- `Telegram/SourceFiles/history/history_widget.cpp`: `mokagram_history.h`:101
- `Telegram/SourceFiles/history/view/history_view_bottom_info.cpp`: `mokagram_history.h`:10
- `Telegram/SourceFiles/history/view/history_view_context_menu.cpp`: `mokagram_history.h`:10
- `Telegram/SourceFiles/history/view/history_view_element.cpp`: `mokagram_history_filters.h`:10
- `Telegram/SourceFiles/history/view/history_view_message.cpp`: `mokagram_history.h`:59
- `Telegram/SourceFiles/window/window_main_menu.cpp`: `mokagram_history.h`:20
- `Telegram/SourceFiles/window/window_peer_menu.cpp`: `mokagram_history.h`:17

## inline

- `Telegram/SourceFiles/history/history_widget.cpp`: `mokagram_inline_ui.h`:9
- `Telegram/SourceFiles/history/view/controls/history_view_compose_controls.cpp`: `mokagram_inline_ui.h`:9

## lang

- `Telegram/SourceFiles/boxes/filters/edit_filter_box.cpp`: `mokagram_lang.h`:11
- `Telegram/SourceFiles/boxes/sticker_set_box.cpp`: `mokagram_lang.h`:8
- `Telegram/SourceFiles/dialogs/dialogs_inner_widget.cpp`: `mokagram_lang.h`:11
- `Telegram/SourceFiles/dialogs/dialogs_widget.cpp`: `mokagram_lang.h`:8
- `Telegram/SourceFiles/history/history_inner_widget.cpp`: `mokagram_lang.h`:9
- `Telegram/SourceFiles/history/view/history_view_context_menu.cpp`: `mokagram_lang.h`:8
- `Telegram/SourceFiles/history/view/reactions/history_view_reactions_selector.cpp`: `mokagram_lang.h`:49
- `Telegram/SourceFiles/info/profile/info_profile_actions.cpp`: `mokagram_lang.h`:10
- `Telegram/SourceFiles/info/profile/info_profile_top_bar.cpp`: `mokagram_lang.h`:79
- `Telegram/SourceFiles/lang/translate_external_provider.cpp`: `mokagram_lang.h`:4
- `Telegram/SourceFiles/media/player/media_player_widget.cpp`: `mokagram_lang.h`:12
- `Telegram/SourceFiles/media/view/media_view_pdf.cpp`: `mokagram_lang.h`:5
- `Telegram/SourceFiles/settings/sections/settings_main.cpp`: `mokagram_lang.h`:9
- `Telegram/SourceFiles/ui/boxes/peer_qr_box.cpp`: `mokagram_lang.h`:33
- `Telegram/SourceFiles/wallet/wallet_content.cpp`: `mokagram_lang.h`:56
- `Telegram/SourceFiles/window/window_main_menu.cpp`: `mokagram_lang.h`:12
- `Telegram/SourceFiles/window/window_peer_menu.cpp`: `mokagram_lang.h`:9

## misc

- `Telegram/SourceFiles/boxes/peers/edit_peer_color_box.cpp`: `mokagram_misc.h`:51
- `Telegram/SourceFiles/boxes/sticker_set_box.cpp`: `mokagram_misc.h`:10
- `Telegram/SourceFiles/core/application.cpp`: `mokagram_misc.h`:31
- `Telegram/SourceFiles/data/components/sponsored_messages.cpp`: `mokagram_misc.h`:26
- `Telegram/SourceFiles/data/data_peer.cpp`: `mokagram_misc.h`:10
- `Telegram/SourceFiles/history/history_inner_widget.cpp`: `mokagram_misc.h`:164
- `Telegram/SourceFiles/history/view/history_view_bottom_info.cpp`: `mokagram_misc.h`:11
- `Telegram/SourceFiles/history/view/history_view_context_menu.cpp`: `mokagram_misc.h`:20
- `Telegram/SourceFiles/info/profile/info_profile_actions.cpp`: `mokagram_misc.h`:26, `mokagram_datereg.h`:27
- `Telegram/SourceFiles/info/profile/info_profile_top_bar.cpp`: `mokagram_misc.h`:80
- `Telegram/SourceFiles/lang/lang_instance.cpp`: `mokagram_misc.h`:9
- `Telegram/SourceFiles/platform/win/tray_win.cpp`: `mokagram_misc.h`:10
- `Telegram/SourceFiles/window/main_window.cpp`: `mokagram_misc.h`:9
- `Telegram/SourceFiles/window/window_peer_menu.cpp`: `mokagram_misc.h`:15

## msginfo

- `Telegram/SourceFiles/history/history_inner_widget.cpp`: `mokagram_message_info.h`:11

## music

- `Telegram/SourceFiles/api/api_updates.cpp`: `mokagram_tyanka_hikka.h`:9
- `Telegram/SourceFiles/core/application.cpp`: `mokagram_music_ui.h`:20, `mokagram_tyanka_hikka.h`:21
- `Telegram/SourceFiles/dialogs/dialogs_inner_widget.h`: `mokagram_music_presence.h`:21
- `Telegram/SourceFiles/history/history.cpp`: `mokagram_tyanka_hikka.h`:9
- `Telegram/SourceFiles/history/history_inner_widget.h`: `mokagram_music_presence.h`:27
- `Telegram/SourceFiles/history/history_widget.cpp`: `mokagram_island.h`:12
- `Telegram/SourceFiles/history/view/history_view_list_widget.h`: `mokagram_music_presence.h`:20
- `Telegram/SourceFiles/history/view/history_view_top_bar_widget.cpp`: `mokagram_music_presence.h`:13
- `Telegram/SourceFiles/history/view/history_view_top_bar_widget.h`: `mokagram_music_presence.h`:10
- `Telegram/SourceFiles/info/profile/info_profile_actions.cpp`: `mokagram_music_presence.h`:29, `mokagram_music_ui.h`:30, `mokagram_soundcloud.h`:31
- `Telegram/SourceFiles/info/profile/info_profile_top_bar.h`: `mokagram_music_presence.h`:15
- `Telegram/SourceFiles/mainwidget.cpp`: `mokagram_music_ui.h`:10, `mokagram_island.h`:74
- `Telegram/SourceFiles/media/player/media_player_instance.cpp`: `mokagram_music_ui.h`:10
- `Telegram/SourceFiles/media/player/media_player_widget.cpp`: `mokagram_soundcloud.h`:9, `mokagram_music_ui.h`:10
- `Telegram/SourceFiles/ui/boxes/peer_qr_box.cpp`: `mokagram_player_style.h`:34
- `Telegram/SourceFiles/window/window_main_menu.cpp`: `mokagram_music_ui.h`:21

## notes

- `Telegram/SourceFiles/dialogs/ui/dialogs_layout.cpp`: `mokagram_notes.h`:9
- `Telegram/SourceFiles/history/view/history_view_top_bar_widget.cpp`: `mokagram_notes.h`:12
- `Telegram/SourceFiles/info/profile/info_profile_actions.cpp`: `mokagram_notes.h`:28

## passcode

- `Telegram/SourceFiles/boxes/passcode_box.cpp`: `mokagram_fake_passcode.h`:43
- `Telegram/SourceFiles/core/application.cpp`: `mokagram_passcode_guard.h`:26, `mokagram_fake_passcode.h`:29
- `Telegram/SourceFiles/window/window_lock_widgets.cpp`: `mokagram_lock_screen.h`:33, `mokagram_passcode_guard.h`:34, `mokagram_fake_passcode.h`:35

## peek

- `Telegram/SourceFiles/api/api_updates.cpp`: `mokagram_peek.h`:10
- `Telegram/SourceFiles/history/view/history_view_top_bar_widget.cpp`: `mokagram_peek.h`:10
- `Telegram/SourceFiles/info/profile/info_profile_status_label.cpp`: `mokagram_peek.h`:9
- `Telegram/SourceFiles/window/window_peer_menu.cpp`: `mokagram_peek.h`:11

## perf

- `Telegram/SourceFiles/core/application.cpp`: `mokagram_perf.h`:10

## pet

- `Telegram/SourceFiles/core/application.cpp`: `mokagram_pet.h`:9
- `Telegram/SourceFiles/history/history_widget.cpp`: `mokagram_pet.h`:13

## plugins

- `Telegram/SourceFiles/api/api_updates.cpp`: `mokagram_plugin_api.h`:87
- `Telegram/SourceFiles/apiwrap.cpp`: `mokagram_plugin_install.h`:125
- `Telegram/SourceFiles/boxes/peers/edit_peer_color_box.cpp`: `mokagram_plugin_install.h`:52
- `Telegram/SourceFiles/core/application.cpp`: `mokagram_plugin_api.h`:11, `mokagram_plugins.h`:12
- `Telegram/SourceFiles/data/data_document_resolver.cpp`: `mokagram_plugin_install.h`:8
- `Telegram/SourceFiles/data/data_file_click_handler.cpp`: `mokagram_plugin_install.h`:9
- `Telegram/SourceFiles/data/data_send_action.cpp`: `mokagram_plugin_api.h`:8
- `Telegram/SourceFiles/history/history_item.cpp`: `mokagram_plugin_api.h`:12
- `Telegram/SourceFiles/history/history_widget.cpp`: `mokagram_plugin_install.h`:104
- `Telegram/SourceFiles/history/view/history_view_bottom_info.cpp`: `mokagram_plugin_api.h`:8
- `Telegram/SourceFiles/history/view/history_view_context_menu.cpp`: `mokagram_plugin_install.h`:11
- `Telegram/SourceFiles/history/view/history_view_top_bar_widget.cpp`: `mokagram_plugin_install.h`:14
- `Telegram/SourceFiles/inline_bots/bot_attach_web_view.cpp`: `mokagram_plugin_install.h`:9
- `Telegram/SourceFiles/mtproto/mtp_instance.cpp`: `mokagram_plugins.h`:18
- `Telegram/SourceFiles/settings/sections/settings_information.cpp`: `mokagram_plugin_install.h`:10
- `Telegram/SourceFiles/settings/sections/settings_main.cpp`: `mokagram_plugin_install.h`:106
- `Telegram/SourceFiles/settings/settings_builder.cpp`: `mokagram_plugin_install.h`:23
- `Telegram/SourceFiles/settings/settings_credits_graphics.cpp`: `mokagram_plugin_install.h`:11
- `Telegram/SourceFiles/settings/settings_power_saving.cpp`: `mokagram_plugin_install.h`:10
- `Telegram/SourceFiles/window/window_main_menu.cpp`: `mokagram_plugin_install.h`:18
- `Telegram/SourceFiles/window/window_peer_menu.cpp`: `mokagram_plugin_install.h`:14
- `Telegram/SourceFiles/window/window_session_controller.cpp`: `mokagram_plugin_api.h`:8, `mokagram_plugin_install.h`:9

## quote

- `Telegram/SourceFiles/core/application.cpp`: `mokagram_quote.h`:15
- `Telegram/SourceFiles/history/history_inner_widget.cpp`: `mokagram_quote.h`:14

## saveinator

- `Telegram/SourceFiles/core/application.cpp`: `mokagram_saveinator.h`:32
- `Telegram/SourceFiles/history/history_inner_widget.cpp`: `mokagram_saveinator.h`:165
- `Telegram/SourceFiles/history/history_widget.cpp`: `mokagram_saveinator.h`:102
- `Telegram/SourceFiles/history/view/history_view_chat_section.cpp`: `mokagram_saveinator.h`:9
- `Telegram/SourceFiles/history/view/history_view_context_menu.cpp`: `mokagram_saveinator.h`:21

## scam

- `Telegram/SourceFiles/core/application.cpp`: `mokagram_scam.h`:16
- `Telegram/SourceFiles/core/click_handler_types.cpp`: `mokagram_scam.h`:10
- `Telegram/SourceFiles/history/history_item.cpp`: `mokagram_scam.h`:11
- `Telegram/SourceFiles/history/history_item_components.cpp`: `mokagram_scam.h`:11
- `Telegram/SourceFiles/history/view/history_view_message.cpp`: `mokagram_scam.h`:10

## settings

- `Telegram/SourceFiles/core/application.cpp`: `mokagram_settings.h`:19, `mokagram_settings_box.h`:22, `mokagram_network_settings.h`:23
- `Telegram/SourceFiles/data/data_chat_filters.cpp`: `mokagram_settings.h`:10
- `Telegram/SourceFiles/data/data_peer_values.cpp`: `mokagram_settings.h`:9, `mokagram_settings.h`:10
- `Telegram/SourceFiles/data/data_user.cpp`: `mokagram_settings.h`:9
- `Telegram/SourceFiles/dialogs/dialogs_widget.cpp`: `mokagram_settings.h`:11
- `Telegram/SourceFiles/history/history_inner_widget.cpp`: `mokagram_settings.h`:15
- `Telegram/SourceFiles/history/view/history_view_bottom_info.cpp`: `mokagram_settings.h`:12
- `Telegram/SourceFiles/history/view/history_view_list_widget.cpp`: `mokagram_settings.h`:84
- `Telegram/SourceFiles/history/view/media/history_view_gif.cpp`: `mokagram_settings.h`:68
- `Telegram/SourceFiles/history/view/media/history_view_sticker.cpp`: `mokagram_settings.h`:39
- `Telegram/SourceFiles/info/info_wrap_widget.cpp`: `mokagram_settings_box.h`:10
- `Telegram/SourceFiles/info/profile/info_profile_actions.cpp`: `mokagram_settings.h`:32
- `Telegram/SourceFiles/lang/lang_tag.cpp`: `mokagram_settings.h`:12
- `Telegram/SourceFiles/lang/translate_external_provider.cpp`: `mokagram_settings.h`:3
- `Telegram/SourceFiles/lang/translate_provider.cpp`: `mokagram_settings.h`:11
- `Telegram/SourceFiles/main/main_domain.cpp`: `mokagram_settings.h`:20
- `Telegram/SourceFiles/mainwidget.cpp`: `mokagram_settings.h`:75
- `Telegram/SourceFiles/mainwindow.cpp`: `mokagram_settings.h`:55
- `Telegram/SourceFiles/media/player/media_player_instance.cpp`: `mokagram_settings.h`:9
- `Telegram/SourceFiles/media/player/media_player_widget.cpp`: `mokagram_settings.h`:11
- `Telegram/SourceFiles/media/view/media_view_pdf.cpp`: `mokagram_settings.h`:6
- `Telegram/SourceFiles/media/view/media_view_playback_controls.cpp`: `mokagram_settings.h`:23
- `Telegram/SourceFiles/settings/sections/settings_main.cpp`: `mokagram_settings_box.h`:107
- `Telegram/SourceFiles/settings/settings_common.cpp`: `mokagram_settings_box.h`:34
- `Telegram/SourceFiles/storage/download_manager_mtproto.cpp`: `mokagram_settings.h`:9
- `Telegram/SourceFiles/ui/boxes/peer_qr_box.cpp`: `mokagram_settings.h`:35
- `Telegram/SourceFiles/ui/chat/attach/attach_bot_webview.cpp`: `mokagram_settings.h`:42
- `Telegram/SourceFiles/window/main_window.cpp`: `mokagram_settings.h`:11
- `Telegram/SourceFiles/window/window_filters_menu.cpp`: `mokagram_settings.h`:58
- `Telegram/SourceFiles/window/window_main_menu.cpp`: `mokagram_settings.h`:13

## snippets

- `Telegram/SourceFiles/apiwrap.cpp`: `mokagram_snippets.h`:10

## stash

- `Telegram/SourceFiles/history/history.cpp`: `mokagram_compose_stash.h`:11
- `Telegram/SourceFiles/history/view/controls/history_view_compose_stash.cpp`: `mokagram_compose_stash.h`:9

## stories

- `Telegram/SourceFiles/window/window_main_menu.cpp`: `mokagram_story_post.h`:11
- `Telegram/SourceFiles/window/window_peer_menu.cpp`: `mokagram_story_post.h`:13

## streamer

- `Telegram/SourceFiles/boxes/edit_privacy_box.cpp`: `mokagram_streamer.h`:50
- `Telegram/SourceFiles/boxes/peers/edit_peer_invite_link.cpp`: `mokagram_streamer.h`:66
- `Telegram/SourceFiles/boxes/peers/edit_peer_usernames_list.cpp`: `mokagram_streamer.h`:36
- `Telegram/SourceFiles/boxes/peers/peer_short_info_box.cpp`: `mokagram_streamer.h`:14
- `Telegram/SourceFiles/core/application.cpp`: `mokagram_streamer.h`:24
- `Telegram/SourceFiles/core/local_url_handlers.cpp`: `mokagram_streamer.h`:83
- `Telegram/SourceFiles/dialogs/dialogs_inner_widget.cpp`: `mokagram_streamer.h`:116
- `Telegram/SourceFiles/history/history_inner_widget.cpp`: `mokagram_streamer.h`:211
- `Telegram/SourceFiles/info/profile/info_profile_actions.cpp`: `mokagram_streamer.h`:36
- `Telegram/SourceFiles/info/profile/info_profile_values.cpp`: `mokagram_streamer.h`:42
- `Telegram/SourceFiles/settings/sections/settings_information.cpp`: `mokagram_streamer.h`:132
- `Telegram/SourceFiles/settings/sections/settings_main.cpp`: `mokagram_streamer.h`:12
- `Telegram/SourceFiles/window/notifications_manager.cpp`: `mokagram_streamer.h`:48
- `Telegram/SourceFiles/window/window_main_menu.cpp`: `mokagram_streamer.h`:109

## tiktok

- `Telegram/SourceFiles/history/view/history_view_top_bar_widget.cpp`: `mokagram_tiktok.h`:11
- `Telegram/SourceFiles/mainwidget.cpp`: `mokagram_tiktok.h`:9
- `Telegram/SourceFiles/window/window_session_controller.cpp`: `mokagram_tiktok.h`:11

## tweaks

- `Telegram/SourceFiles/core/application.cpp`: `mokagram_tweaks.h`:28
- `Telegram/SourceFiles/data/data_media_types.cpp`: `mokagram_tweaks.h`:9
- `Telegram/SourceFiles/dialogs/dialogs_widget.cpp`: `mokagram_tweaks.h`:10
- `Telegram/SourceFiles/history/history.cpp`: `mokagram_tweaks.h`:10
- `Telegram/SourceFiles/history/view/history_view_text_helper.cpp`: `mokagram_tweaks.h`:9
- `Telegram/SourceFiles/storage/localimageloader.cpp`: `mokagram_tweaks.h`:9
- `Telegram/SourceFiles/window/window_peer_menu.cpp`: `mokagram_tweaks.h`:12

## ui

- `Telegram/SourceFiles/boxes/delete_messages_box.cpp`: `mokagram_box_parts.h`:26
- `Telegram/SourceFiles/boxes/peers/edit_peer_color_box.cpp`: `mokagram_box_parts.h`:53
- `Telegram/SourceFiles/boxes/report_messages_box.cpp`: `mokagram_report_box.h`:20
- `Telegram/SourceFiles/boxes/send_files_box.cpp`: `mokagram_box_parts.h`:80
- `Telegram/SourceFiles/info/profile/info_profile_actions.cpp`: `mokagram_box_parts.h`:33
- `Telegram/SourceFiles/info/profile/info_profile_top_bar.cpp`: `mokagram_box_parts.h`:83
- `Telegram/SourceFiles/settings/sections/settings_information.cpp`: `mokagram_box_parts.h`:11
- `Telegram/SourceFiles/settings/sections/settings_main.cpp`: `mokagram_box_parts.h`:13
- `Telegram/SourceFiles/settings/settings_builder.cpp`: `mokagram_box_parts.h`:24
- `Telegram/SourceFiles/settings/settings_power_saving.cpp`: `mokagram_box_parts.h`:11
- `Telegram/SourceFiles/ui/boxes/peer_qr_box.cpp`: `mokagram_box_parts.h`:36, `mokagram_profile_gif.h`:37
- `Telegram/SourceFiles/wallet/wallet_content.cpp`: `mokagram_box_parts.h`:57
- `Telegram/SourceFiles/window/window_main_menu.cpp`: `mokagram_box_parts.h`:19
- `Telegram/SourceFiles/window/window_peer_menu.cpp`: `mokagram_box_parts.h`:55

## update

- `Telegram/SourceFiles/core/application.cpp`: `mokagram_update.h`:33
