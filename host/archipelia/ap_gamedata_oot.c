/* Archipelia: ApGameData on the real game: GameDataMgr's Bools and Ints (hos_main.c's helpers, oot_gamedata.h), the
   collected-object table, the event manager. Everything runs on the game thread (ap_link.c: every frame, the title included); nothing but ready() reads before a save is loaded. */
#include "ap_gamedata.h"
#include "ap_link_life.h"
#include "oot_gamedata.h"

#define COLLECTED_AT 0xc58ULL            /* the table's header in GameDataMgr */
#define COLLECTED_MAX (1u << 20)         /* a count above this is not a table */
#define COLLECTED_BIT 0x100000000ULL     /* an entry's flags: collected */

static Ctx *game(void *self) { return (Ctx *)self; }

static int oot_ready(void *self) {
    Ctx *c = game(self);
    int loading = 0;
    if (!oot_singleton(c, OOT_GAMEDATA_SLOT) || !oot_save_loaded(c)) return 0;   /* (the title and the file select: no save) */
    return !(oot_gamedata_bool(c, AP_HASH_LOADING_BANC, &loading) && loading);   /* Sequence_IsLoadingBanc */
}

static int oot_get_bool(void *self, uint32_t hash) {
    Ctx *c = game(self);
    const uint64_t mgr = oot_singleton(c, OOT_GAMEDATA_SLOT);
    const uint64_t entry = mgr ? oot_gd_bool(c, mgr, hash) : 0;
    return entry ? recomp_load8(c, entry + 22) & 1 : -1;
}

static int oot_set_bool(void *self, uint32_t hash, int v) {
    Ctx *c = game(self);
    const uint64_t mgr = oot_singleton(c, OOT_GAMEDATA_SLOT);
    return mgr && oot_gd_bool(c, mgr, hash) && oot_gd_set(c, mgr, hash, v ? 1u : 0u, 1);   /* the game's own setter, as Debug > Game flags */
}

static int64_t oot_get_int(void *self, uint32_t hash) {
    Ctx *c = game(self);
    const uint64_t mgr = oot_singleton(c, OOT_GAMEDATA_SLOT);
    const uint64_t entry = mgr ? oot_gd_int(c, mgr, hash) : 0;
    return entry ? (int64_t)(int32_t)recomp_load32(c, entry + 0x1c) : INT64_MIN;
}

static int oot_set_int(void *self, uint32_t hash, int32_t v) {
    Ctx *c = game(self);
    const uint64_t mgr = oot_singleton(c, OOT_GAMEDATA_SLOT);
    return mgr && oot_gd_int(c, mgr, hash) && oot_gd_set(c, mgr, hash, (uint32_t)v, 0);
}

/* UNVERIFIED (needs the owner's dump, a hidden run): the collected-object table at GameDataMgr + 0xc58, which is OOTRR's
   GDM + 0xdc0 minus 0x168. u32 count at +0, u64 pointer at +8 (as OOTRR's gdm.rs reads it), then 16-byte entries
   {u64 key, u64 flags}; collected = flags & 0x100000000. A count out of range or a null pointer: -1, logged once. */
static int oot_collected(void *self, uint64_t key) {
    static int logged;
    Ctx *c = game(self);
    const uint64_t mgr = oot_singleton(c, OOT_GAMEDATA_SLOT);
    const uint32_t count = mgr ? recomp_load32(c, mgr + COLLECTED_AT) : 0;
    const uint64_t entries = mgr ? recomp_load64(c, mgr + COLLECTED_AT + 8) : 0;
    if (!mgr || !entries || count > COLLECTED_MAX) {
        if (mgr && !logged++) hos_log("archipelia: the collected-object table at GameDataMgr+0xc58 is not readable (count %u, pointer %#llx)", count, (unsigned long long)entries);
        return -1;
    }
    for (uint32_t i = 0; i < count; i++)
        if (recomp_load64(c, entries + 16ULL * i) == key) return (recomp_load64(c, entries + 16ULL * i + 8) & COLLECTED_BIT) != 0;
    return 0;
}

static int oot_event_playing(void *self) {
    Ctx *c = game(self);
    const uint64_t events = oot_singleton(c, OOT_EVENTMGR_SLOT);
    return events && recomp_load64(c, events + 104) ? 1 : 0;
}

static int oot_kill_link(void *self) { return ap_link_kill(game(self)); }

void ap_gamedata_oot(Ctx *c, struct ApGameData *out) {
    out->self = c;
    out->ready = oot_ready;
    out->get_bool = oot_get_bool;
    out->set_bool = oot_set_bool;
    out->get_int = oot_get_int;
    out->set_int = oot_set_int;
    out->collected = oot_collected;
    out->event_playing = oot_event_playing;
    out->kill_link = oot_kill_link;
}
