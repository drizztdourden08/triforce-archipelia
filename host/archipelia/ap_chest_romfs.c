/* Archipelia chest tool: a chest's place from the map files (see ap_chest_romfs.h). The map files are zstd frames made with
   the dictionary bcett.byml.zsdic of Pack/ZsDic.pack.zs (a SARC of dictionaries, itself a frame made without one), a BYML
   inside, as host/oot_heart_containers.c reads them for the heart containers. Each file is taken where the game takes it:
   a mod's (host/mods.c hos_mods_romfs) before the RomFS's, since the randomizer's patch replaces the map files (e2e20 read
   the RomFS's while the game ran the patch's). */
#include "ap_chest_romfs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ap_chest_byml.h"
#include "../../third_party/zstd/lib/zstd.h"   /* (the runtime's own zstd decoder: nx2/build.py HOST_ZSTD_SOURCES) */

extern const char *hos_romfs_dir;   /* (host/nn_fs.c) */
int heart_sarc_find(const uint8_t *d, size_t n, const char *name, size_t *start, size_t *end);   /* host/oot_heart_containers.c */
int hos_mods_romfs(const char *rel, char *out, size_t cap);   /* host/mods.c: a mod's file for a RomFS path; 0 none */

static uint8_t *read_all(const char *path, size_t *n) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    uint8_t *d = NULL;
    const long len = fseek(f, 0, SEEK_END) ? -1 : ftell(f);
    if (len > 0 && len < (1L << 30) && !fseek(f, 0, SEEK_SET) && (d = malloc((size_t)len)) &&
        fread(d, 1, (size_t)len, f) != (size_t)len)
        free(d), d = NULL;
    fclose(f);
    *n = d ? (size_t)len : 0;
    return d;
}

/* the RomFS file rel where the game reads it: a mod's (*from_mod 1) or the RomFS's */
static uint8_t *read_rom(const char *rel, int *from_mod, size_t *n) {
    char path[1024];
    *from_mod = hos_mods_romfs(rel, path, sizeof path);
    if (!*from_mod) snprintf(path, sizeof path, "%s/%s", hos_romfs_dir, rel);
    return read_all(path, n);
}

/* a whole zstd frame (its size in its header) decoded with ddict (NULL: none) */
static uint8_t *unzstd(const uint8_t *src, size_t n, const ZSTD_DDict *ddict, size_t *out_n) {
    const unsigned long long size = ZSTD_getFrameContentSize(src, n);
    if (size == ZSTD_CONTENTSIZE_UNKNOWN || size == ZSTD_CONTENTSIZE_ERROR || size == 0 || size > (1ull << 30)) return NULL;
    uint8_t *out = malloc((size_t)size);
    ZSTD_DCtx *dctx = out ? ZSTD_createDCtx() : NULL;
    const size_t got = dctx ? (ddict ? ZSTD_decompress_usingDDict(dctx, out, (size_t)size, src, n, ddict)
                                     : ZSTD_decompressDCtx(dctx, out, (size_t)size, src, n)) : 0;
    if (dctx) ZSTD_freeDCtx(dctx);
    if (!dctx || ZSTD_isError(got) || got != size) {
        free(out);
        return NULL;
    }
    *out_n = (size_t)size;
    return out;
}

/* the dictionary of the map files, or of the packs when rel is one: made once and kept (the game's thread only) */
static ZSTD_DDict *dictionary(const char *rel) {
    static const char *const names[2] = {"bcett.byml.zsdic", "pack.zsdic"};
    static ZSTD_DDict *ddict[2];
    static int tried[2];
    const size_t len = strlen(rel);
    const int k = len > 8 && !strcmp(rel + len - 8, ".pack.zs");
    if (tried[k] || !hos_romfs_dir) return ddict[k];
    tried[k] = 1;
    size_t n = 0, pack_n = 0, s = 0, e = 0;
    int from_mod;
    uint8_t *file = read_rom("Pack/ZsDic.pack.zs", &from_mod, &n), *pack = file ? unzstd(file, n, NULL, &pack_n) : NULL;
    free(file);
    if (pack && heart_sarc_find(pack, pack_n, names[k], &s, &e)) ddict[k] = ZSTD_createDDict(pack + s, e - s);
    free(pack);
    return ddict[k];
}

int ap_chest_romfs_place(const char *folder, const char *map, uint64_t hash, ApChestPlace *out) {
    static const char *const kinds[2] = {"Dynamic", "Static"};
    const ZSTD_DDict *ddict = dictionary(".bcett.byml.zs");
    if (!ddict) return -1;
    memset(out, 0, sizeof *out);
    uint8_t *bytes[2] = {NULL, NULL};
    size_t sizes[2] = {0, 0};
    int found = 0, read = 0;
    for (int k = 0; k < 2; k++) {
        char rel[160];
        int from_mod = 0;
        size_t n = 0;
        snprintf(rel, sizeof rel, "Banc/%s/%s_%s.bcett.byml.zs", folder, map, kinds[k]);
        uint8_t *packed = read_rom(rel, &from_mod, &n);
        bytes[k] = packed ? unzstd(packed, n, ddict, &sizes[k]) : NULL;
        free(packed);
        read += bytes[k] != NULL;
        if (!found && bytes[k] && ap_chest_byml_place(bytes[k], sizes[k], hash, &out->chest) == 1) {
            found = 1, out->from_mod = from_mod;
            snprintf(out->file, sizeof out->file, "%s", rel);
        }
    }
    for (int k = 0; found && k < 2; k++) {
        const int got = bytes[k] ? ap_chest_byml_chests(bytes[k], sizes[k], hash, out->chest.translate, AP_CHEST_NEAR_RADIUS,
                                                        out->near + out->nears, AP_CHEST_NEAR_MAX - out->nears) : 0;
        if (got > 0) out->nears += got;
    }
    free(bytes[0]), free(bytes[1]);
    return found ? 1 : read ? 0 : -1;
}

uint8_t *ap_chest_romfs_unpack(const char *rel, const uint8_t *frame, size_t n, size_t *out_n) {
    const ZSTD_DDict *ddict = dictionary(rel);
    return ddict ? unzstd(frame, n, ddict, out_n) : NULL;
}

uint8_t *ap_chest_romfs_map(const char *rel, int *from_mod, size_t *n) {
    size_t packed_n = 0;
    uint8_t *packed = read_rom(rel, from_mod, &packed_n), *bytes = packed ? ap_chest_romfs_unpack(rel, packed, packed_n, n) : NULL;
    free(packed);
    return bytes;
}
