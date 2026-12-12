/* Archipelia: a seed whose maps and compasses are removed (`shuffle_mapcompass` = `remove`) holds none. The pinned OOTRR
   gives every dungeon's map and compass at the start for `remove` as it does for `startwith` (its own text: "removed and
   their effects are always on"; its SetPouchAndStatusForGameStart sets them). The owner's rule is that only `startwith`
   gives them, so for a `remove` seed the client clears them once a save is loaded, a new game and a save made before
   alike. No map or compass is in a `remove` seed's pool, so nothing the player found is taken. */
#pragma once
#include <stdint.h>
#include "ap_gamedata.h"
#include "ap_modswitch.h"   /* ApFs */

#define AP_MAPCOMPASS_DUNGEONS 10
#define AP_MAPCOMPASS_FLAGS (2 * AP_MAPCOMPASS_DUNGEONS + 2)
#define AP_MAPCOMPASS_EVERY_NS 250000000LL      /* the flags are looked at four times a second while a save is loaded */
#define AP_MAPCOMPASS_RECHECK_NS 5000000000LL   /* a seed mod with no settings file yet: looked for again this often */

/* the flag names the clear covers: DungeonInfo.<dungeon>.IsGetMap / .IsGetCompass of the ten dungeons, then
   IsGet.Item_Dungeon_Map and IsGet.Item_Dungeon_Compass (OOTRR sets all of them at the start) */
const char *ap_mapcompass_flag(int i, char *buf, unsigned cap);

typedef struct ApMapCompass {
    int removed;        /* 1 the seed's setting is `remove`; 0 not, or no seed mod on; -1 not known yet */
    int was_ready;      /* a save was loaded at the last look */
    int64_t next_ns, recheck_ns;
} ApMapCompass;

void ap_mapcompass_init(ApMapCompass *m);
/* clears each of the flags that is set; returns how many it cleared */
int ap_mapcompass_clear(const ApGameData *gd);
/* game thread, any rate: reads the seed's setting each time a save is loaded (and again while its file is missing),
   then clears the flags of a `remove` seed. Returns how many it cleared now (0 most of the time). */
int ap_mapcompass_tick(ApMapCompass *m, const ApGameData *gd, const ApFs *fs, const char *mods_dir, int64_t now_ns);
