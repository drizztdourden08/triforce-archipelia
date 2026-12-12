/* Archipelia chest tool: actors in a map file (see ap_chest_byml.h): the chest's place, room and kind, and the chests near
   it. Read with bounds: anything short or odd is "not found". The node types are BYML's: 0xa0 string, 0xc0 array, 0xc1
   dictionary, 0xc2 string table, 0xd1 int, 0xd2 float, 0xd3 uint, 0xd4 int64, 0xd5 uint64, 0xd6 double (the 64-bit
   ones: the value word is where the 8 bytes are). */
#include "ap_chest_byml.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    const uint8_t *d;
    size_t n;
    int be;
    size_t keys, strs;   /* (the key and string tables) */
} Byml;

static uint32_t rd(const Byml *b, size_t o, int bytes) {
    if (o > b->n || b->n - o < (size_t)bytes) return 0;
    uint32_t v = 0;
    for (int i = 0; i < bytes; i++) v |= (uint32_t)b->d[o + (b->be ? bytes - 1 - i : i)] << (8 * i);
    return v;
}

static uint64_t rd64(const Byml *b, size_t o) {
    const uint64_t lo = rd(b, o, 4), hi = rd(b, o + 4, 4);
    return b->be ? lo << 32 | hi : hi << 32 | lo;
}

/* the table's entry i as a C string inside the file, NULL when it is not one */
static const char *table_text(const Byml *b, size_t table, uint32_t i) {
    if (!table || table >= b->n || b->d[table] != 0xc2 || i >= rd(b, table + 1, 3)) return NULL;
    const size_t at = table + rd(b, table + 4 + 4 * (size_t)i, 4);
    if (at >= b->n || !memchr(b->d + at, 0, b->n - at)) return NULL;
    return (const char *)b->d + at;
}

/* the value of key in the dictionary at off: its type, the value word's place at *word; 0 when it has none */
static int get(const Byml *b, size_t off, const char *key, size_t *word) {
    if (off >= b->n || b->d[off] != 0xc1) return 0;
    const uint32_t count = rd(b, off + 1, 3);
    for (uint32_t i = 0; i < count; i++) {
        const size_t e = off + 4 + 8 * (size_t)i;
        if (e + 8 > b->n) return 0;
        const char *name = table_text(b, b->keys, rd(b, e, 3));
        if (name && !strcmp(name, key)) {
            *word = e + 4;
            return b->d[e + 3];
        }
    }
    return 0;
}

static float number(const Byml *b, int type, size_t word, int *ok) {
    const uint32_t v = rd(b, word, 4);
    float f;
    double x;
    uint64_t w;
    switch (type) {
    case 0xd2: memcpy(&f, &v, 4); return f;
    case 0xd1: return (float)(int32_t)v;
    case 0xd3: return (float)v;
    case 0xd6: w = rd64(b, v), memcpy(&x, &w, 8); return (float)x;
    default: *ok = 0; return 0;
    }
}

/* key's three numbers (an array) into out: 1, or 0 when it is missing or not three numbers */
static int vec3(const Byml *b, size_t actor, const char *key, float out[3]) {
    size_t w;
    if (get(b, actor, key, &w) != 0xc0) return 0;
    const size_t list = rd(b, w, 4);
    if (list >= b->n || b->d[list] != 0xc0) return 0;
    const uint32_t count = rd(b, list + 1, 3);
    const size_t types = list + 4, values = types + ((count + 3u) & ~3u);
    if (count < 3 || types + 3 > b->n) return 0;
    int ok = 1;
    for (int i = 0; i < 3; i++) out[i] = number(b, b->d[types + i], values + 4 * (size_t)i, &ok);
    return ok;
}

static int hash_of(const Byml *b, size_t actor, uint64_t *hash) {
    size_t w;
    const int t = get(b, actor, "Hash", &w);
    if (t == 0xd4 || t == 0xd5) return *hash = rd64(b, rd(b, w, 4)), 1;
    if (t == 0xd3) return *hash = rd(b, w, 4), 1;
    return 0;
}

/* the actor at off read into out: 0 when it is not a dictionary with a Translate */
static int read_actor(const Byml *b, size_t off, ApChestActor *out) {
    size_t w;
    if (off >= b->n || b->d[off] != 0xc1 || !hash_of(b, off, &out->hash) || !vec3(b, off, "Translate", out->translate))
        return 0;
    if (!vec3(b, off, "Rotate", out->rotate)) out->rotate[0] = out->rotate[1] = out->rotate[2] = 0;
    out->room = -1;
    if (get(b, off, "Dynamic", &w) == 0xc1) {
        const size_t dyn = rd(b, w, 4);
        const int t = get(b, dyn, "DefaultDungeonRoomIndex", &w);
        if (t == 0xd1 || t == 0xd3) out->room = (int)rd(b, w, 4);
    }
    const char *name = get(b, off, "Gyaml", &w) == 0xa0 ? table_text(b, b->strs, rd(b, w, 4)) : NULL;
    snprintf(out->gyaml, sizeof out->gyaml, "%s", name ? name : "?");
    return 1;
}

/* the file opened and its Actors list found: its count, the types' and the values' places; 0 when it is not a map file */
static int actors(Byml *b, const uint8_t *d, size_t n, uint32_t *count, size_t *types, size_t *values) {
    if (n < 16 || !((d[0] == 'Y' && d[1] == 'B') || (d[0] == 'B' && d[1] == 'Y'))) return 0;
    *b = (Byml){d, n, d[0] == 'B', 0, 0};
    b->keys = rd(b, 4, 4), b->strs = rd(b, 8, 4);
    size_t word;
    if (get(b, rd(b, 12, 4), "Actors", &word) != 0xc0) return 0;
    const size_t list = rd(b, word, 4);
    if (list >= n || d[list] != 0xc0) return 0;
    *count = rd(b, list + 1, 3);
    *types = list + 4, *values = *types + ((*count + 3u) & ~3u);
    return 1;
}

int ap_chest_byml_place(const uint8_t *d, size_t n, uint64_t hash, ApChestActor *out) {
    Byml b;
    uint32_t count;
    size_t types, values;
    if (!actors(&b, d, n, &count, &types, &values)) return -1;
    for (uint32_t i = 0; i < count && types + i < n; i++) {
        uint64_t h;
        const size_t off = rd(&b, values + 4 * (size_t)i, 4);
        if (d[types + i] != 0xc1 || !hash_of(&b, off, &h) || h != hash) continue;
        return read_actor(&b, off, out);   /* (an actor with no place is not one to stand at) */
    }
    return 0;
}

int ap_chest_byml_chests(const uint8_t *d, size_t n, uint64_t skip, const float centre[3], float radius, ApChestActor *out,
                         int cap) {
    Byml b;
    uint32_t count;
    size_t types, values;
    if (!actors(&b, d, n, &count, &types, &values)) return -1;
    int got = 0;
    for (uint32_t i = 0; i < count && types + i < n && got < cap; i++) {
        ApChestActor a;
        if (d[types + i] != 0xc1 || !read_actor(&b, rd(&b, values + 4 * (size_t)i, 4), &a)) continue;
        const float dx = a.translate[0] - centre[0], dy = a.translate[1] - centre[1], dz = a.translate[2] - centre[2];
        if (a.hash != skip && !strncmp(a.gyaml, "Obj_TBox", 8) && dx * dx + dz * dz <= radius * radius && dy * dy <= 4.0f)
            out[got++] = a;
    }
    return got;
}

int ap_chest_byml_dynamic(const uint8_t *d, size_t n, uint64_t hash, const char *key, size_t *dyn, size_t *word) {
    Byml b;
    uint32_t count;
    size_t types, values;
    if (!actors(&b, d, n, &count, &types, &values)) return -1;
    for (uint32_t i = 0; i < count && types + i < n; i++) {
        uint64_t h;
        size_t w;
        const size_t off = rd(&b, values + 4 * (size_t)i, 4);
        if (d[types + i] != 0xc1 || !hash_of(&b, off, &h) || h != hash) continue;
        if (get(&b, off, "Dynamic", &w) != 0xc1) return 0;
        *dyn = rd(&b, w, 4);
        return get(&b, *dyn, key, word);
    }
    return 0;
}
