// Archipelia: the checks of our world a hint named, kept on disk for the Tracker (docs/archipelia/tracker.md, Hints). The room
// stores hints, but with no room (or after a restart) the page must still show those items: the location ids are written in
// the seed's own run folder (trk_received.h) with our slot's name, and read back only for that seed and that slot
#pragma once
#include <cstdint>
#include <filesystem>
#include <set>
#include <string>

namespace ap::trk {
/// hinted.txt of `dir`, written whole (.tmp then renamed). A failed write leaves the old file
void hinted_save(const std::filesystem::path& dir, const std::string& slot, const std::set<int64_t>& ids);
/// what hinted_save wrote for `slot`; empty when the file is missing, damaged, or another slot's (never an error)
std::set<int64_t> hinted_load(const std::filesystem::path& dir, const std::string& slot);
}
