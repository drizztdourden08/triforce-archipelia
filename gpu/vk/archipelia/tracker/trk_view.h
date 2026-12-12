// Archipelia: the Tracker's rows as the page shows them: filtered, then grouped (pure; docs/archipelia/tracker.md)
#pragma once
#include <vector>
#include "trk_types.h"

namespace ap::trk {
bool passes(const Loc& l, Filter f);
/// The sections in the page's order: regions alphabetically, spheres from 0 with "Needs items from other worlds" last.
/// Each section counts all its locations (checked of total), and lists only those the filter passes; a section with no
/// row left is dropped. Group::Map groups as Region until the map view comes (tracker.md, later)
std::vector<Section> sections(const std::vector<Loc>& locs, Filter f, Group g);
}
