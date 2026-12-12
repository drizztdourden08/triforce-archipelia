/* Archipelia: the Dodongo's Cavern Lizalfos fix's pure parts (docs/archipelia/lizalfos-rooms.md): the zstd frame of raw
   blocks, the four bools set to false in a small made-up BYML (no game data), and the two saved values. Prints "lizalfos ok"
   when every check held. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fake_gamedata.h"
#include "ap_lizalfos_flags.h"
#include "ap_lizalfos_patch.h"
#include "ap_zstd_raw.h"

static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

/* ---- the frame: read back by hand as the zstd format has it (header, then blocks) ---- */
static int frame_holds(size_t n) {
    uint8_t *src = malloc(n), *frame = malloc(ap_zstd_raw_size(n)), *back = malloc(n);
    for (size_t i = 0; i < n; i++) src[i] = (uint8_t)(i * 7 + 3);
    const size_t len = ap_zstd_raw(src, n, frame, ap_zstd_raw_size(n));
    int ok = len == ap_zstd_raw_size(n) && !memcmp(frame, "\x28\xb5\x2f\xfd", 4) && frame[4] == 0xa0;
    size_t size = (size_t)frame[5] | (size_t)frame[6] << 8 | (size_t)frame[7] << 16 | (size_t)frame[8] << 24, at = 9, got = 0;
    ok = ok && size == n;
    for (int last = 0; ok && !last;) {
        const uint32_t h = frame[at] | frame[at + 1] << 8 | frame[at + 2] << 16;
        const size_t blen = h >> 3;
        last = h & 1;
        ok = ((h >> 1) & 3) == 0 && blen <= 0x20000 && at + 3 + blen <= len && got + blen <= n;
        if (ok) memcpy(back + got, frame + at + 3, blen), got += blen, at += 3 + blen;
    }
    ok = ok && got == n && at == len && !memcmp(back, src, n);
    free(src), free(frame), free(back);
    return ok;
}

static void frame_checks(void) {
    static const size_t sizes[] = {1, 100, 0x20000, 0x20001, 300000};
    for (int i = 0; i < 5; i++) CHECK(frame_holds(sizes[i]));
    uint8_t one = 1, out[64];
    CHECK(ap_zstd_raw_size(0) == 0 && ap_zstd_raw(&one, 0, out, sizeof out) == 0);
    CHECK(ap_zstd_raw(&one, 1, out, 12) == 0 && ap_zstd_raw(&one, 1, out, 13) == 13);   /* (9 + 3 + 1: the room it asks for) */
}

/* ---- a small BYML: Actors with the four Lizalfos and one other actor, each with a Dynamic dictionary ---- */
enum { K_ACTORS, K_DYNAMIC, K_HASH, K_WAIT };
static const uint64_t HASH[4] = {11294355317777031047ull, 142426840690835842ull, 1539353330400110799ull, 2541558834648863509ull};
static uint8_t buf[2048];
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

static uint32_t dict(const uint32_t e[][3], int n) {
    const uint32_t at = start();
    u8(0xc1), u24((uint32_t)n);
    for (int i = 0; i < n; i++) u24(e[i][0]), u8(e[i][1]), u32(e[i][2]);
    return at;
}

static uint32_t dynamic(uint32_t type, uint32_t value) { return dict((const uint32_t[][3]){{K_WAIT, type, value}}, 1); }

static uint32_t actor(uint64_t hash, uint32_t dyn) {
    const uint32_t h = start();
    u32((uint32_t)hash), u32((uint32_t)(hash >> 32));
    return dict((const uint32_t[][3]){{K_DYNAMIC, 0xc1, dyn}, {K_HASH, 0xd5, h}}, 2);
}

static size_t wait_word[5];   /* where each actor's bool word is (its Dynamic dictionary's one entry) */

/* mode 0: each actor its own Dynamic, all true; 1: the first two share one (and the others have theirs); 2: the first shares
   its with the fifth actor, which is not a Lizalfos; 3: the third's is false and the rest true; 4: all false; 5: the second's
   value is an int, not a bool */
static void build(int mode) {
    static const char *const keys[] = {"Actors", "Dynamic", "Hash", "IsIntendedForEventAppear"};
    len = 16;
    buf[0] = 'Y', buf[1] = 'B', buf[2] = 7, buf[3] = 0;
    at32(4, table(keys, 4)), at32(8, 0);
    uint32_t dyn[5], a[5];
    for (int i = 0; i < 5; i++) {
        const uint32_t value = mode == 4 || (mode == 3 && i == 2) ? 0 : 1;
        dyn[i] = i == 1 && mode == 5 ? dynamic(0xd1, value) : dynamic(0xd0, value);
    }
    for (int i = 0; i < 5; i++) {
        wait_word[i] = dyn[i] + 8;
        if (mode == 1 && i == 1) dyn[i] = dyn[0], wait_word[i] = wait_word[0];
        if (mode == 2 && i == 4) dyn[i] = dyn[0], wait_word[i] = wait_word[0];
    }
    for (int i = 0; i < 5; i++) a[i] = actor(i < 4 ? HASH[i] : 99, dyn[i]);
    const uint32_t list = start();
    u8(0xc0), u24(5);
    for (int i = 0; i < 5; i++) u8(0xc1);
    while (len & 3) u8(0);
    for (int i = 0; i < 5; i++) u32(a[i]);
    at32(12, dict((const uint32_t[][3]){{K_ACTORS, 0xc0, list}}, 1));
}

static unsigned word_at(int i) { return buf[wait_word[i]] | buf[wait_word[i] + 1] << 8 | buf[wait_word[i] + 2] << 16 | (unsigned)buf[wait_word[i] + 3] << 24; }

static void patch_checks(void) {
    char why[200];
    uint8_t before[2048];
    build(0);
    const size_t size = len;
    CHECK(ap_lizalfos_patch(buf, len, why, sizeof why) == 1 && len == size);
    for (int i = 0; i < 4; i++) CHECK(word_at(i) == 0);
    CHECK(word_at(4) == 1);                                                   /* (the fifth actor is not one of the four) */
    CHECK(ap_lizalfos_patch(buf, len, why, sizeof why) == 0);                 /* (done already: nothing to do) */
    build(1);   /* two of the four share a dictionary: both are ours, so it is changed once and nothing else is */
    CHECK(ap_lizalfos_patch(buf, len, why, sizeof why) == 1 && word_at(0) == 0 && word_at(1) == 0 && word_at(2) == 0 && word_at(4) == 1);
    build(2);   /* one is shared with an actor that is not ours: refused, nothing changed */
    memcpy(before, buf, len);
    CHECK(ap_lizalfos_patch(buf, len, why, sizeof why) == -1 && strstr(why, "shares") && !memcmp(before, buf, len));
    build(3);   /* a mix of true and false: refused */
    memcpy(before, buf, len);
    CHECK(ap_lizalfos_patch(buf, len, why, sizeof why) == -1 && !memcmp(before, buf, len));
    build(4);
    CHECK(ap_lizalfos_patch(buf, len, why, sizeof why) == 0);
    build(5);   /* not a bool */
    CHECK(ap_lizalfos_patch(buf, len, why, sizeof why) == -1 && strstr(why, "not a bool"));
    build(0);
    CHECK(ap_lizalfos_patch(buf, 8, why, sizeof why) == -1);                  /* (too short to be a map file) */
    memcpy(buf, "NOPE", 4);
    CHECK(ap_lizalfos_patch(buf, len, why, sizeof why) == -1);
}

static void flag_checks(void) {
    FakeGame game;
    ApGameData gd;
    ApLizalfosFlags f = {0};
    fake_init(&game, &gd);
    fake_flag(&game, AP_LIZALFOS_FLAG_1F, 0);
    fake_flag(&game, AP_LIZALFOS_FLAG_2F, 0);
    game.ready = 1;
    CHECK(ap_lizalfos_flags_tick(&f, &gd, 0, 1000000000LL) == 0 && fake_value(&game, AP_LIZALFOS_FLAG_1F) == 0);   /* (not armed) */
    game.ready = 0;
    CHECK(ap_lizalfos_flags_tick(&f, &gd, 1, 2000000000LL) == 0 && fake_value(&game, AP_LIZALFOS_FLAG_2F) == 0);   /* (game data not ready) */
    game.ready = 1;
    CHECK(ap_lizalfos_flags_tick(&f, &gd, 1, 2100000000LL) == 0);                                                  /* (looked at four times a second) */
    CHECK(ap_lizalfos_flags_tick(&f, &gd, 1, 3000000000LL) == 2);
    CHECK(fake_value(&game, AP_LIZALFOS_FLAG_1F) == 1 && fake_value(&game, AP_LIZALFOS_FLAG_2F) == 1);
    CHECK(ap_lizalfos_flags_tick(&f, &gd, 1, 4000000000LL) == 0 && game.n_log == 2);   /* (already true: nothing written) */
    fake_init(&game, &gd);
    game.ready = 1;
    CHECK(ap_lizalfos_flags_tick(&f, &gd, 1, 9000000000LL) == 0 && game.n_log == 0);   /* (no such flags in this game) */
}

int main(void) {
    frame_checks();
    patch_checks();
    flag_checks();
    if (failed) return 1;
    printf("lizalfos ok\n");
    return 0;
}
