// Archipelia: the places the player has shown to have entered (docs/archipelia/tracker.md, Availability)
#pragma once
#include <vector>
#include "trk_search.h"

namespace ap::trk {
/// Reaches, in a settled search, the region of each made check the logic could not reach: the player got there in a way the
/// logic does not count (a trick), so what else is there, or beyond, is judged from there. Only at the one age that can have
/// made the check: its own rule holds at that age, and in a dungeon that age has reached the dungeon already. With both ages
/// possible, or none, nothing is taken as shown. `made`: location indices
void reach_proven(const World& w, Search& s, const std::vector<int>& made);
}
