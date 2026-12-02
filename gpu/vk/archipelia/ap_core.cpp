// Archipelia: service state machine, commands and per-tick work.
#include "ap_core.h"
#include "ap_channel.h"   // P3
#include "ap_log.h"
#include "ap_settings.h"
#include "rando/rando_global.h"   // Archipelia: the Randomizer page's options for the lobby join

namespace ap {
namespace fs = std::filesystem;

Core::Core(const Paths& paths, const std::string& game, const std::string& mods, std::unique_ptr<LobbyPort> lobby)
    : paths_(paths), game_(game), mods_(mods), lobby_(std::move(lobby)), bridge_(*this) {}

Core::~Core() { channel_set_active(false); channel_reset(); }

void Core::set_stage(Stage s, const std::string& status) { v_.stage = s; v_.status = status; }

void Core::fail(const std::string& text) {
    v_.error = text;
    set_stage(Stage::Failed, text);
    console(text);
    if (client_) client_->disconnect();
    if (bridge_.started()) bridge_.end();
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
    if (fs::exists(resume, ec)) {       // a build ended with a restart: part of the session the player started, so it always rejoins (whatever auto_connect is)
        fs::remove(resume, ec);
        log(st_.mode == Mode::Lobby ? "rejoining the saved lobby seat after the restart" : "reconnecting to the saved server and slot after the restart");
        rejoin_saved();
    } else if (!active_seed_.empty()) {   // a plain launch with a seed mod on: Reconnect when the game starts
        if (!st_.auto_connect) log("not reconnecting at game start: the option is off");
        else if (!can_rejoin()) log("not reconnecting at game start: no saved lobby seat, or no saved server and slot");
        else log("reconnecting at game start (Reconnect when the game starts is on)"), rejoin_saved();
    }
    if (v_.stage == Stage::Options) warn_offline();
    v_.loaded = true;
}

void Core::set_settings(const ApSettings& s) {
    st_ = s;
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
    if (closing_ > 0 && --closing_ == 0) { channel_set_active(false); channel_reset(); }
    if (ticks_ % 100 == 0 && !in_room_) refresh_lists();
    update_counts();
}

void Core::update_counts() {
    v_.checked = bridge_.checked(); v_.total = bridge_.total(); v_.goal = bridge_.goal_reached();
    v_.game_state = bridge_.game_state();
    v_.seed_offline = !active_seed_.empty() && v_.stage == Stage::Options;
    v_.can_rejoin = can_rejoin();
    if (v_.stage == Stage::Playing)
        v_.status = v_.room + " | " + v_.slot + " | " + std::to_string(v_.checked) + "/" + std::to_string(v_.total) + " | " + v_.game_state;
}

void Core::pump_build() {
    if (!building_) return;
    std::string out;
    if (build_.poll(out)) {
        if (!out.empty()) { v_.build_log += out; if (v_.build_log.size() > 30000) v_.build_log.erase(0, v_.build_log.size() - 30000); }
        return;
    }
    v_.build_log = build_.log().size() > 30000 ? build_.log().substr(build_.log().size() - 30000) : build_.log();
    building_ = false;
    if (!build_.ok()) { fail(build_.error()); return; }
    write_text_atomic(paths_.resume, "1\n");
    set_stage(Stage::Restart, "The seed is built. Restart the game to load it.");
}

/// The join waits while the Randomizer page's settings string is being made, and is refused while OOTRR refuses the settings
void Core::try_join() {
    const rando::PlayerOptions o = rando::player_options();
    if (o.making) { set_stage(Stage::Joining, "Making the randomizer settings string"); return; }
    join_waiting_ = false;
    if (!o.ready) {
        lobby_active_ = false;
        fail("The randomizer refused these settings: " + (o.error.empty() ? std::string("no settings string.") : o.error) + " Change them on the Randomizer tab.");
        return;
    }
    ApSettings s = st_;
    s.preset = o.preset_id, s.settings_string = o.settings_string;   // (a preset alone, else the string)
    lobby_->configure(s, paths_.seats_json.string(), paths_.patches.string());
    set_stage(Stage::Joining, "Joining");
    lobby_->join(join_target_);
}

void Core::pump_lobby() {
    if (join_waiting_) { try_join(); if (join_waiting_) return; }
    if (!lobby_ || st_.mode != Mode::Lobby || !lobby_active_) return;
    lobby_->poll();
    LobbyReport r = lobby_->report();
    v_.lobbies = r.lobbies;
    v_.approval_needed = r.approval_needed;
    if (r.error) { v_.error = lobby_error_text(*r.error); }
    set_stage(r.stage, r.error ? v_.error : r.status);
    if (auto started = lobby_->take_started()) {
        lobby_active_ = false;
        picked_patch_ = started->patch_name;
        refresh_lists();
        start_connect(started->server, started->slot, started->password);
    }
}

void Core::start_connect(const std::string& server, const std::string& slot, const std::string& password) {
    if (bridge_.started()) bridge_.end();
    channel_reset();
    channel_set_active(true);
    closing_ = 0;
    in_room_ = false; v_.error.clear();
    room_server_ = server; room_slot_ = slot; room_password_ = password;
    client_.reset(new Client(*this, paths_.data_packages));
    set_stage(Stage::Connecting, "Connecting to " + server);
    client_->connect(server, slot, password, st_.deathlink);
}

void Core::connect() {
    if (st_.mode == Mode::Lobby) { v_.error = "In lobby mode the lobby starts the connection."; return; }
    if (st_.server.empty() || st_.slot.empty()) { fail("Enter the server address and the slot name first."); return; }
    start_connect(st_.server, st_.slot, st_.password);
}

void Core::disconnect() {
    if (bridge_.started()) bridge_.end();
    if (client_) client_->disconnect();
    closing_ = 10;   // the host reads X on its next ticks, then the channel is switched off
    in_room_ = false; building_ = false;
    set_stage(Stage::Options, "Not connected");
}

void Core::browse(bool on) {
    if (!lobby_) return;
    lobby_active_ = on; lobby_->browse(on);
    if (on) set_stage(Stage::Browsing, "Looking for lobbies");
}
void Core::join(const std::string& u) {
    if (!lobby_) return;
    lobby_active_ = true, join_waiting_ = true, join_target_ = u;
    try_join();
}
void Core::leave() { if (lobby_) lobby_->leave(); lobby_active_ = false, join_waiting_ = false; disconnect(); }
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
