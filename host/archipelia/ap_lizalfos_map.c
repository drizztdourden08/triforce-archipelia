/* Archipelia: the Lizalfos rooms' map file (see ap_lizalfos_map.h) */
#include "ap_lizalfos_map.h"
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ap_chest_romfs.h"
#include "ap_lizalfos_patch.h"
#include "ap_osfs.h"
#include "ap_zstd_raw.h"

void hos_log(const char *fmt, ...);   /* (host/hos.h) */

#define MAP_FILE "Banc/DodongoCavern/DodongoCavern_Static.bcett.byml"   /* (the game opens it with .zs) */

static char copy_path[1024];
static size_t copy_size;      /* the copy's bytes */
static atomic_int redirect;   /* 1: copy_path and copy_size are set */
static atomic_int part_one;

static int same_text(const char *a, const char *b) {   /* (ASCII, either case, as the mods' keys) */
    for (; *a && *b; a++, b++)
        if ((*a | 32) != (*b | 32)) return 0;
    return !*a && !*b;
}

static uint8_t *read_file(const char *path, size_t *n) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    uint8_t *d = NULL;
    const long len = fseek(f, 0, SEEK_END) ? -1 : ftell(f);
    if (len > 0 && len < (1L << 30) && !fseek(f, 0, SEEK_SET) && (d = malloc((size_t)len)) && fread(d, 1, (size_t)len, f) != (size_t)len)
        free(d), d = NULL;
    fclose(f);
    *n = d ? (size_t)len : 0;
    return d;
}

/* the copy kept at path: 1 when it holds frame (already, or now: written beside it and renamed over it) */
static int keep(const char *path, const uint8_t *frame, size_t n) {
    size_t have = 0;
    uint8_t *old = read_file(path, &have);
    const int same = old && have == n && !memcmp(old, frame, n);
    free(old);
    if (same) return 1;
    char temp[1100];
    snprintf(temp, sizeof temp, "%s.tmp", path);
    FILE *f = fopen(temp, "wb");
    const int wrote = f && fwrite(frame, 1, n, f) == n;
    if (f && fclose(f)) return 0;
    if (!wrote) return remove(temp), 0;
    remove(path);   /* (rename does not replace a file on Windows) */
    return rename(temp, path) == 0;
}

void ap_lizalfos_map_start(const char *seed) {
    char why[200] = "", name[96];
    const char *what = "";
    int from_mod = 0;
    size_t n = 0, frame_n = 0, back_n = 0;
    uint8_t *map = ap_chest_romfs_map(MAP_FILE ".zs", &from_mod, &n), *frame = NULL, *back = NULL;
    if (!map) {
        hos_log("archipelia: Dodongo's Cavern's Lizalfos rooms left as they are: the map file could not be read");
        return;
    }
    const int r = ap_lizalfos_patch(map, n, why, sizeof why);
    if (r < 0) what = "left as they are: ";
    if (r == 0) atomic_store(&part_one, 1), what = "already stand in the game's map file";
    if (r > 0) {
        snprintf(name, sizeof name, "DodongoCavern_Static.%s.bcett.byml.zs", seed);
        frame = malloc(ap_zstd_raw_size(n));
        frame_n = frame ? ap_zstd_raw(map, n, frame, ap_zstd_raw_size(n)) : 0;
        back = frame_n ? ap_chest_romfs_unpack(frame, frame_n, &back_n) : NULL;   /* (the game's own decoder reads it back first) */
        if (!back || back_n != n || memcmp(back, map, n)) snprintf(why, sizeof why, "the copy did not read back as written");
        else if (!ap_osfs_maps_path(name, copy_path, sizeof copy_path) || !keep(copy_path, frame, frame_n))
            snprintf(why, sizeof why, "the copy could not be kept at %s", copy_path);
        else copy_size = frame_n, atomic_store(&redirect, 1), atomic_store(&part_one, 1);
        what = atomic_load(&part_one) ? "stand: the game opens the copy kept at " : "left as they are: ";
    }
    hos_log("archipelia: Dodongo's Cavern's Lizalfos rooms %s%s (map file read from %s)", what, atomic_load(&redirect) ? copy_path : why,
            from_mod ? "the seed's mod" : "the RomFS");
    free(map), free(frame), free(back);
}

int ap_lizalfos_map_ok(void) { return atomic_load(&part_one); }

int hos_archipelia_map_redirect(const char *guest, char *path, size_t cap) {
    if (!atomic_load(&redirect)) return 0;
    const char *rel = strstr(guest, ":/");
    for (rel = rel ? rel + 1 : guest; *rel == '/'; rel++) {}
    return same_text(rel, MAP_FILE ".zs") && (size_t)snprintf(path, cap, "%s", copy_path) < cap;
}

uint64_t hos_archipelia_map_size(uint64_t size, const char *rel) {
    if (!atomic_load(&redirect) || !same_text(rel, MAP_FILE)) return size;
    const uint64_t need = (copy_size + (64u << 10) + 0xfff) & ~(uint64_t)0xfff;
    return need > size ? need : size;
}
