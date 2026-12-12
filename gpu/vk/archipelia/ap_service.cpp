// Archipelia: the service thread. Commands from the menu post to a queue and return at once; the thread (20 ms loop)
// drains them, runs Core::tick and publishes a copy of ApView. Design 2c.
#include "ap_service.h"
#include "ap_client.h"   // kGameName
#include "ap_core.h"
#include "ap_log.h"
#include "ap_ootrr.h"
#include "net/ws_conn.h"
#include "rando/rando_global.h"
#include <atomic>
#include <chrono>
#include <functional>
#include <mutex>
#include <thread>

namespace ap {
namespace {
std::mutex g_mu;                                  // guards g_queue, g_view, g_settings
std::deque<std::function<void(Core&)>> g_queue;
ApView g_view;
ApSettings g_settings;
// (a std::thread still joinable when its static is destroyed ends the process in std::terminate: this one is joined first)
struct Worker {
    std::thread th;
    std::atomic<bool> run{false};
    ~Worker() { run = false; if (th.joinable()) th.join(); }
};
Worker g_worker;
std::atomic<bool>& g_run = g_worker.run;
std::thread& g_thread = g_worker.th;
std::atomic<bool> g_started{false};

void post(std::function<void(Core&)> fn) {
    std::lock_guard<std::mutex> l(g_mu);
    g_queue.push_back(std::move(fn));
}

void run(std::string game, std::string mods) {
    install_host_log();
    log("service started");
    Paths paths = make_paths(game, ootrr_exe(game));
    Core core(paths, game, mods, make_lobby_port());
    core.init();
    {
        std::lock_guard<std::mutex> l(g_mu);
        g_settings = core.settings();
        g_view = core.view();
    }
    while (g_run) {
        std::deque<std::function<void(Core&)>> work;
        { std::lock_guard<std::mutex> l(g_mu); work.swap(g_queue); }
        for (auto& fn : work) fn(core);
        core.tick();
        {
            std::lock_guard<std::mutex> l(g_mu);
            ApView fresh = core.view();
            std::vector<std::string> notices = core.take_notices();
            fresh.notices = g_view.notices;                          // notices wait here until the toast takes them
            fresh.notices.insert(fresh.notices.end(), notices.begin(), notices.end());
            g_view = std::move(fresh);
            g_settings = core.settings();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
}
}  // namespace

bool available(const std::string& game_folder) { return net::ws_supported() && !ootrr_exe(game_folder).empty(); }   // Archipelia: env or the launcher's install

void start(const std::string& game_folder, const std::string& mods_folder) {
    if (g_started.exchange(true)) return;
    if (!available(game_folder)) {
        std::lock_guard<std::mutex> l(g_mu);
        g_view.stage = Stage::Unavailable;
        g_view.status = "Not available yet";
        return;
    }
    rando::service_start(game_folder, ootrr_exe(game_folder));   // Archipelia: the Randomizer page's values and settings string, which the lobby join takes
    g_run = true;
    g_thread = std::thread(run, game_folder, mods_folder);
}

void stop() {
    g_run = false;
    if (g_thread.joinable()) g_thread.join();
    g_started = false;
    rando::service_stop();
}

ApView view() { std::lock_guard<std::mutex> l(g_mu); return g_view; }

RoomInfo room_info() {
    std::lock_guard<std::mutex> l(g_mu);
    const ApView& v = g_view;
    RoomInfo r;
    r.joined = !v.room.empty() && !v.seed_key.empty();
    r.failed = r.joined && v.stage == Stage::Failed, r.link_lost = r.joined && v.link_lost && !r.failed;
    const bool going = v.stage != Stage::Options && v.stage != Stage::Unavailable && v.stage != Stage::Failed;
    r.in_room = r.joined || v.in_lobby || going;
    r.label = !v.lobby_room.name.empty() ? v.lobby_room.name : v.room;
    r.game = kGameName;
    r.seed = r.joined ? v.seed_key : "";
    r.slot = v.slot;
    r.game_state = v.game_state;
    r.mod_seed = v.mod_seed;
    return r;
}

std::vector<std::string> take_notices() {
    std::lock_guard<std::mutex> l(g_mu);
    std::vector<std::string> out;
    out.swap(g_view.notices);
    return out;
}

ApSettings settings() { std::lock_guard<std::mutex> l(g_mu); return g_settings; }
void set_settings(const ApSettings& s) {
    { std::lock_guard<std::mutex> l(g_mu); g_settings = s; }
    post([s](Core& c) { c.set_settings(s); });
}

void browse(bool on) { post([on](Core& c) { c.browse(on); }); }
void target(const LobbyTarget& t) { post([t](Core& c) { c.target(t); }); }
void join_lobby(const LobbyTarget& t) { post([t](Core& c) { c.join_lobby(t); }); }
void join(const std::string& u) { post([u](Core& c) { c.join(u); }); }
void forget_seat() { post([](Core& c) { c.forget_seat(); }); }
void leave() { post([](Core& c) { c.leave(); }); }
void cancel_join() { post([](Core& c) { c.cancel_join(); }); }
void pick_patch(const std::string& n) { post([n](Core& c) { c.pick_patch(n); }); }
void rejoin() { post([](Core& c) { c.rejoin(); }); }
void connect() { post([](Core& c) { c.connect(); }); }
void disconnect() { post([](Core& c) { c.disconnect(); }); }
void build() { post([](Core& c) { c.build(); }); }
void link(bool keep) { post([keep](Core& c) { c.link(keep); }); }
void say(const std::string& t) { post([t](Core& c) { c.say(t); }); }
void pause(bool on) { post([on](Core& c) { c.pause(on); }); }
void skip(const std::string& k, bool on) { post([k, on](Core& c) { c.skip(k, on); }); }
void deathlink(bool on) { post([on](Core& c) { c.deathlink(on); }); }
}  // namespace ap
