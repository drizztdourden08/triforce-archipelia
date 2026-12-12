/* Archipelia: the HUD screen's state as ap_hudshown.c judges it, and its trace, HOS_AP_HUD_TRACE=1 (ap_hudtrace.c) */
#pragma once
#include <stdint.h>

#define AP_HUD_RAW_AT 0x1a5   /* (screen + this) */
#define AP_HUD_AUTO_AT 0x389  /* the game's HUD setting hides parts by itself */
typedef struct ApHudRaw {     /* (bytes only: it starts at an odd address) */
    int8_t request;           /* +0x1a5: above 0 open, below 0 close, 0 none */
    uint8_t state;            /* +0x1a6: 0 closed, 1 opening (In), 2 open, 3 closing (Out) */
    uint8_t close_mode;       /* +0x1a7: 2 closed at once */
    uint8_t visible;          /* +0x1a8 */
    uint8_t frozen;           /* +0x1a9: bit 0 neither updated nor drawn */
    uint8_t other[4];         /* +0x1aa: not judged by, traced */
    uint8_t flags[2];         /* +0x1ae: 0x10 updated once, 0x2000 closed directly */
} ApHudRaw;
/* A layout's root pane, its panes' first (f_80229650(wrapper + 0x40)): visible as f_8022aea0 sets it, alpha as f_802f8ac0 */
typedef struct ApHudRoot { int32_t mode, visible, alpha; } ApHudRoot;   /* (the In or Out it is at, its visible bit, hundredths; -1 not read) */
ApHudRoot ap_hud_hearts(uint64_t screen);   /* the hearts' layout of the HUD's screen */

static inline int ap_hud_flags(const ApHudRaw *r) { return r->flags[0] | r->flags[1] << 8; }

void ap_hudtrace_status(uint64_t screen, const ApHudRaw *r, int up);   /* the HUD screen's update, just run */
void ap_hudtrace_other(void);                                         /* any other screen's: says when the HUD's stopped */

#define AP_EVENT_FADE 0x84c061c8ULL      /* (vtables, as host/oot_wide_hud.h lists them) */
#define AP_LOADING_FADE 0x84c07b30ULL
void ap_hudtrace_fade(uint64_t screen, uint64_t vtable);              /* either fade screen's */
