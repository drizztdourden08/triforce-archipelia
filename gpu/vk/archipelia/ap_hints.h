// Archipelia: the hint list from the DataStorage key `_read_hints_<team>_<slot>`. Pure: names come from a callback.
#pragma once
#include <functional>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "ap_service.h"

namespace ap {
struct HintNames {
    std::function<std::string(int player)> player;                       // alias
    std::function<std::string(int64_t item, int player)> item;           // name in that player's game
    std::function<std::string(int64_t location, int player)> location;
};
// hints: the stored array of {receiving_player, finding_player, location, item, found, entrance}
std::vector<HintRow> parse_hints(const nlohmann::json& hints, const HintNames& names);
}
