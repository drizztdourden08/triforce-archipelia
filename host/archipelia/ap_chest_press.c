/* Archipelia chest tool: presses held for the game's frames (see ap_chest_press.h). The tool asks on the game's thread at
   Link's update; host/nn_hid.c reads on the controller's thread: the press starts at the first read after the ask and
   ends frames presents later, counted with hos_present_count as the control bridge counts its presses. */
#include "ap_chest_press.h"
#include <stdatomic.h>

extern volatile int64_t hos_present_count;   /* (display.c, posix/display_sdl.c: the game's presents; LONG64) */

static atomic_ullong held;   /* the buttons of the press asked or under way; 0 none */
static atomic_llong start;   /* the present it started at; -1 not read yet */
static atomic_int length, reads;

void ap_chest_press(uint64_t buttons, int frames) {
    atomic_store(&held, 0);
    atomic_store(&length, frames > 0 ? frames : 1);
    atomic_store(&start, -1);
    atomic_store(&reads, 0);
    atomic_store(&held, buttons);
}

void ap_chest_press_cancel(void) { atomic_store(&held, 0); }

int ap_chest_press_busy(void) { return atomic_load(&held) != 0; }

int ap_chest_press_reads(void) { return atomic_load(&reads); }

void hos_archipelia_chest_pad(uint64_t *buttons) {
    unsigned long long b = atomic_load(&held);
    if (!b) return;
    const long long now = (long long)__atomic_load_n(&hos_present_count, __ATOMIC_RELAXED);
    long long first = -1;
    atomic_compare_exchange_strong(&start, &first, now);
    if (now >= atomic_load(&start) + atomic_load(&length)) {   /* (over: let go, unless a new press came meanwhile) */
        atomic_compare_exchange_strong(&held, &b, 0);
        return;
    }
    *buttons |= b;
    atomic_fetch_add(&reads, 1);
}
