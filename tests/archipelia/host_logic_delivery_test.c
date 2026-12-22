/* Archipelia host logic test: the Deliverer (ask, Got, pause, retry, cut off, events). */
#include "host_logic_test.h"

void test_deliver(void) {
    begin(1);
    char line[64];
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send_line(line);
    snprintf(line, sizeof line, "D\t%s\t0", REC);
    send_line(line);
    send_line("E");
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
    send_line(line);
    send_line("P\t1");
    tick(1000);
    CHECK(fake_named_value(&game, "OOTRR.AP.Recv.", REC2) == 0);
    send_line("P\t0");
    tick(1000);
    tick(1000);
    CHECK(fake_named_value(&game, "OOTRR.AP.Recv.", REC2) == 1);
    ap_session_free(&ses);
}

void test_deliver_retry_and_aside(void) {
    begin(1);
    char line[64];
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send_line(line);
    snprintf(line, sizeof line, "D\t%s\t0", REC);
    send_line(line);
    send_line("E");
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
    send_line(line);
    snprintf(line, sizeof line, "D	%s	0", REC);
    send_line(line);
    send_line("E");
    tick(1000);   /* asked */
    fake_named(&game, "OOTRR.AP.Open.", REC, 1);
    fake_named(&game, "", "OOTRR.AP.Busy", 1);
    fake_named(&game, "", "OOTRR.AP.Pending", 0);
}

void test_deliver_cut_off(void) {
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

void test_deliver_waits_for_event(void) {
    begin(1);
    char line[64];
    snprintf(line, sizeof line, "S	%s	1", KEY);
    send_line(line);
    snprintf(line, sizeof line, "D	%s	0", REC);
    send_line(line);
    send_line("E");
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
