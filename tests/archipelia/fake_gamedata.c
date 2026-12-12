/* Archipelia tests: the fake game (see fake_gamedata.h). It also carries oot_murmur3, as host/hos_main.c has it. */
#include "fake_gamedata.h"
#include <stdio.h>
#include <string.h>

uint32_t oot_murmur3(const char *text) {
    const size_t n = strlen(text);
    uint32_t h = 0;
    size_t i = 0;
    for (; i + 4 <= n; i += 4) {
        uint32_t k;
        memcpy(&k, text + i, 4);
        k *= 0xcc9e2d51u, k = k << 15 | k >> 17, k *= 0x1b873593u;
        h ^= k, h = h << 13 | h >> 19, h = h * 5 + 0xe6546b64u;
    }
    uint32_t k = 0;
    switch (n & 3) {
    case 3: k ^= (uint32_t)(uint8_t)text[i + 2] << 16;   /* fall through */
    case 2: k ^= (uint32_t)(uint8_t)text[i + 1] << 8;    /* fall through */
    case 1: k ^= (uint8_t)text[i], k *= 0xcc9e2d51u, k = k << 15 | k >> 17, k *= 0x1b873593u, h ^= k;
    }
    h ^= (uint32_t)n;
    h ^= h >> 16, h *= 0x85ebca6bu, h ^= h >> 13, h *= 0xc2b2ae35u, h ^= h >> 16;
    return h;
}

static FakeGame *me(void *self) { return (FakeGame *)self; }

static int find(const FakeGame *g, uint32_t hash) {
    for (int i = 0; i < g->n_flags; i++)
        if (g->flag[i].hash == hash) return i;
    return -1;
}

int fake_value(const FakeGame *g, uint32_t hash) {
    const int i = find(g, hash);
    return i < 0 ? -1 : g->flag[i].value;
}

void fake_flag(FakeGame *g, uint32_t hash, int value) {
    int i = find(g, hash);
    if (i < 0) i = g->n_flags++;
    g->flag[i].hash = hash;
    g->flag[i].value = value ? 1 : 0;
}

void fake_named(FakeGame *g, const char *prefix, const char *key, int value) {
    char name[160];
    snprintf(name, sizeof name, "%s%s", prefix, key);
    fake_flag(g, oot_murmur3(name), value);
}

int fake_named_value(const FakeGame *g, const char *prefix, const char *key) {
    char name[160];
    snprintf(name, sizeof name, "%s%s", prefix, key);
    return fake_value(g, oot_murmur3(name));
}

void fake_collect(FakeGame *g, uint64_t key) { g->collected_key[g->n_collected++] = key; }

int fake_log_index(const FakeGame *g, uint32_t hash, int value) {
    for (int i = 0; i < g->n_log; i++)
        if (g->log[i].hash == hash && g->log[i].value == value && !g->log[i].is_int) return i;
    return -1;
}

static int f_ready(void *self) { return me(self)->ready; }
static int f_get_bool(void *self, uint32_t hash) { return fake_value(me(self), hash); }

static int f_set_bool(void *self, uint32_t hash, int v) {
    FakeGame *g = me(self);
    const int i = find(g, hash);
    if (i < 0) return 0;
    if (g->n_log < FAKE_LOG) {
        g->log[g->n_log].hash = hash, g->log[g->n_log].value = v ? 1 : 0, g->log[g->n_log].is_int = 0;
        g->n_log++;
    }
    if (!g->hold_writes) g->flag[i].value = v ? 1 : 0;
    return 1;
}

static int64_t f_get_int(void *self, uint32_t hash) {
    const FakeGame *g = me(self);
    for (int i = 0; i < g->n_ints; i++)
        if (g->ints[i].hash == hash) return g->ints[i].value;
    return hash == AP_HASH_LIFE && g->has_life ? g->life : INT64_MIN;
}

void fake_int(FakeGame *g, const char *name, int64_t value) {
    const uint32_t hash = oot_murmur3(name);
    for (int i = 0; i < g->n_ints; i++)
        if (g->ints[i].hash == hash) { g->ints[i].value = value; return; }
    if (g->n_ints < 64) g->ints[g->n_ints].hash = hash, g->ints[g->n_ints++].value = value;
}

static int f_set_int(void *self, uint32_t hash, int32_t v) {
    FakeGame *g = me(self);
    if (hash != AP_HASH_LIFE || !g->has_life) return 0;
    if (g->n_log < FAKE_LOG) {
        g->log[g->n_log].hash = hash, g->log[g->n_log].value = v, g->log[g->n_log].is_int = 1;
        g->n_log++;
    }
    if (!g->hold_writes) g->life = v;
    return 1;
}

static int f_collected(void *self, uint64_t key) {
    const FakeGame *g = me(self);
    if (g->keys_unreadable) return -1;
    for (int i = 0; i < g->n_collected; i++)
        if (g->collected_key[i] == key) return 1;
    return 0;
}

static int f_event(void *self) { return me(self)->event_playing; }

static int f_kill_link(void *self) {
    FakeGame *g = me(self);
    if (g->no_link) return 0;
    g->kills++;
    return 1;
}

void fake_init(FakeGame *g, ApGameData *gd) {
    memset(g, 0, sizeof *g);
    gd->self = g;
    gd->ready = f_ready;
    gd->get_bool = f_get_bool;
    gd->set_bool = f_set_bool;
    gd->get_int = f_get_int;
    gd->set_int = f_set_int;
    gd->collected = f_collected;
    gd->event_playing = f_event;
    gd->kill_link = f_kill_link;
}
