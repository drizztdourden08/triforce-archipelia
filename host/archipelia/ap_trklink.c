/* Archipelia: the Tracker's local watch on the game thread (see ap_trklink.h) */
#include "ap_trklink.h"
#include "ap_gamedata.h"
#include "ap_trkwatch.h"
#include "ap_wire.h"
#include "oot_gamedata.h"

/* gpu/vk/vk_api.h HOS_OPT_AP_TRK_DOWN, HOS_OPT_AP_TRK_UP, HOS_OPT_AP_TRK_ACTIVE (the same numbers) */
enum { AP_OPT_TRK_DOWN = 609, AP_OPT_TRK_UP = 610, AP_OPT_TRK_ACTIVE = 611 };
#define AP_TRK_DOWN_PER_TICK 16384   /* (as the room's channel: a list of a few thousand locations takes a few frames) */

int rx_option(int id, int otherwise);
void rx_option_set(int id, int value);

static ApTrkWatch watch;
static int ready;
static char line[AP_WIRE_LINE_MAX];
static size_t line_len;
static int line_over;

static void take_byte(int byte) {
    if (byte != '\n') {
        if (line_len + 1 < sizeof line) line[line_len++] = (char)byte;
        else line_over = 1;
        return;
    }
    line[line_len] = 0;
    if (!line_over && line_len) ap_trkwatch_line(&watch, line);   /* (a longer line cannot come: the renderer cuts its own) */
    line_len = 0, line_over = 0;
}

void ap_trklink_tick(Ctx *c, int64_t now_ns) {
    if (!rx_option(AP_OPT_TRK_ACTIVE, 0)) {   /* (no local seed listed: one option call, nothing else) */
        if (ready) ap_trkwatch_free(&watch), ready = 0, line_len = 0, line_over = 0;
        return;
    }
    if (!ready) ap_trkwatch_init(&watch), ready = 1;
    for (int taken = 0; taken < AP_TRK_DOWN_PER_TICK; taken++) {
        const int byte = rx_option(AP_OPT_TRK_DOWN, 0);
        if (byte <= 0) break;
        take_byte(byte);
    }
    if (ap_trkwatch_due(&watch, now_ns)) {
        ApGameData gd;
        ap_gamedata_oot(c, &gd);
        ap_trkwatch_tick(&watch, &gd, oot_save_loaded(c), now_ns);
    }
    for (int byte; (byte = ap_trkwatch_pop(&watch)) >= 0;) rx_option_set(AP_OPT_TRK_UP, byte);
}
