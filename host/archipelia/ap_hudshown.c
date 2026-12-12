/* Archipelia: whether the game shows its HUD, told to the renderer each frame so the on-screen tracker hides and comes back
   with it (HOS_OPT_AP_HUD_UP). Read from UIPlayerStatusScreen (hearts, magic, items) by the rule the game draws it by,
   f_8379bc90 (every screen's draw, vtable +0x148): its visible flag on, not frozen, updated once, and neither closed nor
   closed at once. An event hides a screen by that flag (f_8019c4b0, SeqOneShotSetScreenVisible) or by closing it
   (f_802f6990 asks, f_802f8af0 starts its Out). A HUD that starts to leave counts as gone.
   A closed screen is no longer updated (f_802f1380 takes it off the list): the renderer lets the last word go stale */
#include "ap_hudshown.h"
#include <stdatomic.h>
#include <stdlib.h>
#include "ap_guest.h"
#include "ap_hudtrace.h"
#include "../../gpu/vk/vk_api.h"

int rx_option(int id, int otherwise);
void rx_option_set(int id, int value);

#define STATUS_VTABLE 0x84c0b710ULL   /* UIPlayerStatusScreen */

enum { CLOSED = 0, CLOSING = 3, CLOSED_AT_ONCE = 2, UPDATED = 0x10, CLOSED_DIRECT = 0x2000 };

static int drawn(const ApHudRaw *r) {   /* f_8379bc90's own test */
    const int flags = ap_hud_flags(r);
    return r->visible == 1 && !(r->frozen & 1) && (flags & UPDATED) && !(flags & CLOSED_DIRECT) &&
           r->state != CLOSED && r->close_mode != CLOSED_AT_ONCE;
}

static int trace_on(void) {
    static atomic_int on = -1;
    int v = atomic_load_explicit(&on, memory_order_relaxed);
    if (v < 0) {
        const char *e = getenv("HOS_AP_HUD_TRACE");
        v = e && e[0] == '1';
        atomic_store_explicit(&on, v, memory_order_relaxed);
    }
    return v;
}

void ap_hudshown_screen(uint64_t screen, uint64_t vtable) {
    const int trace = trace_on();
    if (vtable != STATUS_VTABLE) {
        if (trace) ap_hudtrace_other();
        if (trace && (vtable == AP_EVENT_FADE || vtable == AP_LOADING_FADE)) ap_hudtrace_fade(screen, vtable);
        return;
    }
    const int wanted = rx_option(HOS_OPT_AP_HUD_WANT, 0);
    if (!wanted && !trace) return;
    ApHudRaw r;
    if (!ap_peek(screen + AP_HUD_RAW_AT, &r, sizeof r)) return;
    const int up = drawn(&r) && r.state != CLOSING && r.request >= 0;
    if (wanted) rx_option_set(HOS_OPT_AP_HUD_UP, up);
    if (trace) ap_hudtrace_status(screen, &r, up);
}
