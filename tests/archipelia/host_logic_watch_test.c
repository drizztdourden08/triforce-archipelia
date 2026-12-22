/* Archipelia host logic test: the watch, locations on two reads and the goal. */
#include "host_logic_test.h"

void test_locations(void) {
    begin(1);
    char line[64];
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send_line(line);
    fake_named(&game, "", "Loc_One", 0);
    send_line("L\t100\tLoc_One\t");
    send_line("E");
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
    send_line("R");
    drain();
    CHECK(has("C\t100"));   /* resent on R while unsent */
    send_line("A\t100");
    send_line("R");
    drain();
    CHECK(!has("C\t100"));
    ap_session_free(&ses);
}

/* I-98: a shop's purchase count is an Int flag (get_bool has none): bought once or more is a check */
void test_int_flag_location(void) {
    begin(1);
    char line[64];
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send_line(line);
    fake_int(&game, "Shop_SoldNum.Test", 0);
    send_line("L\t200\tShop_SoldNum.Test\t");
    send_line("E");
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

void test_goal(void) {
    begin(1);
    char line[64];
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send_line(line);
    send_line("E");
    fake_named(&game, "OOTRR.Goal.", KEY, 1);
    tick(500);
    tick(500);
    drain();
    CHECK(has("W\n"));
    tick(10000);
    drain();
    CHECK(has("W\n"));   /* every 10 s until acknowledged */
    send_line("A\t0");
    tick(10000);
    drain();
    CHECK(!has("W\n"));
    ap_session_free(&ses);
}
