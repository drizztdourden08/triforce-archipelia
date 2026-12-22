/* Archipelia host logic test: the spare records (ap_owed.c): own items of checks done in the room, and /send items. */
#include "host_logic_test.h"

static void start(int done, const char *mark) {
    begin(1);
    char line[160];
    fake_named(&game, "", "Test.Owed.Cow", done);
    fake_named(&game, "", "Test.Owed.Mark", 0);
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send_line(line);
    send_line("E");
    snprintf(line, sizeof line, "O\t77\tTest.Owed.Cow\t\t%s\t0\t%s\tPiece", REC, mark);
    send_line(line);
    for (int i = 0; i < 3; i++) tick(1000);
}

static void take(void) {
    fake_named(&game, "OOTRR.AP.Got.", REC, 1);
    fake_named(&game, "", "OOTRR.AP.Pending", 0);
    for (int i = 0; i < 3; i++) tick(1000);
}

void test_owed(void) {
    char line[160];
    start(0, "Test.Owed.Mark");   /* not done here: asked once; only the mark is set after Got */
    CHECK(fake_named_value(&game, "OOTRR.AP.Recv.", REC) == 1);
    drain();
    snprintf(line, sizeof line, "V\t-5001\t%s\t0\tPiece", REC);   /* (the location has the only spare) */
    send_line(line);
    drain();
    CHECK(has("no spare record is left"));
    take();
    CHECK(fake_named_value(&game, "", "Test.Owed.Mark") == 1);
    CHECK(fake_named_value(&game, "", "Test.Owed.Cow") == 0);
    fake_named(&game, "OOTRR.AP.Got.", REC, 0);
    fake_named(&game, "OOTRR.Seed.", KEY, 0);
    send_line("N\tkeep");
    CHECK(fake_named_value(&game, "OOTRR.AP.Got.", REC) == 0);
    ap_session_free(&ses);
    start(0, "");   /* no mark: given, no flag set */
    CHECK(fake_named_value(&game, "OOTRR.AP.Recv.", REC) == 1);
    take();
    CHECK(fake_named_value(&game, "", "Test.Owed.Cow") == 0 && fake_named_value(&game, "", "Test.Owed.Mark") == 0);
    ap_session_free(&ses);
    start(1, "");   /* done in this save: nothing is given */
    CHECK(fake_named_value(&game, "OOTRR.AP.Recv.", REC) == 0);
    ap_session_free(&ses);
    snprintf(line, sizeof line, "%s/archipelia-%s.txt", getenv("AP_TEST_DIR") ? getenv("AP_TEST_DIR") : ".", KEY);
    remove(line);   /* (the parts after this one share the room file) */
}
