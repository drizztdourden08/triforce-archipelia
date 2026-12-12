/* Archipelia: Link's live life, the field the game's damage path writes and his death reads (nx2/oot_patches.py patch_damage:
   the actor's +7184 points at a record whose +8 is the life, a u32). GameData's Life Int is only a mirror of it, so a
   DeathLink received writes this one. Link's actor is known only while his update runs (hos_main.c calls ap_link_note
   from it); a note older than AP_LINK_FRESH_NS means no Link now (a menu, a loading screen): the kill waits. */
#include "ap_link_life.h"
#include "oot_gamedata.h"

#define AP_LINK_FRESH_NS 500000000LL
#define LIFE_RECORD 7184ULL   /* actor +: the pointer to the life record */
#define LIFE_FIELD 8ULL       /* record +: the life */

int hos_oot_is_player(Ctx *c, uint64_t actor);   /* host/hos_main.c */

static uint64_t link_actor;
static int64_t link_seen_ns;

void ap_link_note(uint64_t actor, int64_t now_ns) {
    link_actor = actor;
    link_seen_ns = now_ns;
}

int ap_link_kill(Ctx *c) {
    const uint64_t actor = link_actor;
    if (!actor || hos_now_ns() - link_seen_ns > AP_LINK_FRESH_NS || !hos_oot_is_player(c, actor)) return 0;
    const uint64_t record = recomp_load64(c, actor + LIFE_RECORD);
    if (!record) return 0;
    recomp_store32(c, record + LIFE_FIELD, 0);
    return 1;
}
