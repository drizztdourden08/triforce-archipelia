/* Archipelia: one connected seed (see ap_session.h) */
#include "ap_session.h"
#include <stdio.h>
#include <stdlib.h>
#include "ap_csv.h"
#include "ap_names.h"
#include "ap_slotgate.h"

static const char *const state_names[] = {"title", "nomod", "unlinked", "linked", "foreign"};

void ap_session_init(ApSession *s, ApRoomPathFn room_path, void *room_user) {
    memset(s, 0, sizeof *s);
    s->room_path = room_path;
    s->room_user = room_user;
    ap_out_init(&s->sh.out);
    ap_watch_init(&s->watch);
    ap_deliver_init(&s->deliver);
    ap_owed_init(&s->owed);
    ap_deathlink_init(&s->dl);
}

static void save_room(ApSession *s) {
    if (!s->sh.room_dirty) return;
    s->sh.room_dirty = 0;
    if (s->path[0] && !ap_roomfile_save(s->path, &s->sh.room)) ap_out_info(&s->sh.out, "the room file %s could not be written", s->path);
}

void ap_session_end(ApSession *s) {
    if (!s->active) return;
    s->sh.room.delivering[0] = 0;   /* (a clean end is not a crash: the game stays open) */
    s->sh.room.crashes = 0;
    s->sh.room_dirty = 1;
    save_room(s);
    s->active = 0;
    ap_roomfile_free(&s->sh.room);
    ap_watch_begin(&s->watch, "000000000000");
    ap_deliver_begin(&s->deliver, &s->sh);
}

void ap_session_free(ApSession *s) {
    ap_session_end(s);
    ap_watch_free(&s->watch);
    ap_deliver_free(&s->deliver);
    ap_owed_free(&s->owed);
    ap_out_free(&s->sh.out);
}

int ap_session_pop(ApSession *s) { return ap_out_pop(&s->sh.out); }

void ap_session_set_bind(ApSession *s, ApBindGate *bind) { s->bind = bind; }

/* -2 title (no game data), -1 nomod, 0 unlinked, 1 linked, 2 foreign: the seed's mod is on but the save file is not this
   room's (ap_bindgate.h), so nothing of it is read, linked or sent */
static int seed_state(const ApSession *s, const ApGameData *gd) {
    if (!gd->ready(gd->self)) return -2;
    const int seed = gd->get_bool(gd->self, s->h_seed);
    if (seed < 0 || !s->bind) return seed;
    return ap_bindgate_check(s->bind, s->sh.seed_key, seed == 1, &s->label) ? seed : 2;
}

static void send_state(ApSession *s, int state) {
    char version[16];
    snprintf(version, sizeof version, "%d", AP_WIRE_VERSION);
    const char *fields[2] = {version, state_names[state + 2]};
    ap_out_line(&s->sh.out, 'H', 2, fields);
    if (state == 2 && s->state != 2) ap_out_info(&s->sh.out, "%s", s->bind->why);
    s->state = state;
}

static int linked_state(ApSession *s, const ApGameData *gd);   /* (below, with link_save) */

static void start(ApSession *s, const ApGameData *gd, const ApWireLine *w) {
    ap_session_end(s);
    s->fresh = 0;
    if (w->n < 2 || !ap_key_ok(w->field[0]) || atoi(w->field[1]) != AP_WIRE_VERSION) {
        ap_out_info(&s->sh.out, "S refused: needs a seed key and wire version %d", AP_WIRE_VERSION);
        return;
    }
    memcpy(s->sh.seed_key, w->field[0], 13);
    memset(&s->label, 0, sizeof s->label);   /* (S's optional fields: the slot, the game, the room, kept with the binding) */
    ap_bind_set(&s->label, NULL, w->n > 2 ? w->field[2] : NULL, w->n > 3 ? w->field[3] : NULL, w->n > 4 ? w->field[4] : NULL);
    s->path[0] = 0;
    if (!s->room_path || !s->room_path(s->room_user, s->sh.seed_key, s->path, sizeof s->path)) {
        s->path[0] = 0;
        ap_out_info(&s->sh.out, "no place for this seed's room file: unsent checks are kept only while the game runs");
    } else if (!ap_roomfile_load(s->path, &s->sh.room)) {
        memset(&s->sh.room, 0, sizeof s->sh.room);
    }
    s->active = 1;
    s->h_seed = AP_HASH_SEED(s->sh.seed_key);
    ap_watch_begin(&s->watch, s->sh.seed_key);
    ap_deliver_begin(&s->deliver, &s->sh);
    ap_owed_begin(&s->owed);
    ap_deathlink_init(&s->dl);
    s->next_state_ns = 0;
    s->state = -3;
    send_state(s, linked_state(s, gd));
    save_room(s);
}

static void acknowledge(ApSession *s, const char *ids) {
    if (!strcmp(ids, "0")) {
        ap_watch_goal_acked(&s->watch, &s->sh);
        return;
    }
    char text[AP_WIRE_LINE_MAX], *cursor = text, *item;
    snprintf(text, sizeof text, "%s", ids);
    while ((item = ap_csv_next(&cursor))) {
        const int64_t id = strtoll(item, NULL, 10);
        if (ap_roomfile_unsent_del(&s->sh.room, id)) s->sh.room_dirty = 1;
        ap_watch_ack(&s->watch, id);
    }
}

static void link_save(ApSession *s, const ApGameData *gd, const char *how);

/* seed_state, and I-79: a save that is a new game of this play (the slot gate's own judgement) waiting to be linked is linked
   as fresh at once, so its checks go to the room with no step of the player's; a loaded save still waits for his N */
static int linked_state(ApSession *s, const ApGameData *gd) {
    int state = seed_state(s, gd);
    if (state != 0) s->auto_tried = 0;
    else if (!s->auto_tried && s->bind && ap_slotgate_new_game(s->bind->slots)) {
        s->auto_tried = 1;   /* (once a play: a failed link is not retried every tick) */
        link_save(s, gd, "fresh");
        state = seed_state(s, gd);
    }
    return state;
}

static void link_save(ApSession *s, const ApGameData *gd, const char *how) {
    const int keep = !strcmp(how, "keep");
    const int state = seed_state(s, gd);
    if (state == 2) {
        ap_out_info(&s->sh.out, "N refused: %s", s->bind->why);
    } else if (state != 0) {
        ap_out_info(&s->sh.out, "N refused: this save is not waiting to be linked");
    } else if (!keep && strcmp(how, "fresh")) {
        ap_out_info(&s->sh.out, "N needs keep or fresh");
    } else {
        const int marked = keep ? ap_deliver_mark_got(&s->deliver, &s->sh.room, gd) : 0;   /* (Got first, then Seed) */
        s->fresh = !keep;   /* (a fresh link is a New Game: the checks the game gave at its start are due, once) */
        if (gd->set_bool(gd->self, s->h_seed, 1)) ap_out_info(&s->sh.out, "the save is linked (%d records marked as got). Save the game now to keep it linked", marked);
        else ap_out_info(&s->sh.out, "the save could not be linked: the game has no flag for this seed");
    }
}

void ap_session_line(ApSession *s, const ApGameData *gd, char *line, int64_t now) {
    ApWireLine w;
    if (!ap_wire_split(line, &w)) {
        ap_out_info(&s->sh.out, "a malformed line from the menu was dropped");
        return;
    }
    if (w.kind == 'S') {
        start(s, gd, &w);
        return;
    }
    if (!s->active) return;
    const char *a = w.n > 0 ? w.field[0] : "";
    switch (w.kind) {
    case 'L': if (w.n >= 1) ap_watch_add(&s->watch, &s->sh, strtoll(a, NULL, 10), w.n > 1 ? w.field[1] : "", w.n > 2 ? w.field[2] : ""); break;
    case 'F': if (s->fresh) s->fresh = 0, ap_watch_give(&s->watch, &s->sh, a); break;
    case 'E': ap_watch_start(&s->watch, &s->sh, now); break;
    case 'D': ap_deliver_add(&s->deliver, &s->sh, a, w.n > 1 && w.field[1][0] == '1'); break;
    case 'O': if (w.n >= 7) ap_owed_add(&s->owed, &s->sh, strtoll(a, NULL, 10), w.field[1], w.field[2], w.field[3], w.field[4][0] == '1', w.field[5], w.field[6]); break;
    case 'V': if (w.n >= 4) ap_owed_sent(&s->deliver, &s->sh, strtoll(a, NULL, 10), w.field[1], w.field[2][0] == '1', w.field[3]); break;
    case 'A': acknowledge(s, a); break;
    case 'R': send_state(s, linked_state(s, gd)); ap_watch_resend(&s->watch, &s->sh, now); break;
    case 'K':
        ap_out_info(&s->sh.out, "DeathLink: %s died: Link dies when he is free", a[0] ? a : "another player");
        ap_deathlink_kill(&s->dl, now);
        break;
    case 'P': ap_deliver_pause(&s->deliver, &s->sh, a[0] == '1'); break;
    case 'Z': case 'G': ap_deliver_skip(&s->deliver, &s->sh, a, w.kind == 'Z'); break;
    case 'N': link_save(s, gd, a); break;
    case 'X': ap_session_end(s); return;
    default: ap_out_info(&s->sh.out, "an unknown line '%c' from the menu was dropped", w.kind);
    }
    save_room(s);
}

void ap_session_tick(ApSession *s, const ApGameData *gd, int64_t now) {
    if (!s->active) return;
    if (now >= s->next_state_ns) {
        s->next_state_ns = now + AP_STATE_EVERY_NS;
        const int state = linked_state(s, gd);
        if (state != s->state) send_state(s, state);
    }
    if (s->state == 1) {   /* (only a linked save is read or written) */
        ap_watch_tick(&s->watch, &s->sh, gd, now);
        ap_owed_tick(&s->owed, &s->deliver, &s->sh, gd, now);   /* (before the Deliverer: it holds what must not be asked) */
        ap_deliver_tick(&s->deliver, &s->sh, gd, now);
        ap_deathlink_tick(&s->dl, &s->sh, gd, now);
    } else {
        ap_watch_forget(&s->watch);
        ap_owed_forget(&s->owed, &s->deliver, &s->sh);
    }
    save_room(s);
}
