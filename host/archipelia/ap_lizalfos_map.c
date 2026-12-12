/* Archipelia: the Lizalfos rooms' map file (see ap_lizalfos_map.h) */
#include "ap_lizalfos_map.h"
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include "ap_chest_romfs.h"
#include "ap_filecopy.h"
#include "ap_lizalfos_patch.h"

void hos_log(const char *fmt, ...);   /* (host/hos.h) */

#define MAP_FILE "Banc/DodongoCavern/DodongoCavern_Static.bcett.byml.zs"

static atomic_int part_one;

void ap_lizalfos_map_start(const char *seed) {
    char why[200] = "", name[96];
    int from_mod = 0;
    size_t n = 0;
    uint8_t *map = ap_chest_romfs_map(MAP_FILE, &from_mod, &n);
    if (!map) {
        hos_log("archipelia: Dodongo's Cavern's Lizalfos rooms left as they are: the map file could not be read");
        return;
    }
    snprintf(name, sizeof name, "DodongoCavern_Static.%s.bcett.byml.zs", seed);
    const int r = ap_lizalfos_patch(map, n, why, sizeof why);
    const int kept = r > 0 && ap_filecopy_add(MAP_FILE, name, map, n, why, sizeof why);
    atomic_store(&part_one, r == 0 || kept);
    hos_log("archipelia: Dodongo's Cavern's Lizalfos rooms %s%s (map file read from %s)",
            kept ? "stand: the game opens the copy kept as " : r == 0 ? "already stand in the game's map file" : "left as they are: ",
            kept ? name : r == 0 ? "" : why, from_mod ? "the seed's mod" : "the RomFS");
    free(map);
}

int ap_lizalfos_map_ok(void) { return atomic_load(&part_one); }
