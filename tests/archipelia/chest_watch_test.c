/* Archipelia: a chest's location check through the watch (I-80). The flag names are the room's (`L` lines from slot_data
   `detect`); the hashes are the game's own, as OOTRR data/flags.json gives them at the pinned commit (docs/archipelia/
   ootrr-pin.md). Prints "chest watch ok" when every check held. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fake_gamedata.h"
#include "ap_names.h"
#include "ap_session.h"

#define S_NS 1000000000LL
static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

/* KF Kokiri Sword Chest (Obj_TBox_A_02, placement 16757992849254467386) and KF Midos Bottom Right Chest */
static const char SWORD[] = "IsTreasureBoxOpen.16757992849254467386";
static const char MIDO[] = "IsTreasureBoxOpen.9725242744547055868";
#define SWORD_HASH 0x15c74de1u
#define MIDO_HASH 0xf870d00bu

static FakeGame game;
static ApGameData gd;
static ApSession ses;
static int64_t now;
static char up[8192];

static int room_path(void *user, const char *key, char *out, size_t cap) {
    (void)user;
    snprintf(out, cap, "%s/archipelia-chest-%s.txt", getenv("AP_TEST_DIR") ? getenv("AP_TEST_DIR") : ".", key);
    return 1;
}

static void drain(void) {
    size_t n = 0;
    for (int b; n + 1 < sizeof up && (b = ap_session_pop(&ses)) >= 0;) up[n++] = (char)b;
    up[n] = 0;
}
static int has(const char *text) { return strstr(up, text) != NULL; }
static void send(const char *line) { char copy[256]; snprintf(copy, sizeof copy, "%s", line); ap_session_line(&ses, &gd, copy, now); }
static void ticks(int n) { for (int i = 0; i < n; i++) now += S_NS / 2, ap_session_tick(&ses, &gd, now); }

/* the watch reads the flag the game sets: the name's hash is the game's hash */
static void test_hashes(void) {
    CHECK(ap_hash_flag(SWORD) == SWORD_HASH);
    CHECK(ap_hash_flag(MIDO) == MIDO_HASH);
    CHECK(ap_hash_flag("0x15c74de1") == SWORD_HASH);
}

/* `only_mido`: the room lists the Mido chest and not the sword chest (shuffle_kokiri_sword off, e2e20's seeds). Each run
   has its own seed key, so its own room file. */
static void run(const char *key, int only_mido) {
    fake_init(&game, &gd);
    game.ready = 1;
    fake_named(&game, "OOTRR.Seed.", key, 1);
    fake_named(&game, "OOTRR.Goal.", key, 0);
    fake_named(&game, "", "OOTRR.AP.Pending", 0);
    fake_named(&game, "", "OOTRR.AP.Busy", 0);
    fake_flag(&game, SWORD_HASH, 0);
    fake_flag(&game, MIDO_HASH, 0);
    now = 100 * S_NS;
    ap_session_init(&ses, room_path, NULL);
    char line[128];
    snprintf(line, sizeof line, "S\t%s\t1", key);
    send(line);
    snprintf(line, sizeof line, "L\t200\t%s\t", MIDO);
    send(line);
    if (!only_mido) snprintf(line, sizeof line, "L\t201\t%s\t", SWORD), send(line);
    send("E");
    ticks(2);
    drain();
    CHECK(!has("C\t"));
    fake_flag(&game, SWORD_HASH, 1);   /* the chest opens */
    ticks(2);
    drain();
    CHECK(only_mido ? !has("C\t201") : has("C\t201"));   /* no `L`, no check: the location is not in the room */
    fake_flag(&game, MIDO_HASH, 1);
    ticks(2);
    drain();
    CHECK(has("C\t200") && !has("C\t201"));
    ap_session_free(&ses);
}

int main(void) {
    test_hashes();
    run("0123456789ab", 0);
    run("0123456789ac", 1);
    if (failed) {
        printf("%d check(s) failed\n", failed);
        return 1;
    }
    printf("chest watch ok\n");
    return 0;
}
