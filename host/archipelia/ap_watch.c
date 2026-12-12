/* Archipelia: the location watch (see ap_watch.h) */
#include "ap_watch.h"
#include <stdio.h>
#include <stdlib.h>
#include "ap_csv.h"
#include "ap_names.h"

void ap_watch_init(ApWatch *w) { memset(w, 0, sizeof *w); }

static void clear(ApWatch *w) {
    for (int i = 0; i < w->n; i++) free(w->loc[i].flags), free(w->loc[i].keys);
    w->n = 0;
}

void ap_watch_free(ApWatch *w) {
    clear(w);
    free(w->loc);
    memset(w, 0, sizeof *w);
}

void ap_watch_begin(ApWatch *w, const char *seed_key) {
    clear(w);
    w->running = w->goal_seen = w->goal_done = 0;
    w->next_ns = w->goal_sent_ns = 0;
    w->goal_hash = AP_HASH_GOAL(seed_key);
}

int ap_watch_add(ApWatch *w, const ApShared *sh, int64_t id, const char *flags, const char *keys) {
    if (w->n == w->cap) {
        const int cap = w->cap ? w->cap * 2 : 64;
        ApWatchLoc *grown = (ApWatchLoc *)realloc(w->loc, (size_t)cap * sizeof *grown);
        if (!grown) return 0;
        w->loc = grown;
        w->cap = cap;
    }
    ApWatchLoc *l = &w->loc[w->n];
    memset(l, 0, sizeof *l);
    l->id = id;
    char text[AP_WIRE_LINE_MAX];
    char *cursor, *item;
    snprintf(text, sizeof text, "%s", flags);
    cursor = text;
    while ((item = ap_csv_next(&cursor))) {
        uint32_t *grown = (uint32_t *)realloc(l->flags, (size_t)(l->n_flags + 1) * sizeof *grown);
        if (!grown) break;
        l->flags = grown;
        l->flags[l->n_flags++] = ap_hash_flag(item);
    }
    snprintf(text, sizeof text, "%s", keys);
    cursor = text;
    while ((item = ap_csv_next(&cursor))) {
        char *end;
        const unsigned long long key = strtoull(item, &end, 10);
        uint64_t *grown = *end ? NULL : (uint64_t *)realloc(l->keys, (size_t)(l->n_keys + 1) * sizeof *grown);
        if (!grown) continue;
        l->keys = grown;
        l->keys[l->n_keys++] = key;
    }
    l->found = ap_roomfile_unsent_has(&sh->room, id);   /* (found before the game was closed, not sent yet) */
    w->n++;
    return 1;
}

static void send_found(ApShared *sh, int64_t id) {
    char text[24];
    snprintf(text, sizeof text, "%lld", (long long)id);
    ap_out_one(&sh->out, 'C', text);
}

static void send_goal(ApWatch *w, ApShared *sh, int64_t now) {
    ap_out_line(&sh->out, 'W', 0, NULL);
    w->goal_sent_ns = now;
}

void ap_watch_give(ApWatch *w, ApShared *sh, const char *ids) {
    char text[AP_WIRE_LINE_MAX], *cursor = text, *item;
    snprintf(text, sizeof text, "%s", ids);
    while ((item = ap_csv_next(&cursor))) {
        char *end;
        const long long id = strtoll(item, &end, 10);
        if (*end || id <= 0 || ap_roomfile_unsent_has(&sh->room, id)) continue;
        for (int i = 0; i < w->n; i++)
            if (w->loc[i].id == id) w->loc[i].found = 1;
        if (ap_roomfile_unsent_add(&sh->room, id)) sh->room_dirty = 1;
        send_found(sh, id);
    }
}

void ap_watch_start(ApWatch *w, ApShared *sh, int64_t now) {
    w->running = 1;
    w->next_ns = 0;
    /* Archipelia: the watch starts with a linked save loaded, and only the locations the room lacks are watched: a flag already
       set counts at the first read (a check made while not connected is sent), not only one seen going from clear to set */
    for (int i = 0; i < w->n; i++) w->loc[i].seen = 1;
    ap_watch_resend(w, sh, now);
}

void ap_watch_resend(ApWatch *w, ApShared *sh, int64_t now) {
    for (int i = 0; i < sh->room.n_unsent; i++) send_found(sh, sh->room.unsent[i]);
    if (sh->room.goal_due) send_goal(w, sh, now);
}

void ap_watch_ack(ApWatch *w, int64_t id) {
    for (int i = 0; i < w->n; i++)
        if (w->loc[i].id == id) w->loc[i].acked = 1;
}

void ap_watch_goal_acked(ApWatch *w, ApShared *sh) {
    w->goal_done = 1;
    if (sh->room.goal_due) sh->room.goal_due = 0, sh->room_dirty = 1;
}

void ap_watch_forget(ApWatch *w) {
    for (int i = 0; i < w->n; i++) w->loc[i].seen = 0;
    w->goal_seen = 0;
}

int ap_watch_location_now(const ApWatchLoc *l, const ApGameData *gd) {
    for (int i = 0; i < l->n_flags; i++) {
        const int on = gd->get_bool(gd->self, l->flags[i]);
        if (on == 1) return 1;
        if (on < 0 && gd->get_int(gd->self, l->flags[i]) > 0) return 1;   /* (a count in the Int table, like Shop_SoldNum.*: bought once or more) */
    }
    for (int i = 0; i < l->n_keys; i++)
        if (gd->collected(gd->self, l->keys[i]) == 1) return 1;
    return 0;
}

void ap_watch_tick(ApWatch *w, ApShared *sh, const ApGameData *gd, int64_t now) {
    if (!w->running || now < w->next_ns) return;
    w->next_ns = now + AP_WATCH_EVERY_NS;
    for (int i = 0; i < w->n; i++) {
        ApWatchLoc *l = &w->loc[i];
        if (l->found || l->acked) continue;
        const int here = ap_watch_location_now(l, gd);
        if (here && l->seen) {   /* (a check cannot be taken back, and a read during a save load can hold two saves) */
            l->found = 1;
            if (ap_roomfile_unsent_add(&sh->room, l->id)) sh->room_dirty = 1;
            send_found(sh, l->id);
        }
        l->seen = here;
    }
    const int goal = gd->get_bool(gd->self, w->goal_hash) == 1;
    if (goal && w->goal_seen && !w->goal_done && !sh->room.goal_due) {
        sh->room.goal_due = sh->room_dirty = 1;
        send_goal(w, sh, now);
    } else if (sh->room.goal_due && now - w->goal_sent_ns >= AP_GOAL_CONFIRM_NS) {
        send_goal(w, sh, now);
    }
    w->goal_seen = goal;
}
