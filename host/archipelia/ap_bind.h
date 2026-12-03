/* Archipelia: a save file's binding to one Archipelago room, and the rule that says which save files a room may use.
   Header only, C99 and C++: the host's gate (ap_bindgate.c) and the menu's save list (gpu/vk/archipelia/ap_saves.cpp) use
   the same rule. docs/archipelia/design.md, "Save files and rooms".

   A save file is one of the title's files (host/save_files.h: a folder, "user", "user-2" ...), with every save and autosave
   in it. Its binding is a text file in that folder, beside the game's saves and never inside them, AP_BIND_FILE:
     seed=<seed key>     the room's seed: OOTRR's seed key, 12 hex (its mod is "~Archipelia <seed key>")
     slot=<slot name>    game=<game name>    room=<the lobby's name, or the server's address>
   A save file is bound on its first use with a seed: a save loaded while a room is joined or a seed mod is on. */
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ap_roomfile.h"   /* ap_key_ok */

#define AP_BIND_FILE "archipelia-bound.txt"
enum { AP_BIND_SEED = 13, AP_BIND_SLOT = 64, AP_BIND_GAME = 32, AP_BIND_ROOM = 96 };
typedef struct ApBinding { char seed[AP_BIND_SEED], slot[AP_BIND_SLOT], game[AP_BIND_GAME], room[AP_BIND_ROOM]; } ApBinding;   /* seed "": not bound */

/* what a room may do with a save file */
enum { AP_BIND_FREE = 0,       /* no room, or nothing to protect: playable (an empty file is bound on its first use) */
       AP_BIND_OURS = 1,       /* bound to the room's seed: playable, its checks go to the room */
       AP_BIND_OTHER = -1,     /* bound to another seed: not playable in this room, no check of it is sent */
       AP_BIND_PROGRESS = -2   /* not bound, and it holds saves: made outside any room (vanilla, or before bindings) */ };

/* `from` into `to` (cap bytes): control characters made spaces, cut at a whole letter */
static inline void ap_bind_copy(char *to, size_t cap, const char *from, size_t len) {
    if (len > cap - 1) {
        len = cap - 1;
        while (len && ((unsigned char)from[len] & 0xC0) == 0x80) len--;
    }
    for (size_t i = 0; i < len; i++) to[i] = (unsigned char)from[i] < 32 ? ' ' : from[i];
    to[len] = 0;
}

/* the binding as named: seed, then the labels ("" or NULL leave a label as it is) */
static inline void ap_bind_set(ApBinding *b, const char *seed, const char *slot, const char *game, const char *room) {
    if (seed && strcmp(b->seed, seed)) memset(b, 0, sizeof *b), ap_bind_copy(b->seed, sizeof b->seed, seed, strlen(seed));
    if (slot && slot[0]) ap_bind_copy(b->slot, sizeof b->slot, slot, strlen(slot));
    if (game && game[0]) ap_bind_copy(b->game, sizeof b->game, game, strlen(game));
    if (room && room[0]) ap_bind_copy(b->room, sizeof b->room, room, strlen(room));
}

static inline int ap_bind_same(const ApBinding *a, const ApBinding *b) {
    return !strcmp(a->seed, b->seed) && !strcmp(a->slot, b->slot) && !strcmp(a->game, b->game) && !strcmp(a->room, b->room);
}

/* the file's text read over an empty binding; a seed that is no seed key leaves it unbound. 1 bound */
static inline int ap_bind_parse(const char *text, ApBinding *out) {
    memset(out, 0, sizeof *out);
    for (const char *line = text; line && *line;) {
        const char *end = strchr(line, '\n');
        size_t n = end ? (size_t)(end - line) : strlen(line);
        while (n && (line[n - 1] == '\r' || line[n - 1] == ' ')) n--;
        const char *eq = (const char *)memchr(line, '=', n);
        if (eq && line[0] != '#') {
            const size_t key = (size_t)(eq - line), len = n - key - 1;
            if (key == 4 && !memcmp(line, "seed", 4)) ap_bind_copy(out->seed, sizeof out->seed, eq + 1, len);
            else if (key == 4 && !memcmp(line, "slot", 4)) ap_bind_copy(out->slot, sizeof out->slot, eq + 1, len);
            else if (key == 4 && !memcmp(line, "game", 4)) ap_bind_copy(out->game, sizeof out->game, eq + 1, len);
            else if (key == 4 && !memcmp(line, "room", 4)) ap_bind_copy(out->room, sizeof out->room, eq + 1, len);
        }
        line = end ? end + 1 : NULL;
    }
    if (!ap_key_ok(out->seed)) out->seed[0] = 0;
    return out->seed[0] != 0;
}

/* the file's text: its length, 0 when it does not fit */
static inline size_t ap_bind_format(const ApBinding *b, char *out, size_t cap) {
    const int n = snprintf(out, cap, "# Archipelia: this save file belongs to one Archipelago room (docs/archipelia/design.md)\n"
                                     "seed=%s\nslot=%s\ngame=%s\nroom=%s\n", b->seed, b->slot, b->game, b->room);
    return n > 0 && (size_t)n < cap ? (size_t)n : 0;
}

/* The rule. in_room: a room is joined or a seed mod is on; seed: its seed key ("" not known yet); has_save: the file holds
   a save (made before this run, or this run after it was bound). A file with no save is always free: it is bound, or bound
   again, on its first use. A bound file while the seed is not known yet is free: the host's gate decides once it is. */
static inline int ap_bind_verdict(const ApBinding *b, int has_save, int in_room, const char *seed) {
    if (!in_room || !has_save) return AP_BIND_FREE;
    if (!b || !b->seed[0]) return AP_BIND_PROGRESS;
    if (!seed || !seed[0]) return AP_BIND_FREE;
    return strcmp(b->seed, seed) ? AP_BIND_OTHER : AP_BIND_OURS;
}

/* why a room refuses a save file (OTHER, PROGRESS), one sentence; "" for the others */
static inline void ap_bind_why(int verdict, const ApBinding *b, char *out, size_t cap) {
    if (verdict == AP_BIND_OTHER)
        snprintf(out, cap, "This save file belongs to another seed (%s%s%s). Its checks are not sent to this room: choose this room's save file, or an empty one.",
                 b->seed, b->slot[0] ? ", slot " : "", b->slot);
    else if (verdict == AP_BIND_PROGRESS)
        snprintf(out, cap, "This save file has saves made outside this room. Its checks are not sent to this room: choose this room's save file, or an empty one.");
    else if (cap) out[0] = 0;
}
