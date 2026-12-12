// Archipelia: the Archipelago seed the game runs, found on this PC with no room (docs/archipelia/tracker.md, Without a room):
// the "~Archipelia <seed>" folder switched on in the mods folder, and the seed's .apootrr patch in <archipelia>/patches
#pragma once
#include <filesystem>
#include <string>
#include "../ap_paths.h"

namespace ap::trk {
enum class Offline { NoSeed, NoPatch, Found };
struct OfflineSeed {
    std::string seed_key;
    std::filesystem::path patch;   // Found: the file (the one with this seed's key, as the room's connect picks it)
    std::string error;             // NoPatch: why, with the seed's name and the folder looked in
};
/// NoSeed: no "~Archipelia <seed>" folder in the mods folder. NoPatch: the folder is there and no patch of its seed is
Offline find_offline(const Paths& paths, const std::string& mods_folder, OfflineSeed& out);
}
