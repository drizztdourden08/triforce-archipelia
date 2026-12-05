/* Archipelia: the Deliverer's view of a give in progress (Busy) and of a wait for the game (see ap_deliver.h) */
#include "ap_deliver.h"
#include "ap_names.h"

/* true while the game plays an item get. A Busy that stays on is cut only when BOTH CUT_OFF of wall time and CUT_OFF_FRAMES
   of game frames passed (a game at 0.3 fps is slow, not stuck). A record whose Got is true was taken: it is never reset, or
   it would be given twice. Order for the rest: Got, Open, then Busy, so an item is offered twice at worst, never lost */
int ap_deliver_in_give(ApDeliver *d, ApShared *sh, const ApGameData *gd, int64_t now) {
    if (gd->get_bool(gd->self, d->h_busy) != 1) return d->has_busy = 0;
    if (!d->has_busy) d->has_busy = 1, d->busy_since = now, d->busy_frames = d->frames;
    if (now - d->busy_since < AP_CUT_OFF_NS || d->frames - d->busy_frames < AP_CUT_OFF_FRAMES) return 1;
    d->has_busy = 0;
    for (int i = 0; i < d->n; i++) {
        ApRec *r = &d->rec[i];
        if (r->got == 1 || gd->get_bool(gd->self, r->h_open) != 1) continue;
        if (!gd->set_bool(gd->self, r->h_got, 0) || !gd->set_bool(gd->self, r->h_open, 0)) return 1;
        ap_out_one(&sh->out, 'B', r->key);
    }
    gd->set_bool(gd->self, d->h_busy, 0);
    return 1;
}

/* a record waits for the game: an `I` line once per wait, saying why (an event playing, or the mod still holding a give) */
void ap_deliver_wait_note(ApDeliver *d, ApShared *sh, const ApGameData *gd) {
    int why = 0;
    for (int i = 0; i < d->n && !sh->room.paused; i++) {
        const ApRec *r = &d->rec[i];
        if (r->skipped || r->missing || r->got != 0) continue;
        why = gd->event_playing(gd->self) ? 1 : gd->get_bool(gd->self, d->h_pending) == 1 ? 2 : 0;
        break;
    }
    if (why == 2 && d->wait_why != 2) {   /* (Pending is on for a poll after every ask: only a second poll in a row is a wait) */
        d->wait_why = d->wait_why == 3 ? 2 : 3;
        if (d->wait_why == 3) return;
    } else if (why == 1 && d->wait_why != 1) d->wait_why = 1;
    else {
        d->wait_why = why ? d->wait_why : 0;
        return;
    }
    ap_out_info(&sh->out, why == 1 ? "an item is waiting: the game cannot take it while a cutscene or event plays" :
                                     "an item is waiting: the game is still handling the one before it");
}
