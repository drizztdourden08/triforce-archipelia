// Archipelia: a local seed's rows (see trk_local.h)
#include "trk_local.h"
#include <fstream>
#include <iterator>
#include <sstream>
#include <nlohmann/json.hpp>
#include "trk_area.h"

namespace ap::trk {
namespace fs = std::filesystem;

namespace {
constexpr const char* kMarker = "triforce_rando.json";
// OOTRR's spoiler.rs SHOWN, read the other way: the spoiler's name to the logic's
constexpr const char* kShown[][2] = {
    {"Progressive Bow", "Bow"}, {"Progressive Bomb Bag", "Bomb Bag"}, {"Progressive Slingshot", "Slingshot"},
    {"Progressive Magic Meter", "Magic Meter"}, {"Progressive Ocarina", "Ocarina"},
};

std::string logic_name(const std::string& shown) {
    for (const auto& s : kShown)
        if (shown == s[0]) return s[1];
    return shown;
}

bool read_text(const fs::path& p, std::string& out) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    return true;
}

bool starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }

/// "Placement of N locations", then "  <location>: <item>" lines (spoiler.rs render)
void read_placements(const std::string& text, SeedInfo& out) {
    std::istringstream in(text);
    std::string line;
    bool inside = false;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!inside) { inside = starts(line, "Placement of "); continue; }
        if (!starts(line, "  ")) break;
        const size_t colon = line.rfind(": ");
        if (colon == std::string::npos || colon < 2) continue;
        Loc l;
        l.name = line.substr(2, colon - 2), l.area = area_of(l.name);
        const std::string item = line.substr(colon + 2);
        if (item != "(empty)") l.item = logic_name(item);
        l.own = true;
        out.locs.push_back(std::move(l));
    }
}
}

fs::path active_local_seed(const fs::path& mods_folder) {
    std::error_code ec;
    fs::path older;
    for (fs::directory_iterator it(mods_folder, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = it->path().filename().string();
        if (!it->is_directory(ec) || !fs::is_regular_file(it->path() / kMarker, ec)) continue;
        if (starts(name, "~Randomizer ")) return it->path();
        if (starts(name, "Randomizer ") && older.empty()) older = it->path();
    }
    return older;
}

bool read_local_seed(const fs::path& seed_folder, SeedInfo& out, std::string& error) {
    std::string marker, spoiler;
    if (!read_text(seed_folder / kMarker, marker)) { error = "The seed's " + std::string(kMarker) + " cannot be read."; return false; }
    const nlohmann::json m = nlohmann::json::parse(marker, nullptr, false);
    if (!m.is_object()) { error = "The seed's " + std::string(kMarker) + " is damaged."; return false; }
    if (!read_text(seed_folder / "ootrr" / "spoiler.txt", spoiler)) {
        error = "The seed has no spoiler (ootrr/spoiler.txt): the Tracker lists what it places.";
        return false;
    }
    out = SeedInfo{};
    out.settings = m.value("settings", std::string());
    out.seed = m.value("seed", std::string());
    read_placements(spoiler, out);
    if (out.locs.empty()) { error = "The seed's spoiler lists no placements."; return false; }
    return true;
}
}
