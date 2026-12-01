/* Archipelia: the Deliverer (see ap_deliver.h) */
#include "ap_deliver.h"
#include <stdio.h>
#include <stdlib.h>
#include "ap_names.h"

void ap_deliver_init(ApDeliver *d) { memset(d, 0, sizeof *d); }

void ap_deliver_free(ApDeliver *d) {
    free(d->rec);
    memset(d, 0, sizeof *d);
}

void ap_deliver_begin(ApDeliver *d, ApShared *sh) {
    d->n = d->has_busy = 0;
    d->next_ns = 0;
    d->asked[0] = 0;
    d->h_pending = AP_HASH_PENDING;
    d->h_busy = AP_HASH_BUSY;
    ApRoomFile *r = &sh->room;
    if (!r->delivering[0]) return;
    /* the game closed with this record handed over and not got: a crash for it, as client.py counts GONE while asked */
    r->crashes++;
    if (r->crashes >= AP_CRASHES) {
        ap_roomfile_skipped_add(r, r->delivering);
        ap_out_info(&sh->out, "the game closed %d times while it was handing over record %s: skipped until unskipped", r->crashes, r->delivering);
        r->delivering[0] = 0;
        r->crashes = 0;
    }
    sh->room_dirty = 1;
}

static ApRec *find(ApDeliver *d, const char *key) {
    for (int i = 0; i < d->n; i++)
        if (!strcmp(d->rec[i].key, key)) return &d->rec[i];
    return NULL;
}

int ap_deliver_add(ApDeliver *d, const ApShared *sh, const char *key, int quiet) {
    if (!ap_key_ok(key) || find(d, key)) return 0;
    if (d->n == d->cap) {
        const int cap = d->cap ? d->cap * 2 : 256;
        ApRec *grown = (ApRec *)realloc(d->rec, (size_t)cap * sizeof *grown);
        if (!grown) return 0;
        d->rec = grown;
        d->cap = cap;
    }
    ApRec *r = &d->rec[d->n++];
    memset(r, 0, sizeof *r);
    memcpy(r->key, key, 13);
    r->quiet = quiet;
    r->skipped = ap_roomfile_skipped_has(&sh->room, key);
    r->h_recv = AP_HASH_RECV(key);
    r->h_got = AP_HASH_GOT(key);
    r->h_open = AP_HASH_OPEN(key);
    r->got = r->got_prev = -2;
    return 1;
}

void ap_deliver_pause(ApDeliver *d, ApShared *sh, int on) {
    (void)d;
    if (sh->room.paused != (on != 0)) sh->room.paused = on != 0, sh->room_dirty = 1;
}

void ap_deliver_skip(ApDeliver *d, ApShared *sh, const char *key, int on) {
    if (!ap_key_ok(key)) return;
    ApRec *r = find(d, key);
    if (r) r->skipped = on != 0;
    if (on ? ap_roomfile_skipped_add(&sh->room, key) : ap_roomfile_skipped_del(&sh->room, key)) sh->room_dirty = 1;
    if (on && !strcmp(d->asked, key)) d->asked[0] = 0;
    if (on && !strcmp(sh->room.delivering, key)) sh->room.delivering[0] = 0, sh->room.crashes = 0, sh->room_dirty = 1;
}

int ap_deliver_mark_got(ApDeliver *d, const ApGameData *gd) {
    int set = 0;
    for (int i = 0; i < d->n; i++) {
        ApRec *r = &d->rec[i];
        if (gd->get_bool(gd->self, r->h_got) == 0 && gd->set_bool(gd->self, r->h_got, 1)) set++;
    }
    return set;
}

/* the flags of this poll: Got per record, T for a Got that turned true, M for a record this mod has no flags for */
static void read_records(ApDeliver *d, ApShared *sh, const ApGameData *gd) {
    for (int i = 0; i < d->n; i++) {
        ApRec *r = &d->rec[i];
        r->got = gd->get_bool(gd->self, r->h_got);
        if (!r->missing && (r->got < 0 || gd->get_bool(gd->self, r->h_recv) < 0)) {
            r->missing = 1;
            ap_out_one(&sh->out, 'M', r->key);
        }
        if (r->got == 1) {
            if (r->got_prev == 0) ap_out_one(&sh->out, 'T', r->key);
            r->has_sent = r->tries = 0;   /* (an older save can ask for it again: its tries start over) */
            r->aside_until = 0;
        }
        r->got_prev = r->got;
    }
}

/* true while the game plays an item get; a Busy that stays on past CUT_OFF is cut: Got, Open, then Busy, so an item is
   offered twice at worst, never lost */
static int in_give(ApDeliver *d, ApShared *sh, const ApGameData *gd, int64_t now) {
    if (gd->get_bool(gd->self, d->h_busy) != 1) return d->has_busy = 0;
    if (!d->has_busy) d->has_busy = 1, d->busy_since = now;
    if (now - d->busy_since < AP_CUT_OFF_NS) return 1;
    d->has_busy = 0;
    for (int i = 0; i < d->n; i++) {
        ApRec *r = &d->rec[i];
        if (gd->get_bool(gd->self, r->h_open) != 1) continue;
        if (!gd->set_bool(gd->self, r->h_got, 0) || !gd->set_bool(gd->self, r->h_open, 0)) return 1;
        ap_out_one(&sh->out, 'B', r->key);
    }
    gd->set_bool(gd->self, d->h_busy, 0);
    return 1;
}

/* the record to ask for now, NULL none (client.py Deliverer.next) */
static ApRec *next_record(ApDeliver *d, const ApGameData *gd, int64_t now) {
    if (gd->get_bool(gd->self, d->h_pending) == 1) return NULL;
    for (int i = 0; i < d->n; i++) {   /* (stuck: Recv set and not taken by the game: nudged again after NUDGE) */
        ApRec *r = &d->rec[i];
        if (r->skipped || r->missing || r->got != 0 || gd->get_bool(gd->self, r->h_recv) != 1) continue;
        if (r->has_sent && now - r->sent_ns < AP_NUDGE_NS) return NULL;
        r->sent_ns = now;
        if (!r->has_sent) r->tries = 0;
        r->has_sent = 1;
        return r;
    }
    for (int i = 0; i < d->n; i++) {
        ApRec *r = &d->rec[i];
        if (r->skipped || r->missing || r->got != 0 || r->aside_until > now) continue;
        if (r->has_sent && now - r->sent_ns < AP_RETRY_NS) return NULL;
        if ((r->has_sent ? r->tries : 0) >= AP_TRIES) {
            r->aside_until = now + AP_ASIDE_NS;
            r->has_sent = 0;
            continue;
        }
        r->tries = r->has_sent ? r->tries + 1 : 1;
        r->has_sent = 1;
        r->sent_ns = now;
        return r;
    }
    return NULL;
}

/* Recv true on the record; no such flag: it goes up as M and is skipped */
static int hand_over(ApDeliver *d, ApShared *sh, const ApGameData *gd, ApRec *r) {
    if (gd->set_bool(gd->self, r->h_recv, 1)) return 1;
    r->missing = 1;
    ap_out_one(&sh->out, 'M', r->key);
    if (!strcmp(d->asked, r->key)) d->asked[0] = 0;
    return 0;
}

static void ask(ApDeliver *d, ApShared *sh, const ApGameData *gd, ApRec *k) {
    memcpy(d->asked, k->key, 13);
    if (strcmp(sh->room.delivering, k->key)) {   /* (written before the game is asked: a crash inside the get is known at the next start) */
        memcpy(sh->room.delivering, k->key, 13);
        sh->room.crashes = 0;
        sh->room_dirty = 1;
    }
    if (!hand_over(d, sh, gd, k)) return;
    if (k->quiet) {   /* the mod hands over every quiet item it is asked for at once, without a window */
        for (int i = 0; i < d->n; i++) {
            ApRec *o = &d->rec[i];
            if (o == k || !o->quiet || o->skipped || o->missing || o->got != 0) continue;
            if (gd->get_bool(gd->self, o->h_recv) != 1) hand_over(d, sh, gd, o);
        }
    }
    gd->set_bool(gd->self, d->h_pending, 1);
}

void ap_deliver_tick(ApDeliver *d, ApShared *sh, const ApGameData *gd, int64_t now) {
    if (now < d->next_ns) return;
    d->next_ns = now + AP_POLL_NS;
    read_records(d, sh, gd);
    if (in_give(d, sh, gd, now)) return;
    ApRec *asked = d->asked[0] ? find(d, d->asked) : NULL;
    if (asked && asked->got == 1) {
        d->asked[0] = 0;
        if (!strcmp(sh->room.delivering, asked->key)) sh->room.delivering[0] = 0, sh->room.crashes = 0, sh->room_dirty = 1;
    }
    for (int i = 0; i < d->n; i++) {
        ApRec *r = &d->rec[i];
        if ((sh->room.paused || r->skipped) && gd->get_bool(gd->self, r->h_recv) == 1) gd->set_bool(gd->self, r->h_recv, 0);
    }
    if (sh->room.paused) return;
    ApRec *k = next_record(d, gd, now);
    if (k) ask(d, sh, gd, k);
}
