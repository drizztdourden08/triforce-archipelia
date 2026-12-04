/* Archipelia flag tool: "!flag" is left by the controller's thread and set on the game's thread by the game's own setter */
#include "ap_flag_tool.h"
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include "ap_flag_parse.h"
#include "ap_gamedata.h"
#include "ap_link.h"
#include "ap_names.h"
#include "oot_gamedata.h"

static atomic_flag lock = ATOMIC_FLAG_INIT;
static char asked[200];   /* (under the lock) the arguments left, "" none */

void ap_flag_command(const char *args) {
    while (atomic_flag_test_and_set(&lock)) {}
    snprintf(asked, sizeof asked, "%s", args);
    atomic_flag_clear(&lock);
}

void ap_flag_tick(Ctx *c) {
    static int pending;   /* (the game's thread only) */
    static char text[200];
    if (!pending && !atomic_flag_test_and_set(&lock)) {
        if (asked[0]) memcpy(text, asked, sizeof text), asked[0] = 0, pending = 1;
        atomic_flag_clear(&lock);
    }
    if (!pending) return;
    char name[160];
    int v = 0;
    const char *why = ap_flag_parse(text, ap_link_run_seed(), name, sizeof name, &v);
    if (why) {
        pending = 0;
        hos_log("flag-tool: refused: %s", why);
        return;
    }
    ApGameData gd;
    ap_gamedata_oot(c, &gd);
    if (gd.ready(gd.self) != 1) return;   /* (kept until a save is loaded and no map is loading) */
    pending = 0;
    const uint32_t hash = oot_murmur3(name);
    const int old = gd.get_bool(gd.self, hash);
    if (old < 0) hos_log("flag-tool: refused %s: not a game bool (no such flag)", name);
    else if (!gd.set_bool(gd.self, hash, v)) hos_log("flag-tool: refused %s: the game's setter did not run", name);
    else hos_log("flag-tool: set %s = %d (was %d)", name, v, old);
}
