/* Archipelia: the Tracker's local watch (docs/archipelia/tracker.md, Local live checks). With a local seed and no room, the
   renderer hands down the seed's locations with the flags and keys OOTRR detects them by (the AP watch's own, ap_watch.h),
   and the host says which read set in the save in play. Its own channel (HOS_OPT_AP_TRK_DOWN, HOS_OPT_AP_TRK_UP), apart from
   the room's, so nothing of a room session (binding, delivery, room file) runs for it. No game and no OS in here.

   Down lines (ap_wire.h): `B` a new list (the old one goes; alone: none), `L <index> <flags csv> <keys csv>` a location,
   `E` the list is whole: reading starts. Up lines: `C <index csv>` read set, `U <index csv>` read clear again (another save
   loaded), each change once it read the same twice in a row */
#pragma once
#include <stdint.h>
#include "ap_gamedata.h"
#include "ap_out.h"
#include "ap_watch.h"

#define AP_TRKWATCH_EVERY_NS 500000000LL   /* (as the room's watch) */

typedef struct ApTrkLoc {
    ApWatchLoc w;     /* (id: the renderer's index) */
    int said, last;   /* what went up (0 clear, 1 set), what the last read gave */
} ApTrkLoc;

typedef struct ApTrkWatch {
    ApTrkLoc *loc; int n, cap;
    int running;
    int64_t next_ns;
    ApOut out;
} ApTrkWatch;

void ap_trkwatch_init(ApTrkWatch *t);
void ap_trkwatch_free(ApTrkWatch *t);
void ap_trkwatch_line(ApTrkWatch *t, char *line);                       /* one whole down line, no '\n' */
int ap_trkwatch_due(const ApTrkWatch *t, int64_t now);                    /* 1 when the next tick reads */
/* a read when one is due: `loaded` a save is in play (not the title or the file select) */
void ap_trkwatch_tick(ApTrkWatch *t, const ApGameData *gd, int loaded, int64_t now);
int ap_trkwatch_pop(ApTrkWatch *t);                                       /* the next byte up, -1 none */
