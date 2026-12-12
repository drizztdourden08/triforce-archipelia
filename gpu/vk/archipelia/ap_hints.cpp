// Archipelia: hint rows.
#include "ap_hints.h"

namespace ap {
namespace {
int64_t num(const nlohmann::json& j, const char* k) {
    return j.contains(k) && j[k].is_number_integer() ? j[k].get<int64_t>() : 0;
}
}

std::vector<HintRow> parse_hints(const nlohmann::json& hints, const HintNames& names) {
    std::vector<HintRow> out;
    if (!hints.is_array()) return out;
    for (const auto& h : hints) {
        if (!h.is_object()) continue;
        int finder = (int)num(h, "finding_player"), receiver = (int)num(h, "receiving_player");
        HintRow r;
        r.finder_slot = finder, r.receiver_slot = receiver, r.location_id = num(h, "location");
        r.finder = names.player(finder);
        r.receiver = names.player(receiver);
        r.item = names.item(num(h, "item"), receiver);          // an item is named by its receiver's game
        r.location = names.location(num(h, "location"), finder);
        r.entrance = h.contains("entrance") && h["entrance"].is_string() ? h["entrance"].get<std::string>() : "";
        r.found = h.contains("found") && h["found"].is_boolean() && h["found"].get<bool>();
        out.push_back(std::move(r));
    }
    return out;
}
}  // namespace ap
