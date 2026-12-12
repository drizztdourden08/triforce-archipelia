// Archipelia: what the host feeds the on-screen tracker (host/archipelia/ap_hudfeed.c), as the renderer holds it
#pragma once

namespace ap::trk::ov {
struct Feed {
    bool play = false;     // a save is in play and not loading, told within the last 1.5 s
    bool hidden = false;   // the HUD is hidden (its toggle)
    int rupees = -1;       // -1 not read
    int pieces = -1;       // the pieces of heart he holds toward the next heart, 0 to 3, -1 not read
    int maps = 0;          // bit d the map of dungeon d (Deku Tree, Dodongo, Jabu, Forest, Fire, Water, Shadow, Spirit, Well, Ice Cavern), bit 10 + d its compass
};
Feed feed();
int wanted();   // HOS_OPT_AP_HUD_WANT: 1 while a category is on (vk_replay.cpp, which has no ImGui: so here, not in trk_ov.h)
/// true once as a save comes in play with a category on and no seed listed: the menu then lists the seed this PC runs
/// (trk_feed.h local_open), as the Tracker's page does when it opens, so the counts and the held items need no visit to it first
bool seed_ask();
}
