// Archipelia: the Tracker's rows of an Archipelago seed, from our slot's .apootrr (a stored zip holding patch.json, written
// by OOTRR's apworld: placements, foreign, location_ids, settings, seed). Its settings and seed rebuild the logic world
#pragma once
#include <string>
#include <vector>
#include "trk_types.h"

namespace ap::trk {
struct SeedInfo {
    std::string slot;   // our slot's name, as the patch says
    std::string settings, seed, seed_key;   // seed_key: the patch's own (the mods folder's "~Archipelia <seed_key>"); settings, seed: what `ootrr ap-export --settings <s> --seed <seed>` rebuilds the world from
    std::vector<Loc> locs;
};

/// false with `error` when the file cannot be read or is not an OOTRR patch
bool read_patch(const std::string& patch_file, SeedInfo& out, std::string& error);
}
