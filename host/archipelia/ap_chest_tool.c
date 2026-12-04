/* Archipelia chest tool (see ap_chest_tool.h). One ask at a time (ap_chest_ask.c), carried at Link's update: the age
   switched and the map reached through the Debug tab's own age switch and teleport (hos_oot_live_action, as "!cheat" sends
   them), 1.5 s and 20 frames of play with no event and no load, then Link held at the chest facing it until the game's A
   prompt reads Open (the control bridge's "prompt"), then A held 6 of the game's frames (ap_chest_press.c). No Open in
   3 s and 24 frames, or no opening after A: the next side, the front, the back, the chest's +X, its -X (ap_chest_stand.c).
   The opening is an event starting or the flag IsTreasureBoxOpen.<hash> set after A; success is the flag set once the
   event is over (A every 1.5 s closes the item's message). Every step and the result go to the game log as "chest-tool:
   ..." lines; a step's or a result's line says where Link was put, where he was and what the prompt read. */
#include "ap_chest_tool.h"
#include <stdio.h>
#include <string.h>
#include "ap_chest_ask.h"
#include "ap_chest_press.h"
#include "ap_chest_stand.h"
#include "ap_gamedata.h"
#include "oot_gamedata.h"

#define CHEST_AGE_ACTION 999         /* host/hos_main.c OOT_AGE_ACTION */
#define CHEST_TELEPORT_ACTION 1000   /* host/hos_main.c OOT_TELEPORT_ACTION + the destination */
#define CHEST_REACH 1.0f             /* metres from the chest's centre, when its row has none */
#define PRESS_FRAMES 6               /* (the control bridge's press of 6 frames opened the Mido chests in e2e20) */
#define MS 1000000LL
#define HASH_CHILDHOOD 0xcea220d3u   /* Sequence_IsChildhood */
#define HASH_CURRENT_BANC 0x1d6189dau
#define HASH_PROMPT 0x9824206cu      /* the A button's action, String64 (host/oot_state_tap.c STATE_PROMPT): "Open" */

extern volatile int hos_oot_live_action;   /* host/hos_main.c: taken at Link's next update */
int hos_oot_place_link(Ctx *c, uint64_t actor, const float pos[3], float yaw);  /* host/hos_main.c */

enum { IDLE, AGE, GO, SETTLE, HOLD, PRESS, WATCH, CLOSE };

static struct {
    int state, side, tries, told, frames, placed, offered, restarts;
    int64_t since, next, quiet;   /* (the state's start, the next ask or press, the last time an event played) */
    ApChestAsk a;
    float stand[3], yaw, at[3];   /* (at: Link's position, read when a step ends) */
    char prompt[64], seen[24];
} T;

static void enter(int state, int64_t now) { T.state = state, T.since = now, T.next = 0, T.tries = 0, T.told = 0, T.frames = 0; }

/* where Link was put and where he is (T.at), and the prompt, for a step's or a result's line; "" before he was put */
static const char *context(void) {
    static char out[320];
    char where[128];
    if (!T.placed) return "";
    ap_chest_where(T.a.place.translate, T.a.front, T.at, where, sizeof where);
    snprintf(out, sizeof out, " [%s: put at %.2f %.2f %.2f yaw %.3f; Link at %s; prompt \"%s\"]", ap_chest_side_name(T.side),
             T.stand[0], T.stand[1], T.stand[2], T.yaw, where, T.prompt);
    return out;
}

static void stop(const char *verb, const char *why) {
    hos_log("chest-tool: %s %s: %s%s", verb, T.a.chest ? T.a.chest->name : "?", why, context());
    T.state = IDLE;
}

static void stand(int64_t now) {
    const float reach = T.a.chest->reach > 0 ? T.a.chest->reach : CHEST_REACH;
    ap_chest_stand(T.a.place.translate, T.a.front, reach, T.side, T.stand, &T.yaw);
    enter(HOLD, now);
}

static void next_side(int64_t now) {
    if (++T.side < AP_CHEST_SIDES) stand(now);
    else stop("failed", T.offered ? "A opened nothing where the game offered Open"
                                  : "the game offered Open at none of the four sides");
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

static void opening(int event, int64_t now) {
    snprintf(T.seen, sizeof T.seen, "%s", event ? "an event started" : "its flag was set");
    hos_log("chest-tool: %s: the chest opens (%s after A)", T.a.chest->name, T.seen);
    enter(CLOSE, now);
    T.next = now + 1500 * MS, T.quiet = now;
}

/* Link held at the side until the game offers Open, then A; no Open in 3 s, the next side */
static void hold(Ctx *c, uint64_t actor, int event, int64_t in, int frames, int64_t now) {
    if (event) {
        if (++T.restarts > 3) { stop("failed", "an event started each time Link was held at the chest"); return; }
        hos_log("chest-tool: an event started while Link was held at the %s: waiting for it to end", ap_chest_side_name(T.side));
        enter(SETTLE, now);
        return;
    }
    if (!hos_oot_place_link(c, actor, T.stand, T.yaw)) { stop("failed", "Link's character controller was not found"); return; }
    T.placed = 1;
    if (!T.told++) {
        hos_log("chest-tool: placed at %.2f %.2f %.2f yaw %.3f, facing %s (%s)", T.stand[0], T.stand[1], T.stand[2], T.yaw,
                T.a.chest->name, ap_chest_side_name(T.side));
    } else if (frames >= 3 && in >= 300 * MS && strstr(T.prompt, "Open")) {
        ap_chest_link_pos(c, actor, T.at), T.offered++;
        ap_chest_press(AP_CHEST_PAD_A, PRESS_FRAMES);
        hos_log("chest-tool: the game offers Open: A held %d frames%s", PRESS_FRAMES, context());
        enter(PRESS, now);
    } else if (in >= 3000 * MS && frames >= 24) {
        ap_chest_link_pos(c, actor, T.at);
        hos_log("chest-tool: no Open prompt in 3 s: the next side%s", context());
        next_side(now);
    }
}

/* the opening's event plays (A closes the item's message); the result once it is over */
static void close_step(Ctx *c, uint64_t actor, int event, int open, int64_t in, int64_t now) {
    char line[200];
    const unsigned long long id = (unsigned long long)T.a.chest->hash;
    if (event) {
        T.quiet = now;
        if (now >= T.next && !ap_chest_press_busy()) ap_chest_press(AP_CHEST_PAD_A, PRESS_FRAMES), T.next = now + 1500 * MS;
    } else if (open == 1 && now - T.quiet >= 1000 * MS) {
        ap_chest_link_pos(c, actor, T.at);
        hos_log("chest-tool: opened %s (flag IsTreasureBoxOpen.%llu set)%s", T.a.chest->name, id, context());
        T.state = IDLE;
        return;
    } else if (open != 1 && now - T.quiet >= 3000 * MS) {
        if (open == 0)
            snprintf(line, sizeof line, "%s, but IsTreasureBoxOpen.%llu stayed false (it is in the game data): what played "
                     "was not this chest's opening", T.seen, id);
        else snprintf(line, sizeof line, "%s, but IsTreasureBoxOpen.%llu is not in the game data: another name", T.seen, id);
        stop("failed", line);
        return;
    }
    if (in >= 25000 * MS) stop("failed", "an event still plays 25 s after the opening");
}

void hos_archipelia_chest_tick(Ctx *c, uint64_t actor, int64_t now) {
    const int v = ap_chest_ask_take();
    if (v) {
        if (T.state != IDLE) stop("dropped", "a new ask replaces it");
        memset(&T, 0, sizeof T);
        if (ap_chest_ask_load(c, v, &T.a)) enter(AGE, now);
    }
    if (T.state == IDLE) return;
    ApGameData gd;
    ap_gamedata_oot(c, &gd);
    const int ready = gd.ready(gd.self) == 1, event = gd.event_playing(gd.self) > 0, open = gd.get_bool(gd.self, T.a.flag);
    int child = 1;
    char map[96] = "", line[160];
    oot_gamedata_bool(c, HASH_CHILDHOOD, &child);
    oot_gamedata_string(c, HASH_CURRENT_BANC, map, sizeof map);
    oot_gamedata_string(c, HASH_PROMPT, T.prompt, sizeof T.prompt);
    const int64_t in = now - T.since;
    const int frames = ++T.frames;   /* (Link's updates in this step: the game's frames) */
    switch (T.state) {
    case AGE:
        if (!child == T.a.adult) enter(GO, now);
        else if (ready && !event &&
                 !ask(CHEST_AGE_ACTION, now, 10000 * MS, T.a.adult ? "switching Link to the adult" : "switching Link to the child"))
            stop("failed", "Link's age did not switch");
        break;
    case GO:
        snprintf(line, sizeof line, "teleport to %s (destination %d)", T.a.banc, T.a.chest->destination);
        if (!strcmp(map, T.a.banc)) enter(SETTLE, now);
        else if (ready && !event && !ask(CHEST_TELEPORT_ACTION + T.a.chest->destination, now, 12000 * MS, line))
            stop("failed", "the teleport did not reach the chest's map");
        break;
    case SETTLE:   /* (a map's own entry event can start a few frames in: 20 frames, not only 1.5 s, at 2 frames a second) */
        if (!ready || event || strcmp(map, T.a.banc)) T.since = now, T.frames = 0;
        else if (in >= 1500 * MS && frames >= 20) stand(now);
        break;
    case HOLD:
        hold(c, actor, event, in, frames, now);
        break;
    case PRESS:   /* (Link let go: the game turns him to the chest for its opening) */
        if (event || open == 1) opening(event, now);
        else if (!ap_chest_press_busy()) enter(WATCH, now);
        else if (in >= 5000 * MS) ap_chest_press_cancel(), stop("failed", "the game read no controller input in 5 s");
        break;
    case WATCH:
        if (event || open == 1) {
            opening(event, now);
        } else if (in >= 3000 * MS && frames >= 24) {
            ap_chest_link_pos(c, actor, T.at);
            hos_log("chest-tool: no opening after A (%d input reads carried it): the next side%s", ap_chest_press_reads(),
                    context());
            next_side(now);
        }
        break;
    case CLOSE:
        close_step(c, actor, event, open, in, now);
        break;
    }
}
