/* Archipelia chest tool (see ap_chest_tool.h). One ask at a time, carried at Link's update: the age switched and the map
   reached through the Debug tab's own age switch and teleport (hos_oot_live_action, as "!cheat" sends them), 1.5 s of
   play with no event and no load, Link held 0.4 s in front of the chest facing it, then A (host/nn_hid.c hos_hid_tap, the
   pause menu's presses). The chest opening is seen as an event starting or its flag IsTreasureBoxOpen.<hash> set; no
   opening in 4 s, the other side is tried once. While the opening's event plays (the item's message), A every second.
   Every step and the result go to the game log as "chest-tool: ..." lines. */
#include "ap_chest_tool.h"
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include "ap_chest_romfs.h"
#include "ap_chest_table.h"
#include "ap_gamedata.h"
#include "ap_names.h"
#include "oot_gamedata.h"

#define CHEST_AGE_ACTION 999         /* host/hos_main.c OOT_AGE_ACTION */
#define CHEST_TELEPORT_ACTION 1000   /* host/hos_main.c OOT_TELEPORT_ACTION + the destination */
#define CHEST_REACH 1.0f             /* metres from the chest's centre, when its row has none */
#define MS 1000000LL
#define HASH_CHILDHOOD 0xcea220d3u   /* Sequence_IsChildhood */
#define HASH_CURRENT_BANC 0x1d6189dau

extern volatile int hos_oot_live_action;   /* host/hos_main.c: taken at Link's next update */
void hos_hid_tap(const char *press);       /* host/nn_hid.c */
int hos_oot_destination(int index, const char **child, const char **adult);   /* host/hos_main.c */
int hos_oot_place_link(Ctx *c, uint64_t actor, const float pos[3], float yaw);  /* host/hos_main.c */

enum { IDLE, AGE, GO, SETTLE, HOLD, PRESS, WATCH, CLOSE };

static atomic_int asked;   /* the row + 1, | the age << 16 (0 the row's, 1 the child, 2 the adult); 0 none */
static struct {
    int state, row, adult, side, tries, told;
    int64_t since, next, quiet;   /* (the state's start, the next ask or press, the last time an event played) */
    const ApChest *chest;
    ApChestPlace place;
    float stand[3], yaw;
    uint32_t flag;
    char banc[96];
} T;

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

static void enter(int state, int64_t now) { T.state = state, T.since = now, T.next = 0, T.tries = 0, T.told = 0; }

static void stop(const char *verb, const char *why) {
    hos_log("chest-tool: %s %s: %s", verb, T.chest ? T.chest->name : "?", why);
    T.state = IDLE;
}

/* where Link stands (side 1 the chest's front, its +Z turned by its yaw; -1 behind) and his yaw, facing the chest */
static void stand(void) {
    const float reach = (T.chest->reach > 0 ? T.chest->reach : CHEST_REACH) * (float)T.side;
    const float fx = sinf(T.place.rotate[1]) * reach, fz = cosf(T.place.rotate[1]) * reach;
    T.stand[0] = T.place.translate[0] + fx, T.stand[1] = T.place.translate[1] + 0.05f, T.stand[2] = T.place.translate[2] + fz;
    T.yaw = atan2f(-fx, -fz);
}

static void begin(Ctx *c, int v, int64_t now) {
    if (T.state != IDLE) stop("dropped", "a new ask replaces it");
    T.row = (v & 0xffff) - 1, T.chest = ap_chest_at(T.row);
    T.adult = v >> 16 ? v >> 16 == 2 : T.chest->adult;
    const char *child_banc = NULL, *adult_banc = NULL;
    hos_oot_destination(T.chest->destination, &child_banc, &adult_banc);
    const char *banc = T.adult ? adult_banc : child_banc;
    if (!banc) {
        stop("refused", T.adult ? "its teleport has no map for the adult" : "its teleport has no map for the child");
        return;
    }
    snprintf(T.banc, sizeof T.banc, "%s", banc);
    const int got = ap_chest_romfs_place(T.chest->folder, banc, T.chest->hash, &T.place);
    if (got <= 0) {
        stop("refused", got < 0 ? "the RomFS map files could not be read" : "the chest is not in its map files");
        return;
    }
    float *r = T.place.rotate;
    if (fabsf(r[0]) > 6.3f || fabsf(r[1]) > 6.3f || fabsf(r[2]) > 6.3f)   /* (degrees, not radians) */
        for (int i = 0; i < 3; i++) r[i] *= 3.14159265f / 180.0f;
    char key[24];
    snprintf(key, sizeof key, "%llu", (unsigned long long)T.chest->hash);
    T.flag = ap_hash_named("IsTreasureBoxOpen.", key);
    ApGameData gd;
    ap_gamedata_oot(c, &gd);
    if (gd.get_bool(gd.self, T.flag) == 1) { stop("refused", "it is open already in this save"); return; }
    hos_log("chest-tool: %s: %s at %.2f %.2f %.2f, yaw %.3f (%s), as the %s on %s", T.chest->name, T.place.gyaml,
            T.place.translate[0], T.place.translate[1], T.place.translate[2], r[1], T.place.file, T.adult ? "adult" : "child", banc);
    T.side = 1;
    enter(AGE, now);
}

/* ask again every period while the wait lasts, at most three times; 0 once they are spent */
static int ask(int action, int64_t now, int64_t period, const char *what) {
    if (now < T.next) return 1;
    if (T.tries++ >= 3) return 0;
    hos_oot_live_action = action;
    T.next = now + period;
    hos_log("chest-tool: %s (ask %d)", what, T.tries);
    return 1;
}

void hos_archipelia_chest_tick(Ctx *c, uint64_t actor, int64_t now) {
    const int v = atomic_exchange(&asked, 0);
    if (v) begin(c, v, now);
    if (T.state == IDLE) return;
    ApGameData gd;
    ap_gamedata_oot(c, &gd);
    const int ready = gd.ready(gd.self) == 1, event = gd.event_playing(gd.self) > 0;
    int child = 1;
    char map[96] = "", line[160];
    oot_gamedata_bool(c, HASH_CHILDHOOD, &child);
    oot_gamedata_string(c, HASH_CURRENT_BANC, map, sizeof map);
    const int64_t in = now - T.since;
    switch (T.state) {
    case AGE:
        if (!child == T.adult) enter(GO, now);
        else if (ready && !event &&
                 !ask(CHEST_AGE_ACTION, now, 10000 * MS, T.adult ? "switching Link to the adult" : "switching Link to the child"))
            stop("failed", "Link's age did not switch");
        break;
    case GO:
        snprintf(line, sizeof line, "teleport to %s (destination %d)", T.banc, T.chest->destination);
        if (!strcmp(map, T.banc)) enter(SETTLE, now);
        else if (ready && !event && !ask(CHEST_TELEPORT_ACTION + T.chest->destination, now, 12000 * MS, line))
            stop("failed", "the teleport did not reach the chest's map");
        break;
    case SETTLE:   /* (1.5 s in play on the map, no event, no load) */
        if (!ready || event || strcmp(map, T.banc)) T.since = now;
        else if (in >= 1500 * MS) stand(), enter(HOLD, now);
        break;
    case HOLD:
        if (!hos_oot_place_link(c, actor, T.stand, T.yaw)) {
            stop("failed", "Link's character controller was not found");
            return;
        }
        if (!T.told++)
            hos_log("chest-tool: placed at %.2f %.2f %.2f yaw %.3f, facing %s (%s side)", T.stand[0], T.stand[1], T.stand[2],
                    T.yaw, T.chest->name, T.side > 0 ? "front" : "back");
        if (in >= 400 * MS) enter(PRESS, now);
        break;
    case PRESS:
        if (in >= 400 * MS) hos_hid_tap("0:A/150"), hos_log("chest-tool: A pressed"), enter(WATCH, now);
        break;
    case WATCH:
        if (event || gd.get_bool(gd.self, T.flag) == 1) {
            hos_log("chest-tool: %s: the chest opens", T.chest->name);
            enter(CLOSE, now);
            T.next = now + 1500 * MS, T.quiet = now;
        } else if (in >= 4000 * MS && T.side > 0) {
            hos_log("chest-tool: no opening from the front: the other side");
            T.side = -1, stand(), enter(HOLD, now);
        } else if (in >= 4000 * MS) {
            stop("failed", "no chest opening after A from either side");
        }
        break;
    case CLOSE: {   /* (the item's message closed with A while the opening's event plays) */
        const int open = gd.get_bool(gd.self, T.flag);
        if (in >= 25000 * MS) {
            stop("failed", open == 1 ? "an event still plays 25 s after the opening"
                           : open == 0 ? "the chest's flag was not set" : "the chest's flag is not in the game data");
        } else if (event) {
            T.quiet = now;
            if (now >= T.next) hos_hid_tap("0:A/100"), T.next = now + 1000 * MS;
        } else if (open == 1 && now - T.quiet >= 1000 * MS) {
            hos_log("chest-tool: opened %s (flag IsTreasureBoxOpen.%llu set)", T.chest->name, (unsigned long long)T.chest->hash);
            T.state = IDLE;
        }
        break;
    }
    }
}
