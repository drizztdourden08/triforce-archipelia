/* Archipelia: the changed copies of game files (see ap_filecopy.h) */
#include "ap_filecopy.h"
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ap_chest_romfs.h"
#include "ap_osfs.h"
#include "ap_zstd_raw.h"

typedef struct Copy {
    char rel[160];     /* the game's file, with .zs */
    char path[1024];   /* the copy */
    size_t size;       /* the copy's bytes */
} Copy;

static Copy copies[AP_FILECOPY_MAX];
static atomic_int count;   /* the entries that are set (added at the start, read by the game's loaders) */

/* a is b (ASCII, either case, as the mods' keys), then tail */
static int same_text(const char *a, const char *b, const char *tail) {
    for (; *a && *b; a++, b++)
        if ((*a | 32) != (*b | 32)) return 0;
    return !*a && !strcmp(b, tail);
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

int ap_filecopy_add(const char *rel, const char *name, const uint8_t *bytes, size_t n, char *why, size_t cap) {
    const int at = atomic_load(&count);
    if (at >= AP_FILECOPY_MAX || strlen(rel) >= sizeof copies[0].rel) return snprintf(why, cap, "no room for one more copy"), 0;
    Copy *c = &copies[at];
    size_t back_n = 0;
    uint8_t *frame = malloc(ap_zstd_raw_size(n));
    const size_t frame_n = frame ? ap_zstd_raw(bytes, n, frame, ap_zstd_raw_size(n)) : 0;
    uint8_t *back = frame_n ? ap_chest_romfs_unpack(rel, frame, frame_n, &back_n) : NULL;   /* (the game's own decoder reads it back first) */
    int ok = 0;
    if (!back || back_n != n || memcmp(back, bytes, n)) snprintf(why, cap, "the copy did not read back as written");
    else if (!ap_osfs_maps_path(name, c->path, sizeof c->path) || !keep(c->path, frame, frame_n)) snprintf(why, cap, "the copy %s could not be kept", name);
    else ok = 1;
    free(frame), free(back);
    if (!ok) return 0;
    snprintf(c->rel, sizeof c->rel, "%s", rel);
    c->size = frame_n;
    atomic_store(&count, at + 1);
    return 1;
}

int hos_archipelia_file_redirect(const char *guest, char *path, size_t cap) {
    const int n = atomic_load(&count);
    if (!n) return 0;
    const char *rel = strstr(guest, ":/");
    for (rel = rel ? rel + 1 : guest; *rel == '/'; rel++) {}
    for (int i = 0; i < n; i++)
        if (same_text(rel, copies[i].rel, "")) return (size_t)snprintf(path, cap, "%s", copies[i].path) < cap;
    return 0;
}

uint64_t hos_archipelia_file_size(uint64_t size, const char *rel) {
    const int n = atomic_load(&count);
    for (int i = 0; i < n; i++) {
        if (!same_text(rel, copies[i].rel, ".zs")) continue;
        const uint64_t need = (copies[i].size + (64u << 10) + 0xfff) & ~(uint64_t)0xfff;
        return need > size ? need : size;
    }
    return size;
}
