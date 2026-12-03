// Archipelia: a part of a draw list drawn in literal grey shades (a save file the room refuses, ap_saves.h). Everything
// drawn between grey_begin and grey_end loses its colour: the vertices' colours become their luminance, and every picture
// (a texture with colour: the card, its thumbnail, the hearts) is swapped for a greyscale copy of itself made from its
// pixels once. No shader change. The renderer's thread only.
#pragma once
#include "imgui.h"

namespace ap {
struct GreyScope { ImDrawList* list = nullptr; int vtx = 0, cmd = 0; };
/// Marks where the greyed drawing starts: a new clip rect, so no earlier draw command is shared with it
GreyScope grey_begin(ImDrawList* d);
/// Greys what was drawn since grey_begin (alpha kept) and ends its clip rect
void grey_end(const GreyScope& s);
}  // namespace ap
