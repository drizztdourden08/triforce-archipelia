/* Archipelia: the host's two entry points. The tick moves bytes between the renderer's channel (option ids 600 to 602) and
   the session; everything it decides is in ap_session.c. Game thread only (the game's menus and Link's update). */
#include <stdatomic.h>
#include "ap_link.h"
#include "ap_gamedata.h"
#include "ap_osfs.h"
#include "ap_session.h"
#include "oot_gamedata.h"

/* the ids P3 adds to gpu/vk/vk_api.h (HOS_OPT_AP_UP, HOS_OPT_AP_DOWN, HOS_OPT_AP_ACTIVE); the same numbers, kept here so
   this folder compiles before that edit lands */
enum { AP_OPT_UP = 600, AP_OPT_DOWN = 601, AP_OPT_ACTIVE = 602 };
#define AP_DOWN_PER_TICK 16384
#define AP_MIN_GAP_NS 4000000LL   /* (a frame is longer: the menus' screens and Link's update count once) */

int rx_option(int id, int otherwise);
void rx_option_set(int id, int value);

static ApSession session;
static int session_ready, was_active;
static char line[AP_WIRE_LINE_MAX];
static size_t line_len;
static int line_over;

/* one down byte: a '\n' completes a line; a line over the limit is dropped whole, with an `I` line */
static void take_byte(const ApGameData *gd, int byte, int64_t now) {
    if (byte != '\n') {
        if (line_len + 1 < sizeof line) line[line_len++] = (char)byte;
        else line_over = 1;
        return;
    }
    if (line_over) ap_out_info(&session.sh.out, "a line longer than %d bytes from the menu was dropped", AP_WIRE_LINE_MAX);
    else if (line_len) {
        if (line[line_len - 1] == '\r') line_len--;
        line[line_len] = 0;
        ap_session_line(&session, gd, line, now);
    }
    line_len = 0;
    line_over = 0;
}

static void tick(Ctx *c, int64_t now_ns) {
    if (!rx_option(AP_OPT_ACTIVE, 0)) {   /* (the service wants no host side: one option call, nothing else) */
        if (was_active) {
            was_active = 0;
            ap_session_end(&session);
            line_len = line_over = 0;
        }
        return;
    }
    if (!session_ready) ap_session_init(&session, ap_osfs_room_path, NULL), session_ready = 1;
    was_active = 1;
    ApGameData gd;
    ap_gamedata_oot(c, &gd);
    for (int taken = 0; taken < AP_DOWN_PER_TICK; taken++) {
        const int byte = rx_option(AP_OPT_DOWN, 0);
        if (byte <= 0) break;
        take_byte(&gd, byte, now_ns);
    }
    ap_session_tick(&session, &gd, now_ns);
    for (int byte; (byte = ap_session_pop(&session)) >= 0;) rx_option_set(AP_OPT_UP, byte);
}

/* Called from each menu screen's update (the title and the file select included: host/oot_menu.c) and from Link's update,
   which can be different guest workers: one at a time, and not twice in one frame. */
void hos_archipelia_tick(Ctx *c, int64_t now_ns) {
    static atomic_flag busy = ATOMIC_FLAG_INIT;
    static int64_t last_ns;
    if (atomic_flag_test_and_set(&busy)) return;
    if (now_ns < last_ns || now_ns - last_ns >= AP_MIN_GAP_NS) {   /* (last_ns is read and written under the flag only) */
        last_ns = now_ns;
        tick(c, now_ns);
    }
    atomic_flag_clear(&busy);
}

void hos_archipelia_start(const char *image_path) {
    (void)image_path;
    char game[1024], mods[1024];
    ApFs fs;
    if (!ap_osfs_game_dir(game, sizeof game) || !ap_osfs_mods_dir(mods, sizeof mods)) return;
    ap_osfs_real(&fs);
    const int renames = ap_modswitch_apply(&fs, game, mods);
    if (renames >= 0) hos_log("archipelia: mod switch done, %d folder(s) renamed", renames);
}
