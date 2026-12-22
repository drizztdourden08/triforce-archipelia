/* Archipelia: our own items at locations the room has checked and this save has not (/send_location, another copy of the
   save). The server never sends them, so each is delivered on one of the item's spare records, kept in the room file, and
   the location's flags are then set so that the game does not give it a second time. The save's Got flag is the "given". */
#pragma once
#include "ap_deliver.h"
#include "ap_watch.h"

#define AP_OWED_CANDS 4

typedef struct ApOwedItem {
    char cand[AP_OWED_CANDS][13];   /* spare records it may take, best first */
    int n_cand, quiet, clear_reads, got_reads, told;
} ApOwedItem;

typedef struct ApOwed {
    ApWatch locs;                  /* the locations' ids, flags and keys (only the list of ap_watch.h is used) */
    ApOwedItem *item; int cap;     /* beside locs.loc */
    int64_t next_ns;
} ApOwed;

void ap_owed_init(ApOwed *o);
void ap_owed_free(ApOwed *o);
void ap_owed_begin(ApOwed *o);     /* a session: empty list */
/* an `O`: flags and keys as in an `L`, cands a csv of record keys; a location already listed is left as it is */
void ap_owed_add(ApOwed *o, const ApShared *sh, int64_t id, const char *flags, const char *keys, const char *cands, int quiet);
void ap_owed_forget(ApOwed *o, ApDeliver *d, ApShared *sh);   /* not linked: nothing is given until it is read again */
void ap_owed_tick(ApOwed *o, ApDeliver *d, ApShared *sh, const ApGameData *gd, int64_t now);
