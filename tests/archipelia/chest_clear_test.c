/* Archipelia chest tool: the bounded advance of an event it did not start (host/archipelia/ap_chest_clear.h), plain
   logic. Prints "chest clear ok" when every check held. */
#include <stdio.h>
#include "ap_chest_clear.h"

static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

/* the first frame presses; the pace and a press still held wait; the next press comes after the pace */
static void pace(void) {
    ApChestClear c;
    ap_chest_clear_reset(&c);
    CHECK(ap_chest_clear_step(&c, 1000, 0) == AP_CLEAR_PRESS);
    CHECK(ap_chest_clear_step(&c, 1000 + AP_CLEAR_PACE_NS - 1, 0) == AP_CLEAR_WAIT);
    CHECK(ap_chest_clear_step(&c, 1000 + AP_CLEAR_PACE_NS, 1) == AP_CLEAR_WAIT);
    CHECK(ap_chest_clear_step(&c, 1000 + AP_CLEAR_PACE_NS, 0) == AP_CLEAR_PRESS);
    CHECK(c.presses == 2);
}

/* an event that never ends: gives up after the press count, before the time */
static void count(void) {
    ApChestClear c;
    int64_t now = 0;
    int presses = 0, verdict;
    ap_chest_clear_reset(&c);
    while ((verdict = ap_chest_clear_step(&c, now, 0)) != AP_CLEAR_GIVE_UP && now < 100 * AP_CLEAR_MAX_NS) {
        presses += verdict == AP_CLEAR_PRESS;
        now += AP_CLEAR_PACE_NS;
    }
    CHECK(verdict == AP_CLEAR_GIVE_UP && presses == AP_CLEAR_MAX_PRESSES);
    CHECK(now <= AP_CLEAR_MAX_NS);
}

/* a game slow to take the presses (a press held for long): the time gives up */
static void time_cap(void) {
    ApChestClear c;
    ap_chest_clear_reset(&c);
    CHECK(ap_chest_clear_step(&c, 0, 0) == AP_CLEAR_PRESS);
    CHECK(ap_chest_clear_step(&c, AP_CLEAR_MAX_NS - 1, 1) == AP_CLEAR_WAIT);
    CHECK(ap_chest_clear_step(&c, AP_CLEAR_MAX_NS, 1) == AP_CLEAR_GIVE_UP);
}

/* a reset (the event ended) starts the next event's count and time afresh */
static void reset(void) {
    ApChestClear c;
    ap_chest_clear_reset(&c);
    for (int i = 0; i < 3; i++) ap_chest_clear_step(&c, i * AP_CLEAR_PACE_NS, 0);
    ap_chest_clear_reset(&c);
    CHECK(c.presses == 0);
    CHECK(ap_chest_clear_step(&c, 99 * AP_CLEAR_MAX_NS, 0) == AP_CLEAR_PRESS);
}

int main(void) {
    pace(), count(), time_cap(), reset();
    if (!failed) printf("chest clear ok\n");
    return failed != 0;
}
