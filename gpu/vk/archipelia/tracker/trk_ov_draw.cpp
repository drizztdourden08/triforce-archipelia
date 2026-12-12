// Archipelia: the on-screen tracker drawn over the game's HUD (docs/archipelia/tracker.md, On-screen overlay): blocks stack
// upward from the HUD's bottom left, wrap into columns, and scale down evenly to fit between the hearts (top) and the minimap
// (right). Only blocks whose pictures are all read are stacked: none hangs over an empty place. The counters (rupees and the
// consumables) go down from under the item box, their right end at its right edge; the clocks go left of the box, from its top
#include <algorithm>
#include <chrono>
#include <map>
#include <string>
#include <vector>
#include "trk_ov.h"
#include "trk_ov_blocks.h"
#include "trk_ov_clocks.h"
#include "trk_ov_counters.h"
#include "trk_ov_layout.h"
#include "trk_ov_settings.h"
#include "trk_store.h"

namespace ap::trk::ov {
namespace {
constexpr float kCell = 72, kGap = 6, kSep = 22;   // (layout units of the 3840 x 2160 grid)
constexpr float kLeft = -1810, kBottom = -980, kTop = 500, kClear = 60;   // (the HUD's free corner: units from the middle, y up)

/// the store's held items, a copy kept for half a second; and the check counts, taken again only when its version changed
struct Cache {
    std::map<std::string, int> held;
    std::chrono::steady_clock::time_point held_at{};
    uint64_t version = ~0ull;
    Counts counts;
    Source source = Source::None;
};

Cache& cache() {
    static Cache k;
    return k;
}

void refresh(Cache& k, bool want_counts) {
    const auto now = std::chrono::steady_clock::now();
    if (now - k.held_at > std::chrono::milliseconds(500)) k.held = store().held(), k.held_at = now;
    if (!want_counts) return;
    k.source = store().source();
    if (const uint64_t v = store().version(); v != k.version) k.version = v, k.counts = store().counts();
}

struct Item { int cat; Block block; };

/// The blocks that can be drawn whole. After a start none is until all are, so the stack comes up once and does not jump as each is
/// read; a category turned on later joins when its own pictures are there, and the others stay
void keep_ready(std::vector<Item>& items, const Held& held) {
    static unsigned settled = 0;   // (by category)
    unsigned wanted = 0;
    bool all = true;
    for (const Item& i : items)
        if (i.cat != kCounts) wanted |= 1u << i.cat, all &= i.cat == kDungeons ? dungeons_ready() : group_ready(group_of(i.cat), held);
    if (all) settled |= wanted;
    items.erase(std::remove_if(items.begin(), items.end(), [&](const Item& i) { return i.cat != kCounts && !(settled >> i.cat & 1); }), items.end());
}

Held held_now(const Cache& k) {
    Held held;
    held.store = k.held, held.feed = feed(), held.seed = store().source() != Source::None;
    return held;
}

/// the blocks turned on, in the categories' order, the first at the bottom
std::vector<Item> items_on(const Cache& k) {
    std::vector<Item> items;
    if (on(kCounts) && k.source != Source::None) items.push_back({kCounts, Block{kCountsCols, 1}});
    for (int cat : {kItems, kEquipment, kUpgrades, kSongs, kQuest, kMasks}) {
        const Group grp = group_of(cat);
        if (on(cat)) items.push_back({cat, Block{grp.cols, (grp.n + grp.cols - 1) / grp.cols}});
    }
    if (on(kDungeons)) items.push_back({kDungeons, Block{kDungeonCols, kDungeonRows}});
    if (on(kHearts)) items.push_back({kHearts, Block{group_of(kHearts).cols, 1}});
    return items;
}

/// A save is in play and the HUD is away (a cutscene, an arrival): the pictures are read now, so the stack is there when it comes back
void warm() {
    Cache& k = cache();
    refresh(k, false);
    std::vector<Item> items = items_on(k);
    keep_ready(items, held_now(k));
    counters_ready();
}
}

void draw(ui::Ctx& c, const Hud& hud) {
    if (!showing()) {
        if (any_on() && feed().play) warm();
        return;
    }
    if (!hud.edged || hud.grid.w <= 0 || hud.grid.h <= 0) return;
    const ::mkwvk::game_grid::Place& g = hud.grid;
    const float kx = g.w / 3840.0f, ky = g.h / 2160.0f, k = std::min(kx, ky);
    const Span span = hud_span(hud.screen_edges, g.pic_x, g.pic_w, g.pic_h, g.x, g.w);
    const auto left = [&](float u) { return span.x0 + (u + 1920.0f) * kx; };
    const float mid = (span.x0 + span.x1) * 0.5f, half = std::max(1920.0f, (span.x1 - span.x0) * 0.5f / kx);
    const auto across = [&](float u) { return mid + u * kx; };   // (a box of the canvas from its middle: the minimap's)
    const bool wider = hud.grid.pic_h > 0 && hud.grid.pic_w / hud.grid.pic_h >= 16.0f / 9.0f - 0.001f;   // (the game leaves a narrower picture's HUD as it is, Custom too)
    const float ex = hud.screen_edges && wider ? half - 1920.0f : 0.0f;
    const auto down = [&](float u) { return g.y + (1080.0f - u) * ky; };
    const Box mini = minimap_box(hud.custom && wider, hud.minimap_x, hud.minimap_y, hud.minimap_scale, ex, half);
    Cache& cache_now = cache();
    refresh(cache_now, on(kCounts));
    const Held held = held_now(cache_now);
    Pen pen;
    pen.c = &c, pen.edged = hud.edged, pen.digits = c.f.number ? c.f.number : c.f.strong;
    pen.cell = kCell * k, pen.gap = kGap * k;

    std::vector<Item> items = items_on(cache_now);
    keep_ready(items, held);
    if (!items.empty()) {
        const float x0 = left(kLeft), top = down(kTop);
        float bottom = down(kBottom);
        if (hud.plate) bottom = std::min(bottom, c.h - 64.0f * c.s);   // (the room's plate: ap_badge's 34 tall, 18 from the corner, at the window's)
        const float area_w = across(mini.x0 - kClear) - x0, area_h = bottom - top;
        if (area_w > 0 && area_h > 0) {
            std::vector<Block> blocks;
            for (const Item& i : items) blocks.push_back(i.block);
            const Plan plan_now = plan(blocks, area_w, area_h, pen.cell, pen.gap, kSep * k);
            Pen drawn = pen;
            drawn.cell *= plan_now.scale, drawn.gap *= plan_now.scale;
            for (size_t i = 0; i < items.size(); i++) {
                const ImVec2 at(x0 + plan_now.at[i].x, top + plan_now.at[i].y);
                const int cat = items[i].cat;
                if (cat == kCounts) draw_counts(drawn, cache_now.counts, at);
                else if (cat == kDungeons) draw_dungeons(drawn, held, at);
                else draw_group(drawn, group_of(cat), held, at);
            }
        }
    }
    const Box item = item_frame(hud.custom && wider, hud.buttons_x, hud.buttons_y, hud.buttons_scale, ex, half);
    const Placed at = under_items(item), beside = beside_items(item);
    draw_counters(pen, held, across(at.x), down(at.y));
    draw_clocks(pen, held.feed.game_minutes, across(beside.x), down(beside.y));
}
}
