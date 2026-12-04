/* Archipelia: reads of the game's memory for the Load list's modules (ap_loadscreen.c, ap_loadtrace.c), as host/oot_menu.c
   reads it: inside the guest's space only (below 1 MB is a null pointer's), a stray pointer costs a page, not a fault.
   Nothing is ever written through these. */
#pragma once
#include <stdint.h>
#include <string.h>
#include "../hos.h"

static inline int ap_peek(uint64_t a, void *dst, size_t n) {
    if (a < 0x100000 || a >= HOS_GUEST_SPACE || n > HOS_GUEST_SPACE - a) return 0;
    memcpy(dst, GP(a), n);
    return 1;
}
static inline uint64_t ap_peek64(uint64_t a) {
    uint64_t v = 0;
    return ap_peek(a, &v, 8) ? v : 0;
}
