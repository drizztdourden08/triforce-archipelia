/* Archipelia: a pushed object's speed curve (see ap_push_curve.h). BYML, little-endian: 0xc1 dictionary, 0xc0 array, 0xc2
   string table, 0xd2 float. Read with bounds; nothing is changed before all of it was checked. */
#include "ap_push_curve.h"
#include <stdio.h>
#include <string.h>

static uint32_t rd(const uint8_t *d, size_t n, size_t o, int bytes) {
    uint32_t v = 0;
    if (o > n || n - o < (size_t)bytes) return 0;
    for (int i = 0; i < bytes; i++) v |= (uint32_t)d[o + (size_t)i] << (8 * i);
    return v;
}

/* the value of key in the dictionary at off: the place of its word, 0 when it is not there or not of that type */
static size_t value(const uint8_t *d, size_t n, size_t off, const char *key, int type) {
    const size_t keys = rd(d, n, 4, 4);
    if (off >= n || d[off] != 0xc1 || keys >= n || d[keys] != 0xc2) return 0;
    const uint32_t entries = rd(d, n, off + 1, 3), names = rd(d, n, keys + 1, 3);
    for (uint32_t i = 0; i < entries; i++) {
        const size_t e = off + 4 + 8 * (size_t)i;
        const uint32_t k = rd(d, n, e, 3);
        if (n < 8 || e > n - 8) return 0;
        const size_t at = k < names ? keys + rd(d, n, keys + 4 + 4 * (size_t)k, 4) : n;
        if (at < n && memchr(d + at, 0, n - at) && !strcmp((const char *)d + at, key)) return d[e + 3] == type ? e + 4 : 0;
    }
    return 0;
}

static float get(const uint8_t *d, size_t o) {
    float f;
    memcpy(&f, d + o, 4);
    return f;
}

static void scale(uint8_t *d, size_t o, float by) {
    const float f = get(d, o) * by;
    memcpy(d + o, &f, 4);
}

int ap_push_curve(uint8_t *d, size_t n, float frames, char *why, size_t cap) {
    if (n < 16 || memcmp(d, "YB", 2)) return snprintf(why, cap, "not a param file"), -1;
    const size_t speed = value(d, n, rd(d, n, 12, 4), "MoveSpeed", 0xc1);
    const size_t curve = speed ? rd(d, n, speed, 4) : 0, max_x = curve ? value(d, n, curve, "MaxX", 0xd2) : 0;
    const size_t data = curve ? value(d, n, curve, "Data", 0xc0) : 0, list = data ? rd(d, n, data, 4) : n;
    if (!max_x || list >= n || d[list] != 0xc0) return snprintf(why, cap, "it has no speed curve"), -1;
    const uint32_t count = rd(d, n, list + 1, 3);
    const size_t types = list + 4, values = types + ((count + 3u) & ~3u);
    if (count < 8 || count % 4 || values > n || (n - values) / 4 < count) return snprintf(why, cap, "its speed curve has no whole knots"), -1;
    for (uint32_t i = 0; i < count; i++)
        if (d[types + i] != 0xd2) return snprintf(why, cap, "its speed curve holds something other than floats"), -1;
    if (get(d, max_x) == frames / 2) return 0;
    if (get(d, max_x) != frames) return snprintf(why, cap, "its step takes %g frames, not %g", (double)get(d, max_x), (double)frames), -1;
    for (uint32_t i = 0; i < count; i++)
        if (i % 4 != 1) scale(d, values + 4 * (size_t)i, i % 4 ? 2.0f : 0.5f);
    scale(d, max_x, 0.5f);
    return 1;
}
