/* Archipelia chest tool (see ap_chest_tool.h). One ask at a time (ap_chest_ask.c), carried at Link's update: the age
   switched and the map reached through the Debug tab's own age switch and teleport (hos_oot_live_action, as "!cheat" sends
   them), 1.5 s and 20 frames of play with no event and no load, then the stand points, A and the verdict (ap_chest_try.c).
   Every step and the result go to the game log as "chest-tool: ..." lines. */
#include "ap_chest_tool.h"
#include <stdio.h>
#include <string.h>
#include "ap_chest_run.h"
#include "oot_gamedata.h"

#define CHEST_AGE_ACTION 999         /* host/hos_main.c OOT_AGE_ACTION */
#define CHEST_TELEPORT_ACTION 1000   /* host/hos_main.c OOT_TELEPORT_ACTION + the destination */
#define MS 1000000LL
#define HASH_CHILDHOOD 0xcea220d3u   /* Sequence_IsChildhood */
#define HASH_CURRENT_BANC 0x1d6189dau
#define WAIT_CAP_NS (120000LL * MS)  /* the age, teleport and settle steps each: past it the ask fails */
#define CLEAR_FRAMES 6               /* A held for the game's frames, as the tool's own press (ap_chest_try.c PRESS_FRAMES) */
#define HASH_PROMPT 0x9824206cu      /* the A button's action, String64 (host/oot_state_tap.c STATE_PROMPT): "Open" */

extern volatile int hos_oot_live_action;   /* host/hos_main.c: taken at Link's next update */

static ApChestRun T;

void ap_chest_enter(ApChestRun *r, int state, int64_t now) {
    r->state = state, r->since = now, r->next = 0, r->tries = 0, r->told = 0, r->frames = 0;
    r->began = now;
    ap_chest_clear_reset(&r->clear);
}

const char *ap_chest_context(ApChestRun *r) {
    static char out[512];
    char where[160], room[24] = "";
    if (!r->placed) return "";
    ap_chest_where(r->a.place.chest.translate, r->a.front, r->link, where, sizeof where);
    if (r->a.place.chest.room >= 0) snprintf(room, sizeof room, "; its room %d", r->a.place.chest.room);
    snprintf(out, sizeof out, " [spot %d/%d, %+d deg, %.2f m: put at %.2f %.2f %.2f yaw %.3f; Link at %s%s; prompt \"%s\"; "
             "%d frames, %.1f s]", r->spot + 1, AP_CHEST_SPOTS, r->at.bearing, r->at.reach, r->at.pos[0], r->at.pos[1],
             r->at.pos[2], r->at.yaw, where, room, r->prompt, r->step_frames, (double)r->step_ns / 1e9);
    return out;
}

void ap_chest_stop(ApChestRun *r, const char *verb, const char *why) {
    hos_log("chest-tool: %s %s: %s%s", verb, r->a.chest ? r->a.chest->name : "?", why, ap_chest_context(r));
    r->state = CHEST_IDLE;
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

/* the waits for no event, a ready game and the chest's map: an event the tool did not start is advanced with A, at a
   pace, and given up after a count and a time; every wait ends in WAIT_CAP_NS. 0 once the ask is over */
static int waiting(ApChestRun *r, int ready, int event, const char *map, int64_t now) {
    char why[256];
    const int v = ap_chest_clear_step(&r->clear, now, ap_chest_press_busy(), event, !strcmp(r->prompt, "Open"));
    if (v == AP_CLEAR_IDLE) {
        if (ap_chest_press_busy()) ap_chest_press_cancel();   /* (the event ended: a press held on would fall on what the game offers next) */
    } else if (v == AP_CLEAR_PRESS) {
        ap_chest_press(AP_CHEST_PAD_A, CLEAR_FRAMES);
        hos_log("chest-tool: an event it did not start plays (A prompt \"%s\", map %s): A held %d frames to advance it "
                "(press %d of %d)", r->prompt, map, CLEAR_FRAMES, r->clear.presses, AP_CLEAR_MAX_PRESSES);
    } else if (v == AP_CLEAR_GIVE_UP) {
        snprintf(why, sizeof why, "an event it did not start kept playing: %d A presses in %.1f s (A prompt \"%s\", map %s)",
                 r->clear.presses, (double)(now - r->clear.first) / 1e9, r->prompt, map);
        ap_chest_stop(r, "failed", why);
        return 0;
    }
    if (now - r->began >= WAIT_CAP_NS) {
        snprintf(why, sizeof why, "waited %d s with the game %s, %s and the map %s (the chest's is %s)",
                 (int)((now - r->began) / (1000 * MS)), ready ? "ready" : "not ready", event ? "an event playing" : "no event",
                 map, r->a.banc);
        ap_chest_stop(r, "failed", why);
        return 0;
    }
    return 1;
}

void hos_archipelia_chest_tick(Ctx *c, uint64_t actor, int64_t now) {
    const int v = ap_chest_ask_take();
    if (v) {
        if (T.state != CHEST_IDLE) ap_chest_stop(&T, "dropped", "a new ask replaces it");
        memset(&T, 0, sizeof T);
        T.spot = -1;
        if (ap_chest_ask_load(c, v, &T.a)) ap_chest_enter(&T, CHEST_AGE, now);
    }
    if (T.state == CHEST_IDLE) return;
    ApGameData gd;
    ap_gamedata_oot(c, &gd);
    const int ready = gd.ready(gd.self) == 1, event = gd.event_playing(gd.self) > 0;
    int child = 1;
    char map[96] = "", line[160];
    oot_gamedata_bool(c, HASH_CHILDHOOD, &child);
    oot_gamedata_string(c, HASH_CURRENT_BANC, map, sizeof map);
    T.prompt[0] = 0;
    oot_gamedata_string(c, HASH_PROMPT, T.prompt, sizeof T.prompt);
    if (T.state <= CHEST_SETTLE && !waiting(&T, ready, event, map, now)) return;
    const int64_t in = now - T.since;
    const int frames = ++T.frames;   /* (Link's updates in this step: the game's frames) */
    switch (T.state) {
    case CHEST_AGE:
        if (!child == T.a.adult) ap_chest_enter(&T, CHEST_GO, now);
        else if (ready && !event &&
                 !ask(CHEST_AGE_ACTION, now, 10000 * MS, T.a.adult ? "switching Link to the adult" : "switching Link to the child"))
            ap_chest_stop(&T, "failed", "Link's age did not switch");
        break;
    case CHEST_GO:
        snprintf(line, sizeof line, "teleport to %s (destination %d)", T.a.banc, T.a.chest->destination);
        if (!strcmp(map, T.a.banc)) ap_chest_enter(&T, CHEST_SETTLE, now);
        else if (ready && !event && !ask(CHEST_TELEPORT_ACTION + T.a.chest->destination, now, 12000 * MS, line))
            ap_chest_stop(&T, "failed", "the teleport did not reach the chest's map");
        break;
    case CHEST_SETTLE:   /* (a map's own entry event can start a few frames in: 20 frames, not only 1.5 s, at 2 frames a second) */
        if (!ready || event || strcmp(map, T.a.banc)) T.since = now, T.frames = 0;
        else if (in >= 1500 * MS && frames >= 20) ap_chest_at_spot(&T, now);
        break;
    default: {
        const ApChestSeen s = {event, gd.get_bool(gd.self, T.a.flag), frames, in, now, &gd};
        ap_chest_try_step(&T, c, actor, &s);
        break;
    }
    }
}
