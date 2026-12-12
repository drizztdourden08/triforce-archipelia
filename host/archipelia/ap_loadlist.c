/* Archipelia: the game's Load list in a run (see ap_loadlist.h) */
#include "ap_loadlist.h"
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include "../../gpu/vk/vk_api.h"   /* HOS_OPT_AP_LOAD_* */
#include "ap_caption.h"
#include "ap_link.h"
#include "ap_loadorder.h"
#include "ap_loadscreen.h"
#include "ap_loadtrace.h"
#include "ap_osfs.h"
#include "ap_panel_names.h"
#include "ap_slothook.h"

#define REOPEN_NS 500000000LL   /* (not seen this long: the list was shut, and what it shows is read again when it opens) */
#define FRESH_NS 100000000LL

void rx_option_set(int id, int value);

static struct {
    uint64_t screen;
    int64_t seen_ns;
    int places;           /* the entries it had when its saves were read */
    int saves;            /* the saves with a known time (ap_load_order), -1 their order is not known */
    int slot_of[AP_SLOTS];
    ApSlotSeeds seeds;
    int logged;
} list;
static atomic_int refused_slot = -1;   /* (the cursor's entry, refused: its slot; -1 not refused) */
static _Atomic int64_t refused_ns;

/* the saves' order (their captions' times) and the slots' seeds, as they are on the disk when the list opens */
static void learn(void) {
    list.saves = -1;
    char dir[1024], path[1100], sep;
    if (!ap_slotgate_seeds(ap_slots(), &list.seeds) || !ap_osfs_slots_dir(dir, sizeof dir, &sep)) return;
    ApFs fs;
    ap_osfs_real(&fs);
    int64_t time[AP_SLOTS] = {0};
    int present[AP_SLOTS] = {0};
    for (int s = 0; s < AP_SLOTS; s++) {
        char head[8192];   /* (the time is in the table before the picture, about 1.4 KB in) */
        snprintf(path, sizeof path, "%s%cslot_%02d%ccaption.sav", dir, sep, s, sep);
        const int n = fs.read(fs.user, path, head, sizeof head);
        if (n <= 0) continue;
        present[s] = 1;
        time[s] = ap_caption_time((const unsigned char *)head, (size_t)n);
    }
    list.saves = ap_load_order(time, present, list.slot_of);
}

static int units(float v) {
    const long u = lroundf(v) + 4096;
    return u < 0 ? 0 : u > 8191 ? 8191 : (int)u;
}

/* to the renderer: each place's box and mark, then their number (the frame's marks are whole) */
static void publish(const ApLoadScreen *ls, const int *mark) {
    for (int p = 0; p < ls->n; p++) {
        const ApLoadPlace *q = &ls->place[p];
        rx_option_set(HOS_OPT_AP_LOAD_X, p | units(q->x0) << 4 | units(q->x1) << 17);
        rx_option_set(HOS_OPT_AP_LOAD_Y, p | units(q->y0) << 4 | units(q->y1) << 17);
        rx_option_set(HOS_OPT_AP_LOAD_MARK, p | (q->boxed ? mark[p] : AP_PLACE_NONE) << 4 | (int)(q->alpha * 255.0f + 0.5f) << 8);
    }
    rx_option_set(HOS_OPT_AP_LOAD_COUNT, ls->n);
}

/* the slot place p shows, -1 an empty entry or no known order (Archipelia, I-93) */
static int place_slot(int places, int p) { return ap_place_slot(list.slot_of, list.saves, places, p); }

/* once an opening, when every entry has its box: which save each shows, what it is to the run, where it is */
static void log_list(const ApLoadScreen *ls, const int *mark, const char *seed) {
    static const char *const what[] = {"-", "this seed's", "refused"};
    if (list.logged) return;
    if (list.saves < 0 || list.saves > ls->n) {   /* (Archipelia, I-93: fewer saves than entries is the empty entries) */
        list.logged = 1;
        hos_log("archipelia: the Load list has %d entries and the save folder %d saves with a known time (-1: a time not read, "
                "or no folder; more saves than entries): no entry is marked or refused (the host's slot gate still refuses another seed's save)", ls->n, list.saves);
        return;
    }
    for (int p = 0; p < ls->n; p++)
        if (!ls->place[p].boxed) return;
    list.logged = 1;
    char line[1536];
    int at = snprintf(line, sizeof line, "archipelia: the Load list in the run of seed %s, top first:", seed);
    for (int p = ls->n - 1; p >= 0 && at < (int)sizeof line - 96; p--) {
        const ApLoadPlace *q = &ls->place[p];
        const int slot = place_slot(ls->n, p);
        char name[16] = "empty";
        if (slot >= 0) snprintf(name, sizeof name, "slot_%02d", slot);
        at += snprintf(line + at, sizeof line - (size_t)at, " place %d %s %s (box x %.0f..%.0f y %.0f..%.0f);", p,
                       name, what[mark[p]], q->x0, q->x1, q->y0, q->y1);
    }
    hos_log("%s", line);
}

void ap_loadlist_tick(uint64_t screen) {
    static atomic_flag busy = ATOMIC_FLAG_INIT;
    if (!ap_loadscreen_is(screen) || atomic_flag_test_and_set(&busy)) return;
    const int64_t now = hos_now_ns();
    ApLoadScreen ls;
    ap_loadscreen_read(screen, &ls);
    if (screen != list.screen || ls.n != list.places || now - list.seen_ns > REOPEN_NS || now < list.seen_ns) {
        list.screen = screen, list.places = ls.n, list.logged = 0;
        learn();
    }
    list.seen_ns = now;
    const char *seed = ap_link_run_seed();
    int mark[AP_LOAD_PLACES] = {0};
    if (seed[0]) {
        for (int p = 0; p < ls.n; p++) mark[p] = ap_place_mark(&list.seeds, place_slot(ls.n, p), seed);
        publish(&ls, mark);
        log_list(&ls, mark, seed);
    }
    const int refused = ls.has_cursor && ls.focused >= 0 && mark[ls.focused] == AP_PLACE_REFUSED;
    atomic_store(&refused_slot, refused ? place_slot(ls.n, ls.focused) : -1);
    atomic_store(&refused_ns, now);
    atomic_flag_clear(&busy);
}

int ap_loadlist_refused_focus(int *slot) {
    const int s = atomic_load(&refused_slot);
    const int64_t at = atomic_load(&refused_ns), now = hos_now_ns();
    if (s < 0 || now - at > FRESH_NS || now < at) return 0;
    if (slot) *slot = s;
    return 1;
}

/* host/oot_menu.c, each menu screen's update (ap_link.h) */
void hos_archipelia_menu_tick(uint64_t screen) {
    ap_loadtrace_tick(screen);
    ap_loadlist_tick(screen);
    ap_panel_names_tick(screen);   /* (the pause panel's header names, for the Tracker's header: ap_panel_names.c) */
}
