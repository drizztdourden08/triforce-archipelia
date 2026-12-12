/* Archipelia: host/archipelia's logic (session, watch, deliver, deathlink, roomfile, modswitch) against a fake game, a fake
   clock and a fake file system. No game, no windows.h. Prints "host logic ok" when every check held. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fake_gamedata.h"
#include "ap_modswitch.h"
#include "ap_names.h"
#include "ap_session.h"
#include "ap_slotgate.h"

#define S_NS 1000000000LL
static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

static const char KEY[] = "0123456789ab";
static const char REC[] = "aaaaaaaaaaaa";
static const char REC2[] = "bbbbbbbbbbbb";

static FakeGame game;
static ApGameData gd;
static ApSession ses;
static int64_t now;
static char up[65536];

static int room_path(void *user, const char *key, char *out, size_t cap) {
    (void)user;
    snprintf(out, cap, "%s/archipelia-%s.txt", getenv("AP_TEST_DIR") ? getenv("AP_TEST_DIR") : ".", key);
    return 1;
}

/* everything queued up since the last drain, as text */
static const char *drain(void) {
    size_t n = 0;
    for (int b; n + 1 < sizeof up && (b = ap_session_pop(&ses)) >= 0;) up[n++] = (char)b;
    up[n] = 0;
    return up;
}
static int has(const char *text) { return strstr(up, text) != NULL; }
static int count(const char *text) {
    int n = 0;
    for (const char *p = up; (p = strstr(p, text)); p++) n++;
    return n;
}
static void send(const char *line) { char copy[512]; snprintf(copy, sizeof copy, "%s", line); ap_session_line(&ses, &gd, copy, now); }
static void tick(int64_t seconds_ms) { now += seconds_ms * 1000000LL; ap_session_tick(&ses, &gd, now); }

static void begin(int seed_flag) {
    fake_init(&game, &gd);
    game.ready = 1;
    game.has_life = 1, game.life = 12;
    if (seed_flag >= -0) fake_named(&game, "OOTRR.Seed.", KEY, seed_flag);
    fake_named(&game, "OOTRR.Goal.", KEY, 0);
    fake_named(&game, "", "OOTRR.AP.Pending", 0);
    fake_named(&game, "", "OOTRR.AP.Busy", 0);
    for (int i = 0; i < 2; i++) {
        const char *k = i ? REC2 : REC;
        fake_named(&game, "OOTRR.AP.Recv.", k, 0);
        fake_named(&game, "OOTRR.AP.Got.", k, 0);
        fake_named(&game, "OOTRR.AP.Open.", k, 0);
    }
    now = 100 * S_NS;
    ap_session_init(&ses, room_path, NULL);
}

static void test_state(void) {
    const int seeds[] = {-1, 0, 1};
    const char *want[] = {"H\t1\tnomod", "H\t1\tunlinked", "H\t1\tlinked"};
    for (int i = 0; i < 3; i++) {
        begin(seeds[i]);
        if (seeds[i] < 0) game.n_flags = 0;   /* no Seed flag at all */
        char line[64];
        snprintf(line, sizeof line, "S\t%s\t1", KEY);
        send(line);
        drain();
        CHECK(has(want[i]));
        game.ready = 0;
        tick(300);
        drain();
        if (seeds[i] >= 0) CHECK(has("H\t1\ttitle"));
        ap_session_free(&ses);
    }
    begin(1);
    send("S\tnope\t1");
    drain();
    CHECK(has("I\t") && !ses.active);
    ap_session_free(&ses);
}

static void test_locations(void) {
    begin(1);
    char line[64];
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send(line);
    fake_named(&game, "", "Loc_One", 0);
    send("L\t100\tLoc_One\t");
    send("E");
    drain();
    tick(500);
    drain();
    CHECK(!has("C\t"));
    fake_named(&game, "", "Loc_One", 1);
    tick(500);
    drain();
    CHECK(!has("C\t"));   /* one read is not enough */
    tick(500);
    drain();
    CHECK(has("C\t100"));
    tick(500);
    drain();
    CHECK(!has("C\t100"));   /* once */
    send("R");
    drain();
    CHECK(has("C\t100"));   /* resent on R while unsent */
    send("A\t100");
    send("R");
    drain();
    CHECK(!has("C\t100"));
    ap_session_free(&ses);
}

/* I-98: a shop's purchase count is an Int flag (get_bool has none): bought once or more is a check */
static void test_int_flag_location(void) {
    begin(1);
    char line[64];
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send(line);
    fake_int(&game, "Shop_SoldNum.Test", 0);
    send("L\t200\tShop_SoldNum.Test\t");
    send("E");
    drain();
    tick(500);
    drain();
    CHECK(!has("C\t"));
    fake_int(&game, "Shop_SoldNum.Test", 1);
    tick(500);
    tick(500);
    drain();
    CHECK(has("C\t200"));
    ap_session_free(&ses);
}

static void test_goal(void) {
    begin(1);
    char line[64];
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send(line);
    send("E");
    fake_named(&game, "OOTRR.Goal.", KEY, 1);
    tick(500);
    tick(500);
    drain();
    CHECK(has("W\n"));
    tick(10000);
    drain();
    CHECK(has("W\n"));   /* every 10 s until acknowledged */
    send("A\t0");
    tick(10000);
    drain();
    CHECK(!has("W\n"));
    ap_session_free(&ses);
}

static void test_deliver(void) {
    begin(1);
    char line[64];
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send(line);
    snprintf(line, sizeof line, "D\t%s\t0", REC);
    send(line);
    send("E");
    drain();
    tick(1000);
    CHECK(fake_named_value(&game, "OOTRR.AP.Recv.", REC) == 1);   /* asked */
    CHECK(fake_named_value(&game, "", "OOTRR.AP.Pending") == 1);
    drain();
    fake_named(&game, "OOTRR.AP.Got.", REC, 1);
    fake_named(&game, "", "OOTRR.AP.Pending", 0);   /* the mod took the item and cleared Pending */
    tick(1000);
    tick(1000);
    drain();
    CHECK(has("T\t"));   /* Got went false to true */
    /* paused: nothing asked */
    snprintf(line, sizeof line, "D\t%s\t0", REC2);
    send(line);
    send("P\t1");
    tick(1000);
    CHECK(fake_named_value(&game, "OOTRR.AP.Recv.", REC2) == 0);
    send("P\t0");
    tick(1000);
    tick(1000);
    CHECK(fake_named_value(&game, "OOTRR.AP.Recv.", REC2) == 1);
    ap_session_free(&ses);
}

static void test_deliver_retry_and_aside(void) {
    begin(1);
    char line[64];
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send(line);
    snprintf(line, sizeof line, "D\t%s\t0", REC);
    send(line);
    send("E");
    tick(1000);
    CHECK(game.n_log > 0);
    game.hold_writes = 1;   /* the game takes no writes: the ask repeats every RETRY, then goes aside after TRIES */
    fake_named(&game, "OOTRR.AP.Recv.", REC, 0);
    fake_named(&game, "", "OOTRR.AP.Pending", 0);   /* (the first ask left Pending on; the game never took it) */
    int asked = game.n_log;
    for (int i = 0; i < 70; i++) tick(1000);
    CHECK(game.n_log > asked);
    CHECK(game.n_log - asked <= 12);   /* bounded: a record set aside is not asked for 60 s */
    ap_session_free(&ses);
}

/* a give in progress: Busy and Open on, as the mod leaves them while the item plays */
static void start_give(void) {
    begin(1);
    char line[64];
    snprintf(line, sizeof line, "S	%s	1", KEY);
    send(line);
    snprintf(line, sizeof line, "D	%s	0", REC);
    send(line);
    send("E");
    tick(1000);   /* asked */
    fake_named(&game, "OOTRR.AP.Open.", REC, 1);
    fake_named(&game, "", "OOTRR.AP.Busy", 1);
    fake_named(&game, "", "OOTRR.AP.Pending", 0);
}

static void test_deliver_cut_off(void) {
    start_give();   /* a slow game: more than CUT_OFF of wall time, far fewer frames, Got turned true: never reset */
    fake_named(&game, "OOTRR.AP.Got.", REC, 1);
    for (int i = 0; i < 130; i++) tick(1000);
    drain();
    CHECK(fake_named_value(&game, "OOTRR.AP.Got.", REC) == 1 && fake_named_value(&game, "OOTRR.AP.Open.", REC) == 1);
    CHECK(fake_named_value(&game, "", "OOTRR.AP.Busy") == 1 && !has("B	"));
    ap_session_free(&ses);
    start_give();   /* slow and not got yet: still not cut, only CUT_OFF_FRAMES of progress cut it */
    for (int i = 0; i < 130; i++) tick(1000);
    CHECK(fake_named_value(&game, "OOTRR.AP.Open.", REC) == 1 && fake_named_value(&game, "", "OOTRR.AP.Busy") == 1);
    for (int i = 0; i < AP_CUT_OFF_FRAMES; i++) tick(1000);   /* a hung give: cut, and re-offered */
    drain();
    CHECK(has("B	"));
    CHECK(fake_named_value(&game, "OOTRR.AP.Open.", REC) == 0 || fake_named_value(&game, "OOTRR.AP.Recv.", REC) == 1);
    CHECK(fake_named_value(&game, "", "OOTRR.AP.Busy") == 0);
    ap_session_free(&ses);
}

static void test_deliver_waits_for_event(void) {
    begin(1);
    char line[64];
    snprintf(line, sizeof line, "S	%s	1", KEY);
    send(line);
    snprintf(line, sizeof line, "D	%s	0", REC);
    send(line);
    send("E");
    game.event_playing = 1;
    tick(1000);
    tick(1000);
    drain();
    CHECK(has("cutscene or event"));
    tick(1000);
    tick(1000);
    drain();
    CHECK(count("cutscene or event") == 0);   /* once per wait */
    ap_session_free(&ses);
}

static void test_deathlink(void) {
    begin(1);
    char line[64];
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send(line);
    send("E");
    tick(100);
    drain();
    game.life = 0;
    tick(100);
    drain();
    CHECK(count("Y\n") == 1);
    CHECK(has("his death goes out"));   /* (said in the log too) */
    tick(100);
    drain();
    CHECK(count("Y\n") == 0);   /* once per death */
    /* in: applied when Life > 0 and no event */
    game.life = 12;
    tick(100);
    send("K");
    game.event_playing = 1;
    tick(100);
    CHECK(game.life == 12);
    game.event_playing = 0;
    tick(100);
    drain();
    CHECK(game.life == 0 && game.kills == 1 && has("k\t1") && has("Link dies when he is free"));   /* through Link's live life, not only the Int */
    tick(100);
    drain();
    CHECK(!has("Y\n"));   /* the death a K made is not sent back */
    /* in: dropped after 30 s */
    game.life = 12;
    tick(100);
    game.event_playing = 1;
    send("K");
    tick(31000);
    drain();
    CHECK(has("k\t0"));
    ap_session_free(&ses);
}

static void test_link_save(void) {
    begin(0);
    char line[64];
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send(line);
    snprintf(line, sizeof line, "D\t%s\t0", REC);
    send(line);
    drain();
    send("N\tkeep");
    drain();
    CHECK(fake_named_value(&game, "OOTRR.AP.Got.", REC) == 1);
    CHECK(fake_named_value(&game, "OOTRR.Seed.", KEY) == 1);
    CHECK(fake_log_index(&game, ap_hash_named("OOTRR.AP.Got.", REC), 1) < fake_log_index(&game, ap_hash_named("OOTRR.Seed.", KEY), 1));   /* Got first, then Seed */
    send("N\tkeep");
    drain();
    CHECK(has("I\t"));   /* already linked: refused */
    ap_session_free(&ses);
}

static void test_roomfile(void) {
    const char *dir = getenv("AP_TEST_DIR") ? getenv("AP_TEST_DIR") : ".";
    char path[512];
    snprintf(path, sizeof path, "%s/roomfile-test.txt", dir);
    ApRoomFile a;
    memset(&a, 0, sizeof a);
    a.goal_due = 1, a.paused = 1, a.crashes = 1;
    snprintf(a.delivering, sizeof a.delivering, "%s", REC);
    ap_roomfile_unsent_add(&a, 7), ap_roomfile_unsent_add(&a, 9);
    ap_roomfile_skipped_add(&a, REC2);
    CHECK(ap_roomfile_save(path, &a));
    ApRoomFile b;
    memset(&b, 0, sizeof b);
    CHECK(ap_roomfile_load(path, &b));
    CHECK(b.goal_due == 1 && b.paused == 1 && b.crashes == 1 && !strcmp(b.delivering, REC));
    CHECK(ap_roomfile_unsent_has(&b, 7) && ap_roomfile_unsent_has(&b, 9) && !ap_roomfile_unsent_has(&b, 8));
    CHECK(ap_roomfile_skipped_has(&b, REC2));
    ap_roomfile_free(&a), ap_roomfile_free(&b);
    remove(path);
    memset(&b, 0, sizeof b);
    CHECK(!ap_roomfile_load(path, &b));
}

static void test_crashes(void) {
    const char *dir = getenv("AP_TEST_DIR") ? getenv("AP_TEST_DIR") : ".";
    char path[512], line[64];
    snprintf(path, sizeof path, "%s/archipelia-%s.txt", dir, KEY);
    remove(path);
    for (int run = 0; run < 3; run++) {   /* the game closes (no X) while a record is being handed over */
        begin(1);
        snprintf(line, sizeof line, "S\t%s\t1", KEY);
        send(line);
        snprintf(line, sizeof line, "D\t%s\t0", REC);
        send(line);
        send("E");
        drain();
        tick(1000);
        ses.active = 0;   /* power loss: no ap_session_end, the room file stays as it was */
        ap_session_free(&ses);
    }
    begin(1);
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send(line);
    snprintf(line, sizeof line, "D\t%s\t0", REC);
    send(line);
    drain();
    CHECK(has("I\t") || ses.sh.room.n_skipped >= 1);   /* set aside after CRASHES */
    ap_session_end(&ses);
    ap_session_free(&ses);
    remove(path);
}

/* the mod switch on a fake file system */
static char names[8][64];
static int n_names;
static char renames[16][160];
static int n_renames, removed;
static void each_add(void *ctx, const char *name) { (void)ctx; (void)name; }
static int f_list(void *u, const char *dir, void (*each)(void *, const char *), void *ctx) {
    (void)u, (void)dir;
    for (int i = 0; i < n_names; i++) each(ctx, names[i]);
    return 1;
}
static int f_rename(void *u, const char *from, const char *to) {
    (void)u;
    snprintf(renames[n_renames++], sizeof renames[0], "%s>%s", strrchr(from, '/') ? strrchr(from, '/') + 1 : from, strrchr(to, '/') ? strrchr(to, '/') + 1 : to);
    return 1;
}
static int f_remove(void *u, const char *p) { (void)u, (void)p; removed++; return 1; }
static int f_read(void *u, const char *p, char *buf, size_t cap) {
    (void)u, (void)p;
    const char *text = "~Archipelia 0123456789ab\n";
    if (strlen(text) + 1 > cap) return -1;
    memcpy(buf, text, strlen(text) + 1);
    return (int)strlen(text);
}
static void f_log(void *u, const char *t) { (void)u, (void)t; }
static int has_rename(const char *r) {
    for (int i = 0; i < n_renames; i++) if (!strcmp(renames[i], r)) return 1;
    return 0;
}

static void test_modswitch(void) {
    (void)each_add;
    snprintf(names[0], 64, "~Randomizer abc"), snprintf(names[1], 64, "~Archipelia ffffffffffff");
    snprintf(names[2], 64, "-~Archipelia 0123456789ab"), snprintf(names[3], 64, "OtherMod");
    n_names = 4;
    ApFs fs = {NULL, f_list, f_rename, f_remove, f_read, f_log};
    const int n = ap_modswitch_apply(&fs, "game", "game/mods");
    CHECK(n == 3);
    CHECK(has_rename("~Randomizer abc>-~Randomizer abc"));
    CHECK(has_rename("~Archipelia ffffffffffff>-~Archipelia ffffffffffff"));
    CHECK(has_rename("-~Archipelia 0123456789ab>~Archipelia 0123456789ab"));
    CHECK(removed == 1);

    // a build that was cut off is turned off at any start; a name already taken gets one more "-"; other mods stay
    snprintf(names[0], 64, "Archipelia 44340d6d4647"), snprintf(names[1], 64, "~Archipelia 0123456789ab");
    snprintf(names[2], 64, "Archipelia ffffffffffff"), snprintf(names[3], 64, "-Archipelia ffffffffffff");
    snprintf(names[4], 64, "Archipelia textures");
    n_names = 5, n_renames = 0;
    CHECK(ap_modswitch_unfinished(&fs, "game/mods") == 2);
    CHECK(has_rename("Archipelia 44340d6d4647>-Archipelia 44340d6d4647"));
    CHECK(has_rename("Archipelia ffffffffffff>--Archipelia ffffffffffff"));
}

/* I-79: a new game of this play is linked as fresh with no N; a loaded save waiting to be linked still asks (H unlinked) */
typedef struct TextFile { const char *text; } TextFile;
static int text_read(void *user, char *buf, size_t cap) {
    const char *t = ((TextFile *)user)->text;
    const size_t n = strlen(t) < cap ? strlen(t) : cap;
    memcpy(buf, t, n);
    return (int)n;
}
static int text_write(void *user, const char *text) { (void)user, (void)text; return 1; }

static void play_with_gate(int loaded_slot) {
    static TextFile bound = {"seed=0123456789ab\n"}, slots = {"slot_01=0123456789ab\n"};
    static ApBindIo bio = {&bound, text_read, text_write}, sio = {&slots, text_read, text_write};
    static ApBindGate bg;
    static ApSlotGate sg;
    begin(0);
    ap_bindgate_init(&bg, &bio, 1);
    ap_slotgate_init(&sg, &sio);
    bg.slots = &sg;
    ap_session_set_bind(&ses, &bg);
    if (loaded_slot >= 0) ap_slotgate_opened(&sg, loaded_slot);
    ap_slotgate_play(&sg, 1);
    char line[64];
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send(line);
    tick(1000);
}

static void test_new_game_auto_link(void) {
    play_with_gate(-1);   /* no slot read: a new game */
    drain();
    CHECK(fake_named_value(&game, "OOTRR.Seed.", KEY) == 1 && ses.state == 1);
    CHECK(!has("unlinked"));
    send("F\t309,310");   /* I-97: the checks the game gave at this New Game go to the room, once */
    drain();
    CHECK(has("C\t309") && has("C\t310"));
    send("F\t311");
    drain();
    CHECK(!has("C\t311"));
    ap_session_free(&ses);
    play_with_gate(1);    /* slot_01 read: a loaded save, recorded for this seed, not linked */
    drain();
    CHECK(fake_named_value(&game, "OOTRR.Seed.", KEY) == 0 && ses.state == 0);
    send("F\t309");   /* a loaded save is not a New Game: nothing is given */
    drain();
    CHECK(!has("C\t309"));
    ap_session_free(&ses);
}

int main(void) {
    test_state();
    test_locations();
    test_int_flag_location();
    test_goal();
    test_deliver();
    test_deliver_retry_and_aside();
    test_deliver_cut_off();
    test_deliver_waits_for_event();
    test_deathlink();
    test_link_save();
    test_new_game_auto_link();
    test_roomfile();
    test_crashes();
    test_modswitch();
    if (failed) {
        printf("%d check(s) failed\n", failed);
        return 1;
    }
    printf("host logic ok\n");
    return 0;
}
