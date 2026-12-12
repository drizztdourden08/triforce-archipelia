// Archipelia: slot_data parse. Ported from OOTRR archipelago/ootrr/client.py (OOTRRContext.enter).
#include "ap_slotdata.h"
#include <algorithm>

namespace ap {
namespace {
const char* const kOtherFlags[] = {"HavePlayedGetEvent.", "IsGet_SmallKey_GerudoFortress.", "IsGoldSkullDead."};

bool other_flag(const std::string& f) {
    for (const char* p : kOtherFlags)
        if (f.rfind(p, 0) == 0) return true;
    return false;
}

std::vector<std::string> strings(const nlohmann::json& j) {
    std::vector<std::string> out;
    if (!j.is_array()) return out;
    for (const auto& e : j) out.push_back(e.is_string() ? e.get<std::string>() : e.dump());   // keys may arrive as numbers
    return out;
}

bool int_of(const nlohmann::json& j, int64_t& v) {
    if (j.is_number_integer()) { v = j.get<int64_t>(); return true; }
    if (j.is_string()) { try { v = std::stoll(j.get<std::string>()); return true; } catch (...) {} }
    return false;
}
}  // namespace

bool parse_slot_data(const nlohmann::json& sd, SlotData& out, std::string& error) {
    out = SlotData{};
    if (!sd.is_object() || !sd.contains("detect") || !sd["detect"].is_object()) {
        error = "not an OOTRR Archipelago room";
        return false;
    }
    if (sd.contains("seed_key") && sd["seed_key"].is_string()) out.seed_key = sd["seed_key"].get<std::string>();
    if (sd.contains("app") && sd["app"].is_string()) out.app = sd["app"].get<std::string>();

    struct Raw { std::string name; std::vector<std::string> flags, keys; };
    std::vector<Raw> raw;
    std::map<std::string, int> uses;
    for (auto it = sd["detect"].begin(); it != sd["detect"].end(); ++it) {
        Raw r{it.key(), {}, {}};
        if (it.value().is_array() && it.value().size() >= 2) { r.flags = strings(it.value()[0]); r.keys = strings(it.value()[1]); }
        std::set<std::string> distinct(r.flags.begin(), r.flags.end());
        distinct.insert(r.keys.begin(), r.keys.end());
        for (const auto& x : distinct) uses[x]++;
        raw.push_back(std::move(r));
    }
    const nlohmann::json empty = nlohmann::json::object();
    const auto& ids = sd.contains("ids") && sd["ids"].is_object() ? sd["ids"] : empty;
    for (const Raw& r : raw) {
        Detect d;
        auto id = ids.find(r.name);
        if (id == ids.end() || !int_of(*id, d.id)) {
            if (!out.unknown++) out.unknown_example = r.name;
            continue;
        }
        for (const auto& f : r.flags) if (!other_flag(f) && uses[f] == 1) d.flags.push_back(f);
        for (const auto& k : r.keys) if (uses[k] == 1) d.keys.push_back(k);
        if (!d.flags.empty() || !d.keys.empty()) out.detect.push_back(std::move(d));
    }
    if (sd.contains("spare") && sd["spare"].is_object())
        for (auto it = sd["spare"].begin(); it != sd["spare"].end(); ++it) {
            int64_t item = 0;
            if (int_of(nlohmann::json(it.key()), item)) out.spare[item] = strings(it.value());
        }
    if (sd.contains("start_checks") && sd["start_checks"].is_array())
        for (const auto& e : sd["start_checks"]) {
            int64_t id = 0;
            if (int_of(e, id)) out.start_checks.push_back(id);
        }
    if (sd.contains("quiet"))
        for (const auto& k : strings(sd["quiet"])) out.quiet.insert(k);
    return true;
}
}  // namespace ap
