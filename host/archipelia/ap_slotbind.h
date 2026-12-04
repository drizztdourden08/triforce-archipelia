/* Archipelia: the seed each save of a save file was written in, and the rule that says which saves a room may load.
   Header only, C99 and C++: the host's slot gate (ap_slotgate.c) uses it, and a renderer that shows the saves can read the
   same file. docs/archipelia/design.md, "Save files and rooms".

   A save file (ap_bind.h) holds many saves: the game's slots, "<folder>/save/<uid>/slot_NN" (slot_00 to slot_11, the
   autosaves among them). Which seed each slot was last written in is a text file beside the save file's binding, never
   inside the game's save (the game's Commit replaces the save folder whole), AP_SLOTS_FILE:
     slot_03=69b7fefe972b test 4      a slot written while its play was a seed's: the seed key, a space, the room's label
   A slot with no line was written outside any run (no room joined and no seed's mod on), or before slots were recorded. */
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ap_bind.h"   /* ApBinding's sizes, ap_bind_copy, AP_BIND_* verdicts; ap_roomfile.h ap_key_ok */

#define AP_SLOTS_FILE "archipelia-slots.txt"
enum { AP_SLOTS = 12 };   /* (the game looks for slot_00 to slot_11) */
typedef struct ApSlotSeed { char seed[AP_BIND_SEED], room[AP_BIND_ROOM]; } ApSlotSeed;   /* seed "": none */
typedef struct ApSlotSeeds { ApSlotSeed slot[AP_SLOTS]; } ApSlotSeeds;

/* the file's text read over no seeds: a line that is none, a slot out of range and a seed that is no seed key are passed over */
static inline void ap_slots_parse(const char *text, ApSlotSeeds *out) {
    memset(out, 0, sizeof *out);
    for (const char *line = text; line && *line;) {
        const char *end = strchr(line, '\n');
        size_t n = end ? (size_t)(end - line) : strlen(line);
        while (n && (line[n - 1] == '\r' || line[n - 1] == ' ')) n--;
        if (n >= 8 + AP_BIND_SEED - 1 && !memcmp(line, "slot_", 5) && line[5] >= '0' && line[5] <= '9' && line[6] >= '0' &&
            line[6] <= '9' && line[7] == '=') {
            const int slot = (line[5] - '0') * 10 + (line[6] - '0');
            ApSlotSeed s;
            memset(&s, 0, sizeof s);
            ap_bind_copy(s.seed, sizeof s.seed, line + 8, AP_BIND_SEED - 1);
            const size_t rest = 8 + AP_BIND_SEED - 1;
            if (n > rest + 1 && line[rest] == ' ') ap_bind_copy(s.room, sizeof s.room, line + rest + 1, n - rest - 1);
            if (slot < AP_SLOTS && ap_key_ok(s.seed) && (n == rest || line[rest] == ' ')) out->slot[slot] = s;
        }
        line = end ? end + 1 : NULL;
    }
}

/* the file's text: its length, 0 when it does not fit */
static inline size_t ap_slots_format(const ApSlotSeeds *s, char *out, size_t cap) {
    int n = snprintf(out, cap, "# Archipelia: the seed each save slot was last written in (docs/archipelia/design.md)\n");
    if (n <= 0 || (size_t)n >= cap) return 0;
    size_t at = (size_t)n;
    for (int i = 0; i < AP_SLOTS; i++) {
        if (!s->slot[i].seed[0]) continue;
        n = snprintf(out + at, cap - at, "slot_%02d=%s%s%s\n", i, s->slot[i].seed, s->slot[i].room[0] ? " " : "", s->slot[i].room);
        if (n <= 0 || (size_t)n >= cap - at) return 0;
        at += (size_t)n;
    }
    return at;
}

/* a slot's record set to `seed` and `room` (seed "" or NULL: cleared); 1 when it changed */
static inline int ap_slots_set(ApSlotSeeds *s, int slot, const char *seed, const char *room) {
    if (slot < 0 || slot >= AP_SLOTS) return 0;
    ApSlotSeed next;
    memset(&next, 0, sizeof next);
    if (seed && seed[0]) {
        ap_bind_copy(next.seed, sizeof next.seed, seed, strlen(seed));
        if (room) ap_bind_copy(next.room, sizeof next.room, room, strlen(room));
    }
    if (!memcmp(&next, &s->slot[slot], sizeof next)) return 0;
    s->slot[slot] = next;
    return 1;
}

/* The rule, as ap_bind_verdict's for a file. in_room: a room is joined or a seed's mod is on; seed: its seed key ("" not
   known yet: free, the host decides once it is). OURS: written in this seed. OTHER: in another seed. PROGRESS: written
   outside any run, or before slots were recorded: not this room's either (the owner, 12-03: "disabled if not the right
   one"). Only the host may take a PROGRESS slot as the room's, when the save it loaded carries this seed's own flag
   (ap_slotgate.h) */
static inline int ap_slot_verdict(const ApSlotSeed *s, int in_room, const char *seed) {
    if (!in_room || !seed || !seed[0]) return AP_BIND_FREE;
    if (!s || !s->seed[0]) return AP_BIND_PROGRESS;
    return strcmp(s->seed, seed) ? AP_BIND_OTHER : AP_BIND_OURS;
}

/* Whether a save file's own verdict (ap_bind_verdict) refuses it with no look at its saves. The host's gate and the title's
   save list both ask it (I-79). With each save's seed recorded (slots_on) the save in play decides, so a file bound to
   another seed, or holding saves made outside any room, is not refused for that alone: a new game in it is the room's.
   linked: the loaded save carries the seed's own flag (the host knows it; the list does not, 0) */
static inline int ap_file_refused(int verdict, int linked, int slots_on) {
    const int ok = verdict == AP_BIND_FREE || verdict == AP_BIND_OURS || (verdict == AP_BIND_PROGRESS && linked);
    return !ok && !slots_on;
}

/* why a room refuses a save (OTHER, PROGRESS), one sentence; "" for the others */
static inline void ap_slot_why(int verdict, const ApSlotSeed *s, char *out, size_t cap) {
    if (verdict == AP_BIND_OTHER)
        snprintf(out, cap, "This save was made in another seed (%s%s%s). Its checks are not sent to this room: load a save made in this room, or start a new game.",
                 s->seed, s->room[0] ? ", room " : "", s->room);
    else if (verdict == AP_BIND_PROGRESS)
        snprintf(out, cap, "This save was made outside this room. Its checks are not sent to this room: load a save made in this room, or start a new game.");
    else if (cap) out[0] = 0;
}
