/* Archipelia: the game's Load list read from its memory (see ap_loadscreen.h) */
#include "ap_loadscreen.h"
#include <string.h>
#include "ap_guest.h"

int ap_loadscreen_is(uint64_t screen) { return screen && ap_peek64(screen) == AP_LOAD_LIST_VTABLE; }

/* The button's hit box (button+0x58): its global matrix at +0x28 (3 x 4 by column: the scale at [0] and [4], the
   translation at [9] and [10]; all 0 while its page is not shown), its rectangle at +0x84 (x, y, w, h about its origin),
   its alpha at +0x78 */
static void box_of(ApLoadPlace *p) {
    float m[12], b[4], alpha = 0;
    const uint64_t box = ap_peek64(p->button + 0x58);
    if (!ap_peek(box + 0x28, m, sizeof m) || !ap_peek(box + 0x84, b, sizeof b)) return;
    if (!(m[0] > 1e-3f) || !(m[4] > 1e-3f) || !(b[2] > 0) || !(b[3] > 0)) return;
    p->x0 = m[9] + m[0] * b[0], p->x1 = m[9] + m[0] * (b[0] + b[2]);
    p->y0 = m[10] + m[4] * b[1], p->y1 = m[10] + m[4] * (b[1] + b[3]);
    p->boxed = 1;
    p->alpha = ap_peek(box + 0x78, &alpha, 4) && alpha >= 0.0f && alpha <= 1.0f ? alpha : 1.0f;   /* (as oot_menu.c's Mods entry reads it) */
}

/* the button the screens' focus manager has its cursor on, if that is on this screen: 0 none. -1: no manager read */
static int64_t cursor_button(uint64_t screen) {
    const uint64_t mgr = ap_peek64(ap_peek64(screen + 32) + 96);
    if (!mgr) return -1;
    for (int k = 0; k < 2; k++) {
        const uint64_t ctrl = ap_peek64(mgr + 40 + 8 * (uint64_t)k), e = ctrl ? ap_peek64(ctrl + 120) : 0;
        if (e && ap_peek64(e + 32) == screen) return (int64_t)ap_peek64(e + 24);
    }
    return 0;
}

void ap_loadscreen_read(uint64_t screen, ApLoadScreen *out) {
    memset(out, 0, sizeof *out);
    out->focused = -1;
    int32_t off = 0;
    ap_peek(screen + 156, &off, 4);
    uint64_t node = ap_peek64(screen + 144);   /* (+136 the list's head, +144 its first node, +156 an entry's offset from its node) */
    int lit = -1;
    for (; node && node != screen + 136 && out->n < AP_LOAD_PLACES; node = ap_peek64(node + 8)) {
        ApLoadPlace *p = &out->place[out->n];
        p->button = ap_peek64(node - (uint64_t)(int64_t)off + 24);
        box_of(p);
        uint8_t state = 0;   /* (the button's state at +56: 3 focused) */
        if (ap_peek(p->button + 56, &state, 1) && state == 3) lit = out->n;
        out->n++;
    }
    const int64_t on = cursor_button(screen);
    if (on < 0) {   /* (no focus manager: the focused button's own state) */
        out->focused = lit, out->has_cursor = lit >= 0;
        return;
    }
    for (int i = 0; on && i < out->n; i++)
        if (out->place[i].button == (uint64_t)on) out->focused = i, out->has_cursor = 1;
}
