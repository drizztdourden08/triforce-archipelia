/* Archipelia: own items of checks done in the room (see ap_owed.h) */
#include "ap_owed.h"
#include <stdio.h>
#include <stdlib.h>
#include "ap_csv.h"
#include "ap_names.h"

void ap_owed_init(ApOwed *o) { memset(o, 0, sizeof *o); }

void ap_owed_free(ApOwed *o) {
    ap_watch_free(&o->locs);
    free(o->item);
    memset(o, 0, sizeof *o);
}

void ap_owed_begin(ApOwed *o) {
    ap_watch_begin(&o->locs, "000000000000");
    o->next_ns = 0;
}

static void parse(ApOwedItem *it, const char *cands) {
    char text[AP_WIRE_LINE_MAX], *cursor = text, *key;
    snprintf(text, sizeof text, "%s", cands);
    while (it->n_cand < AP_OWED_CANDS && (key = ap_csv_next(&cursor)))
        if (ap_key_ok(key)) memcpy(it->cand[it->n_cand++], key, 13);
}

/* the record of id: the one it has, else the first candidate no other id has taken; NULL none is free */
static const char *assign(ApShared *sh, const ApOwedItem *it, int64_t id) {
    const char *have = ap_roomfile_owed_key(&sh->room, id);
    if (have) return have;
    for (int i = 0; i < it->n_cand; i++) {
        if (ap_roomfile_owed_taken(&sh->room, it->cand[i])) continue;
        if (!ap_roomfile_owed_add(&sh->room, id, it->cand[i])) return NULL;
        sh->room_dirty = 1;
        return ap_roomfile_owed_key(&sh->room, id);
    }
    return NULL;
}

void ap_owed_sent(ApDeliver *d, ApShared *sh, int64_t id, const char *cands, int quiet, const char *name) {
    ApOwedItem it;
    memset(&it, 0, sizeof it);
    parse(&it, cands);
    const char *key = assign(sh, &it, id);
    if (key) ap_deliver_add(d, sh, key, quiet);
    else ap_out_info(&sh->out, "no spare record is left for %s, sent by the server: it cannot be delivered", name);
}

void ap_owed_add(ApOwed *o, const ApShared *sh, int64_t id, const char *flags, const char *keys, const char *cands, int quiet,
                 const char *mark, const char *name) {
    for (int i = 0; i < o->locs.n; i++)
        if (o->locs.loc[i].id == id) return;
    if (o->locs.n == o->cap) {
        const int cap = o->cap ? o->cap * 2 : 16;
        ApOwedItem *grown = (ApOwedItem *)realloc(o->item, (size_t)cap * sizeof *grown);
        if (!grown) return;
        o->item = grown;
        o->cap = cap;
    }
    ApOwedItem *it = &o->item[o->locs.n];
    memset(it, 0, sizeof *it);
    it->quiet = quiet;
    it->mark = mark[0] ? ap_hash_flag(mark) : 0;
    snprintf(it->name, sizeof it->name, "%s", name);
    parse(it, cands);
    ap_watch_add(&o->locs, sh, id, flags, keys);
}

void ap_owed_forget(ApOwed *o, ApDeliver *d, ApShared *sh) {
    for (int i = 0; i < o->locs.n; i++) {
        const char *key = ap_roomfile_owed_key(&sh->room, o->locs.loc[i].id);
        if (key) ap_deliver_hold(d, sh, key, 1);
        o->item[i].clear_reads = o->item[i].got_reads = 0;
    }
    o->next_ns = 0;
}

static void tell(ApShared *sh, ApOwedItem *it, int64_t id, const char *what) {
    if (!it->told++) ap_out_info(&sh->out, "%s (location %lld) was checked in the room, not in this save: %s", it->name, (long long)id, what);
}

void ap_owed_tick(ApOwed *o, ApDeliver *d, ApShared *sh, const ApGameData *gd, int64_t now) {
    if (now < o->next_ns) return;
    o->next_ns = now + AP_WATCH_EVERY_NS;
    for (int i = 0; i < o->locs.n; i++) {
        const ApWatchLoc *l = &o->locs.loc[i];
        ApOwedItem *it = &o->item[i];
        const char *key = ap_roomfile_owed_key(&sh->room, l->id);
        if (key && gd->get_bool(gd->self, AP_HASH_GOT(key)) == 1) {
            it->clear_reads = 0;
            /* given: the location is marked done. Not while the get plays: a cut-off get clears Got again (ap_deliver_busy.c) */
            if (++it->got_reads < 2 || gd->get_bool(gd->self, d->h_busy) == 1) continue;
            if (it->mark && gd->get_bool(gd->self, it->mark) == 0) gd->set_bool(gd->self, it->mark, 1);
            continue;
        }
        it->got_reads = 0;
        if (ap_watch_location_now(l, gd)) {   /* the save did this check: the game gave the item itself */
            it->clear_reads = 0;
            if (key) ap_deliver_hold(d, sh, key, 1);
            continue;
        }
        if (++it->clear_reads < 2) continue;   /* (a read during a save load can hold two saves) */
        if (!key) key = assign(sh, it, l->id);
        if (!key) { tell(sh, it, l->id, "no spare record is left for it, so do the check in this save to get it"); continue; }
        if (!it->mark || gd->get_bool(gd->self, it->mark) < 0) tell(sh, it, l->id, "it is given now, and the check gives it again");
        ap_deliver_add(d, sh, key, it->quiet);
        ap_deliver_hold(d, sh, key, 0);
    }
}
