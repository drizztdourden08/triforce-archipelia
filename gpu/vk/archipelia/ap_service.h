// gpu/vk/archipelia/ap_service.h
#pragma once
#include <string>
#include <vector>
namespace ap {
enum class Mode { Lobby, Server };
enum class Stage { Unavailable, Options, Browsing, Joining, Waiting, Ready, Fetching, Building, Restart,
                   Connecting, Linking, Playing, Failed };
struct LobbyRow { std::string name, url, host; int players = 0; bool lan = false; };
struct HintRow { std::string finder, receiver, item, location, entrance; bool found = false; };
struct ApSettings { Mode mode = Mode::Server; std::string server, slot = "Link", password, lobby_url, preset, settings_string;
                    bool deathlink = false, auto_connect = true; };
struct ApView {
    Stage stage = Stage::Options; std::string status, error;   // status: one line for the page header
    std::string room, slot, seed_key, game_state;               // game_state: H's state
    int checked = 0, total = 0; bool goal = false, paused = false;
    std::vector<std::string> console, notices;                  // notices: taken by the toast
    std::vector<HintRow> hints; std::vector<LobbyRow> lobbies;
    std::vector<std::string> patches;                           // Server mode .apootrr names
    std::string build_log; bool approval_needed = false;
    bool seed_offline = false;                                  // a seed mod is on and no room is connected: its checks wait
    bool can_rejoin = false;                                    // a saved lobby seat (lobby mode) or a saved server and slot (server mode)
    bool loaded = false;                                        // Core::init ran: settings.ini is read, settings() is true
};
bool available();                              // false on Linux and when ARCHIPELIA_OOTRR_EXE is unset
void start(const std::string& game_folder, const std::string& mods_folder);   // once, from ap_page_boot (a reconnect is pending) or ap_page_open
void stop();                                   // DLL unload
ApView view();                                 // copy under the service mutex
std::vector<std::string> take_notices();
ApSettings settings(); void set_settings(const ApSettings& s);   // saved to settings.ini
void browse(bool on); void join(const std::string& url_or_code); void leave();
void pick_patch(const std::string& name); void rejoin(); void connect(); void disconnect();
void build(); void link(bool keep); void say(const std::string& text);
void pause(bool on); void skip(const std::string& record_key, bool on); void deathlink(bool on);
}
