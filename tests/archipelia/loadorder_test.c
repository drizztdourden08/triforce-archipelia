/* Archipelia: which save each entry of the game's Load list shows and what it is to a run (host/archipelia/ap_caption.h,
   ap_loadorder.h), on made-up captions. No game, no windows.h. Prints "loadorder ok" when every check held. */
#include <stdio.h>
#include <string.h>
#include "ap_caption.h"
#include "ap_loadorder.h"

static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

static void put32(unsigned char *b, uint32_t v) { b[0] = (unsigned char)v, b[1] = (unsigned char)(v >> 8), b[2] = (unsigned char)(v >> 16), b[3] = (unsigned char)(v >> 24); }

/* a caption as the game writes one: a header, the (key, value) table with the time among other keys, then a JPEG */
static size_t caption(unsigned char *b, int y, int mo, int d, int h, int mi, int s) {
    static const uint32_t keys[6] = {0x9811a3f7u, 0xdfd840d3u, 0xbd46f485u, 0x23f3d75eu, 0x27853bf7u, 0x5ee50bedu};
    const int part[6] = {y, mo, d, h, mi, s};
    memset(b, 0, 1600);
    put32(b, 0x01020304u), put32(b + 4, 0x002d80ebu), put32(b + 8, 0x2a0);
    put32(b + 0x100, 0x12345678u), put32(b + 0x104, 7);   /* (a key that is not the time's) */
    for (int k = 0; k < 6; k++) put32(b + 0x118 + 16 * (size_t)k, keys[(k + 3) % 6]), put32(b + 0x11c + 16 * (size_t)k, (uint32_t)part[(k + 3) % 6]);
    b[1396] = 0xFF, b[1397] = 0xD8, b[1398] = 0xFF;
    put32(b + 1400, keys[0]), put32(b + 1404, 2099);   /* (the picture's bytes are not read) */
    return 1600;
}

static void caption_time(void) {
    unsigned char a[1600], b[1600];
    const int64_t t1 = ap_caption_time(a, caption(a, 2026, 12, 2, 21, 41, 56));
    const int64_t t2 = ap_caption_time(b, caption(b, 2026, 12, 2, 21, 39, 27));
    CHECK(t1 > 0 && t2 > 0 && t1 > t2);
    CHECK(ap_caption_time(a, caption(a, 2026, 12, 3, 0, 0, 0)) > t1);   /* (the next day is later than any hour of this one) */
    CHECK(ap_caption_time(a, caption(a, 2026, 13, 2, 21, 41, 56)) == 0);   /* (no month 13) */
    caption(a, 2026, 12, 2, 21, 41, 56);
    memset(a + 0x118, 0, 16);   /* (one part gone) */
    CHECK(ap_caption_time(a, 1600) == 0);
    CHECK(ap_caption_time(a, 0) == 0);
}

static void order(void) {
    /* the six saves of load-order-46: slot_05 newest, slot_00 oldest; places from the bottom */
    const int64_t time[AP_SLOTS] = {10, 20, 30, 40, 50, 60};
    const int present[AP_SLOTS] = {1, 1, 1, 1, 1, 1};
    int slot_of[AP_SLOTS];
    CHECK(ap_load_order(time, present, slot_of) == 6);
    for (int p = 0; p < 6; p++) CHECK(slot_of[p] == p);
    const int64_t mixed[AP_SLOTS] = {60, 10, 0, 50, 0, 20, 0, 0, 0, 0, 0, 40};
    const int there[AP_SLOTS] = {1, 1, 0, 1, 0, 1, 0, 0, 0, 0, 0, 1};
    CHECK(ap_load_order(mixed, there, slot_of) == 5);
    CHECK(slot_of[0] == 1 && slot_of[1] == 5 && slot_of[2] == 11 && slot_of[3] == 3 && slot_of[4] == 0);   /* (place 4, the top: slot_00) */
    const int64_t tie[AP_SLOTS] = {30, 30, 10};
    const int three[AP_SLOTS] = {1, 1, 1};
    CHECK(ap_load_order(tie, three, slot_of) == 3);
    CHECK(slot_of[0] == 2 && slot_of[1] == 0 && slot_of[2] == 1);   /* (the same second: the lower slot is the older) */
    const int64_t unknown[AP_SLOTS] = {30, 0, 10};
    CHECK(ap_load_order(unknown, three, slot_of) == -1);
}

/* (Archipelia, I-93) the list pads with empty entries under the oldest save: 2 saves in 6 places (e2e25) */
static void padded(void) {
    const int slot_of[AP_SLOTS] = {1, 0};
    for (int p = 0; p < 4; p++) CHECK(ap_place_slot(slot_of, 2, 6, p) == -1);
    CHECK(ap_place_slot(slot_of, 2, 6, 4) == 1 && ap_place_slot(slot_of, 2, 6, 5) == 0);
    CHECK(ap_place_slot(slot_of, 2, 2, 0) == 1);   /* (no padding: place p is rank p) */
    CHECK(ap_place_slot(slot_of, -1, 6, 5) == -1 && ap_place_slot(slot_of, 2, 1, 0) == -1);
}

static void marks(void) {
    ApSlotSeeds seeds;
    memset(&seeds, 0, sizeof seeds);
    ap_slots_set(&seeds, 0, "0123456789ab", "room");
    ap_slots_set(&seeds, 1, "ba9876543210", "other");
    CHECK(ap_place_mark(&seeds, 0, "0123456789ab") == AP_PLACE_OURS);
    CHECK(ap_place_mark(&seeds, 1, "0123456789ab") == AP_PLACE_REFUSED);   /* (another seed's) */
    CHECK(ap_place_mark(&seeds, 2, "0123456789ab") == AP_PLACE_REFUSED);   /* (no seed's) */
    CHECK(ap_place_mark(&seeds, 1, "") == AP_PLACE_NONE);                  /* (no run) */
    CHECK(ap_place_mark(&seeds, -1, "0123456789ab") == AP_PLACE_NONE);
}

int main(void) {
    caption_time();
    order();
    padded();
    marks();
    if (failed) return 1;
    printf("loadorder ok\n");
    return 0;
}
