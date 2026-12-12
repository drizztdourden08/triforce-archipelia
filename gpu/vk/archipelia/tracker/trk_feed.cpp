// Archipelia: what feeds the Tracker (see trk_feed.h)
#include "trk_feed.h"
#include <map>
#include <mutex>
#include "../ap_log.h"
#include "../ap_paths.h"
#include "trk_hinted.h"
#include "trk_local.h"
#include "trk_offline.h"
#include "trk_patch.h"
#include "trk_received.h"
#include "trk_refresh.h"
#include "trk_store.h"
#include "trk_wallet.h"
#include "trk_watch.h"
#include "trk_world.h"

namespace ap::trk {
namespace fs = std::filesystem;

namespace {
std::mutex g_mu;                        // (the service and the menu thread both open seeds)
std::vector<std::string> g_received;    // the items received, in the server's order
fs::path g_local;                       // the local seed listed now; empty when none is
std::string g_offline;                  // the Archipelago seed listed with no room (settings and seed); empty when none is
fs::path g_run;                         // the run folder of the room's seed: where its received items are kept (trk_received.h)
std::set<int64_t> g_hinted;             // the checks of our world a hint names (kept in g_run with g_slot)
std::string g_slot;                     // our slot in the seed listed, from its patch
std::string g_said;                     // the last reason logged for an empty list (each opening with no seed asks again)

std::map<std::string, int> held_of(const std::vector<std::string>& names) {
    std::map<std::string, int> held;
    for (const std::string& n : names) held[n]++;
    return held;
}

void open_seed(Source source, const SeedInfo& info, const Paths& paths, bool watch = false, bool carry = false) {
    g_said.clear();
    log("the Tracker lists " + std::to_string(info.locs.size()) + (source == Source::Local ? " locations of the local seed" : " locations of the room's seed"));
    store().begin(source, info.locs, carry);
    watch_close();   // (after begin: a watch of the seed before cannot open late. A local seed's opens once exported)
    refresher().open(store().gen(), source, watch, info.settings, info.seed, paths.ootrr_exe, paths.root / "tracker");
}

/// the hints kept for this seed and slot: shown from the moment the seed is listed, with no room too
void load_hinted(const SeedInfo& info) {
    g_slot = info.slot;
    g_hinted = hinted_load(g_run, g_slot);
    store().set_hinted(g_hinted);
}

void fail(Source source, const std::string& error) {
    if (error != g_said) g_said = error, log("the Tracker has no rows: " + error);
    store().begin(source, {});
    watch_close();
    store().set_status(error);
}
}

void ap_connected(const Paths& paths, const std::string& patch_file, const std::set<int64_t>& checked,
                  const std::set<std::string>& same_game) {
    std::lock_guard<std::mutex> lk(g_mu);
    g_local.clear(), g_received.clear();
    SeedInfo info;
    std::string error;
    const std::string listed = g_offline;
    g_offline.clear();   // (what the list made with no room was: it is replaced, not added to, by the room's)
    if (!read_patch(patch_file, info, error)) { fail(Source::Archipelago, error); return; }
    for (Loc& l : info.locs) l.our_game = l.own || same_game.count(l.player) > 0;
    g_run = run_dir(paths, info.seed_key);
    open_seed(Source::Archipelago, info, paths, false, !listed.empty() && listed == info.settings + "\n" + info.seed);   // (the seed already listed: its access stays until the recompute)
    load_hinted(info);
    store().set_checked_ids(checked);
}

void ap_reconnected(const std::set<int64_t>& checked) {
    store().set_checked_ids(checked);
    refresher().poke();
}

void ap_items(const std::vector<std::string>& names, int first) {
    std::map<std::string, int> held;
    {
        std::lock_guard<std::mutex> lk(g_mu);
        if (first <= 0) g_received.clear();
        if (first > (int)g_received.size()) return;   // (a gap: the server sends the whole list again on the next sync)
        g_received.resize(first);
        g_received.insert(g_received.end(), names.begin(), names.end());
        held = held_of(g_received);
        if (!g_run.empty()) received_save(g_run, g_received);
    }
    store().set_held(held);
    refresher().poke();
}

void ap_checked(const std::vector<int64_t>& ids) {
    store().add_checked_ids(ids);
    refresher().poke();
}

void ap_closed() {
    std::lock_guard<std::mutex> lk(g_mu);
    g_received.clear(), g_local.clear(), g_offline.clear(), g_run.clear(), g_hinted.clear(), g_slot.clear();
    store().end();
    wallet_set({});
    watch_close();
}

void ap_hinted(const std::vector<int64_t>& ids) {
    std::lock_guard<std::mutex> lk(g_mu);
    const size_t before = g_hinted.size();
    g_hinted.insert(ids.begin(), ids.end());   // (a hint stays: the room never takes one back)
    if (g_hinted.size() == before) return;
    if (!g_run.empty() && !g_slot.empty()) hinted_save(g_run, g_slot, g_hinted);
    store().set_hinted(g_hinted);
}

void ap_wallet(bool online, int points, int cost) { wallet_set({online, points, cost}); }
void ap_reply(const std::string& line) { reply_push(line); }

// The seed the game runs is an Archipelago one and no room is reachable: its locations from its patch, its checks from the save
// in play (the local watch), its received items from the last run's file (trk_received.h), until the room connects
static void open_offline(const std::string& game_folder, const std::string& mods_folder) {
    const Paths paths = make_paths(game_folder, env_ootrr_exe());
    OfflineSeed found;
    const Offline what = find_offline(paths, mods_folder, found);
    g_local.clear();
    SeedInfo info;
    std::string error;
    if (what == Offline::NoSeed) { g_offline.clear(), fail(Source::Local, "No seed is switched on: make or pick one on the Randomizer tab."); return; }
    if (what == Offline::NoPatch) { g_offline.clear(), fail(Source::Local, found.error); return; }
    if (!read_patch(found.patch.string(), info, error)) { g_offline.clear(), fail(Source::Local, error); return; }
    const std::string id = info.settings + "\n" + info.seed;
    if (id == g_offline) return;   // (listed already)
    g_offline = id, g_run = run_dir(paths, info.seed_key);
    for (Loc& l : info.locs) l.our_game = l.own;   // (no room says the other players' games: their items show by name)
    open_seed(Source::Archipelago, info, paths, true);
    load_hinted(info);
    g_received = received_load(g_run);
    store().set_held(held_of(g_received));
    store().set_standing("Not connected to the room: showing what this PC knows.");
    refresher().poke();
}

void local_open(const std::string& game_folder, const std::string& mods_folder) {
    std::lock_guard<std::mutex> lk(g_mu);
    if (store().source() == Source::Archipelago && g_offline.empty()) return;   // (a room's list)
    const fs::path seed = active_local_seed(mods_folder);
    if (seed.empty()) { open_offline(game_folder, mods_folder); return; }
    g_offline.clear();
    if (seed == g_local) return;
    g_local = seed;
    SeedInfo info;
    std::string error;
    if (!read_local_seed(seed, info, error)) { fail(Source::Local, error); return; }
    open_seed(Source::Local, info, make_paths(game_folder, env_ootrr_exe()), true);
}
}
