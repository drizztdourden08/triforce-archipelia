/* Archipelia host logic test: the shared fixtures (see host_logic_test.h). */
#include "host_logic_test.h"

int failed;
FakeGame game;
ApGameData gd;
ApSession ses;
int64_t now;
char up[65536];

static int room_path(void *user, const char *key, char *out, size_t cap) {
    (void)user;
    snprintf(out, cap, "%s/archipelia-%s.txt", getenv("AP_TEST_DIR") ? getenv("AP_TEST_DIR") : ".", key);
    return 1;
}

const char *drain(void) {
    size_t n = 0;
    for (int b; n + 1 < sizeof up && (b = ap_session_pop(&ses)) >= 0;) up[n++] = (char)b;
    up[n] = 0;
    return up;
}
int has(const char *text) { return strstr(up, text) != NULL; }
int count(const char *text) {
    int n = 0;
    for (const char *p = up; (p = strstr(p, text)); p++) n++;
    return n;
}
void send_line(const char *line) { char copy[512]; snprintf(copy, sizeof copy, "%s", line); ap_session_line(&ses, &gd, copy, now); }
void tick(int64_t seconds_ms) { now += seconds_ms * 1000000LL; ap_session_tick(&ses, &gd, now); }

void begin(int seed_flag) {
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
