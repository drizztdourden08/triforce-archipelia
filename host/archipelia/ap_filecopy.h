/* Archipelia: a game file the game reads with our change in it. The host never writes into a seed's mod folder or the
   player's RomFS: it reads the file where the game reads it (ap_chest_romfs_map), changes its bytes, and keeps the result in
   <game>/archipelia/maps/ as a zstd frame of raw blocks (ap_zstd_raw.h). The game's open of that file is pointed at the copy
   (hos_archipelia_file_redirect, one line in nn_fs.c). Used by ap_lizalfos_map.c and ap_statues.c. */
#pragma once
#include <stddef.h>
#include <stdint.h>

#define AP_FILECOPY_MAX 8

/* At the start, before the game opens a file: bytes (n of them, changed) are kept as the copy `name` of the game file rel
   ("Pack/Actor/X.pack.zs"), and the game's open of rel reads it from now on. 1 done, 0 not (the reason in why). */
int ap_filecopy_add(const char *rel, const char *name, const uint8_t *bytes, size_t n, char *why, size_t cap);
/* nn_fs.c, at each open of a game file (guest path "rom:/..."): the copy's path into path when this file has one; 1 when it
   was changed */
int hos_archipelia_file_redirect(const char *guest, char *path, size_t cap);
/* mods.c, the memory the game makes for loading a file: size raised to hold the copy, for a copied file's path (no .zs) */
uint64_t hos_archipelia_file_size(uint64_t size, const char *rel);
