// Archipelia: the service's lobby side: browsing, joining, leaving, and the per-tick pump of the lobby port.
#include "ap_core.h"
#include "ap_log.h"
#include "ap_settings.h"
#include "rando/rando_global.h"   // Archipelia: the Randomizer page's options for the lobby join

namespace ap {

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
    lobby_active_ = false, join_waiting_ = false, lobby_watch_ = false, room_stopped_ = false;
    v_.in_lobby = false; v_.join_failed = true; v_.error = text; v_.lobby_room = RoomView();
    set_stage(Stage::Options, "Not connected");
    console(text);
}

/// The room the lobby handed over: joined once. A repeat of lobby.started for the room already joined (in it, not stopped) is left alone;
/// client_ is no test: it stays after a disconnect, so a left or failed room joins again
void Core::start_room(const LobbyStarted& started) {
    const bool same = lobby_watch_ && !room_stopped_ && room_server_ == started.server && room_slot_ == started.slot && room_password_ == started.password;
    lobby_active_ = false, lobby_watch_ = true, room_stopped_ = false;
    picked_patch_ = started.patch_name;
    if (same) return;
    refresh_lists();
    start_connect(started.server, started.slot, started.password);
}

/// The game is in the room and the port is still read: a stopped room ends the Archipelago connection (the seat is kept and
/// the tab says so); the room running again comes as a new take_started
void Core::watch_lobby(const LobbyReport& r) {
    if (r.error || !r.joined) {   // the lobby session ended: the room connection goes on without it, a stopped room has nobody left to resume it
        const std::string why = r.error ? lobby_error_text(*r.error) : std::string();
        const bool stopped = room_stopped_;
        lobby_watch_ = false, room_stopped_ = false;
        if (why.empty()) return;
        if (stopped) fail_join(why);
        else console("The lobby ended: " + why + " The room goes on without it.");
        lobby_->detach();
        return;
    }
    if (!r.room.stopped && !room_stopped_) return;
    if (!room_stopped_) {   // (it stays until start_room: the resume's room.status comes before its lobby.started)
        room_stopped_ = true;
        close_room();
        say_offline("The host stopped the room. You join it again by yourself when it runs");
    }
    set_stage(r.stage, r.status);
}

void Core::pump_lobby() {
    if (join_waiting_) { try_join(); if (join_waiting_) return; }
    if (!lobby_ || st_.mode != Mode::Lobby || !(browsing_ || lobby_active_ || lobby_watch_)) return;
    lobby_->poll();
    LobbyReport r = lobby_->report();
    v_.lobbies = r.lobbies; v_.servers = r.servers; v_.scan_error = r.scan_error; v_.scanning = r.scanning;
    v_.check = r.check; v_.saved_seat = r.saved_seat; v_.seat_name = r.seat_name, v_.seat_server = r.seat_server;
    v_.lobby_room = r.room;
    if (r.room.reconnecting && !active_seed_.empty() && !(client_ && client_->slot_connected()))
        say_offline("Archipelia cannot be reached. Trying again; your checks are sent when it is back");
    if (lobby_watch_ && !lobby_active_) {
        watch_lobby(r);
        if (auto started = lobby_->take_started()) start_room(*started);
        return;
    }
    if (!lobby_active_) return;
    if (r.error) { fail_join(lobby_error_text(*r.error)); lobby_->detach(); return; }   // (a failed join never sends leave: the saved seat is the lobby's to clear)
    if (!r.joined) return;
    v_.approval_needed = r.approval_needed;
    set_stage(r.stage, r.status);
    if (auto started = lobby_->take_started()) {
        start_room(*started);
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

/// The player's own leave (Leave lobby): `leave` goes to the lobby and the saved seat is cleared; see end_lobby
void Core::leave() {
    if (lobby_) lobby_->leave();
    end_lobby();
}

/// Back or Cancel while joining: the session ends without a `leave`, the saved seat stays; see end_lobby
void Core::cancel_join() {
    if (lobby_) lobby_->detach();
    end_lobby();
}

/// Ends the lobby from any step: the room's Archipelago connection ends too, the page lands on Options
void Core::end_lobby() {
    lobby_active_ = false, join_waiting_ = false, lobby_watch_ = false, room_stopped_ = false;
    close_room();
    v_.in_lobby = false; v_.join_failed = false; v_.error.clear(); v_.lobby_room = RoomView();
    set_stage(Stage::Options, "Not connected");
}
}  // namespace ap
