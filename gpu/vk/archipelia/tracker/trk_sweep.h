// Archipelia: the Tracker's access and spheres from an OOTRR bundle (docs/archipelia/tracker.md, Availability)
#pragma once
#include <map>
#include <string>
#include <vector>
#include "trk_store.h"
#include "trk_world.h"

namespace ap::trk {
/// The items held, by the logic's name: Archipelago, the received items (work.held); local, the items of the checked
/// locations (every item of a local seed comes from one of its locations or from the start, which the world counts itself)
std::map<std::string, int> held_items(const Store::Work& work);
/// Per location of work.locs: Checked, Available (not checked, reachable with the items held now), Locked, or Unknown when
/// the world has no such location
std::vector<Access> compute_access(const Bundle& b, const Store::Work& work);
/// Per location: the round of a sweep from the start, collecting the own items found, in which it is first reached
/// (kNoSphere: never, it needs an item of another world). Depends on the placements only: once per seed
std::vector<int> compute_spheres(const Bundle& b, const Store::Work& work);
}
