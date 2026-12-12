/* Archipelia: what the game does to its HUD, logged (HOS_AP_HUD_TRACE=1, read by ap_hudshown.c): one line each time the judged
   state changes, and one each time a value changes, the ones judged by and the others that could hide it. Reads only */
#include "ap_hudtrace.h"
#include <stdatomic.h>
#include <string.h>
#include "ap_guest.h"

#define STOPPED_NS 100000000LL   /* (no update for this long: stopped) */

/* A layout's root pane, its panes' first (f_80229650(wrapper + 0x40)): visible as f_8022aea0 sets it, alpha as f_802f8ac0 */
typedef struct Root { int32_t mode, visible, alpha; } Root;   /* (the In or Out it is at, its visible bit, hundredths) */
typedef struct Seen {
    ApHudRaw raw;
    uint8_t pad;
    int32_t updater[3];      /* the updater's pauses by screen number, +0xdc, +0xe0, +0xe4 */
    Root screen, hearts;     /* the whole screen's layout, and its hearts' (screen + 0x318) */
    int32_t setting;         /* +0x389, +0x38a: the game's own HUD setting hides parts by itself, all of it */
} Seen;

static _Atomic int64_t last_ns;   /* the HUD's last update, 0: told stopped */

static Root root_of(uint64_t wrapper) {
    Root r = {-1, -1, -1};
    uint8_t mode;
    uint32_t flags;
    float alpha;
    const uint64_t pane = ap_peek64(ap_peek64(wrapper + 0x80) + 0x100);
    if (ap_peek(wrapper + 0x3a, &mode, 1)) r.mode = mode;
    if (pane && ap_peek(pane + 0xa8, &flags, 4)) r.visible = flags & 1;
    if (pane && ap_peek(pane + 0x74, &alpha, 4) && alpha >= 0.0f && alpha <= 100.0f) r.alpha = (int32_t)(alpha * 100.0f + 0.5f);
    return r;
}

static void look(uint64_t screen, const ApHudRaw *raw, Seen *s) {
    memset(s, 0, sizeof *s);   /* (compared whole) */
    s->raw = *raw;
    s->raw.flags[0] &= 0x10, s->raw.flags[1] &= 0x20;   /* (the two judged by: others turn at each update) */
    const uint64_t updater = ap_peek64(screen + 0x20);
    static const int at[3] = {0xdc, 0xe0, 0xe4};
    for (int i = 0; i < 3; i++) ap_peek(updater + at[i], &s->updater[i], 4);
    s->screen = root_of(ap_peek64(screen + 0x28));
    s->hearts = root_of(ap_peek64(ap_peek64(screen + 0x318) + 0x20));
    uint8_t setting[2] = {0};
    if (ap_peek(screen + 0x389, setting, 2)) s->setting = setting[0] | setting[1] << 8;
}

void ap_hudtrace_status(uint64_t screen, const ApHudRaw *r, int up) {
    static atomic_flag busy = ATOMIC_FLAG_INIT;
    static Seen was;
    static uint64_t screen_was;
    static int up_was = -1;
    if (!atomic_load(&last_ns)) hos_log("archipelia hud trace: the HUD's update runs");
    atomic_store(&last_ns, hos_now_ns());
    if (atomic_flag_test_and_set(&busy)) return;
    Seen now;
    look(screen, r, &now);
    if (screen != screen_was || memcmp(&now, &was, sizeof now)) {
        hos_log("archipelia hud trace: screen %#llx state %d request %d close %d visible %d frozen %d other %d %d %d %d flags %#x | "
                "updater %d %d %d | root in/out %d visible %d alpha %d | hearts in/out %d visible %d alpha %d | setting auto %d off %d",
                (unsigned long long)screen, r->state, r->request, r->close_mode, r->visible, r->frozen, r->other[0], r->other[1],
                r->other[2], r->other[3], ap_hud_flags(r), now.updater[0], now.updater[1], now.updater[2], now.screen.mode,
                now.screen.visible, now.screen.alpha, now.hearts.mode, now.hearts.visible, now.hearts.alpha,
                now.setting & 0xff, now.setting >> 8);
        was = now, screen_was = screen;
    }
    if (up != up_was) hos_log("archipelia hud trace: the HUD is %s", up ? "UP" : "DOWN"), up_was = up;
    atomic_flag_clear(&busy);
}

void ap_hudtrace_other(void) {
    int64_t last = atomic_load(&last_ns);
    if (!last || hos_now_ns() - last < STOPPED_NS) return;
    if (atomic_compare_exchange_strong(&last_ns, &last, 0))
        hos_log("archipelia hud trace: the HUD's update stopped (the overlay hides with no word of it)");
}

/* A fade screen's update, just run: its state, and its root pane's alpha and visible bit */
void ap_hudtrace_fade(uint64_t screen, uint64_t vtable) {
    static _Atomic uint64_t was[2];
    const int loading = vtable == AP_LOADING_FADE;
    ApHudRaw r;
    if (!ap_peek(screen + AP_HUD_RAW_AT, &r, sizeof r)) return;
    const Root root = root_of(ap_peek64(screen + 0x28));
    const uint64_t now = 1ull << 63 | (uint64_t)r.state << 40 | (uint64_t)r.close_mode << 32 | (uint64_t)r.visible << 24 |
                         (uint64_t)(root.mode & 15) << 16 | (uint64_t)(root.visible & 1) << 12 | (uint64_t)(root.alpha & 0xff);
    if (atomic_exchange(&was[loading], now) == now) return;
    hos_log("archipelia hud trace: %s fade %#llx state %d request %d close %d visible %d frozen %d flags %#x | root in/out %d "
            "visible %d alpha %d", loading ? "loading" : "event", (unsigned long long)screen, r.state, r.request, r.close_mode,
            r.visible, r.frozen, ap_hud_flags(&r), root.mode, root.visible, root.alpha);
}
