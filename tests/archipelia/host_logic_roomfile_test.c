/* Archipelia host logic test: the room file round trip and crash counting. */
#include "host_logic_test.h"

void test_roomfile(void) {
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

void test_crashes(void) {
    const char *dir = getenv("AP_TEST_DIR") ? getenv("AP_TEST_DIR") : ".";
    char path[512], line[64];
    snprintf(path, sizeof path, "%s/archipelia-%s.txt", dir, KEY);
    remove(path);
    for (int run = 0; run < 3; run++) {   /* the game closes (no X) while a record is being handed over */
        begin(1);
        snprintf(line, sizeof line, "S\t%s\t1", KEY);
        send_line(line);
        snprintf(line, sizeof line, "D\t%s\t0", REC);
        send_line(line);
        send_line("E");
        drain();
        tick(1000);
        ses.active = 0;   /* power loss: no ap_session_end, the room file stays as it was */
        ap_session_free(&ses);
    }
    begin(1);
    snprintf(line, sizeof line, "S\t%s\t1", KEY);
    send_line(line);
    snprintf(line, sizeof line, "D\t%s\t0", REC);
    send_line(line);
    drain();
    CHECK(has("I\t") || ses.sh.room.n_skipped >= 1);   /* set aside after CRASHES */
    ap_session_end(&ses);
    ap_session_free(&ses);
    remove(path);
}
