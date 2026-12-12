// Archipelia: the on-screen tracker's dungeon table (see trk_ov_blocks.h). The map and compass come from the save (the host's
// feed, GameData's DungeonInfo flags); the keys, which no confirmed save name gives, from the Tracker's store by the logic's names
#include <string>
#include "trk_icons.h"
#include "trk_ov_blocks.h"

namespace ap::trk::ov {
namespace {
struct Dungeon { const char* label; const char* logic; bool small_keys, boss_key; };
constexpr Dungeon kTable[10] = {
    {"DT", "Deku Tree", false, false}, {"DC", "Dodongos Cavern", false, false}, {"JJ", "Jabu Jabus Belly", false, false},
    {"FO", "Forest Temple", true, true}, {"FI", "Fire Temple", true, true}, {"WA", "Water Temple", true, true},
    {"SH", "Shadow Temple", true, true}, {"SP", "Spirit Temple", true, true}, {"BW", "Bottom of the Well", true, false},
    {"IC", "Ice Cavern", false, false},
};

int held_of(const Held& h, const std::string& name) {
    const auto it = h.store.find(name);
    return it == h.store.end() ? 0 : it->second;
}

/// one cell: the picture of `icon_name`, full when held (with its count when there is one), else a silhouette
void put(const Pen& p, ImVec2 a, const char* icon_name, int count, bool held, bool numbered) {
    Look look{icon_name, held, numbered && held ? count : -1};
    draw_cell(p, a, look);
}
}

void draw_dungeons(const Pen& p, const Held& held, ImVec2 origin) {
    const float step = p.cell + p.gap;
    const char* const rows[4] = {"Item_Dungeon_Map", "Item_Dungeon_Compass", "Item_Dungeon_SmallKey", "Item_Dungeon_BossKey"};
    const ui::Art* arts[4];
    bool ready = true;
    for (int r = 0; r < 4; r++) arts[r] = icon(rows[r], 128), ready &= arts[r] != nullptr;   // (nullptr while it is read)
    if (!ready) return;   // (the letters come with their pictures, never alone)
    for (int r = 0; r < 4; r++)   // (the row's picture, a column before the dungeons')
        draw_icon(*p.c, arts[r], ImVec2(origin.x, origin.y + (r + 1) * step), ImVec2(origin.x + p.cell, origin.y + (r + 1) * step + p.cell), false);
    for (int d = 0; d < 10; d++) {
        const Dungeon& g = kTable[d];
        const float x = origin.x + (d + 1) * step;
        edged_at(p, p.c->f.strong, p.cell * 0.4f, x + p.cell * 0.5f - ui::size_of(p.c->f.strong, p.cell * 0.4f, g.label).x * 0.5f, origin.y + p.cell * 0.5f, false, ui::kGoldHi, g.label);
        const std::string name = g.logic;
        const bool map = (held.feed.maps >> d & 1) || held_of(held, "Map (" + name + ")") > 0;
        const bool compass = (held.feed.maps >> (10 + d) & 1) || held_of(held, "Compass (" + name + ")") > 0;
        put(p, ImVec2(x, origin.y + step), rows[0], 0, map, false);
        put(p, ImVec2(x, origin.y + 2 * step), rows[1], 0, compass, false);
        if (g.small_keys) {
            const int keys = held_of(held, "Small Key (" + name + ")");
            put(p, ImVec2(x, origin.y + 3 * step), rows[2], keys, keys > 0 || held_of(held, "Small Key Ring (" + name + ")") > 0, true);
        }
        if (g.boss_key) put(p, ImVec2(x, origin.y + 4 * step), rows[3], 0, held_of(held, "Boss Key (" + name + ")") > 0, false);
    }
}
}
