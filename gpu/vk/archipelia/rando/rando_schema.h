// Archipelia: OOTRR's settings as its own `settings-dump --compact` describes them (ported from launcher/Logic/Randomizer/RandoSchema.cs).
#pragma once
#include <cstdint>
#include <set>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

namespace ap::rando {
using json = nlohmann::json;

struct Group { std::string id, label, tip; };
struct Choice { std::string id, label, tip; };
// One dependency: the setting `on` must have one of `values` (negate: must not).
struct Dep { std::string on; bool negate = false; std::vector<json> values; };

struct Setting {
    std::string id; int num = 0;
    std::string label, group;
    std::string kind;                    // toggle, choice, multi, number or list
    std::string tag, tip;
    json default_value;                  // null when the dump has none
    std::vector<Choice> choices;
    int64_t min = 0, max = 0, step = 1;
    std::string max_by;                  // empty: none
    int64_t times = 0;                   // a number that stands for a multiple (150 with times 100 is 1.5x); 0: plain
    int max_items = 0;
    std::vector<Dep> deps;
    bool has_disabled = false; json disabled;   // the value held while the dependencies do not hold
    bool legacy = false;
    bool unsupported = false;            // OOTRR's build does not apply it yet
    std::set<std::string> not_live;      // values its menu marks "live": false (a choice id, or "true"/"false" for a toggle)
    bool is_live(const std::string& choice) const { return not_live.count(choice) == 0; }
};

struct Preset { std::string id, name, tip; int order = 0; json settings; };

struct Schema {
    int version = 0;
    std::string string_prefix;
    std::vector<Group> groups;
    std::vector<Setting> settings;
    std::vector<Preset> presets;         // ordered by `order`
    const Setting* find(const std::string& id) const;
    const Preset* preset(const std::string& id) const;
};

// False with a reason for text that is not JSON or has no groups or settings.
bool parse_schema(const std::string& text, Schema& out, std::string& error);
bool parse_schema(const json& root, Schema& out, std::string& error);
}
