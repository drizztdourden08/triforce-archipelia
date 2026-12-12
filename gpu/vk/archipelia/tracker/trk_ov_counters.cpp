// Archipelia: the counters under the item box (see trk_ov_counters.h)
#include "trk_ov_counters.h"
#include <algorithm>
#include <string>
#include <vector>
#include "trk_icons.h"
#include "trk_ov_settings.h"
#include "../../vk_menu.h"

namespace ap::trk::ov {
namespace {
struct Counter { int cat; const char* icon; const char* pouch; };   // (pouch null: the host's feed of the rupees)
constexpr Counter kCounters[] = {
    {kRupees, "Obj_Rupee_Green", nullptr}, {kBombs, "Item_Bomb", "Item_Bomb"}, {kBombchus, "Item_Bombchu", "Item_Bombchu"},
    {kArrows, "Item_Arrow_Normal", "Item_Arrow_Normal"}, {kSeeds, "Item_DekuSeed", "Item_DekuSeed"}, {kNuts, "Item_DekuNut", "Item_DekuNut"},
    {kSticks, "Item_DekuStick", "Item_DekuStick"}, {kBeans, "Item_MagicBean", "Item_MagicBean"},
};
static_assert(sizeof kCounters / sizeof kCounters[0] == kBeans + 1 - kRupees);
struct Row { const ui::Art* art; std::string text; };
}

bool counters_ready() {
    bool all = true;
    for (const Counter& k : kCounters)
        if (on(k.cat)) all &= ready(k.icon);
    return all;
}

void draw_counters(const Pen& p, const Held& held, float right, float y) {
    static bool up = false;   // (once up, a row turned on later joins when its own picture is there)
    if (!(up |= counters_ready())) return;
    const float px = p.cell * 0.9f, side = p.cell * 0.85f;
    std::vector<Row> rows;
    float widest = ui::size_of(p.digits, px, on(kRupees) ? "9999" : "99").x;   // (the room kept: the pictures stay put as a number grows)
    for (const Counter& k : kCounters) {
        if (!on(k.cat)) continue;
        const int number = k.pouch ? ::mkwvk::menu_item_held(k.pouch) : held.feed.rupees;
        const ui::Art* art = icon(k.icon, 128);
        if (number < 0 || !art) continue;
        rows.push_back({art, std::to_string(number)});
        widest = std::max(widest, ui::size_of(p.digits, px, rows.back().text.c_str()).x);
    }
    for (const Row& r : rows) {
        const float x = right - widest - p.gap * 2;
        draw_icon(*p.c, r.art, ImVec2(x - side, y - side * 0.5f), ImVec2(x, y + side * 0.5f), false);
        edged_at(p, p.digits, px, right, y, true, ui::kInk, r.text.c_str());
        y += p.cell + p.gap;
    }
}
}
