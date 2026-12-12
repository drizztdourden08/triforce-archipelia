/* Archipelia: Dodongo's Cavern's two Lizalfos rooms (docs/archipelia/lizalfos-rooms.md). Each room's pair is placed with
   Dynamic.IsIntendedForEventAppear true, which keeps it hidden until the front door's scene plays; the back door plays none,
   so a Link who comes in that way finds no enemy and both doors stay locked. Set to false, the pair stands in the room from
   the start. After Kaepora (Kaepora-HQ/kaepora, MIT: patcher/mod.cpp StandLizalfos). */
#pragma once
#include <stddef.h>
#include <stdint.h>

#define AP_LIZALFOS_ACTORS 4

/* In the unpacked DodongoCavern_Static map file d (n bytes of BYML, changed in place, its size kept): each of the four
   Lizalfos' bool set from true to false. 1 changed, 0 all four were false already, -1 refused with the reason in why (an
   actor missing, not a bool, not true, a mix of true and false, or its Dynamic dictionary shared with another actor, whose
   value would change with it; nothing is changed then) */
int ap_lizalfos_patch(uint8_t *d, size_t n, char *why, size_t cap);
