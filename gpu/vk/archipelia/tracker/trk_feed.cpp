// Archipelia: what feeds the Tracker (see trk_feed.h)
#include "trk_feed.h"
#include <map>
#include <mutex>
#include "../ap_log.h"
#include "../ap_paths.h"
#include "trk_local.h"
#include "trk_patch.h"
#include "trk_refresh.h"
#include "trk_store.h"
#include "trk_watch.h"
#include "trk_world.h"

namespace ap::trk {
namespace fs = std::filesystem;

namespace {
std::mutex g_mu;                        // (the service and the menu thread both open seeds)
std::vector<std::string> g_received;    // the items received, in the server's order
fs::path g_local;                       // the local seed listed now; empty when none is
std::string g_said;                     // the last reason logged for an empty list (each opening with no seed asks again)

void open_seed(Source source, const SeedInfo& info, const Paths& paths) {
    g_said.clear();
    log("the Tracker lists " + std::to_string(info.locs.size()) + (source == Source::Local ? " locations of the local seed" : " locations of the room's seed"));
    store().begin(source, info.locs);
    watch_close();   // (after begin: a watch of the seed before cannot open late. A local seed's opens once exported)
    refresher().open(store().gen(), source, info.settings, info.seed, paths.ootrr_exe, paths.root / "tracker");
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
    if (!read_patch(patch_file, info, error)) { fail(Source::Archipelago, error); return; }
    for (Loc& l : info.locs) l.our_game = l.own || same_game.count(l.player) > 0;
    open_seed(Source::Archipelago, info, paths);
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
        for (const std::string& n : g_received) held[n]++;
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
    g_received.clear(), g_local.clear();
    store().end();
    watch_close();
}

void local_open(const std::string& game_folder, const std::string& mods_folder) {
    std::lock_guard<std::mutex> lk(g_mu);
    if (store().source() == Source::Archipelago) return;
    const fs::path seed = active_local_seed(mods_folder);
    if (seed == g_local && !seed.empty()) return;
    g_local = seed;
    if (seed.empty()) { fail(Source::Local, "No seed is switched on: make or pick one on the Randomizer tab."); return; }
    SeedInfo info;
    std::string error;
    if (!read_local_seed(seed, info, error)) { fail(Source::Local, error); return; }
    open_seed(Source::Local, info, make_paths(game_folder, env_ootrr_exe()));
}
}
