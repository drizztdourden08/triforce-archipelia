/* Archipelia chest tool: a chest's place, room and kind and the chests near it in a map file (host/archipelia/
   ap_chest_byml.h), on a small BYML built here (no game data). Prints "chest byml ok" when every check held. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "ap_chest_byml.h"

static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)
#define NEAR(a, b) (fabsf((a) - (b)) < 0.001f)

enum { K_ACTORS, K_DYNAMIC, K_ROOM, K_GYAML, K_HASH, K_ROTATE, K_TRANSLATE };   /* (the key table's order) */
enum { S_TBOX, S_ROCK };

static uint8_t buf[4096];
static size_t len;

static void u8(unsigned v) { buf[len++] = (uint8_t)v; }
static void u24(uint32_t v) { u8(v & 255), u8((v >> 8) & 255), u8((v >> 16) & 255); }
static void u32(uint32_t v) { u24(v), u8(v >> 24); }
static void at32(size_t o, uint32_t v) { for (int i = 0; i < 4; i++) buf[o + (size_t)i] = (uint8_t)(v >> (8 * i)); }
static uint32_t start(void) { while (len & 3) u8(0); return (uint32_t)len; }

static uint32_t table(const char *const *s, int n) {
    const uint32_t at = start();
    uint32_t off = 4 + 4 * (uint32_t)(n + 1);
    u8(0xc2), u24((uint32_t)n);
    for (int i = 0; i < n; i++) u32(off), off += (uint32_t)strlen(s[i]) + 1;
    u32(off);
    for (int i = 0; i < n; i++) memcpy(buf + len, s[i], strlen(s[i]) + 1), len += strlen(s[i]) + 1;
    return at;
}

static uint32_t floats(float x, float y, float z) {
    const float v[3] = {x, y, z};
    const uint32_t at = start();
    u8(0xc0), u24(3), u8(0xd2), u8(0xd2), u8(0xd2), u8(0);
    for (int i = 0; i < 3; i++) { uint32_t w; memcpy(&w, &v[i], 4); u32(w); }
    return at;
}

/* a dictionary of n (key, type, value) entries */
static uint32_t dict(const uint32_t e[][3], int n) {
    const uint32_t at = start();
    u8(0xc1), u24((uint32_t)n);
    for (int i = 0; i < n; i++) u24(e[i][0]), u8(e[i][1]), u32(e[i][2]);
    return at;
}

static uint32_t actor(uint64_t hash, int gyaml, float x, float y, float z, float turn, int room) {
    const uint32_t h = start();
    u32((uint32_t)hash), u32((uint32_t)(hash >> 32));
    const uint32_t tr = floats(x, y, z), rot = turn != 0 ? floats(0, turn, 0) : 0;
    const uint32_t dyn = room >= 0 ? dict((const uint32_t[][3]){{K_ROOM, 0xd1, (uint32_t)room}}, 1) : 0;
    uint32_t e[5][3] = {{K_HASH, 0xd5, h}, {K_GYAML, 0xa0, (uint32_t)gyaml}, {K_TRANSLATE, 0xc0, tr}};
    int n = 3;
    if (rot) e[n][0] = K_ROTATE, e[n][1] = 0xc0, e[n++][2] = rot;
    if (dyn) e[n][0] = K_DYNAMIC, e[n][1] = 0xc1, e[n++][2] = dyn;
    return dict((const uint32_t(*)[3])e, n);
}

/* chest A with a turn and a room; chest B 1 m off; a rock between them; chest C 9 m off; chest D 3 m above A */
static void build(void) {
    static const char *const keys[] = {"Actors", "Dynamic", "DefaultDungeonRoomIndex", "Gyaml", "Hash", "Rotate", "Translate"};
    static const char *const strs[] = {"Obj_TBox_A_01", "LiftRock_B_01"};
    len = 16;
    buf[0] = 'Y', buf[1] = 'B', buf[2] = 7, buf[3] = 0;
    at32(4, table(keys, 7)), at32(8, table(strs, 2));
    uint32_t a[5] = {actor(0x1111222233334444ULL, S_TBOX, 1, 2, 3, 1.5f, 4), actor(5, S_TBOX, 2, 2, 3, 0, -1),
                     actor(6, S_ROCK, 1.5f, 2, 3, 0, -1), actor(7, S_TBOX, 10, 2, 3, 0, -1), actor(8, S_TBOX, 1, 5, 3, 0, -1)};
    const uint32_t list = start();
    u8(0xc0), u24(5);
    for (int i = 0; i < 5; i++) u8(0xc1);
    while (len & 3) u8(0);
    for (int i = 0; i < 5; i++) u32(a[i]);
    at32(12, dict((const uint32_t[][3]){{K_ACTORS, 0xc0, list}}, 1));
}

int main(void) {
    ApChestActor c, near[4];
    build();
    CHECK(ap_chest_byml_place(buf, len, 0x1111222233334444ULL, &c) == 1);
    CHECK(NEAR(c.translate[0], 1) && NEAR(c.translate[1], 2) && NEAR(c.translate[2], 3) && NEAR(c.rotate[1], 1.5f));
    CHECK(c.room == 4 && !strcmp(c.gyaml, "Obj_TBox_A_01"));
    CHECK(ap_chest_byml_place(buf, len, 5, &c) == 1 && c.room == -1 && NEAR(c.rotate[1], 0) && NEAR(c.translate[0], 2));
    CHECK(ap_chest_byml_place(buf, len, 99, &c) == 0);
    CHECK(ap_chest_byml_place((const uint8_t *)"not a map file at all", 21, 5, &c) == -1);
    const float centre[3] = {1, 2, 3};
    const int n = ap_chest_byml_chests(buf, len, 0x1111222233334444ULL, centre, 3.0f, near, 4);
    CHECK(n == 1 && near[0].hash == 5);   /* (not the rock, not the chest 9 m off, not the one upstairs) */
    CHECK(ap_chest_byml_chests(buf, len, 0x1111222233334444ULL, centre, 10.0f, near, 4) == 2);
    if (failed) return 1;
    printf("chest byml ok\n");
    return 0;
}
