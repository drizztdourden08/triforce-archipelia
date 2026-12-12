/* Archipelia: apply <game>/archipelia/next-mod.txt before mods are indexed. The file holds one folder name
   (`~Archipelia <seed_key>`): in the mods folder every other `~Randomizer*` / `~Archipelia*` folder gets a leading `-`
   (off), the named one loses its leading `-` (on), the file is deleted. Renames only. The file system is a table so a
   test runs it on a fake one. */
#pragma once
#include <stddef.h>

typedef struct ApFs {
    void *user;
    int (*list)(void *user, const char *dir, void (*each)(void *ctx, const char *name), void *ctx);   /* 1 listed */
    int (*rename)(void *user, const char *from, const char *to);                                      /* 1 done */
    int (*remove)(void *user, const char *path);                                                      /* 1 done */
    int (*read)(void *user, const char *path, char *buf, size_t cap);                                 /* bytes, -1 none */
    void (*log)(void *user, const char *text);
} ApFs;

/* renames made; -1 when there is no next-mod.txt (or its name is no folder name) */
int ap_modswitch_apply(const ApFs *fs, const char *game_dir, const char *mods_dir);
/* At every start, before the mods are indexed: an `Archipelia <seed_key>` folder is a seed's build that was cut off before it
   got its `~` (ap_build.cpp). The game would load it under the room's own seed, whose files do not cover all of its files (a
   dungeon's door then leads where the other seed says). It gets a leading `-` (off). Renames made */
int ap_modswitch_unfinished(const ApFs *fs, const char *mods_dir);
/* the seed key of the `~Archipelia <seed_key>` folder that is on in the mods folder (after the switch): 1 found */
int ap_modswitch_active(const ApFs *fs, const char *mods_dir, char seed[13]);
