/* Archipelia: no maps or compasses in a `remove` seed (see ap_mapcompass.h) */
#include "ap_mapcompass.h"
#include <stdio.h>
#include <string.h>
#include "ap_names.h"
#include "ap_seedopts.h"

static const char *const DUNGEONS[AP_MAPCOMPASS_DUNGEONS] = {
    "InsideTheDekuTree", "DodongoCavern", "InsideJabuJabuBelly", "ForestTemple", "FireTemple",
    "WaterTemple", "ShadowTemple", "SpiritTemple", "BottomOfTheWell", "IceCavern",
};

const char *ap_mapcompass_flag(int i, char *buf, unsigned cap) {
    if (i < 0 || i >= AP_MAPCOMPASS_FLAGS) return NULL;
    if (i == 2 * AP_MAPCOMPASS_DUNGEONS) snprintf(buf, cap, "IsGet.Item_Dungeon_Map");
    else if (i == 2 * AP_MAPCOMPASS_DUNGEONS + 1) snprintf(buf, cap, "IsGet.Item_Dungeon_Compass");
    else snprintf(buf, cap, "DungeonInfo.%s.%s", DUNGEONS[i / 2], i % 2 ? "IsGetCompass" : "IsGetMap");
    return buf;
}

void ap_mapcompass_init(ApMapCompass *m) {
    memset(m, 0, sizeof *m);
    m->removed = -1;
}

int ap_mapcompass_clear(const ApGameData *gd) {
    char name[96];
    int cleared = 0;
    for (int i = 0; i < AP_MAPCOMPASS_FLAGS; i++) {
        const uint32_t hash = oot_murmur3(ap_mapcompass_flag(i, name, sizeof name));
        if (gd->get_bool(gd->self, hash) == 1 && gd->set_bool(gd->self, hash, 0)) cleared++;
    }
    return cleared;
}

/* 1 remove, 0 any other value or no seed mod, -1 a seed mod whose settings file is not there (yet) */
static int read_setting(const ApFs *fs, const char *mods_dir) {
    char value[32];
    const int got = ap_seedopts_value(fs, mods_dir, "shuffle_mapcompass", value, sizeof value);
    if (got == -2) return -1;
    return got == 1 && !strcmp(value, "remove");
}

int ap_mapcompass_tick(ApMapCompass *m, const ApGameData *gd, const ApFs *fs, const char *mods_dir, int64_t now_ns) {
    if (now_ns < m->next_ns) return 0;
    m->next_ns = now_ns + AP_MAPCOMPASS_EVERY_NS;
    if (!gd->ready(gd->self)) {
        m->was_ready = 0;
        return 0;
    }
    if (!m->was_ready || (m->removed < 0 && now_ns >= m->recheck_ns)) {   /* a save was just loaded: the seed may have changed */
        m->removed = read_setting(fs, mods_dir);
        m->recheck_ns = now_ns + AP_MAPCOMPASS_RECHECK_NS;
    }
    m->was_ready = 1;
    return m->removed == 1 ? ap_mapcompass_clear(gd) : 0;
}
