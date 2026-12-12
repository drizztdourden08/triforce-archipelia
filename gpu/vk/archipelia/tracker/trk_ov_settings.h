// Archipelia: the on-screen tracker's categories (docs/archipelia/tracker.md, On-screen overlay). Each is saved in the menu's
// options file (vk_menu.cpp, rows "Overlay ..." on the hidden tab: triforce_options.ini overlay_<name>), off by default
#pragma once

namespace ap::trk::ov {
enum Cat { kCounts, kItems, kEquipment, kUpgrades, kSongs, kQuest, kMasks, kDungeons, kHearts,
           kRupees, kBombs, kBombchus, kArrows, kSeeds, kNuts, kSticks, kBeans, kGameClock, kRealClock, kCats };   // (kRupees .. kBeans: the counters under the item box, trk_ov_counters.h; the two clocks left of it, trk_ov_clocks.h)
const char* label(int cat);   // the Tracker page's list: "Check counts", "Items", ...
bool on(int cat);
void set(int cat, bool value);   // saved at once
bool any_on();                   // one check: nothing on, nothing drawn
}
