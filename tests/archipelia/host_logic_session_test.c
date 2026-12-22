/* Archipelia host logic test: the seed state, `N keep` and a new game's own link. */
#include "host_logic_test.h"
#include "ap_slotgate.h"

void test_state(void) {
    const int seeds[] = {-1, 0, 1};
    const char *want[] = {"H\t1\tnomod", "H\t1\tunlinked", "H\t1\tlinked"};
    for (int i = 0; i < 3; i++) {
        begin(seeds[i]);
        if (seeds[i] < 0) game.n_flags = 0;   /* no Seed flag at all */
        char line[64];
        snprintf(line, sizeof line, "S\t%s\t1", KEY);
        send_line(line);
        drain();
        CHECK(has(want[i]));
        game.ready = 0;
        tick(300);
        drain();
        if (seeds[i] >= 0) CHECK(has("H\t1\ttitle"));
        ap_session_free(&ses);
    }
    begin(1);
    send_line("S\tnope\t1");
    drain();
    CHECK(has("I\t") && !ses.active);
    ap_session_free(&ses);
}

void test_link_save(void) {
    begin(0);
    char line[64];
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send_line(line);
    snprintf(line, sizeof line, "D\t%s\t0", REC);
    send_line(line);
    drain();
    send_line("N\tkeep");
    drain();
    CHECK(fake_named_value(&game, "OOTRR.AP.Got.", REC) == 1);
    CHECK(fake_named_value(&game, "OOTRR.Seed.", KEY) == 1);
    CHECK(fake_log_index(&game, ap_hash_named("OOTRR.AP.Got.", REC), 1) < fake_log_index(&game, ap_hash_named("OOTRR.Seed.", KEY), 1));   /* Got first, then Seed */
    send_line("N\tkeep");
    drain();
    CHECK(has("I\t"));   /* already linked: refused */
    ap_session_free(&ses);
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
    send_line(line);
    tick(1000);
}

void test_new_game_auto_link(void) {
    play_with_gate(-1);   /* no slot read: a new game */
    drain();
    CHECK(fake_named_value(&game, "OOTRR.Seed.", KEY) == 1 && ses.state == 1);
    CHECK(!has("unlinked"));
    send_line("F\t309,310");   /* I-97: the checks the game gave at this New Game go to the room, once */
    drain();
    CHECK(has("C\t309") && has("C\t310"));
    send_line("F\t311");
    drain();
    CHECK(!has("C\t311"));
    ap_session_free(&ses);
    play_with_gate(1);    /* slot_01 read: a loaded save, recorded for this seed, not linked */
    drain();
    CHECK(fake_named_value(&game, "OOTRR.Seed.", KEY) == 0 && ses.state == 0);
    send_line("F\t309");   /* a loaded save is not a New Game: nothing is given */
    drain();
    CHECK(!has("C\t309"));
    ap_session_free(&ses);
}
