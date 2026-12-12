// Archipelia: the Tracker's rows of a local seed, the one switched on in the mods folder ("~Randomizer <seed>", the launcher's
// Randomizer.cs layout): triforce_rando.json gives the settings string and the seed, ootrr/spoiler.txt the placements
#pragma once
#include <filesystem>
#include <string>
#include "trk_patch.h"

namespace ap::trk {
/// The seed folder switched on ("~Randomizer <seed>", or an older "Randomizer <seed>", holding triforce_rando.json); empty
/// when none is
std::filesystem::path active_local_seed(const std::filesystem::path& mods_folder);
/// false with `error` when the seed's files cannot be read. The items keep the logic's names (the spoiler shows some tiered
/// items as "Progressive ...": spoiler.rs SHOWN, turned back here)
bool read_local_seed(const std::filesystem::path& seed_folder, SeedInfo& out, std::string& error);
}
