/* Archipelia chest tool: a chest's place, read at run time from the map files the game itself reads (a mod's where a mod
   has the file, else the player's own RomFS; nothing of the game is in the repo) */
#pragma once
#include <stdint.h>
#include "ap_chest_byml.h"

#define AP_CHEST_NEAR_MAX 8      /* the other chests kept */
#define AP_CHEST_NEAR_RADIUS 3.0f   /* metres: the other chests that close to it are kept (a stand point must not be nearer them) */

typedef struct ApChestPlace {
    ApChestActor chest;                       /* its place, room and kind */
    char file[160];                           /* the map file it was found in, under the RomFS */
    int from_mod;                             /* 1: that file is a mod's (the randomizer's patch), as the game reads it */
    int nears;                                /* the other chests within AP_CHEST_NEAR_RADIUS, in either map file */
    ApChestActor near[AP_CHEST_NEAR_MAX];
} ApChestPlace;

/* The actor hash in Banc/<folder>/<map>_Dynamic.bcett.byml.zs, else <map>_Static, and the chests near it in both: 1 found,
   0 in neither, -1 the map files or their dictionary could not be read. Reads files: a test command's cost, once per ask */
int ap_chest_romfs_place(const char *folder, const char *map, uint64_t hash, ApChestPlace *out);

/* The file rel ("Banc/<folder>/<map>_Static.bcett.byml.zs", or a "Pack/Actor/<actor>.pack.zs") where the game reads it (a
   mod's, else the RomFS's), unpacked:
   its bytes (freed by the caller) and size, *from_mod 1 for a mod's. NULL when it cannot be read. */
uint8_t *ap_chest_romfs_map(const char *rel, int *from_mod, size_t *n);
/* A zstd frame unpacked with the dictionary of files named as rel: as above, NULL when it does not decode */
uint8_t *ap_chest_romfs_unpack(const char *rel, const uint8_t *frame, size_t n, size_t *out_n);
