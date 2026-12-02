// Archipelia: the service's lobby side: browsing, joining, leaving, and the per-tick pump of the lobby port.
#include "ap_core.h"
#include "ap_log.h"
#include "ap_settings.h"
#include "rando/rando_global.h"   // Archipelia: the Randomizer page's options for the lobby join

namespace ap {

/// A restart rejoins the seat it was in: the address and code saved with the seat, not the Manual address field (that is
/// an address alone when the code was typed on the tab)
void Core::resume_lobby() {
    const std::string target = lobby_ ? lobby_->saved_seat() : std::string();
    if (target.empty()) {
        log("cannot rejoin the lobby after the restart: no saved seat with a lobby code in " + paths_.seats_json.string());
        return;
    }
    log("rejoining the saved lobby seat");
    join(target);
}

/// The join waits while the Randomizer page's settings string is being made, and is refused while OOTRR refuses the settings
void Core::try_join() {
    const rando::PlayerOptions o = rando::player_options();
    if (o.making) { set_stage(Stage::Joining, "Making the randomizer settings string"); return; }
    join_waiting_ = false;
    if (!o.ready) {
        fail_join("The randomizer refused these settings: " + (o.error.empty() ? std::string("no settings string.") : o.error) + " Change them on the Randomizer tab.");
        return;
    }
    ApSettings s = st_;
    s.preset = o.preset_id, s.settings_string = o.settings_string;   // (a preset alone, else the string)
    lobby_->configure(s, paths_.seats_json.string(), paths_.patches.string());
    set_stage(Stage::Joining, "Joining");
    if (join_by_target_) lobby_->join_target(join_t_);
    else lobby_->join(join_target_);
}

/// A join that did not start or that the lobby refused: the page goes back to Options, flagged, with the sentence
void Core::fail_join(const std::string& text) {
    lobby_active_ = false, join_waiting_ = false;
    v_.in_lobby = false; v_.join_failed = true; v_.error = text; v_.lobby_room = RoomView();
    set_stage(Stage::Options, "Not connected");
    console(text);
}

void Core::pump_lobby() {
    if (join_waiting_) { try_join(); if (join_waiting_) return; }
    if (!lobby_ || st_.mode != Mode::Lobby || !(browsing_ || lobby_active_)) return;
    lobby_->poll();
    LobbyReport r = lobby_->report();
    v_.lobbies = r.lobbies; v_.servers = r.servers; v_.scan_error = r.scan_error; v_.scanning = r.scanning;
    v_.check = r.check; v_.saved_seat = r.saved_seat; v_.seat_name = r.seat_name, v_.seat_server = r.seat_server;
    v_.lobby_room = r.room;
    if (!lobby_active_) return;
    if (r.error) { fail_join(lobby_error_text(*r.error)); lobby_->leave(); return; }
    if (!r.joined) return;
    v_.approval_needed = r.approval_needed;
    set_stage(r.stage, r.status);
    if (auto started = lobby_->take_started()) {
        lobby_active_ = false;
        picked_patch_ = started->patch_name;
        refresh_lists();
        start_connect(started->server, started->slot, started->password);
    }
}

void Core::browse(bool on) {
    browsing_ = on;
    if (lobby_) lobby_->browse(on);
    if (on) return;
    v_.lobbies.clear(); v_.servers.clear(); v_.scan_error.clear(); v_.scanning = false; v_.check = LobbyCheckView();
}

void Core::target(const LobbyTarget& t) { if (lobby_) lobby_->target(t); }
void Core::forget_seat() { if (lobby_) lobby_->forget_seat(); }

void Core::begin_join() {
    lobby_active_ = true, join_waiting_ = true;
    v_.in_lobby = true; v_.join_failed = false; v_.error.clear();
    try_join();
}

void Core::join(const std::string& u) {
    if (!lobby_) return;
    join_by_target_ = false, join_target_ = u;
    begin_join();
}

void Core::join_lobby(const LobbyTarget& t) {
    if (!lobby_) return;
    join_by_target_ = true, join_t_ = t;
    begin_join();
}

/// Leaves the lobby from any step: the port's session and the room's Archipelago connection both end, the page lands on Options
void Core::leave() {
    if (lobby_) lobby_->leave();
    lobby_active_ = false, join_waiting_ = false;
    close_room();
    v_.in_lobby = false; v_.join_failed = false; v_.error.clear(); v_.lobby_room = RoomView();
    set_stage(Stage::Options, "Not connected");
}
}  // namespace ap
