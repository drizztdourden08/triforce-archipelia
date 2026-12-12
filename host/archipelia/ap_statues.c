/* Archipelia: faster statues (see ap_statues.h) */
#include "ap_statues.h"
#include <stdio.h>
#include <stdlib.h>
#include "ap_chest_romfs.h"
#include "ap_filecopy.h"
#include "ap_osfs.h"
#include "ap_push_curve.h"
#include "ap_seedopts.h"

void hos_log(const char *fmt, ...);   /* (host/hos.h) */
int heart_sarc_find(const uint8_t *d, size_t n, const char *name, size_t *start, size_t *end);   /* host/oot_heart_containers.c */

/* the packs with a statue in them, the param whose curve it takes, and the frames of a step. An enemy Amos's pack holds the
   statue's param too, and Goron City's statue takes a block's (its own param names that one as its parent) */
static const struct { const char *pack, *param; float frames; } STATUES[] = {
    {"Obj_AmosStatue_A_01", "Obj_AmosStatue_A_01", 61}, {"Enemy_Amos", "Obj_AmosStatue_A_01", 61},
    {"Enemy_Amos_AlwaysRespawn", "Obj_AmosStatue_A_01", 61}, {"Obj_Goron_Statue_A_01", "Obj_MovableBox_A_05", 53},
    {"Obj_ShadowTemple_Statue_A_01", "Obj_ShadowTemple_Statue_A_01", 130},
};
#define COUNT ((int)(sizeof STATUES / sizeof STATUES[0]))

/* one pack: 1 the game reads it faster (its copy, or as the seed has it), 0 left as it is, with the reason */
static int faster(int i, const char *seed, char *why, size_t cap) {
    char rel[128], name[128], param[128];
    int from_mod = 0;
    size_t n = 0, s = 0, e = 0;
    snprintf(rel, sizeof rel, "Pack/Actor/%s.pack.zs", STATUES[i].pack);
    snprintf(name, sizeof name, "%s.%s.pack.zs", STATUES[i].pack, seed);
    snprintf(param, sizeof param, "GameParameter/GrabMoveActorParam/%s.game__object__GrabMoveActorParam.bgyml", STATUES[i].param);
    uint8_t *pack = ap_chest_romfs_map(rel, &from_mod, &n);
    int r = -1;
    if (!pack) snprintf(why, cap, "the file could not be read");
    else if (!heart_sarc_find(pack, n, param, &s, &e)) snprintf(why, cap, "it has no push settings");
    else r = ap_push_curve(pack + s, e - s, STATUES[i].frames, why, cap);
    const int ok = r == 0 || (r > 0 && ap_filecopy_add(rel, name, pack, n, why, cap));
    free(pack);
    return ok;
}

void ap_statues_start(const char *seed) {
    ApFs fs;
    char mods[1024], why[200] = "";
    int done = 0;
    ap_osfs_real(&fs);
    if (!ap_osfs_mods_dir(mods, sizeof mods) || ap_seedopts_on(&fs, mods, "faster_blocks") != 1) return;
    for (int i = 0; i < COUNT; i++) {
        if (faster(i, seed, why, sizeof why)) done++;
        else hos_log("archipelia: %s keeps its push speed: %s", STATUES[i].pack, why);
    }
    hos_log("archipelia: the seed's faster blocks reach the statues too (%d of %d files)", done, COUNT);
}
