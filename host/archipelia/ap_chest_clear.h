/* Archipelia chest tool: an event the tool did not start (a message box, the map's entry event) is advanced with the
   tool's own A press, at a bounded pace, and given up after a bounded count and time. Plain logic: no game, no clock. */
#pragma once
#include <stdint.h>

#define AP_CLEAR_PACE_NS 1500000000LL      /* between two presses */
#define AP_CLEAR_MAX_PRESSES 10            /* presses for one event that will not end */
#define AP_CLEAR_MAX_NS 30000000000LL      /* time for one event that will not end */

typedef struct ApChestClear {
    int presses;
    int64_t first, next;   /* when the event was first seen; the earliest next press; first < 0 while no event plays */
} ApChestClear;

enum { AP_CLEAR_WAIT, AP_CLEAR_PRESS, AP_CLEAR_GIVE_UP };

void ap_chest_clear_reset(ApChestClear *c);
/* one frame with an event playing: PRESS now, WAIT (the pace, or a press still held), or GIVE_UP (count or time spent) */
int ap_chest_clear_step(ApChestClear *c, int64_t now, int press_busy);
