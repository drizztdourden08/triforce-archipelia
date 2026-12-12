// Archipelia: the items a room sent us, kept on disk for the Tracker (docs/archipelia/tracker.md, Without a room). The host keeps
// only hashed delivery records, not the items' names, so the Tracker writes the names as they arrive, in the seed's own run
// folder of our data folder, and reads them back when the game starts with no room reachable
#pragma once
#include <filesystem>
#include <string>
#include <vector>
#include "../ap_paths.h"

namespace ap::trk {
/// <archipelia>/tracker/runs/<seed_key>: this seed's own run folder (no characters a file name cannot hold)
std::filesystem::path run_dir(const Paths& paths, const std::string& seed_key);
/// the items received, in the server's order; the file is written whole each time, to .tmp then renamed
void received_save(const std::filesystem::path& dir, const std::vector<std::string>& names);
/// what received_save wrote; empty when the file is missing or damaged (a count that is not the lines', a wrong header): never an error
std::vector<std::string> received_load(const std::filesystem::path& dir);
}
