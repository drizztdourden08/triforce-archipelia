/* Archipelia: which save each entry of the game's Load list shows, and what it is to the run. Header only, C99.

   The Load list (the screen of vtable 0x84c0eba0) has one entry, a carousel's "place", per save, and no field the host
   knows says which slot a place shows. What the traces showed (X:/triforce-build/runs/load-trace-46, load-order-46): the
   list is sorted by the time each save was made, the newest at the top, and a place's number is its rank from the
   bottom: the top entry is place n-1, the bottom one place 0. So:
     place p shows the slot of rank p when the saves are sorted by their caption's time (ap_caption.h), oldest first;
     two saves of the same second: the lower slot number counts as the older (the game's order of two such is not known).
   The list pads itself with empty entries (6 places for 2, 4 or 6 saves, e2e25), drawn dark under the oldest save, so the
   saves fill the places from the top and places 0 .. places-saves-1 are empty (Archipelia, I-93). */
#pragma once
#include <stdint.h>
#include "ap_slotbind.h"   /* AP_SLOTS, ApSlotSeeds, ap_slot_verdict */

enum { AP_PLACE_NONE, AP_PLACE_OURS, AP_PLACE_REFUSED };   /* what an entry is to the run: nothing, the run's, refused */

/* slot_of[p] for each place, from each slot's time (present: a save is there): the number of saves. A save whose time
   is not known (0) makes the order unknown: -1 then */
static inline int ap_load_order(const int64_t time[AP_SLOTS], const int present[AP_SLOTS], int slot_of[AP_SLOTS]) {
    int n = 0;
    for (int s = 0; s < AP_SLOTS; s++) {
        if (!present[s]) continue;
        if (!time[s]) return -1;
        int at = n++;
        while (at > 0 && time[slot_of[at - 1]] > time[s]) slot_of[at] = slot_of[at - 1], at--;   /* (ties keep slot order) */
        slot_of[at] = s;
    }
    return n;
}

/* the slot place p of a list of `places` entries shows, from ap_load_order's `saves` (Archipelia, I-93): -1 an empty entry,
   or the order is not known (saves < 0) or does not fit the list (more saves than places) */
static inline int ap_place_slot(const int slot_of[AP_SLOTS], int saves, int places, int p) {
    if (saves < 0 || saves > places || saves > AP_SLOTS) return -1;
    const int rank = p - (places - saves);
    return rank >= 0 && rank < saves ? slot_of[rank] : -1;
}

/* what slot `slot`'s save is to the run whose seed key is `seed` ("" no run: AP_PLACE_NONE); the rule is ap_slot_verdict's:
   a save written in another seed, or in none (or before slots were recorded), is refused */
static inline int ap_place_mark(const ApSlotSeeds *seeds, int slot, const char *seed) {
    if (slot < 0 || slot >= AP_SLOTS || !seed || !seed[0]) return AP_PLACE_NONE;
    const int v = ap_slot_verdict(&seeds->slot[slot], 1, seed);
    return v == AP_BIND_OURS ? AP_PLACE_OURS : v == AP_BIND_FREE ? AP_PLACE_NONE : AP_PLACE_REFUSED;
}
