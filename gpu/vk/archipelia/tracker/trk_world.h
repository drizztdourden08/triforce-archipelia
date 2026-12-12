// Archipelia: the logic world of an OOTRR bundle (`ootrr ap-export`, format "ootrr-ap-bundle"), as OOTRR's apworld reads it
// (archipelago/ootrr/logic.py World and Bundle, MIT, OOTRR). Rules stay the bundle's compiled JSON trees (trk_rule.h)
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>
#include <nlohmann/json.hpp>

namespace ap::trk {
struct World {
    std::vector<std::string> items;          // item index to the logic's name
    std::vector<bool> adv, event;            // an item that opens something; an event (not a real item)
    std::map<std::string, int> item_ix;      // the first index of a name
    std::vector<int> region_time;            // time-of-day flags a region has by itself
    std::vector<std::string> region_name, region_dungeon;   // region_dungeon: empty outside a dungeon
    std::vector<std::vector<int>> region_exits, region_locs;
    std::vector<int> exit_from, exit_to;
    std::vector<nlohmann::json> exit_rule;
    std::vector<std::string> loc_name;
    std::vector<int> loc_region, loc_event;  // loc_event: the event item it gives, -1 none
    std::vector<nlohmann::json> loc_rule;
    std::map<std::string, int> loc_ix;
    nlohmann::json goal;
    std::vector<std::pair<int, int>> start;  // (item, count) held from the start
    int root = 0;
    std::vector<int> real;                   // the locations that hold an item
    std::vector<std::vector<int>> users;     // item to the rules (exits, then nexits + location) that read it
    std::vector<int> tod_users;              // the rules that ask the time of day
    int nexits = 0;
};

struct Bundle {
    World world;
    std::vector<int> free;                   // the shuffled locations (the tracker's rows)
    std::map<int, int> fixed;                // location to the item it always holds
    nlohmann::json detect;                   // the shuffled locations' game flags and keys, as OOTRR's slot_data has
                                             // them: {name: [flags, keys]} (the local watch reads them: trk_watch.h)
    std::string settings, seed;
};

/// false with `error` when the JSON is not a bundle or is malformed
bool parse_bundle(const nlohmann::json& raw, Bundle& out, std::string& error);
}
