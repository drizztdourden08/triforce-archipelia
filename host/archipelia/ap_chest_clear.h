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

enum { AP_CLEAR_WAIT, AP_CLEAR_PRESS, AP_CLEAR_GIVE_UP, AP_CLEAR_IDLE };

void ap_chest_clear_reset(ApChestClear *c);
/* One frame. A press only while an event the tool did not start is really playing and the game does not offer Open (a
   chest's own prompt: A there would open that chest, e2e21 run1: the neighbour of the target):
   IDLE no event plays (the count starts afresh; the caller lets go of a press still held, which would outlast the event
   and fall on whatever the game offers next), WAIT (the pace, a press still held, or Open offered), PRESS now, or
   GIVE_UP (count or time spent) */
int ap_chest_clear_step(ApChestClear *c, int64_t now, int press_busy, int event, int open_offered);
