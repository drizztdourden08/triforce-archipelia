/* Archipelia: the game's pause panel (Key Items, Threads of Time, Map: pages 0, 1, 2) stepped to the page the Tracker was left
   toward (I-116; docs/archipelia/tracker.md, Placement). The renderer keeps the Tracker up meanwhile and says the page it waits
   for (option HOS_OPT_AP_GOTO: the page + 1, 0 none); the L or R that gets there is given to the game at its own reads of the
   pad, after the buttons the player still holds from the Tracker were taken out (nn_hid.c mods_input), so the press that left
   the Tracker neither hides this one nor turns a page itself. One press a page: the next once the page has come and settled
   (a press while a page slides in is lost, host/oot_menu.c's tab_goal), again after RETRY_NS if none came */
#include <stdatomic.h>
#include "../hos.h"
#include "ap_panelstep.h"
#include "../../gpu/vk/vk_api.h"

int rx_option(int id, int otherwise);

enum { BTN_L = 6, BTN_R = 7, PAGES = 3 };   /* (nn_hid.c's B_L and B_R) */
#define PRESS_NS 75000000LL
#define SETTLE_NS 250000000LL
#define RETRY_NS 900000000LL
#define FRESH_NS 250000000LL

static _Atomic int page_now = -1;
static _Atomic int64_t page_seen, page_came;

void hos_archipelia_panel_page(int page, int64_t now) {
    if (page != atomic_load(&page_now) || now - atomic_load(&page_seen) > FRESH_NS) atomic_store(&page_came, now);
    atomic_store(&page_now, page), atomic_store(&page_seen, now);
}

void hos_archipelia_panel_pad(uint64_t *buttons) {
    static int64_t pressed;      /* (the pad's reads are one thread's at a time) */
    static int from = -1, way;
    const int want = rx_option(HOS_OPT_AP_GOTO, 0) - 1, cur = atomic_load(&page_now);
    const int64_t now = hos_now_ns();
    if (want < 0 || want >= PAGES) {
        from = -1;
        return;
    }
    *buttons &= ~(1ULL << BTN_L | 1ULL << BTN_R);
    if (cur < 0 || now - atomic_load(&page_seen) > FRESH_NS) return;
    if (cur != want && now - atomic_load(&page_came) > SETTLE_NS && (from != cur || now - pressed > RETRY_NS)) {
        from = cur, pressed = now, way = want < cur ? BTN_L : BTN_R;
        hos_log("archipelia: the panel's page %d toward %d: %s", cur, want, way == BTN_L ? "L" : "R");
    }
    if (from >= 0 && now - pressed < PRESS_NS) *buttons |= 1ULL << way;
}
