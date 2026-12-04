/* Archipelia chest tool: one actor's place in a map file (BYML), found by its 64-bit placement id */
#pragma once
#include <stddef.h>
#include <stdint.h>

/* In the map file d (n bytes of BYML, either byte order: a root dictionary with Actors, a list of dictionaries with Hash,
   Gyaml, Translate and Rotate), the actor whose Hash is hash: its Translate and Rotate (zeros when it has none; the file's
   units) and its Gyaml (cut to gyaml_cap). 1 found, 0 not in this file, -1 not a map file */
int ap_chest_byml_place(const uint8_t *d, size_t n, uint64_t hash, float translate[3], float rotate[3], char *gyaml,
                        size_t gyaml_cap);
