// Archipelia: the Tracker's access and spheres from an OOTRR bundle (docs/archipelia/tracker.md, Availability)
#pragma once
#include <map>
#include <string>
#include <vector>
#include "trk_store.h"
#include "trk_world.h"

namespace ap::trk {
/// The items held, by the logic's name: the items of our checked locations and, in a room, the received ones
/// (trk_store.h held_all; the rest comes from the start, which the world counts itself).
/// No item is counted twice: the world's `start` is the OOTRR settings' starting items, built into the seed and never sent
/// by the server; the room's own start_inventory is a separate list (the apworld refuses OOTRR's start items there and
/// pushes it as precollected), which the server sends as received items (location -2) and so arrives in work.held only
std::map<std::string, int> held_items(const Store::Work& work);
/// Per location of work.locs: Checked, Available (not checked, reachable with the items held now, or from a place a
/// made check shows the player entered: trk_proven.h), Locked, or Unknown when
/// the world has no such location
std::vector<Access> compute_access(const Bundle& b, const Store::Work& work);
/// Per location: the round of a sweep from the start, collecting the own items found, in which it is first reached
/// (kNoSphere: never, it needs an item of another world). Depends on the placements only: once per seed
std::vector<int> compute_spheres(const Bundle& b, const Store::Work& work);
}
