/* Archipelia: the HUD screen's state as ap_hudshown.c judges it, and its trace, HOS_AP_HUD_TRACE=1 (ap_hudtrace.c) */
#pragma once
#include <stdint.h>

#define AP_HUD_RAW_AT 0x1a5   /* (screen + this) */
typedef struct ApHudRaw {     /* (bytes only: it starts at an odd address) */
    int8_t request;           /* +0x1a5: above 0 open, below 0 close, 0 none */
    uint8_t state;            /* +0x1a6: 0 closed, 1 opening (In), 2 open, 3 closing (Out) */
    uint8_t close_mode;       /* +0x1a7: 2 closed at once */
    uint8_t visible;          /* +0x1a8 */
    uint8_t frozen;           /* +0x1a9: bit 0 neither updated nor drawn */
    uint8_t other[4];         /* +0x1aa: not judged by, traced */
    uint8_t flags[2];         /* +0x1ae: 0x10 updated once, 0x2000 closed directly */
} ApHudRaw;
static inline int ap_hud_flags(const ApHudRaw *r) { return r->flags[0] | r->flags[1] << 8; }

void ap_hudtrace_status(uint64_t screen, const ApHudRaw *r, int up);   /* the HUD screen's update, just run */
void ap_hudtrace_other(void);                                         /* any other screen's: says when the HUD's stopped */

#define AP_EVENT_FADE 0x84c061c8ULL      /* (vtables, as host/oot_wide_hud.h lists them) */
#define AP_LOADING_FADE 0x84c07b30ULL
void ap_hudtrace_fade(uint64_t screen, uint64_t vtable);              /* either fade screen's */
