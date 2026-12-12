/* Archipelia: DeathLink (see ap_deathlink.h) */
#include "ap_deathlink.h"

void ap_deathlink_init(ApDeathlink *dl) {
    memset(dl, 0, sizeof *dl);
    dl->life_prev = -1;
}

void ap_deathlink_kill(ApDeathlink *dl, int64_t now) {
    dl->pending = 1;
    dl->pending_until = now + AP_DEATH_DROP_NS;
}

static void answer(ApShared *sh, const char *result) { ap_out_one(&sh->out, 'k', result); }

/* a waiting `K`: done when Link is free, 2 when already dead, dropped after the wait */
static void apply_kill(ApDeathlink *dl, ApShared *sh, const ApGameData *gd, int64_t life, int64_t now) {
    if (now > dl->pending_until) {
        dl->pending = 0;
        answer(sh, "0");
    } else if (life == 0) {
        dl->pending = 0;
        answer(sh, "2");
    } else if (life != INT64_MIN && !gd->event_playing(gd->self) && gd->kill_link(gd->self)) {
        gd->set_int(gd->self, AP_HASH_LIFE, 0);   /* (the mirror, so the fall to 0 reads at once) */
        dl->pending = 0;
        dl->suppress = 1;
        dl->suppress_until = now + AP_DEATH_QUIET_NS;
        answer(sh, "1");
    }
}

void ap_deathlink_tick(ApDeathlink *dl, ApShared *sh, const ApGameData *gd, int64_t now) {
    if (now < dl->next_ns) return;
    dl->next_ns = now + AP_DEATH_EVERY_NS;
    const int64_t life = gd->get_int(gd->self, AP_HASH_LIFE);
    if (dl->pending) apply_kill(dl, sh, gd, life, now);
    if (life == INT64_MIN) return;
    if (dl->suppress && (life == 0 || now > dl->suppress_until)) dl->suppress = 0;
    else if (!dl->suppress && life == 0 && dl->life_prev > 0) {
        ap_out_info(&sh->out, "DeathLink: Link's life fell from %lld to 0: his death goes out", (long long)dl->life_prev);
        ap_out_line(&sh->out, 'Y', 0, NULL);
    }
    dl->life_prev = life;
}
