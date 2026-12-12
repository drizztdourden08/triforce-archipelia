// Archipelia: the checks a seed's settings make the game give at a New Game (the world's slot_data does not say). The game gives the
// item itself; only our client can tell the room when it belongs to another player.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace ap {
// patch_text: the seed's patch (.apootrr JSON: `settings`, `location_ids`). decoded: `ootrr settings-dump --decode <settings> --compact`'s
// output. The ids of the locations the settings give at start; empty when none. False (error set) when either text cannot be read.
bool start_checks_of(const std::string& patch_text, const std::string& decoded, std::vector<int64_t>& ids, std::string& error);
// The patch's `settings` string, for the decode.
bool patch_settings(const std::string& patch_text, std::string& settings, std::string& error);
}
