/* Archipelia: the location watch list: two reads in a row, `C` lines, and the goal flag. Port of OOTRR client.py poll(). */
#pragma once
#include <stdint.h>
#include "ap_gamedata.h"
#include "ap_out.h"

#define AP_WATCH_EVERY_NS 500000000LL     /* a read of every watched location */
#define AP_GOAL_CONFIRM_NS 10000000000LL  /* CONFIRM: `W` again until the server has it */

typedef struct ApWatchLoc {
    int64_t id;
    uint32_t *flags; int n_flags;
    uint64_t *keys; int n_keys;
    int seen, found, acked;
} ApWatchLoc;

typedef struct ApWatch {
    ApWatchLoc *loc; int n, cap;
    int running;
    int64_t next_ns;
    uint32_t goal_hash;
    int goal_seen, goal_done;   /* goal_done: the server has it (`A 0`) */
    int64_t goal_sent_ns;
} ApWatch;

void ap_watch_init(ApWatch *w);
void ap_watch_free(ApWatch *w);
void ap_watch_begin(ApWatch *w, const char *seed_key);   /* a session: empty list, the goal flag's hash */
/* an `L`: flags are names (or 0x<hash>), keys decimal u64, both comma lists; 1 added */
int ap_watch_add(ApWatch *w, const ApShared *sh, int64_t id, const char *flags, const char *keys);
/* an `F`: the checks the game gave at a New Game (csv of ids); each is kept as unsent and sent as a `C`, whatever the flags say */
void ap_watch_give(ApWatch *w, ApShared *sh, const char *ids);
void ap_watch_start(ApWatch *w, ApShared *sh, int64_t now);   /* `E`: watching starts; what is unsent goes up */
void ap_watch_ack(ApWatch *w, int64_t id);                    /* the server has it: no more reads */
void ap_watch_forget(ApWatch *w);                             /* not linked: one read is not enough again */
void ap_watch_goal_acked(ApWatch *w, ApShared *sh);           /* `A 0`: the goal is no longer due */
void ap_watch_resend(ApWatch *w, ApShared *sh, int64_t now);  /* `R`: every unsent `C`, `W` if the goal is due */
void ap_watch_tick(ApWatch *w, ApShared *sh, const ApGameData *gd, int64_t now);
/* 1 when one of the location's flags or keys reads set now (the Tracker's local watch reads the same way: ap_trkwatch.c) */
int ap_watch_location_now(const ApWatchLoc *l, const ApGameData *gd);
