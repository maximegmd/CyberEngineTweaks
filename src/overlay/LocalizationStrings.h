#pragma once

/**
 * @file LocalizationStrings.h
 * @brief CET 界面本地化文案访问函数
 *
 * All visible UI strings use stable keys loaded from cet_languages.json.
 * This allows updating translations without recompiling the ASI and keeps
 * ImGui window IDs decoupled from the active display language.
 */

#include "Localization.h"

namespace Localization
{
// 主窗口与各功能窗口
inline const char* WINDOW_TITLE() { return T("window.main"); }
inline const char* WINDOW_CONSOLE() { return T("window.console"); }
inline const char* WINDOW_BINDINGS() { return T("window.bindings"); }
inline const char* WINDOW_SETTINGS() { return T("window.settings"); }
inline const char* WINDOW_TWEAKDB() { return T("window.tweakdb"); }
inline const char* WINDOW_GAME_LOG() { return T("window.gamelog"); }
inline const char* WINDOW_IMGUI_DEBUG() { return T("window.imgui_debug"); }
inline const char* WINDOW_LANGUAGE() { return T("window.language"); }

// 主菜单按钮
inline const char* MENU_CONSOLE() { return T("menu.console"); }
inline const char* MENU_BINDINGS() { return T("menu.bindings"); }
inline const char* MENU_SETTINGS() { return T("menu.settings"); }
inline const char* MENU_TWEAKDB_EDITOR() { return T("menu.tweakdb"); }
inline const char* MENU_GAME_LOG() { return T("menu.gamelog"); }
inline const char* MENU_IMGUI_DEBUG() { return T("menu.imgui_debug"); }
inline const char* MENU_RELOAD_MODS() { return T("menu.reload_mods"); }
inline const char* MENU_LANGUAGE() { return T("menu.language"); }

// 通知
inline const char* NOTIFY_OVERLAY_BIND() { return T("notify.overlay_bind"); }

// 按键绑定
inline const char* BINDINGS_OVERLAY_KEY() { return T("bindings.overlay_key"); }
inline const char* BINDINGS_OVERLAY_KEY_DESC() { return T("bindings.overlay_key_desc"); }
inline const char* BINDINGS_WINDOW_TITLE() { return T("window.bindings"); }
inline const char* BINDINGS_SAVE() { return T("bindings.save"); }
inline const char* BINDINGS_RESET_CHANGES() { return T("bindings.reset_changes"); }
inline const char* BINDINGS_BINDING() { return T("bindings.binding"); }
inline const char* BINDINGS_UNBOUND() { return T("bindings.unbound"); }
inline const char* BINDINGS_FIRST_TIME_SETUP_TITLE() { return T("bindings.first_time_setup"); }
inline const char* BINDINGS_FIRST_TIME_SETUP_TEXT1() { return T("bindings.first_time_setup_text1"); }
inline const char* BINDINGS_FIRST_TIME_SETUP_TEXT2() { return T("bindings.first_time_setup_text2"); }
inline const char* BINDINGS_HOTKEYS() { return T("bindings.hotkeys"); }
inline const char* BINDINGS_HOTKEYS_TOOLTIP() { return T("bindings.hotkeys_tooltip"); }
inline const char* BINDINGS_INPUTS() { return T("bindings.inputs"); }
inline const char* BINDINGS_INPUTS_TOOLTIP() { return T("bindings.inputs_tooltip"); }
inline const char* BINDINGS_UNBIND_TOOLTIP() { return T("bindings.unbind_tooltip"); }
inline const char* BINDINGS_TOOLTIP_UNAVAILABLE() { return T("bindings.tooltip_unavailable"); }
inline const char* BINDINGS_EXPAND_ALL() { return T("bindings.expand_all"); }
inline const char* BINDINGS_COLLAPSE_ALL() { return T("bindings.collapse_all"); }

// 设置
inline const char* SETTINGS_LANGUAGE_SECTION() { return T("settings.language_section"); }
inline const char* SETTINGS_LANGUAGE_LABEL() { return T("settings.language_label"); }
inline const char* SETTINGS_LANGUAGE_AUTO() { return T("settings.language_auto"); }
inline const char* SETTINGS_LANGUAGE_TOOLTIP() { return T("settings.language_tooltip"); }
inline const char* SETTINGS_PATCHES() { return T("settings.patches"); }
inline const char* SETTINGS_PATCH_ASYNC_LABEL() { return T("settings.patch.async_label"); }
inline const char* SETTINGS_PATCH_ASYNC_TOOLTIP() { return T("settings.patch.async_tip"); }
inline const char* SETTINGS_PATCH_AA_LABEL() { return T("settings.patch.aa_label"); }
inline const char* SETTINGS_PATCH_AA_TOOLTIP() { return T("settings.patch.aa_tip"); }
inline const char* SETTINGS_PATCH_VIGNETTE_LABEL() { return T("settings.patch.vignette_label"); }
inline const char* SETTINGS_PATCH_VIGNETTE_TOOLTIP() { return T("settings.patch.vignette_tip"); }
inline const char* SETTINGS_PATCH_BOUNDARY_LABEL() { return T("settings.patch.boundary_label"); }
inline const char* SETTINGS_PATCH_BOUNDARY_TOOLTIP() { return T("settings.patch.boundary_tip"); }
inline const char* SETTINGS_PATCH_VSYNC_LABEL() { return T("settings.patch.vsync_label"); }
inline const char* SETTINGS_PATCH_VSYNC_TOOLTIP() { return T("settings.patch.vsync_tip"); }
inline const char* SETTINGS_DEVELOPER() { return T("settings.developer"); }
inline const char* SETTINGS_DEV_REMOVE_DEAD_LABEL() { return T("settings.dev.remove_dead_label"); }
inline const char* SETTINGS_DEV_REMOVE_DEAD_TOOLTIP() { return T("settings.dev.remove_dead_tip"); }
inline const char* SETTINGS_DEV_ASSERTIONS_LABEL() { return T("settings.dev.assertions_label"); }
inline const char* SETTINGS_DEV_ASSERTIONS_TOOLTIP() { return T("settings.dev.assertions_tip"); }
inline const char* SETTINGS_DEV_DUMP_OPTIONS_LABEL() { return T("settings.dev.dump_options_label"); }
inline const char* SETTINGS_DEV_DUMP_OPTIONS_TOOLTIP() { return T("settings.dev.dump_options_tip"); }
inline const char* SETTINGS_DEV_JIT_LABEL() { return T("settings.dev.jit_label"); }
inline const char* SETTINGS_DEV_JIT_TOOLTIP() { return T("settings.dev.jit_tip"); }
inline const char* SETTINGS_LOAD() { return T("settings.load"); }
inline const char* SETTINGS_SAVE() { return T("settings.save"); }
inline const char* SETTINGS_DEFAULTS() { return T("settings.defaults"); }

// 日志
inline const char* LOG_CLEAR_OUTPUT() { return T("log.clear"); }
inline const char* LOG_AUTO_SCROLL() { return T("log.auto_scroll"); }
inline const char* IMGUI_STYLE_EDITOR() { return T("imgui.style_editor"); }

// TweakDB 编辑器
inline const char* TWEAKDB_NOT_INITIALIZED() { return T("tweakdb.not_initialized"); }
inline const char* TWEAKDB_REBUILDING() { return T("tweakdb.rebuilding"); }
inline const char* TWEAKDB_TAB_RECORDS() { return T("tweakdb.tab.records"); }
inline const char* TWEAKDB_TAB_QUERIES() { return T("tweakdb.tab.queries"); }
inline const char* TWEAKDB_TAB_FLATS() { return T("tweakdb.tab.flats"); }
inline const char* TWEAKDB_TAB_ADVANCED() { return T("tweakdb.tab.advanced"); }
inline const char* TWEAKDB_SEARCH() { return T("tweakdb.search"); }
inline const char* TWEAKDB_REGEX() { return T("tweakdb.regex"); }
inline const char* TWEAKDB_REFRESH_ALL() { return T("tweakdb.refresh_all"); }
inline const char* TWEAKDB_CREATE_RECORD() { return T("tweakdb.create_record"); }
inline const char* TWEAKDB_DELETE_RECORD() { return T("tweakdb.delete_record"); }
inline const char* TWEAKDB_CLONE_RECORD() { return T("tweakdb.clone_record"); }
inline const char* TWEAKDB_RECORD_NAME() { return T("tweakdb.record_name"); }
inline const char* TWEAKDB_RECORD_TYPE() { return T("tweakdb.record_type"); }

// 通用确认弹窗
inline const char* DIALOG_UNSAVED_CHANGES() { return T("dialog.unsaved_changes"); }
inline const char* DIALOG_UNSAVED_TEXT1() { return T("dialog.unsaved_text1"); }
inline const char* DIALOG_UNSAVED_TEXT2() { return T("dialog.unsaved_text2"); }
inline const char* DIALOG_APPLY() { return T("dialog.apply"); }
inline const char* DIALOG_DISCARD() { return T("dialog.discard"); }
inline const char* DIALOG_CANCEL() { return T("dialog.cancel"); }
} // namespace Localization
