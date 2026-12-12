/* Archipelia: DeathLink. Out: Life (an Int) falling from above 0 to 0 sends `Y`, once per death. In: `K` sets Link's live life to 0
   (ap_link_life.c; the Int mirrored after) when no event plays, answers `k 1` (done), `k 2` (already 0) or `k 0` (dropped). */
#pragma once
#include <stdint.h>
#include "ap_gamedata.h"
#include "ap_out.h"

#define AP_DEATH_EVERY_NS 100000000LL      /* Life is read ten times a second */
#define AP_DEATH_DROP_NS 30000000000LL     /* a `K` with no chance for 30 s is dropped */
#define AP_DEATH_QUIET_NS 10000000000LL    /* the death a `K` made is not sent back out (until Life reads 0, or this) */

typedef struct ApDeathlink {
    int64_t life_prev;      /* last read, -1 none */
    int64_t next_ns;
    int pending;            /* a `K` waits */
    int64_t pending_until;
    int suppress;           /* a `K` was applied: the fall to 0 that follows is not Link's own */
    int64_t suppress_until;
} ApDeathlink;

void ap_deathlink_init(ApDeathlink *dl);   /* also the start of a session */
void ap_deathlink_kill(ApDeathlink *dl, int64_t now);   /* `K` */
void ap_deathlink_tick(ApDeathlink *dl, ApShared *sh, const ApGameData *gd, int64_t now);
