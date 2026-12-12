/* Archipelia: the host's two entry points. The tick moves bytes between the renderer's channel (option ids 600 to 602) and
   the session; everything it decides is in ap_session.c. Game thread only (the game's menus and Link's update). */
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include "ap_link.h"
#include "ap_flag_tool.h"
#include "ap_gamedata.h"
#include "ap_lizalfos_flags.h"
#include "ap_lizalfos_map.h"
#include "ap_statues.h"
#include "ap_mapcompass.h"
#include "ap_names.h"
#include "ap_osfs.h"
#include "ap_session.h"
#include "ap_slothook.h"
#include "ap_hudfeed.h"
#include "ap_trklink.h"
#include "oot_gamedata.h"

/* the ids P3 adds to gpu/vk/vk_api.h (HOS_OPT_AP_UP, HOS_OPT_AP_DOWN, HOS_OPT_AP_ACTIVE); the same numbers, kept here so
   this folder compiles before that edit lands */
enum { AP_OPT_UP = 600, AP_OPT_DOWN = 601, AP_OPT_ACTIVE = 602 };
#define AP_DOWN_PER_TICK 16384
#define AP_MIN_GAP_NS 4000000LL   /* (a frame is longer: the menus' screens and Link's update count once) */
#define AP_PLAY_EVERY_NS 100000000LL   /* (the slot gate's look at whether a save is loaded: ap_slotgate_play) */

int rx_option(int id, int otherwise);
void rx_option_set(int id, int value);

static ApSession session;
static ApBindGate bind_gate;   /* (this run's save file: ap_bindgate.h) */
static char mod_seed[13];      /* the seed of the `~Archipelia` mod that is on, "" none */
static char mods_dir[1024];    /* the mods folder, "" unknown (hos_archipelia_start) */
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

/* No room joined, a seed's mod on: the save file played with it is bound to that seed, and the save in play judged
   (ap_slotgate.h: what it writes keeps the seed), four times a second, so a room of another seed never sends its checks.
   The verdict is logged when it changes */
static void bind_offline(Ctx *c, int64_t now_ns) {
    static int64_t next_ns;
    static int logged = AP_BIND_FREE;
    if (!mod_seed[0] || !bind_gate.on || now_ns < next_ns) return;
    next_ns = now_ns + AP_STATE_EVERY_NS;
    ApGameData gd;
    ap_gamedata_oot(c, &gd);
    if (!gd.ready(gd.self)) return;
    const int linked = gd.get_bool(gd.self, AP_HASH_SEED(mod_seed));
    if (linked < 0) return;
    ap_bindgate_check(&bind_gate, mod_seed, linked == 1, NULL);
    if (bind_gate.verdict == logged) return;
    logged = bind_gate.verdict;
    if (logged == AP_BIND_OURS) hos_log("archipelia: this save file and its save in play are the seed %s's", mod_seed);
    else hos_log("archipelia: %s", bind_gate.why);
}

/* A `remove` seed holds no map or compass (ap_mapcompass.h), with a room joined or not */
static void hold_mapcompass(Ctx *c, int64_t now_ns) {
    static ApMapCompass mc = {-1, 0, 0, 0};
    if (!mods_dir[0]) return;
    ApGameData gd;
    ApFs fs;
    ap_gamedata_oot(c, &gd);
    ap_osfs_real(&fs);
    const int cleared = ap_mapcompass_tick(&mc, &gd, &fs, mods_dir, now_ns);
    if (cleared) hos_log("archipelia: the seed removes maps and compasses: %d map and compass flag(s) cleared", cleared);
}

/* A seed's mod on, its map file has the Dodongo's Cavern Lizalfos standing (ap_lizalfos_map.h) and a save is in play: both
   rooms' saved values are true, so the pair is there from either door (ap_lizalfos_flags.h) */
static void hold_lizalfos(Ctx *c, int64_t now_ns) {
    static ApLizalfosFlags lf;
    if (!mod_seed[0] || !ap_lizalfos_map_ok()) return;
    ApGameData gd;
    ap_gamedata_oot(c, &gd);
    const int set = ap_lizalfos_flags_tick(&lf, &gd, oot_save_loaded(c), now_ns);
    if (set) hos_log("archipelia: Dodongo's Cavern's Lizalfos rooms: %d saved value(s) set so the pair stands from either door", set);
}

static void tick(Ctx *c, int64_t now_ns) {
    static int64_t play_ns;   /* (whether a save is loaded, ten times a second, before the checks below judge it) */
    if (ap_slots()->on && (now_ns < play_ns || now_ns - play_ns >= AP_PLAY_EVERY_NS))
        play_ns = now_ns, ap_slotgate_play(ap_slots(), oot_save_loaded(c));
    hold_mapcompass(c, now_ns);
    hold_lizalfos(c, now_ns);
    ap_hudfeed_tick(c, now_ns);   /* (the on-screen tracker's values: idle unless a category is on) */
    ap_trklink_tick(c, now_ns);   /* (the Tracker's local watch: its own channel, idle unless a local seed is listed) */
    if (!rx_option(AP_OPT_ACTIVE, 0)) {   /* (the service wants no host side: one option call, nothing else) */
        if (was_active) {
            was_active = 0;
            ap_session_end(&session);
            line_len = line_over = 0;
        }
        bind_offline(c, now_ns);
        return;
    }
    if (!session_ready) {
        ap_session_init(&session, ap_osfs_room_path, NULL);
        ap_session_set_bind(&session, &bind_gate);
        session_ready = 1;
    }
    was_active = 1;
    ApGameData gd;
    ap_gamedata_oot(c, &gd);
    for (int taken = 0; taken < AP_DOWN_PER_TICK; taken++) {
        const int byte = rx_option(AP_OPT_DOWN, 0);
        if (byte <= 0) break;
        take_byte(&gd, byte, now_ns);
    }
    ap_session_tick(&session, &gd, now_ns);
    static char goal_logged[sizeof session.sh.seed_key];   /* (the goal flag the watch reads, said once per seed: "!flag goal") */
    if (session.active && strcmp(goal_logged, session.sh.seed_key)) {
        snprintf(goal_logged, sizeof goal_logged, "%s", session.sh.seed_key);
        hos_log("archipelia: the watch reads the goal flag OOTRR.Goal.%s", goal_logged);
    }
    for (int byte; (byte = ap_session_pop(&session)) >= 0;) rx_option_set(AP_OPT_UP, byte);
}

/* Called from each menu screen's update (the title and the file select included: host/oot_menu.c) and from Link's update,
   which can be different guest workers: one at a time, and not twice in one frame. */
void hos_archipelia_tick(Ctx *c, int64_t now_ns) {
    ap_flag_tick(c);   /* (the flag tool's ask, kept in its own file) */
    static atomic_flag busy = ATOMIC_FLAG_INIT;
    static int64_t last_ns;
    if (atomic_flag_test_and_set(&busy)) return;
    if (now_ns < last_ns || now_ns - last_ns >= AP_MIN_GAP_NS) {   /* (last_ns is read and written under the flag only) */
        last_ns = now_ns;
        tick(c, now_ns);
    }
    atomic_flag_clear(&busy);
}

const char *ap_link_run_seed(void) {
    return was_active && session_ready && session.active && session.sh.seed_key[0] ? session.sh.seed_key : mod_seed;
}

void hos_archipelia_start(const char *image_path) {
    (void)image_path;
    ApBindIo io;
    const int known = ap_osfs_bind_io(&io);
    ap_bindgate_init(&bind_gate, known ? &io : NULL, known && ap_osfs_had_save());
    ApBindIo slots_io;
    ap_slotgate_init(ap_slots(), ap_osfs_slots_io(&slots_io) ? &slots_io : NULL);
    bind_gate.slots = ap_slots();
    char game[1024], mods[1024];
    ApFs fs;
    if (!ap_osfs_game_dir(game, sizeof game) || !ap_osfs_mods_dir(mods, sizeof mods)) return;
    ap_osfs_real(&fs);
    snprintf(mods_dir, sizeof mods_dir, "%s", mods);
    const int renames = ap_modswitch_apply(&fs, game, mods);
    if (renames >= 0) hos_log("archipelia: mod switch done, %d folder(s) renamed", renames);
    ap_modswitch_unfinished(&fs, mods);
    if (ap_modswitch_active(&fs, mods, mod_seed)) hos_log("archipelia: the seed %s's mod is on", mod_seed);
}

/* hos_main.c, once the mods are indexed, with a seed's mod on: the Lizalfos rooms' map file (ap_lizalfos_map.h) and the
   statues' push speed (ap_statues.h) */
void hos_archipelia_maps(void) {
    if (mod_seed[0]) ap_lizalfos_map_start(mod_seed), ap_statues_start(mod_seed);
}
