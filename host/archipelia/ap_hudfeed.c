/* Archipelia: the on-screen tracker's feed (see ap_hudfeed.h). Idle (one option call) while no overlay category is on.
   Every value is read from GameData by a hash that host/hos_main.c (oot_discord_refresh) or ap_mapcompass.c already uses */
#include "ap_hudfeed.h"
#include <stdio.h>
#include "ap_gamedata.h"
#include "oot_gamedata.h"

/* gpu/vk/vk_api.h HOS_OPT_AP_HUD_WANT .. HOS_OPT_AP_HUD_MAPS (the same numbers) */
enum { AP_OPT_HUD_WANT = 612, AP_OPT_HUD_STATE = 613, AP_OPT_HUD_RUPEES = 614, AP_OPT_HUD_MAXLIFE = 615, AP_OPT_HUD_MAPS = 616 };
#define AP_HUD_EVERY_NS 250000000LL
#define AP_HASH_MAX_LIFE 0xfbe01da1u   /* PlayerStatus.MaxLife (quarter hearts), as hos_main.c's Discord status reads it */
#define AP_HASH_RUPEES 0xa77921d7u     /* PlayerStatus.CurrentRupee */
#define AP_HUD_DUNGEONS 10

extern uint32_t hos_gameplay_hud_hidden;   /* host/hos_wide_ui.c: the HUD hidden by its toggle */
int rx_option(int id, int otherwise);
void rx_option_set(int id, int value);

static const char *const dungeons[AP_HUD_DUNGEONS] = {"InsideTheDekuTree", "DodongoCavern", "InsideJabuJabuBelly", "ForestTemple",
    "FireTemple", "WaterTemple", "ShadowTemple", "SpiritTemple", "BottomOfTheWell", "IceCavern"};
static uint32_t flag_hash[2][AP_HUD_DUNGEONS];   /* the IsGetMap and IsGetCompass flags' hashes */
static int hashed, was_on;
static int64_t next_ns;

static void hash_flags(void) {
    char name[96];
    for (int d = 0; d < AP_HUD_DUNGEONS; d++) {
        snprintf(name, sizeof name, "DungeonInfo.%s.IsGetMap", dungeons[d]);
        flag_hash[0][d] = oot_murmur3(name);
        snprintf(name, sizeof name, "DungeonInfo.%s.IsGetCompass", dungeons[d]);
        flag_hash[1][d] = oot_murmur3(name);
    }
    hashed = 1;
}

static int read_int(const ApGameData *gd, uint32_t hash) {
    const int64_t v = gd->get_int(gd->self, hash);
    return v == INT64_MIN || v < 0 || v > 100000 ? -1 : (int)v;
}

void ap_hudfeed_tick(Ctx *c, int64_t now_ns) {
    if (!rx_option(AP_OPT_HUD_WANT, 0)) {   /* (nothing on: one option call, and a last "no save" so the overlay hides) */
        if (was_on) rx_option_set(AP_OPT_HUD_STATE, 0), was_on = 0;
        return;
    }
    if (now_ns < next_ns && now_ns >= next_ns - AP_HUD_EVERY_NS) return;
    next_ns = now_ns + AP_HUD_EVERY_NS;
    was_on = 1;
    ApGameData gd;
    ap_gamedata_oot(c, &gd);
    const int ready = gd.ready(gd.self);
    rx_option_set(AP_OPT_HUD_STATE, (ready ? 1 : 0) | (__atomic_load_n(&hos_gameplay_hud_hidden, __ATOMIC_RELAXED) ? 2 : 0));
    if (!ready) return;
    if (!hashed) hash_flags();
    rx_option_set(AP_OPT_HUD_RUPEES, read_int(&gd, AP_HASH_RUPEES));
    rx_option_set(AP_OPT_HUD_MAXLIFE, read_int(&gd, AP_HASH_MAX_LIFE));
    int maps = 0;   /* bit d: the map of dungeon d, bit 10 + d: its compass */
    for (int k = 0; k < 2; k++)
        for (int d = 0; d < AP_HUD_DUNGEONS; d++)
            if (gd.get_bool(gd.self, flag_hash[k][d]) == 1) maps |= 1 << (k * AP_HUD_DUNGEONS + d);
    rx_option_set(AP_OPT_HUD_MAPS, maps);
}
