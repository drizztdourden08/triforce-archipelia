/* Archipelia host logic test: host/archipelia's logic (session, watch, deliver, deathlink, roomfile, modswitch) against a fake game, a fake
   clock and a fake file system. No game, no windows.h. Prints "host logic ok" when every check held. One program: the parts are
   in host_logic_*_test.c, run here in order (they share the room file). */
#include "host_logic_test.h"

int main(void) {
    test_state();
    test_locations();
    test_int_flag_location();
    test_goal();
    test_deliver();
    test_deliver_retry_and_aside();
    test_deliver_cut_off();
    test_deliver_waits_for_event();
    test_owed();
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
