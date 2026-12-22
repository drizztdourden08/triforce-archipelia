/* Archipelia host logic test: DeathLink out and in. */
#include "host_logic_test.h"

void test_deathlink(void) {
    begin(1);
    char line[64];
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send_line(line);
    send_line("E");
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
    send_line("K");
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
    send_line("K");
    tick(31000);
    drain();
    CHECK(has("k\t0"));
    ap_session_free(&ses);
}
