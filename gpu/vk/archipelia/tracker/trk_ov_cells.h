// Archipelia: the on-screen tracker's cells: what each category shows, and what is held (docs/archipelia/tracker.md,
// On-screen overlay). A cell is one picture; a progressive item is one cell showing the best step held
#pragma once
#include <map>
#include <string>
#include "trk_ov_feed.h"

namespace ap::trk::ov {
/// One step of a cell. pouch: the game's name of the item, counted by the inventory feed (oot_cheat_items.h) and also the
/// name of its icon; "@Name": an item by the logic's name, held by the Tracker's store (what the save cannot give: bottles,
/// trade items, keys); "$hearts": his most life over 4; "$pieces": the pieces of heart found in all (-1
/// not known); "$always": held always (the green tunic). icon: the picture's name when it is not the pouch's
struct Step { const char* pouch; const char* icon = nullptr; };
struct Cell {
    Step steps[3];
    int n = 1;
    bool amount = false;   // the count of the best step held, at the icon's bottom right
    const char* of = nullptr;   // the pouch whose count is the amount instead (a weapon shows its ammunition), when the cell is held
    unsigned tint = 0;     // 0xRRGGBB the picture is drawn in once held (a song's colour in the game's songbook); 0 none
    bool rim = false;      // a thin gold edge once held (the white songs, which are near a silhouette's tone without it)
};
struct Group { const Cell* cells; int n; int cols; };
Group group_of(int cat);   // trk_ov_settings.h's Cat: Items, Equipment, Upgrades, Songs, Quest, Masks, Hearts (others: n 0)

/// What a cell shows now: the picture, whether it is held (else a silhouette), the amount (-1 none), the tier (the
/// best step held, 1 to n, of a cell of more than one step; -1 none), the tint (0 none) and the gold edge
struct Look { std::string icon; bool held = false; int amount = -1; int tier = -1; unsigned tint = 0; bool rim = false; };
struct Held {
    std::map<std::string, int> store;   // the Tracker's store, by the logic's item name
    Feed feed;
    bool seed = false;                  // a seed is listed: the store's names are known
};
Look look_of(const Cell& cell, const Held& held);
int count_of(const Step& step, const Held& held);   // 0 not held (or not known)
}
