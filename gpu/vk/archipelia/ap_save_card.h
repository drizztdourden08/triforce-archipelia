// Archipelia: what a save card adds to the title's list (vk_menu.cpp draw_files): the lobby's name with the seed under it,
// right-aligned at the card's bottom right and taking no line of the card, and the logo at its top right.
#pragma once
#include "../vk_ui.h"

namespace ap {
namespace ui = ::mkwvk::ui;   // (as ap_layout.h: the Triforce UI is mkwvk::ui)
/// Card `file`'s room name and, under it, its seed, ending at x `right` and cut at `left`, the seed line's middle at y `bottom`,
/// the text `px` pixels (nothing for a file with no binding)
void save_card_text(ui::Ctx& c, int file, float left, float right, float bottom, float px);
/// The Archipelia logo `size` pixels wide, its right edge at `right_mid`.x (the room text's) and its middle at `right_mid`.y,
/// when the card's file has a binding or the room refuses it (that one with a red prohibition sign beside it); drawn after the
/// card's greying so it keeps its colours
void save_card_logo(ui::Ctx& c, int file, ImVec2 right_mid, float size);
}  // namespace ap
