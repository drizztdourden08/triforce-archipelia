// Archipelia: parse OOTRR's settings-dump (see rando_schema.h).
#include "rando_schema.h"
#include <algorithm>
#include <map>

namespace ap::rando {
namespace {
std::string str(const json& n, const char* key) {
    if (!n.is_object()) return "";
    auto it = n.find(key);
    return it != n.end() && it->is_string() ? it->get<std::string>() : "";
}
int64_t num(const json& n, const char* key, int64_t otherwise) {
    if (!n.is_object()) return otherwise;
    auto it = n.find(key);
    if (it == n.end()) return otherwise;
    if (it->is_number_integer()) return it->get<int64_t>();
    if (it->is_number_float()) return (int64_t)it->get<double>();
    return otherwise;
}
bool flag(const json& n, const char* key) {
    if (!n.is_object()) return false;
    auto it = n.find(key);
    return it != n.end() && it->is_boolean() && it->get<bool>();
}

// Menu items with an id and a view whose options say "live": false, anywhere in the menu: id -> those options' "ours" values.
void not_live_in(const json& n, std::map<std::string, std::set<std::string>>& dead) {
    if (n.is_array()) { for (const auto& x : n) not_live_in(x, dead); return; }
    if (!n.is_object()) return;
    std::string id = str(n, "id");
    auto view = n.find("view");
    if (!id.empty() && view != n.end() && view->is_object()) {
        auto opts = view->find("opts");
        if (opts != view->end() && opts->is_array())
            for (const auto& opt : *opts) {
                std::string ours = str(opt, "ours");
                if (ours.empty() || !opt.is_object()) continue;
                auto live = opt.find("live");
                if (live != opt.end() && live->is_boolean() && !live->get<bool>()) dead[id].insert(ours);
            }
    }
    for (const auto& kv : n.items()) not_live_in(kv.value(), dead);
}

Dep parse_dep(const json& d) {
    Dep o;
    o.on = str(d, "on");
    if (!d.is_object()) return o;
    if (d.contains("in") && d["in"].is_array()) { for (const auto& x : d["in"]) o.values.push_back(x); }
    else if (d.contains("not")) { o.negate = true; o.values.push_back(d["not"]); }
    else o.values.push_back(d.contains("is") ? d["is"] : json());
    return o;
}
}

const Setting* Schema::find(const std::string& id) const {
    for (const auto& s : settings) if (s.id == id) return &s;
    return nullptr;
}
const Preset* Schema::preset(const std::string& id) const {
    for (const auto& p : presets) if (p.id == id) return &p;
    return nullptr;
}

bool parse_schema(const std::string& text, Schema& out, std::string& error) {
    json root = json::parse(text, nullptr, false);
    if (root.is_discarded()) { error = "The randomizer's settings could not be read: not JSON."; return false; }
    return parse_schema(root, out, error);
}

bool parse_schema(const json& root, Schema& out, std::string& error) {
    if (!root.is_object() || !root.contains("groups") || !root["groups"].is_array() || !root.contains("settings") ||
        !root["settings"].is_array() || root["settings"].empty()) {
        error = "The randomizer's settings could not be read: no groups or no settings.";
        return false;
    }
    Schema s;
    s.version = (int)num(root, "schema_version", 0);
    s.string_prefix = str(root, "string_prefix");
    for (const auto& g : root["groups"]) {
        Group o{str(g, "id"), str(g, "label"), str(g, "tip")};
        if (!o.id.empty()) s.groups.push_back(o);
    }
    std::map<std::string, std::set<std::string>> dead;
    if (root.contains("menu")) not_live_in(root["menu"], dead);
    for (const auto& j : root["settings"]) {
        if (str(j, "id").empty()) continue;
        Setting t;
        t.id = str(j, "id"); t.num = (int)num(j, "num", 0); t.label = str(j, "label"); t.group = str(j, "group");
        t.kind = str(j, "kind"); t.tag = str(j, "tag"); t.tip = str(j, "tip");
        if (j.contains("default")) t.default_value = j["default"];
        if (j.contains("choices") && j["choices"].is_array())
            for (const auto& c : j["choices"]) t.choices.push_back({str(c, "id"), str(c, "label"), str(c, "tip")});
        t.min = num(j, "min", 0); t.max = num(j, "max", 0); t.step = std::max<int64_t>(1, num(j, "step", 1));
        t.max_by = str(j, "max_by"); t.times = std::max<int64_t>(0, num(j, "times", 0));
        t.max_items = (int)num(j, "max_items", 0);
        if (j.contains("deps") && j["deps"].is_array())
            for (const auto& d : j["deps"]) { Dep dep = parse_dep(d); if (!dep.on.empty()) t.deps.push_back(std::move(dep)); }
        if (j.contains("disabled") && !j["disabled"].is_null()) { t.has_disabled = true; t.disabled = j["disabled"]; }
        t.legacy = flag(j, "legacy"); t.unsupported = flag(j, "unsupported");
        auto nl = dead.find(t.id);
        if (nl != dead.end()) t.not_live = nl->second;
        s.settings.push_back(std::move(t));
    }
    if (root.contains("presets") && root["presets"].is_array())
        for (const auto& p : root["presets"])
            if (p.is_object() && p.contains("settings") && p["settings"].is_object())
                s.presets.push_back({str(p, "id"), str(p, "name"), str(p, "tip"), (int)num(p, "order", 0), p["settings"]});
    std::stable_sort(s.presets.begin(), s.presets.end(), [](const Preset& a, const Preset& b) { return a.order < b.order; });
    out = std::move(s);
    return true;
}
}
