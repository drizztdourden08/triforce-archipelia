/* Archipelia: part one of the Dodongo's Cavern Lizalfos fix (docs/archipelia/lizalfos-rooms.md): the map file the game
   opens has the four Lizalfos standing (ap_lizalfos_patch.h). The host never writes into a seed's mod folder or the player's
   RomFS: it reads the file where the game reads it (a seed's mod, else the RomFS), changes the four values, and keeps the
   result in <game>/archipelia/maps/ as a zstd frame of raw blocks (ap_zstd_raw.h). The game's open of that map file is
   pointed at the copy (hos_archipelia_map_redirect, one line in nn_fs.c). After Kaepora (MIT). */
#pragma once
#include <stddef.h>
#include <stdint.h>

/* At the start, once the mods are indexed, with a seed's mod on (seed is its key): makes the copy and logs the outcome */
void ap_lizalfos_map_start(const char *seed);
/* 1 when the game now reads a map file whose four Lizalfos stand (the copy, or the file as it was when it had them) */
int ap_lizalfos_map_ok(void);
/* nn_fs.c, at each open of a game file (guest path "rom:/..."): the copy's path into path when this is the map file and a
   copy is kept; 1 when it was changed */
int hos_archipelia_map_redirect(const char *guest, char *path, size_t cap);
/* mods.c, the memory the game makes for loading a file: size raised to hold the copy, for the map file's path (without .zs) */
uint64_t hos_archipelia_map_size(uint64_t size, const char *rel);
