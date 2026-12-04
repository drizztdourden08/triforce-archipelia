/* Archipelia chest tool: a chest's place, read from the player's own RomFS at run time (nothing of the game is in the repo) */
#pragma once
#include <stdint.h>

typedef struct ApChestPlace {
    float translate[3], rotate[3];   /* (the map file's: metres, and radians about each axis) */
    char gyaml[64];                  /* the actor's kind, Obj_TBox_A_01 and the like */
    char file[160];                  /* the map file it was found in, under the RomFS */
} ApChestPlace;

/* The actor hash in romfs Banc/<folder>/<map>_Dynamic.bcett.byml.zs, else <map>_Static: 1 found, 0 in neither, -1 the
   RomFS or its dictionary could not be read. Reads files: a test command's cost, once per ask */
int ap_chest_romfs_place(const char *folder, const char *map, uint64_t hash, ApChestPlace *out);
