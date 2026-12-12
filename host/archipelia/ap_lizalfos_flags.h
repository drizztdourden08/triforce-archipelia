/* Archipelia: part two of the Dodongo's Cavern Lizalfos fix (docs/archipelia/lizalfos-rooms.md). Each room's module creates
   its pair when the front door's scene plays or when its saved value is true: DodongoCavern_AppearLizalfos_1F (the lower
   room) and DodongoCavern_AppearLizalfos_2F (the upper). With both true the pair is created whichever way Link comes in.
   Only with the map file's four Lizalfos standing (ap_lizalfos_map.h): a pair created while they wait for a scene is
   invisible. A cleared room removes its pair by itself. After Kaepora (MIT). */
#pragma once
#include <stdint.h>
#include "ap_gamedata.h"

#define AP_LIZALFOS_FLAG_2F 0xaf24307bu   /* DodongoCavern_AppearLizalfos_2F */
#define AP_LIZALFOS_FLAG_1F 0xab6fe0d2u   /* DodongoCavern_AppearLizalfos_1F */
#define AP_LIZALFOS_EVERY_NS 250000000LL  /* looked at four times a second */

typedef struct ApLizalfosFlags {
    int64_t next_ns;
} ApLizalfosFlags;

/* game thread: when armed (a seed on, the map file's part done, a save in play) and the game's data is ready, each of the
   two values that is false is set. How many it set now (0 most of the time) */
int ap_lizalfos_flags_tick(ApLizalfosFlags *f, const ApGameData *gd, int armed, int64_t now_ns);
