/* Archipelia: the slot gate (see ap_slotgate.h) */
#include "ap_slotgate.h"
#include <string.h>

static void lock(ApSlotGate *g) {
    while (atomic_flag_test_and_set_explicit(&g->busy, memory_order_acquire)) {}
}
static void unlock(ApSlotGate *g) { atomic_flag_clear_explicit(&g->busy, memory_order_release); }

void ap_slotgate_init(ApSlotGate *g, const ApBindIo *io) {
    memset(g, 0, sizeof *g);
    atomic_flag_clear(&g->busy);
    if (io && io->read && io->write) g->io = *io, g->on = 1;
    g->opened = g->play_slot = g->pending = -1;
}

/* (lock held) the slots file, read once */
static void load(ApSlotGate *g) {
    if (g->loaded) return;
    g->loaded = 1;
    char text[4096];
    const int n = g->io.read(g->io.user, text, sizeof text - 1);
    if (n <= 0) return;
    text[n] = 0;
    ap_slots_parse(text, &g->seeds);
}

/* (lock held) the slots file written whole (kept in memory for this run when the write fails) */
static void keep(ApSlotGate *g) {
    char text[4096];
    const size_t n = ap_slots_format(&g->seeds, text, sizeof text);
    if (n) g->io.write(g->io.user, text);
}

void ap_slotgate_opened(ApSlotGate *g, int slot) {
    if (!g || !g->on || slot < 0 || slot >= AP_SLOTS) return;
    lock(g);
    g->opened = slot;
    unlock(g);
}

void ap_slotgate_play(ApSlotGate *g, int save_loaded) {
    if (!g || !g->on) return;
    lock(g);
    if (save_loaded && g->opened >= 0) {   /* (a save loaded: from the title, or the pause menu's Load in play) */
        g->play_slot = g->opened, g->opened = -1, g->judged = 0, g->pending = -1;
    } else if (save_loaded && !g->in_play) {   /* (a play begun with no slot read: a new game) */
        g->play_slot = -1, g->judged = 0, g->pending = -1;
    } else if (!save_loaded && g->in_play) {   /* (back at the title: what is written now is no play's) */
        /* (Archipelia, I-94: and no slot is the one in play or read for it: a second read of the loaded save's file, after the
           play took the first, would otherwise be taken for the next play's load and judge a new game as that save) */
        g->judged = 0, g->pending = -1, g->play_slot = g->opened = -1;
    }
    g->in_play = save_loaded;
    unlock(g);
}

int ap_slotgate_check(ApSlotGate *g, const char *seed, int linked, const char *room, char *why, size_t cap) {
    if (cap) why[0] = 0;
    if (!g || !g->on || !ap_key_ok(seed)) return AP_BIND_OURS;
    lock(g);
    load(g);
    int verdict = AP_BIND_OURS;
    ApSlotSeed none, *s = &none;
    memset(&none, 0, sizeof none);
    if (g->play_slot >= 0) {
        s = &g->seeds.slot[g->play_slot];
        verdict = ap_slot_verdict(s, 1, seed);
        if (verdict == AP_BIND_PROGRESS && linked) {   /* (this seed's own flag: a save of this seed made before slots were recorded) */
            if (ap_slots_set(&g->seeds, g->play_slot, seed, room)) keep(g);
            verdict = AP_BIND_OURS;
        }
    }
    const int ok = verdict == AP_BIND_OURS || verdict == AP_BIND_FREE;
    g->judged = 1;   /* (a refused play writes what it is: another seed's, or no seed's) */
    ap_bind_copy(g->play_seed, sizeof g->play_seed, ok ? seed : s->seed, strlen(ok ? seed : s->seed));
    ap_bind_copy(g->play_room, sizeof g->play_room, ok && room ? room : s->room, strlen(ok && room ? room : s->room));
    if (g->pending >= 0 && ap_slots_set(&g->seeds, g->pending, g->play_seed, g->play_room)) keep(g);   /* (written before this check) */
    g->pending = -1;
    if (!ok) ap_slot_why(verdict, s, why, cap);
    unlock(g);
    return ok ? AP_BIND_OURS : verdict;
}

void ap_slotgate_wrote(ApSlotGate *g, int slot) {
    if (!g || !g->on || slot < 0 || slot >= AP_SLOTS) return;
    lock(g);
    load(g);
    const int judged = g->in_play && g->judged;
    if (g->in_play && !g->judged) g->pending = slot;   /* (this play, not judged yet: the check gives it the play's seed) */
    if (ap_slots_set(&g->seeds, slot, judged ? g->play_seed : NULL, g->play_room)) keep(g);
    unlock(g);
}

int ap_slotgate_new_game(ApSlotGate *g) {
    if (!g || !g->on) return 0;
    lock(g);
    const int fresh = g->in_play && g->play_slot < 0;
    unlock(g);
    return fresh;
}

int ap_slotgate_slot(ApSlotGate *g) {
    if (!g) return -1;
    lock(g);
    const int slot = g->in_play ? g->play_slot : -1;
    unlock(g);
    return slot;
}

int ap_slotgate_seeds(ApSlotGate *g, ApSlotSeeds *out) {
    if (!g || !g->on) return 0;
    lock(g);
    load(g);
    *out = g->seeds;
    unlock(g);
    return 1;
}
