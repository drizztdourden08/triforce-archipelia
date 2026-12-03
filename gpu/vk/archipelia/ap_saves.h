// Archipelia: the save list's side of a room (docs/archipelia/design.md, "Save files and rooms"). Each save file of the
// title's list (vk_menu.cpp draw_files) has a binding beside its saves (host/archipelia/ap_bind.h): which seed, which slot,
// which room. Every file with a binding always says, on its own plate under its card, its room, game and seed, joined or
// not. While a room is joined, or a seed's mod is on, a file the room may not use (another seed's, or one with saves made
// outside any room) is dimmed and cannot be chosen; the host's gate
// (host/archipelia/ap_bindgate.c) refuses it too, whatever is chosen. The list's header names the room's game, seed and slot.
// The save list's thread only (the renderer's).
#pragma once
#include <string>

namespace save_file_rows { struct List; }

namespace ap {
/// The save list as the host named it. force: read the files' bindings again (the list opened); otherwise only when the
/// room or the list changed. mods_folder: where a seed's mod is looked for when the service has not said
void saves_update(const save_file_rows::List& files, const std::string& mods_folder, bool force);
bool save_blocked(int file);          // the room may not use it: choosing it is refused
std::string save_tag(int file);       // the plate under its card: room, game and seed ("" none)
std::string save_why(int file);       // why it is refused, one sentence ("" when it is not)
std::string saves_header();           // the room, its game, seed and slot, for the list's header ("" no room and no seed mod)
}  // namespace ap
