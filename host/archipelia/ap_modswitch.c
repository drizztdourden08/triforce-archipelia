/* Archipelia: the mod switch (see ap_modswitch.h) */
#include "ap_modswitch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ap_roomfile.h"   /* ap_key_ok */

#define NAME_MAX_LEN 256
#define NAMES_MAX 2048

typedef struct Names { char (*name)[NAME_MAX_LEN]; int n; } Names;

static void collect(void *ctx, const char *name) {
    Names *list = (Names *)ctx;
    if (list->n < NAMES_MAX && strlen(name) < NAME_MAX_LEN) strcpy(list->name[list->n++], name);
}

static int is_ours(const char *name) { return !strncmp(name, "~Randomizer", 11) || !strncmp(name, "~Archipelia", 11); }

/* a folder name only: no separator, not . or .. (the file is the owner's tool's, but it must not name a path) */
static int plain_name(const char *name) {
    return name[0] && strcmp(name, ".") && strcmp(name, "..") && !strpbrk(name, "/\\:");
}

static int move(const ApFs *fs, const char *mods, const char *from, const char *to) {
    char a[1100], b[1100], text[1200];
    snprintf(a, sizeof a, "%s/%s", mods, from);
    snprintf(b, sizeof b, "%s/%s", mods, to);
    const int ok = fs->rename(fs->user, a, b);
    snprintf(text, sizeof text, "archipelia: mod switch: %s -> %s%s", from, to, ok ? "" : " failed");
    if (fs->log) fs->log(fs->user, text);
    return ok;
}

static int has_name(const Names *list, const char *name) {
    for (int i = 0; i < list->n; i++) if (!strcmp(list->name[i], name)) return 1;
    return 0;
}

int ap_modswitch_unfinished(const ApFs *fs, const char *mods_dir) {
    Names names = {(char(*)[NAME_MAX_LEN])malloc((size_t)NAMES_MAX * NAME_MAX_LEN), 0};
    if (!names.name) return 0;
    int renames = 0;
    if (fs->list(fs->user, mods_dir, collect, &names)) {
        for (int i = 0; i < names.n; i++) {
            char off[32];   /* (more "-" while an earlier one has the name) */
            if (strncmp(names.name[i], "Archipelia ", 11) || !ap_key_ok(names.name[i] + 11)) continue;
            for (int dashes = 1; dashes <= 7; dashes++) {
                snprintf(off, sizeof off, "%.*s%.23s", dashes, "-------", names.name[i]);
                if (has_name(&names, off)) continue;
                renames += move(fs, mods_dir, names.name[i], off);
                break;
            }
        }
    }
    free(names.name);
    return renames;
}

int ap_modswitch_apply(const ApFs *fs, const char *game_dir, const char *mods_dir) {
    char file[1100], want[NAME_MAX_LEN + 8], off[NAME_MAX_LEN + 16];
    snprintf(file, sizeof file, "%s/archipelia/next-mod.txt", game_dir);
    const int got = fs->read(fs->user, file, want, sizeof want - 1);
    if (got < 0) return -1;
    size_t len = (size_t)got;
    want[len] = 0;
    while (len && strchr(" \t\r\n", want[len - 1])) want[--len] = 0;
    char *first = want;
    while (*first && strchr(" \t\r\n", *first)) first++;
    if (!plain_name(first) || strlen(first) >= NAME_MAX_LEN - 1) {
        if (fs->log) fs->log(fs->user, "archipelia: mod switch: next-mod.txt does not hold a folder name, ignored");
        fs->remove(fs->user, file);
        return -1;
    }
    snprintf(off, sizeof off, "-%s", first);
    Names names = {(char(*)[NAME_MAX_LEN])malloc((size_t)NAMES_MAX * NAME_MAX_LEN), 0};
    if (!names.name) return -1;
    int renames = 0, here = 0, was_off = 0;
    if (fs->list(fs->user, mods_dir, collect, &names)) {
        for (int i = 0; i < names.n; i++) {
            here += !strcmp(names.name[i], first);
            was_off += !strcmp(names.name[i], off);
        }
        if (!here && !was_off) {
            if (fs->log) fs->log(fs->user, "archipelia: mod switch: the named mod folder is not in the mods folder, nothing changed");
        } else {
            for (int i = 0; i < names.n; i++) {
                const char *name = names.name[i];
                if (is_ours(name) && strcmp(name, first)) {
                    snprintf(off, sizeof off, "-%s", name);
                    renames += move(fs, mods_dir, name, off);
                }
            }
            if (!here && was_off) {
                snprintf(off, sizeof off, "-%s", first);
                renames += move(fs, mods_dir, off, first);
            }
        }
    }
    free(names.name);
    fs->remove(fs->user, file);
    return renames;
}

typedef struct Active { char *seed; int found; } Active;

static void find_active(void *ctx, const char *name) {
    Active *a = (Active *)ctx;
    if (a->found || strncmp(name, "~Archipelia ", 12) || !ap_key_ok(name + 12)) return;
    memcpy(a->seed, name + 12, 13);
    a->found = 1;
}

int ap_modswitch_active(const ApFs *fs, const char *mods_dir, char seed[13]) {
    Active a = {seed, 0};
    seed[0] = 0;
    if (!fs->list(fs->user, mods_dir, find_active, &a)) return 0;
    return a.found;
}
