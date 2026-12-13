#include "Shortcuts.h"
#include "Application/Views/BaseClasses/View.h"
#include "Externals/TinyXML/tinyxml.h"
#include "System/Console/Trace.h"
#include <cstring>

namespace {
struct DefaultBinding {
    const char *name;
    const char *required, *forbidden;
    bool pressed;
};
const DefaultBinding defaults[] = {
    {"groove.previous", "LEFT+B", "", true},
    {"groove.next", "RIGHT+B", "", true},
    {"groove.previous_16", "DOWN+B", "", true},
    {"groove.next_16", "UP+B", "", true},
    {"groove.clear", "B+A", "", true},
    {"groove.decrease", "LEFT+A", "B", true},
    {"groove.increase", "RIGHT+A", "B", true},
    {"groove.decrease_sync", "DOWN+A", "B", true},
    {"groove.increase_sync", "UP+A", "B", true},
    {"groove.insert", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT", true},
    {"groove.phrase", "DOWN+R", "B+A", true},
    {"groove.play_from_start", "R+START", "B+A", true},
    {"groove.down", "DOWN", "B+A+R", true},
    {"groove.up", "UP", "B+A+R", true},
    {"groove.play", "START", "B+A+R", true},
    {"mixer.mute", "R+B", "", true},
    {"mixer.solo", "R+A", "B", true},
    {"mixer.unmute_all", "R+L", "B+A", true},
    {"mixer.previous_view", "R+UP", "B+A+L", true},
    {"mixer.fx", "R+DOWN", "B+A+L+UP", true},
    {"mixer.table", "R+RIGHT", "B+A+L+UP+DOWN", true},
    {"mixer.play_from_start", "R+START", "B+A+L+UP+DOWN+RIGHT", true},
    {"mixer.clear", "B+A", "R", true},
    {"mixer.edit", "A", "B+R", true},
    {"mixer.increase_coarse", "A+UP", "B+R", true},
    {"mixer.decrease_coarse", "A+DOWN", "B+R", true},
    {"mixer.increase_fine", "A+RIGHT", "B+R", true},
    {"mixer.decrease_fine", "A+LEFT", "B+R", true},
    {"mixer.up", "UP", "A+B+R", true},
    {"mixer.down", "DOWN", "A+B+R", true},
    {"mixer.left", "LEFT", "A+B+R", true},
    {"mixer.right", "RIGHT", "A+B+R", true},
    {"mixer.play", "START", "A+B+R", true},
    {"mixer.selection_play_from_start", "R+START", "A+B", true},
    {"mixer.selection_play", "START", "A+B+R", true},
    {"mixer.mute_release", "R", "", false},
    {"mixer.solo_release", "R", "", false},
    {"fx.mixer", "R+UP", "", true},
    {"fx.play_from_start", "R+START", "UP", true},
    {"fx.reset", "B+A", "R", true},
    {"fx.play", "START", "R+B", true},
    {"fx.decrease_coarse", "A+DOWN", "R+B+START", true},
    {"fx.increase_coarse", "A+UP", "R+B+START", true},
    {"fx.decrease_fine", "A+LEFT", "R+B+START", true},
    {"fx.increase_fine", "A+RIGHT", "R+B+START", true},
    {"fx.down", "DOWN", "A+B+L+R+SELECT+START", true},
    {"fx.up", "UP", "A+B+L+R+SELECT+START", true},
    {"fx.right", "RIGHT", "A+B+L+R+SELECT+START", true},
    {"fx.left", "LEFT", "A+B+L+R+SELECT+START", true},
    {"table.previous", "B+LEFT", "", true},
    {"table.next", "B+RIGHT", "", true},
    {"table.previous16", "B+DOWN", "", true},
    {"table.next16", "B+UP", "", true},
    {"table.cut", "B+A", "", true},
    {"table.select", "B+L", "", true},
    {"table.decrease_coarse", "A+DOWN", "B", true},
    {"table.increase_coarse", "A+UP", "B", true},
    {"table.decrease_fine", "A+LEFT", "B", true},
    {"table.increase_fine", "A+RIGHT", "B", true},
    {"table.insert", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT", true},
    {"table.paste", "A+SELECT", "B", true},
    {"table.parent", "R+UP", "A+B", true},
    {"table.view_left", "R+LEFT", "A+B", true},
    {"table.view_right", "R+RIGHT", "A+B", true},
    {"table.play_from_start", "R+START", "A+B", true},
    {"table.down", "DOWN", "A+B+R", true},
    {"table.up", "UP", "A+B+R", true},
    {"table.left", "LEFT", "A+B+R", true},
    {"table.right", "RIGHT", "A+B+R", true},
    {"table.play", "START", "A+B+R", true},
    {"table.selection_extend", "B+L", "", true},
    {"table.selection_interpolate", "B+R", "L", true},
    {"table.selection_copy", "B", "L+R", true},
    {"table.selection_cut", "A+L", "B", true},
    {"table.selection_parent", "R+UP", "A+B", true},
    {"table.selection_play_from_start", "R+START", "A+B", true},
    {"table.selection_down", "DOWN", "A+B+R+L", true},
    {"table.selection_up", "UP", "A+B+R+L", true},
    {"table.selection_left", "LEFT", "A+B+R+L", true},
    {"table.selection_right", "RIGHT", "A+B+R+L", true},
    {"table.selection_play", "START", "A+B+R+L", true},
    {"chain.previous_channel", "B+LEFT", "", true},
    {"chain.next_channel", "B+RIGHT", "", true},
    {"chain.previous_chain", "B+UP", "", true},
    {"chain.next_chain", "B+DOWN", "", true},
    {"chain.cut", "B+A", "", true},
    {"chain.begin_clone_selection", "B+L", "", true},
    {"chain.mute", "B+R", "", true},
    {"chain.decrease_coarse", "A+DOWN", "B", true},
    {"chain.increase_coarse", "A+UP", "B", true},
    {"chain.decrease_fine", "A+LEFT", "B", true},
    {"chain.increase_fine", "A+RIGHT", "B", true},
    {"chain.paste", "A+SELECT", "B", true},
    {"chain.insert", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT", true},
    {"chain.solo", "A+R", "B", true},
    {"chain.song", "R+LEFT", "A+B", true},
    {"chain.phrase", "R+RIGHT", "A+B", true},
    {"chain.mixer", "R+DOWN", "A+B", true},
    {"chain.play_from_start", "R+START", "A+B", true},
    {"chain.unmute_all", "R+L", "A+B", true},
    {"chain.down", "DOWN", "A+B+R+L", true},
    {"chain.up", "UP", "A+B+R+L", true},
    {"chain.left", "LEFT", "A+B+R+L", true},
    {"chain.right", "RIGHT", "A+B+R+L", true},
    {"chain.play", "START", "A+B+R+L", true},
    {"chain.selection_copy", "B", "LEFT+DOWN+RIGHT+UP+L+A+R+START+SELECT",
     true},
    {"chain.selection_mute", "B+R", "", true},
    {"chain.selection_extend", "B+L", "", true},
    {"chain.selection_decrease_coarse", "A+DOWN", "B", true},
    {"chain.selection_increase_coarse", "A+UP", "B", true},
    {"chain.selection_decrease_fine", "A+LEFT", "B", true},
    {"chain.selection_increase_fine", "A+RIGHT", "B", true},
    {"chain.selection_cut", "A+L", "B", true},
    {"chain.selection_solo", "A+R", "B", true},
    {"chain.selection_song", "R+LEFT", "A+B", true},
    {"chain.selection_phrase", "R+RIGHT", "A+B", true},
    {"chain.selection_mixer", "R+DOWN", "A+B", true},
    {"chain.selection_play_from_start", "R+START", "A+B", true},
    {"chain.selection_unmute_all", "R+L", "A+B", true},
    {"chain.selection_down", "DOWN", "A+B+R", true},
    {"chain.selection_up", "UP", "A+B+R", true},
    {"chain.selection_left", "LEFT", "A+B+R", true},
    {"chain.selection_right", "RIGHT", "A+B+R", true},
    {"chain.selection_play", "START", "A+B+R", true},
    {"chain.next_unused", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT", true},
    {"chain.clone", "A+L", "", true},
    {"chain.edit_hold", "A", "", true},
    {"chain.mute_release", "R", "", false},
    {"chain.solo_release", "R", "", false},
    {"command_selector.up", "UP", "", true},
    {"command_selector.down", "DOWN", "", true},
    {"command_selector.left", "LEFT", "", true},
    {"command_selector.right", "RIGHT", "", true},
    {"command_selector.confirm", "A", "", true},
    {"command_selector.cancel", "B", "", true},
    {"project_picker.delete_prompt", "B+A", "", true},
    {"project_picker.page_up", "B+UP", "A", true},
    {"project_picker.page_down", "B+DOWN", "A", true},
    {"project_picker.activate", "A", "B", true},
    {"project_picker.previous", "UP", "LEFT+DOWN+RIGHT+L+B+A+R+START+SELECT",
     true},
    {"project_picker.next", "DOWN", "LEFT+RIGHT+UP+L+B+A+R+START+SELECT", true},
    {"project_picker.left", "LEFT", "DOWN+RIGHT+UP+L+B+A+R+START+SELECT", true},
    {"project_picker.right", "RIGHT", "LEFT+DOWN+UP+L+B+A+R+START+SELECT",
     true},
    {"new_project.keyboard_input", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT",
     true},
    {"new_project.keyboard_erase", "B", "LEFT+DOWN+RIGHT+UP+L+A+R+START+SELECT",
     true},
    {"new_project.keyboard_cursor_left", "L",
     "LEFT+DOWN+RIGHT+UP+B+A+R+START+SELECT", true},
    {"new_project.keyboard_cursor_right", "R",
     "LEFT+DOWN+RIGHT+UP+L+B+A+START+SELECT", true},
    {"new_project.keyboard_up", "UP", "LEFT+DOWN+RIGHT+L+B+A+R+START+SELECT",
     true},
    {"new_project.keyboard_down", "DOWN", "LEFT+RIGHT+UP+L+B+A+R+START+SELECT",
     true},
    {"new_project.keyboard_left", "LEFT", "DOWN+RIGHT+UP+L+B+A+R+START+SELECT",
     true},
    {"new_project.keyboard_right", "RIGHT", "LEFT+DOWN+UP+L+B+A+R+START+SELECT",
     true},
    {"new_project.keyboard_done", "START", "LEFT+DOWN+RIGHT+UP+L+B+A+R+SELECT",
     true},
    {"new_project.activate", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT",
     true},
    {"new_project.increment", "A+UP", "", true},
    {"new_project.decrement", "A+DOWN", "", true},
    {"new_project.up", "UP", "LEFT+DOWN+RIGHT+L+B+A+R+START+SELECT", true},
    {"new_project.down", "DOWN", "LEFT+RIGHT+UP+L+B+A+R+START+SELECT", true},
    {"new_project.left", "LEFT", "DOWN+RIGHT+UP+L+B+A+R+START+SELECT", true},
    {"new_project.right", "RIGHT", "LEFT+DOWN+UP+L+B+A+R+START+SELECT", true},
    {"message_box.confirm", "A", "", true},
    {"message_box.left", "LEFT", "", true},
    {"message_box.right", "RIGHT", "", true},
    {"message_box.confirm_release", "A", "", false},
    {"message_box.left_release", "LEFT", "", false},
    {"message_box.right_release", "RIGHT", "", false},
    {"sample_browser.page_up", "B+UP", "", true},
    {"sample_browser.page_down", "B+DOWN", "", true},
    {"sample_browser.activate", "A", "B", true},
    {"sample_browser.activate_previous", "A+UP", "B", true},
    {"sample_browser.activate_next", "A+DOWN", "B", true},
    {"sample_browser.preview", "START", "A+B", true},
    {"sample_browser.preview_previous", "START+UP", "A+B", true},
    {"sample_browser.preview_next", "START+DOWN", "A+B", true},
    {"sample_browser.load", "START+RIGHT", "A+B", true},
    {"sample_browser.parent", "START+LEFT", "A+B", true},
    {"sample_browser.parent_alt", "R+LEFT", "DOWN+RIGHT+UP+L+B+A+START+SELECT",
     true},
    {"sample_browser.previous", "UP", "LEFT+DOWN+RIGHT+L+B+A+R+START+SELECT",
     true},
    {"sample_browser.next", "DOWN", "LEFT+RIGHT+UP+L+B+A+R+START+SELECT", true},
    {"sample_browser.left", "LEFT", "DOWN+RIGHT+UP+L+B+A+R+START+SELECT", true},
    {"sample_browser.right", "RIGHT", "LEFT+DOWN+UP+L+B+A+R+START+SELECT",
     true},
    {"song.record", "B+START", "LEFT+DOWN+RIGHT+UP+L+A+R+SELECT", true},
    {"record_options.up", "UP", "LEFT+DOWN+RIGHT+L+B+A+R+START+SELECT", true},
    {"record_options.down", "DOWN", "LEFT+RIGHT+UP+L+B+A+R+START+SELECT", true},
    {"record_options.left", "A+LEFT", "DOWN+RIGHT+UP+L+B+R+START+SELECT", true},
    {"record_options.right", "A+RIGHT", "LEFT+DOWN+UP+L+B+R+START+SELECT",
     true},
    // Accept older shortcut files; the view no longer uses the toggle action.
    {"record_options.toggle", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT",
     true},
    {"record_options.back", "R+LEFT", "DOWN+RIGHT+UP+L+B+A+START+SELECT", true},
    {"record.cancel_count_in", "START", "LEFT+DOWN+RIGHT+UP+L+B+A+R+SELECT",
     true},
    {"record.stop", "START", "LEFT+DOWN+RIGHT+UP+L+B+A+R+SELECT", true},
    {"record.close", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT", true},
    {"record.back", "B", "LEFT+DOWN+RIGHT+UP+L+A+R+START+SELECT", true},
    {"record.up", "UP", "LEFT+DOWN+RIGHT+L+B+A+R+START+SELECT", true},
    {"record.down", "DOWN", "LEFT+RIGHT+UP+L+B+A+R+START+SELECT", true},
    {"record.accept", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT", true},
    {"sample_editor.tap", "A", "", true},
    {"sample_editor.clear", "B+A", "LEFT+DOWN+RIGHT+UP+L+R+START+SELECT", true},
    {"sample_editor.back", "R+LEFT", "DOWN+RIGHT+UP+L+B+A+START+SELECT", true},
    {"sample_editor.preview", "START", "LEFT+DOWN+RIGHT+UP+L+B+A+R+SELECT",
     true},
    {"sample_editor.play_song", "R+START", "LEFT+DOWN+RIGHT+UP+L+B+A+SELECT",
     true},
    {"sample_editor.zoom", "L", "LEFT+DOWN+RIGHT+UP+B+A+R+START+SELECT", true},
    {"sample_editor.edit_up", "A+UP", "", true},
    {"sample_editor.edit_down", "A+DOWN", "", true},
    {"sample_editor.edit_left", "A+LEFT", "", true},
    {"sample_editor.edit_right", "A+RIGHT", "", true},
    {"sample_editor.down", "DOWN", "LEFT+RIGHT+UP+L+B+A+R+START+SELECT", true},
    {"sample_editor.right", "RIGHT", "LEFT+DOWN+UP+L+B+A+R+START+SELECT", true},
    {"sample_editor.up", "UP", "LEFT+DOWN+RIGHT+L+B+A+R+START+SELECT", true},
    {"sample_editor.left", "LEFT", "DOWN+RIGHT+UP+L+B+A+R+START+SELECT", true},
    {"project.activate", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT", true},
    {"project.tap_tempo", "B", "LEFT+DOWN+RIGHT+UP+L+A+R+START+SELECT", true},
    {"project.down", "DOWN", "A+B+L+R+SELECT+START", true},
    {"project.up", "UP", "A+B+L+R+SELECT+START", true},
    {"project.left", "LEFT", "A+B+L+R+SELECT+START", true},
    {"project.right", "RIGHT", "A+B+L+R+SELECT+START", true},
    {"project.edit_down", "A+DOWN", "", true},
    {"project.edit_up", "A+UP", "", true},
    {"project.edit_left", "A+LEFT", "", true},
    {"project.edit_right", "A+RIGHT", "", true},
    {"project.nudge_down", "B+LEFT", "A", true},
    {"project.nudge_up", "B+RIGHT", "A", true},
    {"project.song", "R+DOWN", "", true},
    {"project.play", "START", "R", true},
    {"instrument.previous", "B+LEFT", "", true},
    {"instrument.next", "B+RIGHT", "", true},
    {"instrument.previous_16", "B+DOWN", "", true},
    {"instrument.next_16", "B+UP", "", true},
    {"instrument.phrase", "R+LEFT", "B", true},
    {"instrument.table", "R+DOWN", "B", true},
    {"instrument.play_from_start", "R+START", "B", true},
    {"instrument.play", "START", "B+R", true},
    {"instrument.open_editor", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT",
     true},
    {"instrument.begin_new", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT",
     true},
    {"instrument.import_sample", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT",
     true},
    {"instrument.new_table", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT",
     true},
    {"instrument.begin_clone", "L+B", "", true},
    {"instrument.clone_table", "L+A", "", true},
    {"instrument.down", "DOWN", "A+B+L+R+START+SELECT", true},
    {"instrument.up", "UP", "A+B+L+R+START+SELECT", true},
    {"instrument.left", "LEFT", "A+B+L+R+START+SELECT", true},
    {"instrument.right", "RIGHT", "A+B+L+R+START+SELECT", true},
    {"instrument.edit_down", "A+DOWN", "", true},
    {"instrument.edit_up", "A+UP", "", true},
    {"instrument.edit_left", "A+LEFT", "", true},
    {"instrument.edit_right", "A+RIGHT", "", true},
    {"instrument.engine_modifier", "A", "", true},
    {"instrument.clear_sample", "B+A", "", true},
    {"instrument.clear_table", "B+A", "", true},
    {"song.down", "DOWN", "A+B+R+L", true},
    {"song.up", "UP", "A+B+R+L", true},
    {"song.left", "LEFT", "A+B+R+L", true},
    {"song.right", "RIGHT", "A+B+R+L", true},
    {"song.page_down", "B+DOWN", "", true},
    {"song.page_up", "B+UP", "", true},
    {"song.next_section", "L+DOWN", "A+B+R", true},
    {"song.previous_section", "L+UP", "A+B+R", true},
    {"song.selection_down", "DOWN", "A+B+R", true},
    {"song.selection_up", "UP", "A+B+R", true},
    {"song.selection_left", "LEFT", "A+B+R", true},
    {"song.selection_right", "RIGHT", "A+B+R", true},
    {"song.insert", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT", true},
    {"song.next_unused", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT", true},
    {"song.begin_clone_selection", "L+B", "", true},
    {"song.clone", "L+A", "", true},
    {"song.deep_clone", "L+A", "", true},
    {"song.mute", "B+R", "", true},
    {"song.solo", "A+R", "B", true},
    {"song.unmute_all", "R+L", "A+B", true},
    {"song.selection_mute", "B+R", "", true},
    {"song.selection_solo", "A+R", "B", true},
    {"song.selection_unmute_all", "R+L", "A+B", true},
    {"song.mute_release", "R", "", false},
    {"song.solo_release", "R", "", false},
    {"song.toggle_mode_left", "B+LEFT", "", true},
    {"song.toggle_mode_right", "B+RIGHT", "", true},
    {"song.play", "START", "A+B+R+L", true},
    {"song.stop", "R+START", "A+B", true},
    {"song.start_row", "L+START", "A+B+R", true},
    {"song.immediate", "B+START", "", true},
    {"song.nudge_down", "L+LEFT", "A+B+R", true},
    {"song.nudge_up", "L+RIGHT", "A+B+R", true},
    {"song.selection_play", "START", "A+B+R", true},
    {"song.selection_stop", "R+START", "A+B", true},
    {"song.chain", "R+RIGHT", "A+B", true},
    {"song.project", "R+UP", "A+B", true},
    {"song.mixer", "R+DOWN", "A+B", true},
    {"song.selection_chain", "R+RIGHT", "A+B", true},
    {"song.selection_project", "R+UP", "A+B", true},
    {"song.selection_mixer", "R+DOWN", "A+B", true},
    {"song.cut", "B+A", "R", true},
    {"song.paste", "A+SELECT", "B", true},
    {"song.decrease_coarse", "A+DOWN", "B", true},
    {"song.increase_coarse", "A+UP", "B", true},
    {"song.decrease_fine", "A+LEFT", "B", true},
    {"song.increase_fine", "A+RIGHT", "B", true},
    {"song.edit_hold", "A", "", true},
    {"song.selection_extend", "B+L", "", true},
    {"song.selection_copy", "B", "LEFT+DOWN+RIGHT+UP+L+A+R+START+SELECT", true},
    {"song.selection_cut", "A+L", "B", true},
    {"phrase.down", "DOWN", "A+B+L+R", true},
    {"phrase.up", "UP", "A+B+L+R", true},
    {"phrase.left", "LEFT", "A+B+L+R", true},
    {"phrase.right", "RIGHT", "A+B+L+R", true},
    {"phrase.selection_down", "DOWN", "A+B+L+R", true},
    {"phrase.selection_up", "UP", "A+B+L+R", true},
    {"phrase.selection_left", "LEFT", "A+B+L+R", true},
    {"phrase.selection_right", "RIGHT", "A+B+L+R", true},
    {"phrase.previous_channel", "B+LEFT", "", true},
    {"phrase.next_channel", "B+RIGHT", "", true},
    {"phrase.previous_in_chain", "B+UP", "", true},
    {"phrase.next_in_chain", "B+DOWN", "", true},
    {"phrase.chain", "R+LEFT", "A+B", true},
    {"phrase.instrument", "R+RIGHT", "A+B", true},
    {"phrase.table", "R+DOWN", "A+B", true},
    {"phrase.groove", "R+UP", "A+B", true},
    {"phrase.selection_chain", "R+LEFT", "A+B", true},
    {"phrase.selection_instrument", "R+RIGHT", "A+B", true},
    {"phrase.mute", "R+B", "", true},
    {"phrase.solo", "R+A", "B", true},
    {"phrase.unmute_all", "R+L", "A+B", true},
    {"phrase.play", "START", "A+B+L+R", true},
    {"phrase.play_song", "R+START", "A+B", true},
    {"phrase.selection_solo", "R+A", "B", true},
    {"phrase.selection_unmute_all", "R+L", "A+B", true},
    {"phrase.selection_play", "START", "A+B+L+R", true},
    {"phrase.selection_play_song", "R+START", "A+B", true},
    {"phrase.mute_release", "R", "", false},
    {"phrase.solo_release", "R", "", false},
    {"phrase.edit_down", "A+DOWN", "B", true},
    {"phrase.edit_up", "A+UP", "B", true},
    {"phrase.edit_left", "A+LEFT", "B", true},
    {"phrase.edit_right", "A+RIGHT", "B", true},
    {"phrase.selection_edit_down", "A+DOWN", "B", true},
    {"phrase.selection_edit_up", "A+UP", "B", true},
    {"phrase.selection_edit_left", "A+LEFT", "B", true},
    {"phrase.selection_edit_right", "A+RIGHT", "B", true},
    {"phrase.command_picker_down", "A+DOWN", "B", true},
    {"phrase.command_picker_up", "A+UP", "B", true},
    {"phrase.audition", "A", "B", true},
    {"phrase.audition_hold", "A", "", true},
    {"phrase.cut", "B+A", "", true},
    {"phrase.paste", "A+SELECT", "B", true},
    {"phrase.begin_clone_selection", "B+L", "", true},
    {"phrase.selection_extend", "B+L", "", true},
    {"phrase.selection_interpolate", "B+R", "L", true},
    {"phrase.selection_copy", "B", "L+R", true},
    {"phrase.selection_cut", "A+L", "B", true},
    {"phrase.insert", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT", true},
    {"phrase.next_instrument", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT",
     true},
    {"phrase.next_table", "A", "LEFT+DOWN+RIGHT+UP+L+B+R+START+SELECT", true},
    {"phrase.clone_instrument", "L+A", "", true},
    {"phrase.clone_table", "L+A", "", true},
    {"song.selection_move_left", "A+LEFT", "B+L+R+SELECT+START", true},
    {"song.selection_move_right", "A+RIGHT", "B+L+R+SELECT+START", true},
    {"song.selection_move_up", "A+UP", "B+L+R+SELECT+START", true},
    {"song.selection_move_down", "A+DOWN", "B+L+R+SELECT+START", true},
    {"chain.selection_move_left", "A+LEFT", "B+L+R+SELECT+START", true},
    {"chain.selection_move_right", "A+RIGHT", "B+L+R+SELECT+START", true},
    {"chain.selection_move_up", "A+UP", "B+L+R+SELECT+START", true},
    {"chain.selection_move_down", "A+DOWN", "B+L+R+SELECT+START", true},
    {"phrase.selection_move_left", "A+LEFT", "B+L+R+SELECT+START", true},
    {"phrase.selection_move_right", "A+RIGHT", "B+L+R+SELECT+START", true},
    {"phrase.selection_move_up", "A+UP", "B+L+R+SELECT+START", true},
    {"phrase.selection_move_down", "A+DOWN", "B+L+R+SELECT+START", true},
    {"table.selection_move_left", "A+LEFT", "B+L+R+SELECT+START", true},
    {"table.selection_move_right", "A+RIGHT", "B+L+R+SELECT+START", true},
    {"table.selection_move_up", "A+UP", "B+L+R+SELECT+START", true},
    {"table.selection_move_down", "A+DOWN", "B+L+R+SELECT+START", true},
    {"song.selection_cancel", "A", "", true},
    {"chain.selection_cancel", "A", "", true},
    {"phrase.selection_cancel", "A", "", true},
    {"table.selection_cancel", "A", "", true},
    // Empty bindings retain the combined clone/selection gesture in old files.
    {"song.begin_clone", "", "", true},
    {"chain.begin_clone", "", "", true},
    {"phrase.begin_clone", "", "", true},
};
const char *buttons[] = {"LEFT", "DOWN", "RIGHT", "UP",    "Y",
                         "B",    "A",    "X",     "R",     "L"};
const unsigned short allButtons =
    (1 << (sizeof(buttons) / sizeof(*buttons))) - 1;

enum Group {
    Selection,
    SelectionCopy,
    SelectionCut,
    SelectionPaste,
    SelectionInterpolate,
    SelectionPlay,
    SelectionMoveLeft,
    SelectionMoveRight,
    SelectionMoveUp,
    SelectionMoveDown,
    SelectionCancel,
    Clone,
    BeginClone,
    Play,
    PlayFromStart,
    Stop,
    PlaySong,
    GroupCount
};
const char *const groupNames[GroupCount] = {
    "selection",           "selection_copy",        "selection_cut",
    "selection_paste",     "selection_interpolate", "selection_play",
    "selection_move_left", "selection_move_right",  "selection_move_up",
    "selection_move_down", "selection_cancel",      "clone",
    "begin_clone",         "play",                  "play_from_start",
    "stop",                "play_song"};
const struct GroupMember {
    Group group;
    Shortcuts::Action action;
} groupMembers[] = {
    {Selection, Shortcuts::TableSelect},
    {Selection, Shortcuts::TableSelectionExtend},
    {Selection, Shortcuts::ChainBeginCloneSelection},
    {Selection, Shortcuts::ChainSelectionExtend},
    {Selection, Shortcuts::SongBeginCloneSelection},
    {Selection, Shortcuts::SongSelectionExtend},
    {Selection, Shortcuts::PhraseBeginCloneSelection},
    {Selection, Shortcuts::PhraseSelectionExtend},
    {SelectionCopy, Shortcuts::TableSelectionCopy},
    {SelectionCopy, Shortcuts::ChainSelectionCopy},
    {SelectionCopy, Shortcuts::SongSelectionCopy},
    {SelectionCopy, Shortcuts::PhraseSelectionCopy},
    {SelectionCut, Shortcuts::TableSelectionCut},
    {SelectionCut, Shortcuts::ChainSelectionCut},
    {SelectionCut, Shortcuts::SongSelectionCut},
    {SelectionCut, Shortcuts::PhraseSelectionCut},
    {SelectionPaste, Shortcuts::TablePaste},
    {SelectionPaste, Shortcuts::ChainPaste},
    {SelectionPaste, Shortcuts::SongPaste},
    {SelectionPaste, Shortcuts::PhrasePaste},
    {SelectionInterpolate, Shortcuts::TableSelectionInterpolate},
    {SelectionInterpolate, Shortcuts::PhraseSelectionInterpolate},
    {SelectionPlay, Shortcuts::MixerSelectionPlay},
    {SelectionPlay, Shortcuts::TableSelectionPlay},
    {SelectionPlay, Shortcuts::SongSelectionPlay},
    {SelectionPlay, Shortcuts::ChainSelectionPlay},
    {SelectionPlay, Shortcuts::PhraseSelectionPlay},
    {SelectionMoveLeft, Shortcuts::SongSelectionMoveLeft},
    {SelectionMoveRight, Shortcuts::SongSelectionMoveRight},
    {SelectionMoveUp, Shortcuts::SongSelectionMoveUp},
    {SelectionMoveDown, Shortcuts::SongSelectionMoveDown},
    {SelectionMoveLeft, Shortcuts::ChainSelectionMoveLeft},
    {SelectionMoveRight, Shortcuts::ChainSelectionMoveRight},
    {SelectionMoveUp, Shortcuts::ChainSelectionMoveUp},
    {SelectionMoveDown, Shortcuts::ChainSelectionMoveDown},
    {SelectionMoveLeft, Shortcuts::PhraseSelectionMoveLeft},
    {SelectionMoveRight, Shortcuts::PhraseSelectionMoveRight},
    {SelectionMoveUp, Shortcuts::PhraseSelectionMoveUp},
    {SelectionMoveDown, Shortcuts::PhraseSelectionMoveDown},
    {SelectionMoveLeft, Shortcuts::TableSelectionMoveLeft},
    {SelectionMoveRight, Shortcuts::TableSelectionMoveRight},
    {SelectionMoveUp, Shortcuts::TableSelectionMoveUp},
    {SelectionMoveDown, Shortcuts::TableSelectionMoveDown},
    {SelectionCancel, Shortcuts::SongSelectionCancel},
    {SelectionCancel, Shortcuts::ChainSelectionCancel},
    {SelectionCancel, Shortcuts::PhraseSelectionCancel},
    {SelectionCancel, Shortcuts::TableSelectionCancel},
    {Play, Shortcuts::GroovePlay},
    {Play, Shortcuts::MixerPlay},
    {Play, Shortcuts::FxPlay},
    {Play, Shortcuts::TablePlay},
    {Play, Shortcuts::ChainPlay},
    {Play, Shortcuts::InstrumentPlay},
    {Play, Shortcuts::ProjectPlay},
    {Play, Shortcuts::SongPlay},
    {Play, Shortcuts::PhrasePlay},
    {PlayFromStart, Shortcuts::GroovePlayFromStart},
    {PlayFromStart, Shortcuts::MixerPlayFromStart},
    {PlayFromStart, Shortcuts::FxPlayFromStart},
    {PlayFromStart, Shortcuts::TablePlayFromStart},
    {PlayFromStart, Shortcuts::ChainPlayFromStart},
    {PlayFromStart, Shortcuts::InstrumentPlayFromStart},
    {Stop, Shortcuts::SongStop},
    {Stop, Shortcuts::SongSelectionStop},
    {PlaySong, Shortcuts::PhrasePlaySong},
    {PlaySong, Shortcuts::PhraseSelectionPlaySong},
    {PlaySong, Shortcuts::EditorPlaySong},
    {BeginClone, Shortcuts::SongBeginClone},
    {BeginClone, Shortcuts::ChainBeginClone},
    {BeginClone, Shortcuts::PhraseBeginClone},
    {BeginClone, Shortcuts::InstrumentBeginClone},
    {Clone, Shortcuts::ChainClone},
    {Clone, Shortcuts::SongClone},
    {Clone, Shortcuts::SongDeepClone},
    {Clone, Shortcuts::PhraseCloneInstrument},
    {Clone, Shortcuts::PhraseCloneTable},
    {Clone, Shortcuts::InstrumentCloneTable},
};

unsigned short SelectionCancelMask(int action, unsigned short buttons) {
    if (action >= Shortcuts::SongSelectionCancel &&
        action <= Shortcuts::TableSelectionCancel) {
        if (buttons == EPBM_A)
            return EPBM_A_TAP;
        if (buttons == EPBM_SELECT)
            return EPBM_SELECT_TAP;
    }
    return buttons;
}

bool ParseMask(const char *text, unsigned short &mask, bool legacy) {
    mask = 0;
    if (!text)
        return false;
    std::string value(text);
    if (value.empty())
        return true;
    size_t start = 0;
    while (start < value.size()) {
        size_t end = value.find('+', start);
        std::string token =
            value.substr(start, end == std::string::npos ? end : end - start);
        if (legacy && token == "L")
            token = "Y";
        else if (legacy && token == "R")
            token = "X";
        else if (token == "SELECT")
            token = "L";
        else if (token == "START")
            token = "R";
        unsigned short bit = 0;
        for (int i = 0; i < 10; ++i)
            if (token == buttons[i])
                bit = 1 << i;
        if (!bit || (mask & bit))
            return false;
        mask |= bit;
        if (end == std::string::npos)
            return true;
        start = end + 1;
    }
    return false; // Trailing '+'.
}
} // namespace

Shortcuts::Shortcuts() {
    for (int i = 0; i < Count; ++i) {
        ParseMask(defaults[i].required, bindings_[i].required, true);
        bindings_[i].required = SelectionCancelMask(i, bindings_[i].required);
        ParseMask(defaults[i].forbidden, bindings_[i].forbidden, true);
        bindings_[i].pressed = defaults[i].pressed;
    }
}

Shortcuts &Shortcuts::Get() {
    static Shortcuts shortcuts;
    static bool loaded = false;
    if (!loaded) {
        loaded = true;
        Path path(Path("bin:shortcuts.xml").GetPath());
        if (path.Exists()) {
            TiXmlDocument document(path.GetPath());
            std::string error;
            if (!document.LoadFile())
                Trace::Log("SHORTCUTS",
                           "Cannot parse shortcuts.xml; using defaults");
            else if (!shortcuts.Load(document.RootElement(), error))
                Trace::Log("SHORTCUTS", "%s; using defaults", error.c_str());
        }
    }
    return shortcuts;
}

bool Shortcuts::Load(const TiXmlElement *root, std::string &error) {
    error.clear();
    const char *version = root ? root->Attribute("version") : 0;
    const bool legacy = version && !std::strcmp(version, "1");
    if (!version || std::strcmp(root->Value(), "SHORTCUTS") ||
        (!legacy && std::strcmp(version, "2"))) {
        error = "Expected SHORTCUTS version=1 or 2";
        return false;
    }
    Shortcuts candidate;
    bool seen[Count] = {};
    unsigned short groupKeys[GroupCount] = {};
    for (const TiXmlElement *element = root->FirstChildElement(); element;
         element = element->NextSiblingElement()) {
        const char *action = element->Attribute("action");
        if (!std::strcmp(element->Value(), "GROUP")) {
            int group = 0;
            while (group < GroupCount &&
                   (!action || std::strcmp(action, groupNames[group])))
                ++group;
            if (group == GroupCount) {
                error = "Unknown shortcut group";
                return false;
            }
            if (groupKeys[group]) {
                error = std::string("Duplicate shortcut group: ") + action;
                return false;
            }
            for (const TiXmlAttribute *attr = element->FirstAttribute(); attr;
                 attr = attr->Next()) {
                if (std::strcmp(attr->Name(), "action") &&
                    std::strcmp(attr->Name(), "keys")) {
                    error = std::string("Unknown shortcut group attribute: ") +
                            attr->Name();
                    return false;
                }
            }
            if (!ParseMask(element->Attribute("keys"), groupKeys[group], legacy) ||
                !groupKeys[group] || element->FirstChildElement()) {
                error = std::string("Invalid shortcut group: ") + action;
                return false;
            }
            continue;
        }
        // Let existing shortcut files keep their other bindings.
        if (action &&
            (!std::strcmp(action, "instrument.print_fx") ||
             !std::strcmp(action, "sample_editor.exit")) &&
            !std::strcmp(element->Value(), "BIND"))
            continue;
        int index = -1;
        for (int i = 0; action && i < Count; ++i)
            if (std::string(action) == defaults[i].name)
                index = i;
        if (std::string(element->Value()) != "BIND" || index < 0) {
            error = "Unknown shortcut action or element";
            return false;
        }
        if (seen[index]) {
            error = std::string("Duplicate shortcut: ") + action;
            return false;
        }
        seen[index] = true;
        for (const TiXmlAttribute *attr = element->FirstAttribute(); attr;
             attr = attr->Next()) {
            std::string name(attr->Name());
            if (name != "action" && name != "keys" && name != "exclude" &&
                name != "event") {
                error = std::string("Unknown shortcut attribute: ") + name;
                return false;
            }
        }
        Binding &binding = candidate.bindings_[index];
        const char *exclude = element->Attribute("exclude");
        const char *event = element->Attribute("event");
        if (!ParseMask(element->Attribute("keys"), binding.required, legacy) ||
            !binding.required ||
            !ParseMask(exclude ? exclude : "", binding.forbidden, legacy) ||
            (binding.required & binding.forbidden) || !event ||
            (std::string(event) != "press" &&
             std::string(event) != "release") ||
            element->FirstChildElement()) {
            error = std::string("Invalid shortcut: ") + action;
            return false;
        }
        binding.pressed = std::string(event) == "press";
        // Mute/Solo release actions run only in their corresponding active
        // mode. Other migrated view actions are dispatched on press.
        if (index >= MixerMute && binding.pressed != defaults[index].pressed) {
            error = std::string("Unsupported event for shortcut: ") + action;
            return false;
        }
        binding.required = SelectionCancelMask(index, binding.required);
    }
    for (size_t i = 0; i < sizeof(groupMembers) / sizeof(*groupMembers); ++i) {
        const GroupMember &member = groupMembers[i];
        unsigned short required = groupKeys[member.group];
        if (!required || seen[member.action])
            continue;
        Binding &binding = candidate.bindings_[member.action];
        // Exact bindings (Song and Chain copy) still reject extra buttons.
        if ((binding.required | binding.forbidden) == allButtons)
            binding.forbidden = allButtons & ~required;
        else
            binding.forbidden &= ~required;
        binding.required = member.group == Selection && required == EPBM_SELECT
                               ? static_cast<unsigned short>(EPBM_SELECT_TAP)
                               : SelectionCancelMask(member.action, required);
    }
    *this = candidate;
    return true;
}

bool Shortcuts::Matches(Action action, unsigned short held,
                        bool pressed) const {
    if (action < 0 || action >= Count)
        return false;
    const Binding &binding = bindings_[action];
    return binding.required && pressed == binding.pressed &&
           (held & binding.required) == binding.required &&
           !(held & binding.forbidden);
}

unsigned short Shortcuts::RemainingButtons(Action action,
                                           unsigned short held) const {
    if (action < 0 || action >= Count)
        return held;
    return held & ~bindings_[action].required;
}

std::string Shortcuts::KeyNames(Action action) const {
    if (bindings_[action].required == EPBM_A_TAP)
        return "A";
    if (bindings_[action].required == EPBM_SELECT_TAP)
        return "L";
    std::string result;
    for (int i = 0; i < 10; ++i) {
        if (bindings_[action].required & (1 << i)) {
            if (!result.empty()) result += "+";
            result += buttons[i];
        }
    }
    return result;
}
