/* Archipelia chest tool: the stand points, A and the verdict (see ap_chest_run.h). Link is held at a stand point
   (ap_chest_stand.c: 0.6 to 0.9 m all the way round, the front first, none nearer another chest) facing the chest until
   the game's A prompt reads exactly Open, then A held 6 of the game's frames (ap_chest_press.c) with Link still held, so
   he cannot slip off the edge of the chest's zone before the game reads it (e2e21: the Deku Map chest). No Open in 2 s
   and 12 frames, or no opening after A: the next stand point. The verdict is the chest's own flag, IsTreasureBoxOpen.
   <hash>: opened only once it is set and the opening's event has been over for 1 s (A every 1.5 s closes the item's
   message). An event that leaves it false is checked against the flags of the chests near it (A opened one of them, or
   nothing changed) and the next stand point is tried. With none left, the result says what the spots showed: Open never
   offered and Link pushed off by something at the chest (closed in: e2e21, the Goron City Maze Left chest behind rocks),
   another prompt, or no prompt at all. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "ap_chest_press.h"
#include "ap_chest_run.h"

#define PRESS_FRAMES 6   /* (the control bridge's press of 6 frames opened the Mido chests in e2e20) */
#define MS 1000000LL
#define PUSHED 0.15f     /* metres: Link farther than this from where he is put was pushed off it */

int hos_oot_place_link(Ctx *c, uint64_t actor, const float pos[3], float yaw);  /* host/hos_main.c */

static int link_pos(Ctx *c, uint64_t actor, float pos[3]) {
    if (!actor) return 0;
    for (int i = 0; i < 3; i++) {
        const uint32_t bits = (uint32_t)recomp_load32(c, actor + 0x31c + 4 * (uint64_t)i);
        memcpy(&pos[i], &bits, 4);
        if (!isfinite(pos[i])) return 0;
    }
    return 1;
}

/* Link's position and the step's frames and time, for the line about to be logged */
static void note(ApChestRun *r, Ctx *c, uint64_t actor, const ApChestSeen *s) {
    if (!link_pos(c, actor, r->link)) memcpy(r->link, r->at.pos, sizeof r->link);
    r->step_frames = s->frames, r->step_ns = s->in;
}

static void give_up(ApChestRun *r) {
    char why[512], what[256];
    if (r->tried == 0)
        snprintf(what, sizeof what, "every stand point is nearer another chest than this one");
    else if (r->offered)
        snprintf(what, sizeof what, "A where the game offered Open did not open it (%d times: %d opened a chest near it, %d "
                 "played an event and changed no chest's flag)", r->offered, r->opened_near, r->no_change);
    else if (r->other && r->pushed)
        snprintf(what, sizeof what, "closed in: something at the chest offers \"%s\" and pushed Link off; Link cannot reach "
                 "its open side now", r->other_prompt);
    else if (r->other)
        snprintf(what, sizeof what, "the game offered \"%s\" there, never Open: something else is at the chest", r->other_prompt);
    else if (r->pushed)
        snprintf(what, sizeof what, "Link was pushed off and the game offered no action: the chest is walled off");
    else snprintf(what, sizeof what, "the game offered no action at any of them: the chest is not in this map or room");
    snprintf(why, sizeof why, "%s (stand points: %d tried, %d left out, Open at %d, Link pushed off at %d; the prompt read "
             "Empty or nothing at %d, something else at %d)", what, r->tried, r->skipped, r->offered, r->pushed, r->empty,
             r->other);
    ap_chest_stop(r, "failed", why);
}

/* the next stand point not nearer another chest, held from the next frame; the result once none is left */
static void next_spot(ApChestRun *r, int64_t now) {
    float others[3 * AP_CHEST_NEAR_MAX];
    const float reach = r->a.chest->reach > 0 ? r->a.chest->reach : AP_CHEST_REACH;
    for (int i = 0; i < r->a.place.nears; i++) memcpy(others + 3 * i, r->a.place.near[i].translate, sizeof(float) * 3);
    while (++r->spot < AP_CHEST_SPOTS) {
        ap_chest_spot(r->a.place.chest.translate, r->a.front, reach, r->spot, &r->at);
        const int k = ap_chest_spot_nearer(r->at.pos, r->a.place.chest.translate, others, r->a.place.nears);
        if (!k) {
            r->tried++;
            ap_chest_enter(r, CHEST_HOLD, now);
            return;
        }
        const ApChestActor *o = &r->a.place.near[k - 1];
        r->skipped++;
        hos_log("chest-tool: spot %d/%d (%+d deg, %.2f m) left out: nearer the chest %s %llu at %.2f %.2f %.2f", r->spot + 1,
                AP_CHEST_SPOTS, r->at.bearing, r->at.reach, o->gyaml, (unsigned long long)o->hash, o->translate[0],
                o->translate[1], o->translate[2]);
    }
    give_up(r);
}

void ap_chest_at_spot(ApChestRun *r, int64_t now) {
    if (r->spot < 0) next_spot(r, now);
    else ap_chest_enter(r, CHEST_HOLD, now);
}

/* the chest near it whose flag went from false to true since A; -1 none */
static int near_opened(ApChestRun *r, const ApChestSeen *s) {
    for (int i = 0; i < r->a.place.nears; i++)
        if (r->near_before[i] == 0 && s->gd->get_bool(s->gd->self, r->a.near_flag[i]) == 1) return i;
    return -1;
}

/* A opened nothing here: which chest it opened, if any, then the next stand point */
static void missed(ApChestRun *r, Ctx *c, uint64_t actor, const ApChestSeen *s, const char *what) {
    const int k = near_opened(r, s);
    note(r, c, actor, s);
    if (k >= 0) {
        r->opened_near++;
        hos_log("chest-tool: %s: A opened the chest %s %llu near it instead (its flag false -> true; this one's %d -> %d): the "
                "next spot%s", what, r->a.place.near[k].gyaml, (unsigned long long)r->a.place.near[k].hash, r->open_before,
                s->open, ap_chest_context(r));
    } else {
        if (s->event || r->state == CHEST_CLOSE) r->no_change++;
        hos_log("chest-tool: %s: no chest's flag changed (this one's %d -> %d, %d input reads carried A): the next spot%s",
                what, r->open_before, s->open, ap_chest_press_reads(), ap_chest_context(r));
    }
    next_spot(r, s->now);
}

static void opening(ApChestRun *r, const ApChestSeen *s) {
    hos_log("chest-tool: %s: the chest opens (%s after A; its flag %d -> %d)", r->a.chest->name,
            s->event ? "an event started" : "its flag was set", r->open_before, s->open);
    ap_chest_enter(r, CHEST_CLOSE, s->now);
    r->next = s->now + 1500 * MS, r->quiet = s->now;
}

/* Link held at the stand point until the game offers Open, then A; no Open in 2 s and 12 frames, the next one */
static void hold(ApChestRun *r, Ctx *c, uint64_t actor, const ApChestSeen *s) {
    if (s->event) {
        if (++r->restarts > 3) { ap_chest_stop(r, "failed", "an event started each time Link was held at the chest"); return; }
        hos_log("chest-tool: an event started while Link was held at spot %d: waiting for it to end", r->spot + 1);
        ap_chest_enter(r, CHEST_SETTLE, s->now);
        return;
    }
    if (!hos_oot_place_link(c, actor, r->at.pos, r->at.yaw)) {
        ap_chest_stop(r, "failed", "Link's character controller was not found");
        return;
    }
    r->placed = 1;
    if (!r->told++) {
        hos_log("chest-tool: spot %d/%d: put at %.2f %.2f %.2f yaw %.3f, %+d deg from the front of %s, %.2f m from it",
                r->spot + 1, AP_CHEST_SPOTS, r->at.pos[0], r->at.pos[1], r->at.pos[2], r->at.yaw, r->at.bearing,
                r->a.chest->name, r->at.reach);
    } else if (s->frames >= 3 && s->in >= 300 * MS && !strcmp(r->prompt, "Open")) {
        note(r, c, actor, s);
        r->offered++, r->open_before = s->open;
        for (int i = 0; i < r->a.place.nears; i++) r->near_before[i] = s->gd->get_bool(s->gd->self, r->a.near_flag[i]);
        ap_chest_press(AP_CHEST_PAD_A, PRESS_FRAMES);
        hos_log("chest-tool: the game offers Open: A held %d frames, Link held (its flag %d)%s", PRESS_FRAMES, s->open,
                ap_chest_context(r));
        ap_chest_enter(r, CHEST_PRESS, s->now);
    } else if (s->in >= 2000 * MS && s->frames >= 12) {
        note(r, c, actor, s);
        const float dx = r->link[0] - r->at.pos[0], dz = r->link[2] - r->at.pos[2];
        const int pushed = dx * dx + dz * dz > PUSHED * PUSHED;
        r->pushed += pushed;
        if (!r->prompt[0] || !strcmp(r->prompt, "Empty")) r->empty++;
        else r->other++, snprintf(r->other_prompt, sizeof r->other_prompt, "%s", r->prompt);
        hos_log("chest-tool: no Open prompt in 2 s%s: the next spot%s", pushed ? " (Link was pushed off the spot)" : "",
                ap_chest_context(r));
        next_spot(r, s->now);
    }
}

/* the opening's event plays (A closes the item's message); the result once it is over */
static void close_step(ApChestRun *r, Ctx *c, uint64_t actor, const ApChestSeen *s) {
    char line[256];
    const unsigned long long id = (unsigned long long)r->a.chest->hash;
    if (s->event) {
        r->quiet = s->now;
        if (s->now >= r->next && !ap_chest_press_busy()) ap_chest_press(AP_CHEST_PAD_A, PRESS_FRAMES), r->next = s->now + 1500 * MS;
    }
    if (s->open == 1 && ((!s->event && s->now - r->quiet >= 1000 * MS) || s->in >= 25000 * MS)) {
        note(r, c, actor, s);
        snprintf(line, sizeof line, "opened %s (flag IsTreasureBoxOpen.%llu %d -> 1%s)", r->a.chest->name, id, r->open_before,
                 s->event ? "; an event still plays 25 s on" : "");
        hos_log("chest-tool: %s%s", line, ap_chest_context(r));
        r->state = CHEST_IDLE;
    } else if (s->open == -1 && !s->event && s->now - r->quiet >= 4000 * MS) {
        snprintf(line, sizeof line, "IsTreasureBoxOpen.%llu is not in the game data: the flag has another name", id);
        ap_chest_stop(r, "failed", line);
    } else if (s->open == 0 && !s->event && s->now - r->quiet >= 4000 * MS) {
        missed(r, c, actor, s, "an event played after A but this chest's flag stayed false");
    } else if (s->in >= 25000 * MS) {
        ap_chest_stop(r, "failed", "an event still plays 25 s after A and the chest's flag is not set");
    }
}

void ap_chest_try_step(ApChestRun *r, Ctx *c, uint64_t actor, const ApChestSeen *s) {
    switch (r->state) {
    case CHEST_HOLD:
        hold(r, c, actor, s);
        break;
    case CHEST_PRESS:   /* (Link held until the game reads A; then let go, so the game turns him to the chest) */
        if (s->event || s->open == 1) opening(r, s);
        else if (!ap_chest_press_busy()) ap_chest_enter(r, CHEST_WATCH, s->now);
        else if (s->in >= 5000 * MS) ap_chest_press_cancel(), ap_chest_stop(r, "failed", "the game read no controller input in 5 s");
        else hos_oot_place_link(c, actor, r->at.pos, r->at.yaw);
        break;
    case CHEST_WATCH:
        if (s->event || s->open == 1) opening(r, s);
        else if (s->in >= 2000 * MS && s->frames >= 12) missed(r, c, actor, s, "no opening in 2 s after A");
        break;
    case CHEST_CLOSE:
        close_step(r, c, actor, s);
        break;
    }
}
