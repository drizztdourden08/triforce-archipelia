// Archipelia: the start-given checks of a seed (see ap_start_checks.h).
#include "ap_start_checks.h"
#include <nlohmann/json.hpp>

namespace ap {
namespace {
struct Rule { const char* setting; std::vector<const char*> locations; };
// OOTRR at pin 7de5a22: randomizer/core/src/slice/edit.rs skipped_locations() is start_state::KAKARIKO_LOCATIONS when the plan's
// gates.zelda is on (the setting skip_child_zelda); no other setting gives a check at New Game. Their items are given at the start.
const Rule kRules[] = {{"skip_child_zelda", {"HC Zeldas Letter", "Song from Impa"}}};

bool on(const nlohmann::json& v) { return v.is_boolean() ? v.get<bool>() : v.is_string() && v.get<std::string>() == "true"; }
}  // namespace

bool patch_settings(const std::string& patch_text, std::string& settings, std::string& error) {
    auto root = nlohmann::json::parse(patch_text, nullptr, false);
    if (root.is_discarded() || !root.is_object() || !root.contains("settings") || !root["settings"].is_string()) {
        error = "The seed's patch has no settings string.";
        return false;
    }
    settings = root["settings"].get<std::string>();
    return true;
}

bool start_checks_of(const std::string& patch_text, const std::string& decoded, std::vector<int64_t>& ids, std::string& error) {
    ids.clear();
    auto patch = nlohmann::json::parse(patch_text, nullptr, false);
    const size_t a = decoded.find('{'), b = decoded.rfind('}');
    auto out = a != std::string::npos && b != std::string::npos && b > a ? nlohmann::json::parse(decoded.substr(a, b - a + 1), nullptr, false) : nlohmann::json();
    if (patch.is_discarded() || !patch.is_object() || !patch.contains("location_ids") || !patch["location_ids"].is_object() ||
        out.is_discarded() || !out.is_object() || !out.contains("settings") || !out["settings"].is_object()) {
        error = "The seed's patch or its settings could not be read.";
        return false;
    }
    for (const Rule& r : kRules) {
        auto s = out["settings"].find(r.setting);
        if (s == out["settings"].end() || !on(*s)) continue;
        for (const char* name : r.locations) {
            auto id = patch["location_ids"].find(name);
            if (id != patch["location_ids"].end() && id->is_number_integer()) ids.push_back(id->get<int64_t>());
        }
    }
    return true;
}
}  // namespace ap
