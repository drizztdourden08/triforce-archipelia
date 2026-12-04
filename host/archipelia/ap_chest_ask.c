/* Archipelia chest tool: an ask (see ap_chest_ask.h). "!chest" comes from the HOS_INPUT_LIVE file on the controller's
   thread and is left for Link's next update, which resolves it: the age, the map the teleport reaches, where the chest
   stands and which way it faces (the whole Rotate), its room, the chests near it, and its open flag, which is said to be in
   the game data or not. */
#include "ap_chest_ask.h"
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include "ap_chest_stand.h"
#include "ap_chest_tool.h"
#include "ap_gamedata.h"
#include "ap_names.h"
#include "oot_gamedata.h"

int hos_oot_destination(int index, const char **child, const char **adult);   /* host/hos_main.c */

static atomic_int asked;

void ap_chest_command(const char *args) {
    char text[160];
    while (*args == ' ') args++;
    snprintf(text, sizeof text, "%s", args);
    for (size_t n = strlen(text); n && (text[n - 1] == '\n' || text[n - 1] == '\r' || text[n - 1] == ' ');) text[--n] = 0;
    if (!strcmp(text, "list")) {
        for (int i = 0; i < ap_chest_count(); i++)
            hos_log("chest-tool: chest %d: %s (%llu, %s)", i, ap_chest_at(i)->name, (unsigned long long)ap_chest_at(i)->hash,
                    ap_chest_at(i)->adult ? "adult" : "child");
        return;
    }
    int age = 0;
    const size_t n = strlen(text);
    if (n > 7 && (!strcmp(text + n - 7, " @child") || !strcmp(text + n - 7, " @adult")))
        age = text[n - 6] == 'c' ? 1 : 2, text[n - 7] = 0;
    const int row = ap_chest_find(text);
    if (row < 0) {
        hos_log("chest-tool: refused \"%s\": not in the chest table (\"!chest list\" names them)", text);
        return;
    }
    atomic_store(&asked, (row + 1) | age << 16);
    hos_log("chest-tool: asked for %s", ap_chest_at(row)->name);
}

int ap_chest_ask_take(void) { return atomic_exchange(&asked, 0); }

static int refuse(const ApChestAsk *a, const char *why) {
    hos_log("chest-tool: refused %s: %s", a->chest->name, why);
    return 0;
}

int ap_chest_ask_load(Ctx *c, int ask, ApChestAsk *a) {
    memset(a, 0, sizeof *a);
    a->chest = ap_chest_at((ask & 0xffff) - 1);
    if (!a->chest) return 0;
    a->adult = ask >> 16 ? ask >> 16 == 2 : a->chest->adult;
    const char *child_banc = NULL, *adult_banc = NULL;
    hos_oot_destination(a->chest->destination, &child_banc, &adult_banc);
    const char *banc = a->adult ? adult_banc : child_banc;
    if (!banc) return refuse(a, a->adult ? "its teleport has no map for the adult" : "its teleport has no map for the child");
    snprintf(a->banc, sizeof a->banc, "%s", banc);
    const int got = ap_chest_romfs_place(a->chest->folder, banc, a->chest->hash, &a->place);
    if (got <= 0) return refuse(a, got < 0 ? "the map files could not be read" : "the chest is not in its map files");
    float *r = a->place.chest.rotate;
    if (fabsf(r[0]) > 6.3f || fabsf(r[1]) > 6.3f || fabsf(r[2]) > 6.3f)   /* (degrees, not radians) */
        for (int i = 0; i < 3; i++) r[i] *= 3.14159265f / 180.0f;
    if (!ap_chest_front(r, a->front)) return refuse(a, "its Rotate turns its front up or down");
    char key[24];
    for (int i = 0; i < a->place.nears; i++) {
        snprintf(key, sizeof key, "%llu", (unsigned long long)a->place.near[i].hash);
        a->near_flag[i] = ap_hash_named("IsTreasureBoxOpen.", key);
    }
    snprintf(key, sizeof key, "%llu", (unsigned long long)a->chest->hash);
    a->flag = ap_hash_named("IsTreasureBoxOpen.", key);
    ApGameData gd;
    ap_gamedata_oot(c, &gd);
    const int open = gd.get_bool(gd.self, a->flag);
    if (open == 1) return refuse(a, "it is open already in this save");
    const float *t = a->place.chest.translate;
    char room[24] = "no dungeon room";
    if (a->place.chest.room >= 0) snprintf(room, sizeof room, "dungeon room %d", a->place.chest.room);
    hos_log("chest-tool: %s: %s at %.2f %.2f %.2f, rotate %.3f %.3f %.3f, front %.2f %.2f, %s (%s, %s), as the %s on %s; "
            "%d other chests within %.0f m; its flag IsTreasureBoxOpen.%s %s", a->chest->name, a->place.chest.gyaml, t[0], t[1],
            t[2], r[0], r[1], r[2], a->front[0], a->front[1], room, a->place.file, a->place.from_mod ? "a mod's" : "the RomFS's",
            a->adult ? "adult" : "child", banc, a->place.nears, AP_CHEST_NEAR_RADIUS, key,
            open == 0 ? "is in the game data" : "is NOT in the game data (another name?)");
    for (int i = 0; i < a->place.nears; i++) {
        const float *o = a->place.near[i].translate;
        hos_log("chest-tool:   near it: %s %llu at %.2f %.2f %.2f", a->place.near[i].gyaml,
                (unsigned long long)a->place.near[i].hash, o[0], o[1], o[2]);
    }
    return 1;
}
