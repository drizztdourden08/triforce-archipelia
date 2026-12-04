/* Archipelia: the gate of this run's save file (see ap_bindgate.h) */
#include "ap_bindgate.h"
#include "ap_slotgate.h"
#include <string.h>

void ap_bindgate_init(ApBindGate *g, const ApBindIo *io, int had_save) {
    memset(g, 0, sizeof *g);
    if (io && io->read && io->write) g->io = *io, g->on = 1;
    g->has_save = had_save;
}

static void load(ApBindGate *g) {
    if (g->loaded) return;
    g->loaded = 1;
    char text[1024];
    const int n = g->io.read(g->io.user, text, sizeof text - 1);
    if (n <= 0) return;
    text[n] = 0;
    ap_bind_parse(text, &g->file);
}

/* the file bound to `seed` with the labels; written only when it changes */
static void bind(ApBindGate *g, const char *seed, const ApBinding *label) {
    ApBinding next = g->file;
    ap_bind_set(&next, seed, label ? label->slot : NULL, label ? label->game : NULL, label ? label->room : NULL);
    g->has_save = 1;   /* (bound and played: what it saves from now on is this seed's) */
    if (ap_bind_same(&next, &g->file)) return;
    g->file = next;   /* (kept for this run even when the write fails: the next start then finds it unbound) */
    char text[512];
    const size_t n = ap_bind_format(&next, text, sizeof text);
    if (n) g->io.write(g->io.user, text);
}

int ap_bindgate_check(ApBindGate *g, const char *seed, int linked, const ApBinding *label) {
    if (!g || !g->on || !ap_key_ok(seed)) return 1;
    load(g);
    const int verdict = ap_bind_verdict(&g->file, g->has_save, 1, seed);
    if (verdict == AP_BIND_FREE || verdict == AP_BIND_OURS || (verdict == AP_BIND_PROGRESS && linked)) {
        bind(g, seed, label);
        g->verdict = ap_slotgate_check(g->slots, seed, linked, g->file.room, g->why, sizeof g->why);
        return g->verdict == AP_BIND_OURS;
    }
    g->verdict = verdict;
    ap_bind_why(verdict, &g->file, g->why, sizeof g->why);
    return 0;
}
