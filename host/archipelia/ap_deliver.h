/* Archipelia: the Deliverer. Hands received items to OOTRR's mailbox flags (Recv, Pending) one at a time, retries, sets
   aside, nudges, cuts off a stuck Busy. Port of OOTRR client.py Deliverer and hand_over(). */
#pragma once
#include <stdint.h>
#include "ap_gamedata.h"
#include "ap_out.h"

#define AP_POLL_NS 1000000000LL       /* POLL 1.0 s */
#define AP_RETRY_NS 8000000000LL      /* RETRY 8 s: a record asked and not got */
#define AP_NUDGE_NS 2000000000LL      /* NUDGE 2 s: a record with Recv set that the game has not taken */
#define AP_TRIES 5                    /* TRIES: asks before a record is set aside */
#define AP_ASIDE_NS 60000000000LL     /* ASIDE 60 s */
#define AP_CUT_OFF_NS 120000000000LL  /* CUT_OFF 120 s: Busy that stays on ... */
#define AP_CUT_OFF_FRAMES 3600        /* ... and the game ran this many frames meanwhile: a game at 0.3 fps is slow, not stuck */
#define AP_CRASHES 2                  /* CRASHES: the game closed this many times while handing over one record */

typedef struct ApRec {
    char key[13];
    int quiet, skipped, missing;
    int held;                     /* an own item whose location the save has done, or not read yet (ap_owed.h) */
    uint32_t h_recv, h_got, h_open;
    int got;                      /* this poll's read: 1, 0, -1 */
    int got_prev;                 /* the poll before: 1, 0, -1, -2 not read yet */
    int has_sent, tries;
    int64_t sent_ns, aside_until;
} ApRec;

typedef struct ApDeliver {
    ApRec *rec; int n, cap;
    int64_t next_ns;                 /* (paused lives in the room file's state: ApShared.room.paused) */
    uint32_t h_pending, h_busy;
    int has_busy; int64_t busy_since; uint32_t frames, busy_frames;   /* frames: ticks so far (game progress) */
    int wait_why;                    /* 0 none, 1 event or 2 pending: logged; 3 pending seen once */
    char asked[13];
} ApDeliver;

void ap_deliver_init(ApDeliver *d);
void ap_deliver_free(ApDeliver *d);
void ap_deliver_begin(ApDeliver *d, ApShared *sh);        /* a session: empty list; counts a crash for a `delivering` record */
int ap_deliver_add(ApDeliver *d, const ApShared *sh, const char *key, int quiet);   /* `D`: 1 added */
void ap_deliver_pause(ApDeliver *d, ApShared *sh, int on);                          /* `P` */
void ap_deliver_skip(ApDeliver *d, ApShared *sh, const char *key, int on);          /* `Z` / `G` */
void ap_deliver_hold(ApDeliver *d, ApShared *sh, const char *key, int on);          /* a record not listed: nothing */
/* `N keep`: Got true on every known record but those of own items owed to a location (ap_owed.h); count set */
int ap_deliver_mark_got(ApDeliver *d, const ApRoomFile *room, const ApGameData *gd);
int ap_deliver_in_give(ApDeliver *d, ApShared *sh, const ApGameData *gd, int64_t now);   /* ap_deliver_busy.c: 1 while a give plays */
void ap_deliver_wait_note(ApDeliver *d, ApShared *sh, const ApGameData *gd);            /* one `I` line per wait: why nothing is asked */
void ap_deliver_tick(ApDeliver *d, ApShared *sh, const ApGameData *gd, int64_t now);
