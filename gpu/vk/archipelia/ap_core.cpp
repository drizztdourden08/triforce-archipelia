// Archipelia: service state machine, commands and per-tick work.
#include "ap_build_log.h"
#include "ap_core.h"
#include "ap_channel.h"   // P3
#include "ap_log.h"
#include "ap_settings.h"
#include "tracker/trk_feed.h"

namespace ap {
namespace fs = std::filesystem;

Core::Core(const Paths& paths, const std::string& game, const std::string& mods, std::unique_ptr<LobbyPort> lobby)
    : paths_(paths), game_(game), mods_(mods), lobby_(std::move(lobby)), bridge_(*this) {}

Core::~Core() { channel_set_active(false); channel_reset(); }

void Core::set_stage(Stage s, const std::string& status) { v_.stage = s; v_.status = status; }

void Core::fail(const std::string& text) {
    v_.error = text;
    v_.slot_taken = false;
    set_stage(Stage::Failed, text);
    console(text);
    if (client_) client_->disconnect();
    if (bridge_.started()) bridge_.end();
    trk::ap_closed();
    closing_ = 10;
    building_ = false;
    warn_offline();
}

void Core::refresh_lists() { v_.patches = list_patches(paths_.patches); }

void Core::init() {
    st_ = load_settings(paths_.settings_ini);
    refresh_lists();
    if (lobby_) lobby_->configure(st_, paths_.seats_json.string(), paths_.patches.string());
    set_stage(Stage::Options, "Not connected");
    std::error_code ec;
    const fs::path& resume = paths_.resume;
    active_seed_ = active_seed_key(mods_);
    if (fs::exists(resume, ec)) {       // a build ended with a restart: part of the session the player started, so it always rejoins (whatever the option says)
        fs::remove(resume, ec);
        log(st_.mode == Mode::Lobby ? "rejoining the saved lobby seat after the restart" : "reconnecting to the saved server and slot after the restart");
        rejoin_saved();
    } else if (!active_seed_.empty()) {   // a plain launch with a seed mod on: Auto reconnect (On by default)
        if (!st_.auto_connect) log("not reconnecting at game start: the option is off");
        else if (!can_rejoin()) log("not reconnecting at game start: no saved lobby seat, or no saved server and slot");
        else log("reconnecting at game start (Auto reconnect is on)"), rejoin_saved();
    }
    if (v_.stage == Stage::Options) warn_offline();
    v_.loaded = true;
}

void Core::set_settings(const ApSettings& s) {
    st_ = s;
    if (v_.stage == Stage::Options && !v_.in_lobby) { v_.join_failed = false; v_.error.clear(); }
    if (!save_settings(paths_.settings_ini, s)) log("cannot write " + paths_.settings_ini.string());
    if (lobby_) lobby_->configure(st_, paths_.seats_json.string(), paths_.patches.string());
}

std::vector<std::string> Core::take_notices() {
    std::vector<std::string> out(notices_.begin(), notices_.end());
    notices_.clear();
    return out;
}

void Core::tick() {
    ticks_++;
    std::string line;
    while (channel_take_line(line)) bridge_.on_host_line(line);
    if (client_) client_->poll();
    pump_lobby();
    pump_build();
    std::string said;   // (every 20 ticks while idle: a seed mod without its settings file, ap_seed_settings.h)
    if (!building_ && (seed_settings_.running() || ticks_ % 20 == 0) &&
        seed_settings_.pump(paths_.ootrr_exe.string(), paths_.patches.string(), mods_, seed_key_.empty() ? active_seed_ : seed_key_, said))
        console(said);
    if (closing_ > 0 && --closing_ == 0) { channel_set_active(false); channel_reset(); }
    if (ticks_ % 100 == 0 && !in_room_) refresh_lists();
    update_counts();
}

void Core::update_counts() {
    v_.checked = bridge_.checked(); v_.total = bridge_.total(); v_.goal = bridge_.goal_reached();
    v_.game_state = bridge_.game_state();
    v_.seed_offline = !active_seed_.empty() && v_.stage == Stage::Options;
    v_.mod_seed = active_seed_;
    v_.can_rejoin = can_rejoin();
    v_.link_lost = !v_.room.empty() && !(client_ && client_->slot_connected());
    if (v_.stage == Stage::Playing && v_.link_lost) v_.status = "Connection to the room lost. Trying again; your checks are kept.";
    else if (v_.stage == Stage::Playing)
        v_.status = v_.room + " | " + v_.slot + " | " + std::to_string(v_.checked) + "/" + std::to_string(v_.total) + " | " + v_.game_state;
}

void Core::pump_build() {
    if (!building_) return;
    std::string out;
    const bool running = build_.poll(out);
    if (!running || !out.empty()) {   // (cleaned as a whole: a line can arrive in two reads)
        v_.build_log = clean_build_log(build_.log());
        if (v_.build_log.size() > 30000) v_.build_log.erase(0, v_.build_log.size() - 30000);
    }
    if (running) return;
    building_ = false;
    if (!build_.ok()) { fail(build_.error()); return; }
    seed_settings_.forget();   // (the build replaced the mod folder: its settings file is written again)
    write_text_atomic(paths_.resume, "1\n");
    set_stage(Stage::Restart, "The seed is built. Restart the game to load it.");
}

void Core::start_connect(const std::string& server, const std::string& slot, const std::string& password) {
    if (bridge_.started()) bridge_.end();
    channel_reset();
    channel_set_active(true);
    closing_ = 0, socket_note_.clear();
    in_room_ = false; v_.error.clear(); v_.room.clear(), v_.slot_taken = false;
    room_server_ = server; room_slot_ = slot; room_password_ = password;
    client_.reset(new Client(*this, paths_.data_packages));
    set_stage(Stage::Connecting, "Connecting to " + server + "...");
    client_->connect(server, slot, password, st_.deathlink);
}

void Core::connect() {
    if (st_.mode == Mode::Lobby) { v_.error = "In lobby mode the lobby starts the connection."; return; }
    if (st_.server.empty() || st_.slot.empty()) { fail("Enter the server address and the slot name first."); return; }
    start_connect(st_.server, st_.slot, st_.password);
}

void Core::close_room() {
    if (bridge_.started()) bridge_.end();
    if (client_) client_->disconnect();
    closing_ = 10;   // the host reads X on its next ticks, then the channel is switched off
    in_room_ = false; building_ = false;
    v_.room.clear(), v_.slot.clear(), v_.slot_taken = false;   // (the room is closed: the panel no longer shows it)
}

void Core::disconnect() { lobby_watch_ = false, room_stopped_ = false; close_room(); set_stage(Stage::Options, "Not connected"); }

void Core::pick_patch(const std::string& name) { picked_patch_ = name; }

void Core::build() {
    if (picked_patch_.empty()) { fail("Pick a patch (.apootrr) first. Put it in " + paths_.patches.string() + "."); return; }
    std::string err;
    std::string key = seed_key_.empty() ? seed_key_of_patch(picked_patch_) : seed_key_;
    v_.build_log.clear();
    if (!build_.start(paths_, (paths_.patches / picked_patch_).string(), game_, mods_, key, err)) { fail(err); return; }
    building_ = true;
    set_stage(Stage::Building, "Building the seed");
}

void Core::link(bool keep) { bridge_.link(keep); set_stage(Stage::Linking, "Linking this save"); }
void Core::say(const std::string& t) { if (client_) client_->say(t); }
void Core::pause(bool on) { v_.paused = on; bridge_.pause(on); }
void Core::skip(const std::string& key, bool on) { bridge_.skip(key, on); }
void Core::deathlink(bool on) { st_.deathlink = on; save_settings(paths_.settings_ini, st_); if (client_) client_->set_deathlink(on); }
}  // namespace ap
