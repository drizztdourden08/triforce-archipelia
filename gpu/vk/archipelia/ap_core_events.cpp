// Archipelia: what the bridge and the AP client tell the service (Core's two callback interfaces).
#include "ap_build.h"
#include "ap_channel.h"   // P3
#include "ap_core.h"
#include "ap_detect_extra.h"
#include "ap_errors.h"
#include "ap_log.h"
#include "ap_run.h"
#include "ap_seed_settings.h"
#include "ap_settings.h"
#include "ap_start_checks.h"
#include "tracker/trk_feed.h"

namespace ap {
namespace {
// The checks this seed's settings make the game give at New Game, from its patch (`file`: seed_patch_file, ap_seed_settings.h); said on a console line when unreadable.
std::vector<int64_t> start_checks(const Paths& paths, const std::string& file, const std::string& seed_key, std::string& note) {
    std::vector<int64_t> ids;
    std::string text, settings, output;
    if (!patch_json_of_file(file, text, note) || !patch_settings_of(text, seed_key, settings, note)) {}
    else if (paths.ootrr_exe.empty()) note = "The randomizer was not found";
    else if (!decode_output(paths.ootrr_exe.string(), settings, output, note)) {}
    else start_checks_of(text, output, ids, note);
    return ids;
}
}  // namespace

// ---- BridgeSink ----
void Core::to_host(const std::string& line) { channel_send(line); }

void Core::console(const std::string& text) {
    log(text);
    v_.console.push_back(text);
    if (v_.console.size() > 200) v_.console.erase(v_.console.begin(), v_.console.end() - 200);
}

void Core::notice(const std::string& text) {
    notices_.push_back(text);
    if (notices_.size() > 50) notices_.pop_front();
}

void Core::location_checks(const std::vector<int64_t>& ids) {
    reported_.add(ids);   // (a dropped link: sent when the slot connects again)
    trk::ap_checked(ids);   // (the client reports back only the checks others sent: the player's own are told here)
    if (client_) client_->location_checks(ids);
}
void Core::scout(const std::vector<int64_t>& ids) {
    if (client_) client_->scout(ids);
}
void Core::goal() {
    reported_.goal = true;
    if (client_) client_->goal();
}
void Core::deathlink_out() {
    const bool sent = client_ && client_->deathlink_bounce("");
    console(sent ? "DeathLink: the death was sent to the room." : "DeathLink: the death was not sent (not connected, or DeathLink is off).");
}
std::string Core::item_name(int64_t item) { return client_ ? client_->item_name(item) : "item " + std::to_string(item); }

void Core::game_state(const std::string& state) {   // H
    // (I-79: a refused save is told over the game, not only in the tab and the log; once each time one is loaded)
    if (state == "foreign" && v_.game_state != state) notice("This save is not this room's: its checks are not sent");
    // (I-79: a loaded save that waits for the player's keep/fresh choice in the tab: said over the game too; a new game links by itself)
    if (state == "unlinked" && v_.game_state != state) notice("This save needs linking: open the Archipelia tab and choose keep or fresh");
    v_.game_state = state;
    if (v_.stage == Stage::Failed || v_.stage == Stage::Restart || v_.stage == Stage::Building) return;
    if (state == "linked") set_stage(Stage::Playing, "");
    else if (state == "unlinked") set_stage(Stage::Linking, "Link this save to the seed: keep its progress or start fresh.");
    else if (state == "foreign")   // (design.md "Save files and rooms": the host tells why on an I line)
        set_stage(Stage::Connecting, "This save is not this room's, so its checks are not sent. Load a save made in this room, or start a new game.");
    else if (state == "title" && !picked_patch_.empty() && !seed_key_.empty() && !mod_installed(mods_, seed_key_)) build();   // (the game reports a missing mod only once a save is loaded, so the title screen is the time to build)
    else if (state == "nomod") {
        if (picked_patch_.empty()) fail("This seed's mod is not installed. Put its .apootrr patch in " + paths_.patches.string() + ", pick it, and connect again.");
        else build();
    } else set_stage(Stage::Connecting, "Connected. Waiting for the game to load a save.");
}

// ---- ClientEvents ----
void Core::on_slot_connected(const nlohmann::json& slot_data, const std::set<int64_t>& checked, const std::set<int64_t>& missing) {
    SlotData sd;
    std::string err;
    if (!parse_slot_data(slot_data, sd, err)) { fail(err); return; }
    if (client_) {   // (locations the world gives no detect for: ap_detect_extra.cpp)
        std::set<int64_t> all(checked);
        all.insert(missing.begin(), missing.end());
        add_extra_detect(sd, all, [this](int64_t id) { return client_->location_name(id); });
    }
    if (sd.unknown > 0)
        console("This room lists " + std::to_string(sd.unknown) + " locations that have no id (for example " + sd.unknown_example + "), so their checks cannot be sent.");
    std::string note;
    const std::string patch = seed_patch_file(paths_.patches.string(), picked_patch_, sd.seed_key);   // (a reconnect at game start picks none)
    sd.start_checks = start_checks(paths_, patch, sd.seed_key, note);
    if (!note.empty()) console("The checks the game gives at a New Game cannot be told: " + note + ". Those of a new game are not sent.");
    v_.room = room_server_; v_.slot = client_ ? client_->alias() : room_slot_; v_.seed_key = sd.seed_key;
    reported_.enter(sd.seed_key + "\t" + room_slot_);
    say_online();
    v_.slot_taken = false;   // (asked again on this connection)
    if (in_room_ && bridge_.started() && sd.seed_key == seed_key_) {
        bridge_.on_reconnect(checked);
        trk::ap_reconnected(checked);
        resend(checked);
        console("Reconnected.");
        game_state(bridge_.game_state());   // (the page's stage and sentence again: the loss had replaced them)
        return;
    }
    seed_key_ = sd.seed_key;
    in_room_ = true;
    bridge_.set_label(v_.slot, kGameName, !v_.lobby_room.name.empty() ? v_.lobby_room.name : room_server_);
    bridge_.begin(sd, checked, missing);
    trk::ap_connected(paths_, patch, checked, client_ ? client_->same_game_players() : std::set<std::string>());
    resend(checked);
    set_stage(Stage::Connecting, "Connected. Waiting for the game.");
}

void Core::on_refused(const std::vector<std::string>& reasons) { fail(refusals_text(reasons)); }
void Core::on_items(const std::vector<ReceivedItem>& items, int first) {
    bridge_.on_items(items, first);
    std::vector<std::string> names;
    for (const ReceivedItem& r : items) names.push_back(client_ ? client_->item_name(r.item) : std::string());
    trk::ap_items(names, first);
}
void Core::on_checked(const std::vector<int64_t>& ids) { bridge_.on_checked(ids), trk::ap_checked(ids); }
void Core::on_scouted(const std::vector<ReceivedItem>& items) {
    if (client_) bridge_.on_scouted(items, client_->slot_number());
}
void Core::on_slot_taken() {
    if (v_.slot_taken) return;
    v_.slot_taken = true;
    console(kSlotTaken);
    notice(kSlotTaken);
}
void Core::on_print(const std::string& line) { console(line); }
void Core::on_deathlink(const std::string& source) { bridge_.on_deathlink(source); }
void Core::on_hints(const std::vector<HintRow>& rows) {
    v_.hints = rows;
    const int mine = client_ ? client_->slot_number() : 0;
    std::vector<int64_t> own;   // (the hints on checks of our own world: the Tracker shows their items for good)
    for (const HintRow& h : rows)
        if (mine > 0 && h.finder_slot == mine && h.location_id > 0) own.push_back(h.location_id);
    trk::ap_hinted(own);
}
void Core::on_command_result(const std::string& line) { trk::ap_reply(line); }
void Core::on_hint_points(int points, int cost) { trk::ap_wallet(true, points, cost); }

void Core::on_socket_error(const std::string& text) {
    if (text != socket_note_) console("Connection problem: " + text), socket_note_ = text;
    // a server never reached (no room yet): the attempt ends, Failed shows the sentence and the step offers Back and Connect
    if (st_.mode == Mode::Server && !in_room_ && v_.stage == Stage::Connecting) { fail("Connection problem: " + text); return; }
    if (v_.stage != Stage::Playing && v_.stage != Stage::Failed) v_.status = "Connection problem: " + text + ". Trying again.";
}

void Core::on_disconnected() {
    console("Disconnected from the server. Trying again.");
    trk::ap_wallet(false, 0, 0);
    if (in_room_) say_offline("Connection to the multiworld room lost. Trying again; your checks are kept");
    if (v_.stage == Stage::Connecting) v_.status = "Disconnected. Trying again.";
}
}  // namespace ap
