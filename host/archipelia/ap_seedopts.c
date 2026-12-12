/* Archipelia: a setting of the seed whose mod is on (see ap_seedopts.h) */
#include "ap_seedopts.h"
#include <stdio.h>
#include <string.h>

#define TEXT_MAX (256 * 1024)   /* a settings file: a few KB; a bigger one is read up to here */

static const char *skip_space(const char *p) {
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    return p;
}

/* where the value of id starts in the file's text, NULL when it is not there */
static const char *value_at(const char *text, const char *id) {
    char key[128];
    if (!text || !id || snprintf(key, sizeof key, "\"%s\"", id) >= (int)sizeof key) return NULL;
    for (const char *at = strstr(text, key); at; at = strstr(at + 1, key)) {
        const char *p = skip_space(at + strlen(key));
        if (*p == ':') return skip_space(p + 1);   /* (else the id as a value, not as a key) */
    }
    return NULL;
}

int ap_seedopts_parse(const char *text, const char *id, char *out, size_t cap) {
    const char *p = value_at(text, id);
    if (!p || !cap || *p != '"') return 0;   /* (a value that is not a string) */
    const char *end = strchr(++p, '"');
    if (!end || (size_t)(end - p) >= cap) return 0;
    memcpy(out, p, (size_t)(end - p));
    out[end - p] = 0;
    return 1;
}

int ap_seedopts_parse_on(const char *text, const char *id) {
    const char *p = value_at(text, id);
    return p && !strncmp(p, "true", 4);
}

typedef struct OnMod { char name[256]; int found; } OnMod;

static void find_on(void *ctx, const char *name) {
    OnMod *m = (OnMod *)ctx;
    if (m->found || (strncmp(name, "~Archipelia ", 12) && strncmp(name, "~Randomizer ", 12)) || strlen(name) >= sizeof m->name) return;
    strcpy(m->name, name);
    m->found = 1;
}

/* the settings file of the seed mod that is on into *text: 1, or -1 and -2 (ap_seedopts_value) */
static int read_settings(const ApFs *fs, const char *mods_dir, const char **out) {
    static char text[TEXT_MAX + 1];   /* (game thread only) */
    OnMod mod = {{0}, 0};
    char path[1400];
    if (!fs->list(fs->user, mods_dir, find_on, &mod) || !mod.found) return -1;
    snprintf(path, sizeof path, "%s/%s/%s", mods_dir, mod.name, AP_SEED_SETTINGS_FILE);
    const int got = fs->read(fs->user, path, text, TEXT_MAX);
    if (got < 0) return -2;
    text[got] = 0;
    *out = text;
    return 1;
}

int ap_seedopts_value(const ApFs *fs, const char *mods_dir, const char *id, char *out, size_t cap) {
    const char *text;
    const int got = read_settings(fs, mods_dir, &text);
    return got < 0 ? got : ap_seedopts_parse(text, id, out, cap);
}

int ap_seedopts_on(const ApFs *fs, const char *mods_dir, const char *id) {
    const char *text;
    const int got = read_settings(fs, mods_dir, &text);
    return got < 0 ? got : ap_seedopts_parse_on(text, id);
}
