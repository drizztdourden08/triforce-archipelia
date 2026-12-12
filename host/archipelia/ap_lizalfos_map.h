/* Archipelia: part one of the Dodongo's Cavern Lizalfos fix (docs/archipelia/lizalfos-rooms.md): the map file the game
   opens has the four Lizalfos standing (ap_lizalfos_patch.h), as a copy beside the game (ap_filecopy.h). After Kaepora
   (MIT). */
#pragma once

/* At the start, once the mods are indexed, with a seed's mod on (seed is its key): makes the copy and logs the outcome */
void ap_lizalfos_map_start(const char *seed);
/* 1 when the game now reads a map file whose four Lizalfos stand (the copy, or the file as it was when it had them) */
int ap_lizalfos_map_ok(void);
