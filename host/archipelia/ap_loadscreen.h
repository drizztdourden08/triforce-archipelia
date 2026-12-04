/* Archipelia: what the game's Load list (the screen of vtable 0x84c0eba0, host/oot_autoload.h OOT_AUTOLOAD_FILES) shows
   now, read from its memory: its entries ("places", ap_loadorder.h), where each one is, and which one the game's cursor
   is on. Read only; the layout of the game's objects is host/oot_menu.c's (each_entry, button_rect, mods_cursor_button). */
#pragma once
#include <stdint.h>

#define AP_LOAD_LIST_VTABLE 0x84c0eba0ULL
enum { AP_LOAD_PLACES = 16 };

typedef struct ApLoadPlace {
    uint64_t button;
    int boxed;               /* its hit box was read: x0..x1, y0..y1 in the layout's units (3840 x 2160, origin in the middle, y up) */
    float x0, y0, x1, y1;
    float alpha;             /* how much of it the game shows, 0 to 1 (the list fading in and out) */
} ApLoadPlace;

typedef struct ApLoadScreen {
    int n;                   /* its places, place 0 the bottom entry */
    ApLoadPlace place[AP_LOAD_PLACES];
    int focused;             /* the place the game's cursor is on, -1 none */
    int has_cursor;          /* the cursor is on this list (not on the Load / Cancel box over it, nor another screen) */
} ApLoadScreen;

int ap_loadscreen_is(uint64_t screen);                     /* 1: the Load list */
void ap_loadscreen_read(uint64_t screen, ApLoadScreen *out);
