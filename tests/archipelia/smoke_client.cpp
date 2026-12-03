// Archipelia P2a, manual smoke (ap_server_smoke.py): the service Core against a real Archipelago server, with a fake
// host standing in for the game. Needs apclientpp + nlohmann (P4). Usage: smoke_client <server> <slot> <folder> [seconds]
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <set>
#include <string>
#include <thread>
#include "ap_channel.h"   // P3: declarations only; the functions are defined below
#include "ap_core.h"
#include "rando/rando_options.h"   // (the Randomizer service is stood in for below)

namespace ap {
static std::deque<std::string> g_to_host, g_from_host;
static std::vector<std::string> g_watch;
int channel_take_down() { return 0; }
void channel_put_up(int) {}
int channel_active() { return 1; }
void channel_set_active(bool) {}
void channel_send(const std::string& l) { g_to_host.push_back(l); }
bool channel_take_line(std::string& l) { if (g_from_host.empty()) return false; l = g_from_host.front(); g_from_host.pop_front(); return true; }
void channel_reset() { g_to_host.clear(); g_from_host.clear(); }
std::unique_ptr<LobbyPort> make_lobby_port() { return nullptr; }
namespace rando { PlayerOptions player_options() { PlayerOptions o; o.error = "no Randomizer service in the smoke"; return o; } }   // (no lobby is joined here)
}

int main(int argc, char** argv) {
    if (argc < 4) { std::printf("usage: smoke_client server slot folder [seconds]\n"); return 2; }
    int seconds = argc > 4 ? std::atoi(argv[4]) : 30;
    ap::Core core(ap::make_paths(argv[3], ""), argv[3], std::string(argv[3]) + "/mods", nullptr);
    core.init();
    ap::ApSettings s;
    s.mode = ap::Mode::Server; s.server = argv[1]; s.slot = argv[2];   // (an Archipelago server: Lobby, the default, waits for a lobby)
    core.set_settings(s);
    core.connect();
    int delivered = 0, asked = 0; bool goal_sent = false;
    for (int t = 0; t < seconds * 50; t++) {
        core.tick();
        while (!ap::g_to_host.empty()) {                          // the fake host
            std::string l = ap::g_to_host.front(); ap::g_to_host.pop_front();
            std::printf("down: %s\n", l.c_str());
            if (l[0] == 'S') ap::g_from_host.push_back("H\t1\tlinked");
            else if (l[0] == 'L') ap::g_watch.push_back(l.substr(2, l.find('\t', 2) - 2));
            else if (l[0] == 'D') { asked++; ap::g_from_host.push_back("T\t" + l.substr(2, 12)); delivered++; }
            else if (l[0] == 'E') {
                for (const auto& id : ap::g_watch) ap::g_from_host.push_back("C\t" + id);
                ap::g_from_host.push_back("W");
                goal_sent = true;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    for (const auto& c : core.view().console) std::printf("console: %s\n", c.c_str());
    if (!core.view().error.empty()) std::printf("error: %s\n", core.view().error.c_str());
    std::printf("stage %d checked %d/%d goal %d records %d/%d\n", (int)core.view().stage, core.view().checked, core.view().total,
                core.view().goal, delivered, asked);
    if (core.view().stage == ap::Stage::Playing && goal_sent && core.view().goal) { std::printf("PASS\n"); return 0; }
    return 1;
}
