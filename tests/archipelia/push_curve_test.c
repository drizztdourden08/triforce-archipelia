/* Archipelia: a pushed statue's speed curve made twice as fast (ap_push_curve.h), in a small made-up param file (no game
   data). Prints "push curve ok" when every check held. */
#include <stdio.h>
#include <string.h>
#include "ap_push_curve.h"

static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

static uint8_t buf[512];
static size_t len, data_at, max_at;

static void u8(unsigned v) { buf[len++] = (uint8_t)v; }
static void u24(uint32_t v) { u8(v & 255), u8((v >> 8) & 255), u8((v >> 16) & 255); }
static void u32(uint32_t v) { u24(v), u8(v >> 24); }
static void f32(float f) { memcpy(buf + len, &f, 4), len += 4; }
static float at(size_t o) { float f; memcpy(&f, buf + o, 4); return f; }

/* {"MoveSpeed": {"Data": [knots, n floats], "MaxX": frames}}, the keys in a table as the format has them */
static void build(const float *knots, uint32_t n, float frames) {
    static const char *const keys[3] = {"Data", "MaxX", "MoveSpeed"};
    len = 0;
    memset(buf, 0, sizeof buf);
    u8('Y'), u8('B'), u8(7), u8(0), u32(16), u32(0), u32(0);
    u8(0xc2), u24(3);
    uint32_t off = 4 + 4 * 4;
    for (int i = 0; i < 3; i++) u32(off), off += (uint32_t)strlen(keys[i]) + 1;
    u32(off);
    for (int i = 0; i < 3; i++) memcpy(buf + len, keys[i], strlen(keys[i]) + 1), len += strlen(keys[i]) + 1;
    len = (len + 3) & ~(size_t)3;
    const uint32_t root = (uint32_t)len;
    memcpy(buf + 12, &root, 4);
    u8(0xc1), u24(1), u24(2), u8(0xc1), u32(root + 12);
    u8(0xc1), u24(2), u24(0), u8(0xc0), u32(root + 12 + 20), u24(1), u8(0xd2), max_at = len, f32(frames);
    u8(0xc0), u24(n);
    for (uint32_t i = 0; i < ((n + 3) & ~3u); i++) u8(i < n ? 0xd2 : 0);
    data_at = len;
    for (uint32_t i = 0; i < n; i++) f32(knots[i]);
}

int main(void) {
    static const float KNOTS[12] = {0, 0, 0, 0, 20, 0.25f, 0.03125f, 0.0625f, 60, 1, 0, 0};
    static const float FAST[12] = {0, 0, 0, 0, 10, 0.25f, 0.0625f, 0.125f, 30, 1, 0, 0};
    uint8_t before[sizeof buf];
    char why[120];
    build(KNOTS, 12, 60);
    const size_t size = len;
    CHECK(ap_push_curve(buf, size, 60, why, sizeof why) == 1 && at(max_at) == 30);
    for (int i = 0; i < 12; i++) CHECK(at(data_at + 4 * (size_t)i) == FAST[i]);   /* half the frames, the same step, twice the slopes */
    memcpy(before, buf, sizeof buf);
    CHECK(ap_push_curve(buf, size, 60, why, sizeof why) == 0 && !memcmp(before, buf, sizeof buf));   /* (fast already) */
    CHECK(ap_push_curve(buf, size, 130, why, sizeof why) == -1 && strstr(why, "30 frames") && !memcmp(before, buf, sizeof buf));
    build(KNOTS, 11, 60);
    memcpy(before, buf, sizeof buf);
    CHECK(ap_push_curve(buf, len, 60, why, sizeof why) == -1 && !memcmp(before, buf, sizeof buf));   /* (not whole knots) */
    build(KNOTS, 12, 60);
    buf[data_at - 1] = 0xd1;
    CHECK(ap_push_curve(buf, size, 60, why, sizeof why) == -1 && at(max_at) == 60);                  /* (not all floats) */
    for (size_t cut = 0; cut < size; cut++) {                                                        /* (a short file is refused whole) */
        build(KNOTS, 12, 60);
        memcpy(before, buf, sizeof buf);
        CHECK(ap_push_curve(buf, cut, 60, why, sizeof why) == -1 && !memcmp(before, buf, sizeof buf));
    }
    if (!failed) printf("push curve ok\n");
    return failed != 0;
}
