/* Archipelia: the one allocator of the spare records, and our own items of checks done in the room only (/send_location,
   another copy of the save), which the server never sends. Items the server sends itself (/send) and these own items take
   their spares here; each is kept in the room file under its id, so a record taken by one is never given to the other. The
   save's Got flag is the "given". */
#pragma once
#include "ap_deliver.h"
#include "ap_watch.h"

#define AP_OWED_CANDS 4

typedef struct ApOwedItem {
    char cand[AP_OWED_CANDS][13];   /* spare records it may take, best first */
    int n_cand, quiet, clear_reads, got_reads, told;
    uint32_t mark;                 /* the flag set once given, so that the game does not give it again; 0 none */
    char name[48];                 /* the item's, for the console */
} ApOwedItem;

typedef struct ApOwed {
    ApWatch locs;                  /* the locations' ids, flags and keys (only the list of ap_watch.h is used) */
    ApOwedItem *item; int cap;     /* beside locs.loc */
    int64_t next_ns;
} ApOwed;

void ap_owed_init(ApOwed *o);
void ap_owed_free(ApOwed *o);
void ap_owed_begin(ApOwed *o);     /* a session: empty list */
/* an `O`: flags and keys as in an `L`, cands a csv of record keys, mark a flag or ""; a location already listed is left as it is */
void ap_owed_add(ApOwed *o, const ApShared *sh, int64_t id, const char *flags, const char *keys, const char *cands, int quiet,
                 const char *mark, const char *name);
/* a `V`: an item the server sent itself; id (negative) names it, so it keeps its record for good */
void ap_owed_sent(ApDeliver *d, ApShared *sh, int64_t id, const char *cands, int quiet, const char *name);
void ap_owed_forget(ApOwed *o, ApDeliver *d, ApShared *sh);   /* not linked: nothing is given until it is read again */
void ap_owed_tick(ApOwed *o, ApDeliver *d, ApShared *sh, const ApGameData *gd, int64_t now);
