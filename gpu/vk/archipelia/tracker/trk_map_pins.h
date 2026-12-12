// Archipelia: where each hint area sits on the game's world map, for the Tracker's Map view (docs/archipelia/tracker.md, Map
// view). The places are the game's own: its world map layout's location labels, read once from the owner's files and
// written here as numbers, as vk_game_tex.h keeps the layouts' colours (the layout itself is never read at run time)
#pragma once
#include <string>

namespace ap::trk {
/// The world map's picture (MapTexWorldAll_00, 4608 x 3360) fills the layout's P_WorldMap_00, of this size in layout units,
/// centred on the layout's origin, y up
constexpr float kWorldW = 7680, kWorldH = 5600;

/// A label of the game's world map: the area it is named for, its place (layout units), the hint areas it stands for
struct MapPin {
    const char* name;
    float x, y;
    const char* areas[3];
};

const MapPin* map_pins(int* n);
int pin_of(const std::string& area);   // the label an area is shown at, or -1 (Link's Pocket, Other: not on the map)
}
