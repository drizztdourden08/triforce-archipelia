// Archipelia: what feeds the Tracker (docs/archipelia/tracker.md, Data sources). The Archipelago half is called by the
// service (ap::Core, on its thread); the local half by the menu when the Tracker opens with no room. No JSON or logic here
#pragma once
#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace ap { struct Paths; }

namespace ap::trk {
/// our slot is in a room: its rows from the room's .apootrr, the server's checked set; same_game: the players on our game
void ap_connected(const Paths& paths, const std::string& patch_file, const std::set<int64_t>& checked,
                  const std::set<std::string>& same_game);
void ap_reconnected(const std::set<int64_t>& checked);
/// the items received, by the logic's name, from index `first` (0: the whole list again)
void ap_items(const std::vector<std::string>& names, int first);
void ap_checked(const std::vector<int64_t>& ids);
void ap_closed();   // the room closed: the rows go
/// hints: the location ids of our world that a hint names (all of the room's list). Kept on disk with the seed and the slot
void ap_hinted(const std::vector<int64_t>& ids);
void ap_wallet(bool online, int points, int cost);   // the slot's hint points and one hint's cost; online false: not connected
void ap_reply(const std::string& line);              // the room's reply to a command we said (a hint's refusal)
/// the Tracker opened with no room: the seed switched on in the mods folder, when it is not the one listed already
void local_open(const std::string& game_folder, const std::string& mods_folder);
}
