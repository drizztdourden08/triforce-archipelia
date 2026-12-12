/* Archipelia: the Tracker's local watch (see ap_trkwatch.h) */
#include "ap_trkwatch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ap_csv.h"
#include "ap_names.h"
#include "ap_wire.h"

void ap_trkwatch_init(ApTrkWatch *t) {
    memset(t, 0, sizeof *t);
    ap_out_init(&t->out);
}

static void clear(ApTrkWatch *t) {
    for (int i = 0; i < t->n; i++) free(t->loc[i].w.flags), free(t->loc[i].w.keys);
    t->n = 0, t->running = 0, t->next_ns = 0;
}

void ap_trkwatch_free(ApTrkWatch *t) {
    clear(t);
    free(t->loc);
    ap_out_free(&t->out);
    memset(t, 0, sizeof *t);
}

/* `L`: as ap_watch_add reads its lists (flags by name or 0x<hash>, keys decimal u64) */
static void add(ApTrkWatch *t, int64_t id, const char *flags, const char *keys) {
    if (t->n == t->cap) {
        const int cap = t->cap ? t->cap * 2 : 256;
        ApTrkLoc *grown = (ApTrkLoc *)realloc(t->loc, (size_t)cap * sizeof *grown);
        if (!grown) return;
        t->loc = grown, t->cap = cap;
    }
    ApTrkLoc *l = &t->loc[t->n];
    memset(l, 0, sizeof *l);
    l->w.id = id;
    char text[AP_WIRE_LINE_MAX], *cursor, *item;
    snprintf(text, sizeof text, "%s", flags);
    for (cursor = text; (item = ap_csv_next(&cursor));) {
        uint32_t *grown = (uint32_t *)realloc(l->w.flags, (size_t)(l->w.n_flags + 1) * sizeof *grown);
        if (!grown) break;
        l->w.flags = grown;
        l->w.flags[l->w.n_flags++] = ap_hash_flag(item);
    }
    snprintf(text, sizeof text, "%s", keys);
    for (cursor = text; (item = ap_csv_next(&cursor));) {
        char *end;
        const unsigned long long key = strtoull(item, &end, 10);
        uint64_t *grown = *end ? NULL : (uint64_t *)realloc(l->w.keys, (size_t)(l->w.n_keys + 1) * sizeof *grown);
        if (!grown) continue;
        l->w.keys = grown;
        l->w.keys[l->w.n_keys++] = key;
    }
    t->n++;
}

void ap_trkwatch_line(ApTrkWatch *t, char *line) {
    ApWireLine w;
    if (!ap_wire_split(line, &w)) return;
    if (w.kind == 'B') {
        clear(t);
        ap_out_clear(&t->out);
    } else if (w.kind == 'L' && w.n >= 1) {
        char *end;
        const long long id = strtoll(w.field[0], &end, 10);
        if (!*end && id >= 0) add(t, id, w.n > 1 ? w.field[1] : "", w.n > 2 ? w.field[2] : "");
    } else if (w.kind == 'E') {
        t->running = 1, t->next_ns = 0;
    }
}

/* the indexes of one kind of change, in lines that fit */
static void send(ApTrkWatch *t, char kind, const int *ix, int n) {
    char text[AP_WIRE_LINE_MAX - 8];
    size_t at = 0;
    for (int i = 0; i < n; i++) {
        char one[24];
        snprintf(one, sizeof one, "%lld", (long long)t->loc[ix[i]].w.id);
        if (at && at + strlen(one) + 2 > sizeof text) ap_out_one(&t->out, kind, text), at = 0;
        at += (size_t)snprintf(text + at, sizeof text - at, "%s%s", at ? "," : "", one);
    }
    if (at) ap_out_one(&t->out, kind, text);
}

int ap_trkwatch_due(const ApTrkWatch *t, int64_t now) { return t->running && t->n && now >= t->next_ns; }

void ap_trkwatch_tick(ApTrkWatch *t, const ApGameData *gd, int loaded, int64_t now) {
    if (!ap_trkwatch_due(t, now)) return;
    t->next_ns = now + AP_TRKWATCH_EVERY_NS;
    if (!loaded || !gd->ready(gd->self)) {   /* (no save, or one loading: the next reads start afresh) */
        for (int i = 0; i < t->n; i++) t->loc[i].last = -1;
        return;
    }
    int *on = (int *)malloc((size_t)t->n * sizeof *on), *off = (int *)malloc((size_t)t->n * sizeof *off), n_on = 0, n_off = 0;
    for (int i = 0; i < t->n && on && off; i++) {
        ApTrkLoc *l = &t->loc[i];
        const int here = ap_watch_location_now(&l->w, gd);
        if (here == l->last && here != l->said) {   /* (the same twice in a row: a read during a load can hold two saves) */
            l->said = here;
            if (here) on[n_on++] = i;
            else off[n_off++] = i;
        }
        l->last = here;
    }
    if (on && off) send(t, 'C', on, n_on), send(t, 'U', off, n_off);
    free(on), free(off);
}

int ap_trkwatch_pop(ApTrkWatch *t) { return ap_out_pop(&t->out); }
