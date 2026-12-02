// Archipelia: the Randomizer page's bounds: ap_layout.h's, shared with the Archipelia page
#pragma once
#include "../ap_layout.h"
namespace ap::rando {
using Bounds = ap::Bounds;
/// Of the window (ap::page_bounds): the same at every output size, with the menu's sides wide or not
inline Bounds bounds(const ui::Ctx& c) { return ap::page_bounds(c); }
}
