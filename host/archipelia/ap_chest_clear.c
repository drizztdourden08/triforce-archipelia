/* Archipelia chest tool: advancing an event it did not start (see ap_chest_clear.h) */
#include "ap_chest_clear.h"

void ap_chest_clear_reset(ApChestClear *c) {
    c->presses = 0, c->first = -1, c->next = 0;
}

int ap_chest_clear_step(ApChestClear *c, int64_t now, int press_busy, int event, int open_offered) {
    if (!event) {
        ap_chest_clear_reset(c);
        return AP_CLEAR_IDLE;
    }
    if (c->first < 0) c->first = now;
    if (now - c->first >= AP_CLEAR_MAX_NS) return AP_CLEAR_GIVE_UP;
    if (now < c->next || press_busy || open_offered) return AP_CLEAR_WAIT;
    if (c->presses >= AP_CLEAR_MAX_PRESSES) return AP_CLEAR_GIVE_UP;
    c->presses++;
    c->next = now + AP_CLEAR_PACE_NS;
    return AP_CLEAR_PRESS;
}
