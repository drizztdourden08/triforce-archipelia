/* Archipelia host logic test: own items of checks done in the room, not in the save (ap_owed.c). */
#include "host_logic_test.h"

static void start(int done) {
    begin(1);
    char line[128];
    fake_named(&game, "", "Test.Owed.Cow", done);
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send_line(line);
    send_line("E");
    snprintf(line, sizeof line, "O\t77\tTest.Owed.Cow\t\t%s\t0", REC);
    send_line(line);
    for (int i = 0; i < 3; i++) tick(1000);
}

void test_owed(void) {
    start(0);   /* not done here: asked once, and the location is marked done after Got */
    CHECK(fake_named_value(&game, "OOTRR.AP.Recv.", REC) == 1);
    fake_named(&game, "OOTRR.AP.Got.", REC, 1);
    fake_named(&game, "", "OOTRR.AP.Pending", 0);
    for (int i = 0; i < 3; i++) tick(1000);
    CHECK(fake_named_value(&game, "", "Test.Owed.Cow") == 1);
    ap_session_free(&ses);
    start(1);   /* done in this save: nothing is given */
    CHECK(fake_named_value(&game, "OOTRR.AP.Recv.", REC) == 0);
    ap_session_free(&ses);
}
