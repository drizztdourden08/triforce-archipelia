// Archipelia: the Tracker's rows from an .apootrr (see trk_patch.h; archipelago/ootrr/__init__.py patch())
#include "trk_patch.h"
#include <fstream>
#include <iterator>
#include <nlohmann/json.hpp>
#include "../lobby/lobby_zip.h"
#include "trk_area.h"

namespace ap::trk {
namespace {
constexpr size_t kMaxPatchBytes = 64u << 20;

bool read_file(const std::string& path, std::string& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    return true;
}

Loc row(const nlohmann::json& p, const std::string& name, int64_t id) {
    Loc l;
    l.name = name, l.area = area_of(name), l.ap_id = id;
    const nlohmann::json& foreign = p.value("foreign", nlohmann::json::object());
    const auto f = foreign.find(name);
    if (f != foreign.end() && f->is_object()) {
        l.item = f->value("item", std::string());
        l.player = f->value("player", std::string());
        l.progression = f->value("progression", false);
        l.own = false;
        return l;
    }
    const nlohmann::json& placements = p.value("placements", nlohmann::json::object());
    const auto it = placements.find(name);
    if (it != placements.end() && it->is_string()) l.item = it->get<std::string>();
    l.player = p.value("slot", std::string());
    return l;
}
}

bool read_patch(const std::string& patch_file, SeedInfo& out, std::string& error) {
    std::string zip, entry, text;
    if (!read_file(patch_file, zip)) { error = "The patch " + patch_file + " cannot be read."; return false; }
    const auto is_patch = [](const std::string& n) { return n == "patch.json"; };
    if (!Archipelia::Lobby::ReadZipEntry(zip, is_patch, kMaxPatchBytes, &entry, &text, &error)) {
        error = "The patch has no readable patch.json: " + error;
        return false;
    }
    const nlohmann::json p = nlohmann::json::parse(text, nullptr, false);
    if (!p.is_object() || !p.contains("location_ids") || !p["location_ids"].is_object()) {
        error = "The patch's patch.json is not an OOTRR patch.";
        return false;
    }
    out = SeedInfo{};
    out.slot = p.value("slot", std::string());
    out.settings = p.value("settings", std::string());
    out.seed = p.value("seed", std::string());
    out.seed_key = p.value("seed_key", std::string());
    for (auto it = p["location_ids"].begin(); it != p["location_ids"].end(); ++it)
        if (it->is_number_integer()) out.locs.push_back(row(p, it.key(), it->get<int64_t>()));
    return true;
}
}
