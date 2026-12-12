// Archipelia: the Tracker's local watch, renderer half (docs/archipelia/tracker.md, Live). A local seed has no room to say
// what is checked, so the game says it: once the seed's world is exported, its shuffled locations go down to the host with
// the game flags and object keys OOTRR detects each one by (the room's own rules: ap_slotdata.h, ap_detect_extra.h), on a
// channel of their own (HOS_OPT_AP_TRK_*, gpu/vk/vk_api.h). The host reads them in the save in play
// (host/archipelia/ap_trkwatch.h) and sends back which are set; the store gets the whole checked set.
#pragma once
#include <cstdint>

namespace ap::trk {
struct Bundle;   // trk_world.h: kept out of this header, which the menu includes without the JSON library

void watch_open(uint64_t gen, const Bundle& b);   // the worker, a local seed's world exported (`gen`: the store's seed)
void watch_close();                               // no local seed listed: the host stops reading

int watch_take_down();         // game thread, HOS_OPT_AP_TRK_DOWN: the next byte 1..255, 0 none
int watch_active();            // game thread, HOS_OPT_AP_TRK_ACTIVE: 0 or 1
void watch_put_up(int byte);   // game thread, HOS_OPT_AP_TRK_UP: one byte of a host line
}
