// Archipelia: the Join step's lobby list with no lobby: one empty state in the middle of the box, a title and one short
// message, each line centred (docs/archipelia/tab-design.md 5.4). It says why once: no list of sources, no second callout
#pragma once
#include "ap_screens.h"
namespace ap {
/// The empty state over x..x+w, top..bottom (pixels): centred in it, or from its top when taller
void list_empty_draw(ui::Ctx& c, const ListEmpty& e, float x, float w, float top, float bottom);
}
