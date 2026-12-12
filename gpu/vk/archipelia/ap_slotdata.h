// Archipelia: slot_data of the room. Rules ported from OOTRR's Python client (client.py, OOTRRContext.enter).
#pragma once
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

namespace ap {
struct Detect { int64_t id = 0; std::vector<std::string> flags, keys; };   // flag names, object keys (decimal u64 text)

struct SlotData {
    std::string seed_key, app;
    std::vector<Detect> detect;                        // locations with something to watch, after the drop rules
    std::map<int64_t, std::vector<std::string>> spare; // item id -> spare record keys
    std::vector<int64_t> start_checks;                 // locations whose checks the game gives at a New Game (the world's `start_checks`)
    std::vector<int64_t> start_checks;                 // location ids whose checks the game gives at a New Game (not slot_data: Core fills it from the seed's patch, ap_start_checks.h)
    std::set<std::string> quiet;                       // record keys delivered as a quiet group
    int unknown = 0; std::string unknown_example;      // locations the room lists that have no id
};

// Drop rules: flags starting with HavePlayedGetEvent. / IsGet_SmallKey_GerudoFortress. / IsGoldSkullDead., and any
// flag or key used by more than one location. False with `error` set when slot_data has no `detect`
// ("not an OOTRR Archipelago room") or is not an object.
bool parse_slot_data(const nlohmann::json& slot_data, SlotData& out, std::string& error);
}
