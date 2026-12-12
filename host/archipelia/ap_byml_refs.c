/* Archipelia: references to BYML containers (see ap_byml_refs.h). Array 0xc0 and dictionary 0xc1 nodes: a 3-byte count
   after the type byte; an array has its types, padded to 4, then a word per value; a dictionary has 8 bytes an entry (key
   3, type 1, value 4). Only types 0xc0 and 0xc1 point at containers. */
#include "ap_byml_refs.h"
#include <stdlib.h>

typedef struct {
    const uint8_t *d;
    size_t n;
    int be, k, *counts;
    const uint32_t *offs;
    uint8_t *seen;   /* a bit for each byte offset: the containers walked */
} Walk;

static uint32_t rd(const Walk *w, size_t o, int bytes) {
    if (o > w->n || w->n - o < (size_t)bytes) return 0;
    uint32_t v = 0;
    for (int i = 0; i < bytes; i++) v |= (uint32_t)w->d[o + (size_t)(w->be ? bytes - 1 - i : i)] << (8 * i);
    return v;
}

static int walk(Walk *w, size_t off, int depth) {
    for (int i = 0; i < w->k; i++) w->counts[i] += w->offs[i] == off;
    if (off + 4 > w->n || depth > 48) return 0;
    if (w->seen[off >> 3] >> (off & 7) & 1) return 1;
    w->seen[off >> 3] |= (uint8_t)(1u << (off & 7));
    const int type = w->d[off];
    const uint32_t count = rd(w, off + 1, 3);
    if (type == 0xc0) {
        const size_t types = off + 4, values = types + ((count + 3u) & ~3u);
        if (values + 4 * (size_t)count > w->n) return 0;
        for (uint32_t i = 0; i < count; i++) {
            const int t = w->d[types + i];
            if ((t == 0xc0 || t == 0xc1) && !walk(w, rd(w, values + 4 * (size_t)i, 4), depth + 1)) return 0;
        }
    } else if (type == 0xc1) {
        if (off + 4 + 8 * (size_t)count > w->n) return 0;
        for (uint32_t i = 0; i < count; i++) {
            const size_t e = off + 4 + 8 * (size_t)i;
            const int t = w->d[e + 3];
            if ((t == 0xc0 || t == 0xc1) && !walk(w, rd(w, e + 4, 4), depth + 1)) return 0;
        }
    }
    return 1;
}

int ap_byml_refs(const uint8_t *d, size_t n, const uint32_t *offs, int k, int *counts) {
    if (n < 16 || !((d[0] == 'Y' && d[1] == 'B') || (d[0] == 'B' && d[1] == 'Y'))) return 0;
    Walk w = {d, n, d[0] == 'B', k, counts, offs, calloc(n / 8 + 1, 1)};
    if (!w.seen) return 0;
    for (int i = 0; i < k; i++) counts[i] = 0;
    const int ok = walk(&w, rd(&w, 12, 4), 0);
    free(w.seen);
    return ok;
}
