// gpu/vk/archipelia/ap_service.h
#pragma once
#include <string>
#include <vector>
namespace ap {
enum class Mode { Lobby, Server };
enum class LobbyWhere { Local, Lan, Remote };
enum class LobbyDetect { Auto, Manual };      // Remote is always Manual
enum class Stage { Unavailable, Options, Joining, Waiting, Ready, Fetching, Building, Restart,
                   Connecting, Linking, Playing, Failed };
struct LobbyRow {                 // one lobby of the Auto list
    std::string name, server, server_name, token;   // server: host:port browsed; token: the joinToken (never drawn)
    std::string engine_ap, admission;               // admission: "open" or "host-approval"
    int seats_free = 0, seats_total = 0; bool joinable = false;
};
struct ServerLine {               // a browsed server that has no lobby row to show
    enum class State { Waiting, Failed, Empty } state = State::Waiting;
    std::string title, text;      // title: server name or address; text: the failure sentence (Failed)
    bool unreachable = false;     // Failed: nothing answered there (no connection, or no answer in time)
};
struct LobbyCheckView {           // lobby.info of the target
    enum class State { Idle, Checking, Ok, Failed } state = State::Idle;
    std::string name, engine_ap, admission, error;
    int seats_free = 0, seats_total = 0; bool joinable = false;
    std::vector<std::string> free_seats;            // the named seats still free
};
struct LobbyTarget { std::string address, code, token, label, seat; };   // code (Manual) or token (Auto), never both
struct RoomSlot { std::string name, game, state, reason; };   // one of our slots in the lobby (state: uploading, checking, waiting, ok, refused...)
struct RoomView {                 // the lobby we are in, from lobby.state (tab-design.md 5.5); empty before the first one
    std::string phase, admission; bool ready = false;   // phase: the lobby's (open, generating...); admission: ours (pending, approved, refused)
    std::string name;                                   // the lobby's name (lobby.info)
    std::vector<RoomSlot> slots;                        // ours
    int others_approved = -1, others_pending = -1;      // the other members (-1: the server did not say)
    bool stopped = false;                               // the host stopped the room (room.status "stopped"): the seat is kept
    bool reconnecting = false;                          // Archipelia's lobby cannot be reached: it is tried again until it can
};
struct HintRow { std::string finder, receiver, item, location, entrance; bool found = false;
                 int finder_slot = 0, receiver_slot = 0; int64_t location_id = 0; };   // the ids: the Tracker keys a hint by them, not by text
inline const char* const kSlotTaken = "Another client is already on this slot";
struct ApSettings { Mode mode = Mode::Lobby; LobbyWhere lobby_where = LobbyWhere::Local;
                    LobbyDetect lobby_detect = LobbyDetect::Auto;
                    std::string server, slot = "Link", password, lobby_url, lobby_code, preset, settings_string;
                    int local_port = 38290; bool deathlink = false, auto_connect = true; };
// lobby_url is the Manual address (host[:port]); lobby_code the Manual code
struct ApView {
    Stage stage = Stage::Options; std::string status, error;   // status: one line for the page header
    std::string room, slot, seed_key, game_state;               // game_state: H's state
    int checked = 0, total = 0; bool goal = false, paused = false;
    std::vector<std::string> console, notices;                  // notices: taken by the toast
    std::vector<HintRow> hints; std::vector<LobbyRow> lobbies;
    std::vector<std::string> patches;                           // Server mode .apootrr names
    std::string build_log; bool approval_needed = false;
    std::vector<ServerLine> servers; std::string scan_error; bool scanning = false;
    LobbyCheckView check; RoomView lobby_room; bool saved_seat = false; std::string seat_name, seat_server; bool in_lobby = false; bool join_failed = false;
    bool seed_offline = false;                                  // a seed mod is on and no room is connected: its checks wait
    std::string mod_seed;                                       // the seed key of the seed mod on at start, "" none
    bool slot_taken = false;                                    // another client is on this slot too (kSlotTaken)
    bool link_lost = false;                                     // in a room whose connection is down: it is tried again (Failed: it is not)
    bool can_rejoin = false;                                    // a saved lobby seat (lobby mode) or a saved server and slot (server mode)
    bool loaded = false;                                        // Core::init ran: settings.ini is read, settings() is true
};
bool available(const std::string& game_folder);   // false without websockets or when no pinned OOTRR is found (ap_ootrr.h: env ARCHIPELIA_OOTRR_EXE, else <game>/randomizer/ootrr)
void start(const std::string& game_folder, const std::string& mods_folder);   // once, from ap_page_boot (a reconnect is pending) or ap_page_open
void stop();                                   // the exit: vk_replay.cpp option_set(HOS_OPT_EXITING)
ApView view();                                 // copy under the service mutex
// What the title and its save list show of the room (ap_saves.h, ap_badge.cpp): a few fields, cheap to copy every frame
struct RoomInfo {
    bool joined = false;          // the slot has been accepted (room, slot and seed known); link_lost says whether it is connected now
    bool link_lost = false;       // joined, but the connection is down
    bool failed = false;          // joined, but the connection was given up (the tab says why)
    bool in_room = false;         // joined, in a lobby, or on the way to a room: the save list follows the room's rule
    std::string label, game, seed, slot, game_state, mod_seed;   // label: the lobby's name, else the server; seed: "" not known yet
};
RoomInfo room_info();
std::vector<std::string> take_notices();
ApSettings settings(); void set_settings(const ApSettings& s);   // saved to settings.ini
void browse(bool on);                      // starts or stops browsing; changes no stage
void target(const LobbyTarget& t);         // the lobby picked or typed: lobby.info (debounced), seats, saved seat
void join_lobby(const LobbyTarget& t);
void join(const std::string& url_or_code); // the restart's resume
void forget_seat();
void leave();                              // the player's own leave: `leave` is sent, the saved seat cleared, the room's connection closed
void cancel_join();                        // Back or Cancel: ends the lobby session and the room's connection, sends no `leave`, keeps the seat
void pick_patch(const std::string& name); void rejoin(); void connect(); void disconnect();
void build(); void link(bool keep); void say(const std::string& text);
void pause(bool on); void skip(const std::string& record_key, bool on); void deathlink(bool on);
}
