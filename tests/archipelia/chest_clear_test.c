/* Archipelia chest tool: the bounded advance of an event it did not start (host/archipelia/ap_chest_clear.h), plain
   logic. Prints "chest clear ok" when every check held. */
#include <stdio.h>
#include "ap_chest_clear.h"
#include "ap_chest_flip.h"

static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

/* the first frame presses; the pace and a press still held wait; the next press comes after the pace */
static void pace(void) {
    ApChestClear c;
    ap_chest_clear_reset(&c);
    CHECK(ap_chest_clear_step(&c, 1000, 0, 1, 0) == AP_CLEAR_PRESS);
    CHECK(ap_chest_clear_step(&c, 1000 + AP_CLEAR_PACE_NS - 1, 0, 1, 0) == AP_CLEAR_WAIT);
    CHECK(ap_chest_clear_step(&c, 1000 + AP_CLEAR_PACE_NS, 1, 1, 0) == AP_CLEAR_WAIT);
    CHECK(ap_chest_clear_step(&c, 1000 + AP_CLEAR_PACE_NS, 0, 1, 0) == AP_CLEAR_PRESS);
    CHECK(c.presses == 2);
}

/* an event that never ends: gives up after the press count, before the time */
static void count(void) {
    ApChestClear c;
    int64_t now = 0;
    int presses = 0, verdict;
    ap_chest_clear_reset(&c);
    while ((verdict = ap_chest_clear_step(&c, now, 0, 1, 0)) != AP_CLEAR_GIVE_UP && now < 100 * AP_CLEAR_MAX_NS) {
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
    CHECK(ap_chest_clear_step(&c, 0, 0, 1, 0) == AP_CLEAR_PRESS);
    CHECK(ap_chest_clear_step(&c, AP_CLEAR_MAX_NS - 1, 1, 1, 0) == AP_CLEAR_WAIT);
    CHECK(ap_chest_clear_step(&c, AP_CLEAR_MAX_NS, 1, 1, 0) == AP_CLEAR_GIVE_UP);
}

/* a reset (the event ended) starts the next event's count and time afresh */
static void reset(void) {
    ApChestClear c;
    ap_chest_clear_reset(&c);
    for (int i = 0; i < 3; i++) ap_chest_clear_step(&c, i * AP_CLEAR_PACE_NS, 0, 1, 0);
    ap_chest_clear_reset(&c);
    CHECK(c.presses == 0);
    CHECK(ap_chest_clear_step(&c, 99 * AP_CLEAR_MAX_NS, 0, 1, 0) == AP_CLEAR_PRESS);
}

/* no event: nothing to press, the count starts afresh, and the caller lets go of a press held on (IDLE) */
static void no_event(void) {
    ApChestClear c;
    ap_chest_clear_reset(&c);
    CHECK(ap_chest_clear_step(&c, 0, 0, 1, 0) == AP_CLEAR_PRESS);
    CHECK(ap_chest_clear_step(&c, AP_CLEAR_PACE_NS, 1, 0, 0) == AP_CLEAR_IDLE);
    CHECK(c.presses == 0 && c.first < 0);
    CHECK(ap_chest_clear_step(&c, 10 * AP_CLEAR_PACE_NS, 0, 0, 1) == AP_CLEAR_IDLE);
}

/* the game offers Open (a chest's prompt): never a press, however late; the time cap still ends the wait */
static void open_offered(void) {
    ApChestClear c;
    ap_chest_clear_reset(&c);
    for (int64_t t = 0; t < AP_CLEAR_MAX_NS; t += AP_CLEAR_PACE_NS) CHECK(ap_chest_clear_step(&c, t, 0, 1, 1) == AP_CLEAR_WAIT);
    CHECK(c.presses == 0);
    CHECK(ap_chest_clear_step(&c, AP_CLEAR_MAX_NS, 0, 1, 1) == AP_CLEAR_GIVE_UP);
    ap_chest_clear_reset(&c);
    CHECK(ap_chest_clear_step(&c, 0, 0, 1, 1) == AP_CLEAR_WAIT);
    CHECK(ap_chest_clear_step(&c, 1, 0, 1, 0) == AP_CLEAR_PRESS);   /* (the prompt went: the event's own A is next) */
}

/* which chest opened: the neighbour's flag 0 -> 1 while the target's stays 0 */
static void flip(void) {
    const int before[3] = {0, 0, -1}, same[3] = {0, 0, 1}, one[3] = {0, 1, 1}, two[3] = {1, 1, 1};
    CHECK(ap_chest_flip_first(before, before, 3) == -1);
    CHECK(ap_chest_flip_first(before, same, 3) == -1);   /* (a flag the game data lacks never counts) */
    CHECK(ap_chest_flip_first(before, one, 3) == 1);
    CHECK(ap_chest_flip_first(before, two, 3) == 0);
    CHECK(ap_chest_flip_first(two, two, 3) == -1);        /* (opened before A: not by it) */
    CHECK(ap_chest_flip_first(before, one, 0) == -1);
}

int main(void) {
    pace(), count(), time_cap(), reset(), no_event(), open_offered(), flip();
    if (!failed) printf("chest clear ok\n");
    return failed != 0;
}
