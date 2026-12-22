// Archipelia: APClient wrapper. Written against the apclientpp public header (MIT, black-sliver, commit
// 7f33a3849887983378258c2fe8fc3887f687c430); third_party/apclientpp is vendored by P4.
#include <apclient.hpp>
#include "ap_client.h"
#include "ap_datapackage.h"
#include "ap_hints.h"
#include "ap_log.h"
#include "ap_twin.h"
#include <chrono>

namespace ap {
struct Client::Impl {
    ClientEvents& ev;
    std::unique_ptr<APDataPackageStore> store;
    std::unique_ptr<APClient> ap;
    Twin twin;
    std::string slot, password, hints_key;
    bool deathlink = false, drop = false, connected = false;
    // an address without a scheme: wss:// first, and once ws:// when the secure attempt fails before the room answers (the Archipelago client's rule)
    std::string bare, uri;
    bool opened = false, fell_back = false, fallback = false;
    // apclientpp retries a silent server forever without an error: each attempt gets this long for the room to answer
    static constexpr std::chrono::seconds kAnswerTime{10};
    std::chrono::steady_clock::time_point deadline;

    Impl(ClientEvents& e, const std::filesystem::path& dir) : ev(e), store(make_data_package_store(dir)) {}

    std::list<std::string> tags() const { return deathlink ? std::list<std::string>{"DeathLink"} : std::list<std::string>{}; }

    HintNames names() {
        return {[this](int p) { return ap->get_player_alias(p); },
                [this](int64_t i, int p) { return ap->get_item_name(i, ap->get_player_game(p)); },
                [this](int64_t l, int p) { return ap->get_location_name(l, ap->get_player_game(p)); }};
    }

    /// Starts an attempt at `uri`; the client it replaces is destroyed here, never inside one of its handlers
    void open(const std::string& to) {
        opened = false, uri = to, deadline = std::chrono::steady_clock::now() + kAnswerTime;
        ap.reset(new APClient(make_uuid(), kGameName, uri, "", store.get()));
        wire();
    }

    void socket_error(const std::string& t) {
        connected = false;
        if (fallback) return;   // (the plain attempt is queued: poll() starts it)
        if (!bare.empty() && !fell_back && !opened) { fell_back = fallback = true; log("secure attempt failed (" + t + "), trying ws://"); return; }
        ev.on_socket_error(t);
    }

    /// An attempt whose room has not answered by its deadline fails as a socket error does (reported once)
    void check_answer() {
        if (drop || opened || fallback || std::chrono::steady_clock::now() < deadline) return;
        deadline = std::chrono::steady_clock::time_point::max();
        log("no answer from " + uri + " in " + std::to_string(kAnswerTime.count()) + " s");
        socket_error("no answer from the server in " + std::to_string(kAnswerTime.count()) + " seconds (check the address and the port)");
    }

    void hint_points_changed() { if (ap) ev.on_hint_points(ap->get_hint_points(), ap->get_hint_cost_points()); }
    void hints_changed(const nlohmann::json& v) { if (ap) ev.on_hints(parse_hints(v, names())); }

    void wire() {
        APClient* c = ap.get();
        c->set_room_info_handler([this] {
            log("room info received, joining slot " + slot);
            opened = true, connected = false;
            ap->ConnectSlot(slot, password, kItemsHandling, tags());
        });
        // apclientpp hands the handler the Connected packet's slot_data itself; it keeps checked and missing locations
        c->set_slot_connected_handler([this](const nlohmann::json& slot_data) {
            log("slot " + slot + " connected");
            connected = true;
            const std::set<int64_t> checked = ap->get_checked_locations(), missing = ap->get_missing_locations();
            hints_key = "_read_hints_" + std::to_string(ap->get_team_number()) + "_" + std::to_string(ap->get_player_number());
            ap->SetNotify({hints_key});
            ap->Get({hints_key});
            hint_points_changed();
            ev.on_slot_connected(slot_data.is_object() ? slot_data : nlohmann::json::object(), checked, missing);
            ap->Bounce(twin.ask(), {}, {ap->get_player_number()});
        });
        c->set_slot_refused_handler([this](const std::list<std::string>& r) {
            std::string why;
            for (const auto& s : r) why += (why.empty() ? "" : ", ") + s;
            log("slot " + slot + " refused: " + why);
            ev.on_refused({r.begin(), r.end()});
        });
        c->set_socket_error_handler([this](const std::string& t) { socket_error(t); });
        c->set_socket_disconnected_handler([this] { connected = false; ev.on_disconnected(); });
        c->set_items_received_handler([this](const std::list<APClient::NetworkItem>& list) {
            std::vector<ReceivedItem> v;
            for (const auto& n : list) v.push_back({n.item, n.location, n.player});
            ev.on_items(v, list.empty() ? 0 : list.front().index);
        });
        c->set_location_checked_handler([this](const std::list<int64_t>& l) { ev.on_checked({l.begin(), l.end()}); });
        c->set_location_info_handler([this](const std::list<APClient::NetworkItem>& list) {
            std::vector<ReceivedItem> v;
            for (const auto& n : list) v.push_back({n.item, n.location, n.player});
            ev.on_scouted(v);
        });
        c->set_print_json_handler([this](const APClient::PrintJSONArgs& a) {
            const std::string line = ap->render_json(a.data, APClient::RenderFormat::TEXT);
            ev.on_print(line);
            if (a.type == "CommandResult") ev.on_command_result(line);
        });
        c->set_room_update_handler([this] { hint_points_changed(); });
        c->set_bounced_handler([this](const nlohmann::json& d) {
            const Twin::Heard heard = twin.hear(d.value("data", nlohmann::json()));
            if (!heard.reply.is_null()) ap->Bounce(heard.reply, {}, {ap->get_player_number()});
            if (heard.taken) ev.on_slot_taken();
            if (!d.contains("tags") || !d["tags"].is_array()) return;
            bool dl = false;
            for (const auto& t : d["tags"]) dl = dl || (t.is_string() && t.get<std::string>() == "DeathLink");
            if (!dl || !d.contains("data") || !d["data"].is_object()) return;
            std::string src = d["data"].value("source", std::string());
            if (src != ap->get_player_alias(ap->get_player_number())) ev.on_deathlink(src);
        });
        c->set_retrieved_handler([this](const std::map<std::string, nlohmann::json>& m) {
            auto it = m.find(hints_key);
            if (it != m.end()) hints_changed(it->second);
        });
        c->set_set_reply_handler([this](const std::string& key, const nlohmann::json& v, const nlohmann::json&) {
            if (key == hints_key) hints_changed(v);
        });
    }
};

Client::Client(ClientEvents& ev, const std::filesystem::path& dir) : impl_(new Impl(ev, dir)) {}
Client::~Client() = default;

void Client::connect(const std::string& uri, const std::string& slot, const std::string& password, bool deathlink) {
    impl_->slot = slot; impl_->password = password; impl_->deathlink = deathlink; impl_->drop = false;
    log("connect: " + uri + " as slot " + slot);
    try {
        impl_->bare = uri.find("://") == std::string::npos && !uri.empty() ? uri : "";
        impl_->opened = impl_->fell_back = impl_->fallback = false;
        impl_->open(impl_->bare.empty() ? uri : "wss://" + uri);   // (an explicit scheme is used as given)
    } catch (const std::exception& e) {
        impl_->ap.reset();
        impl_->ev.on_socket_error(e.what());
    }
}

void Client::disconnect() { impl_->drop = true; }   // the client is destroyed at the end of poll(), never inside a handler

void Client::poll() {
    if (impl_->ap && !impl_->drop) { impl_->ap->poll(); impl_->check_answer(); }
    if (impl_->fallback && !impl_->drop) {
        impl_->fallback = false;
        try { impl_->open("ws://" + impl_->bare); }
        catch (const std::exception& e) { impl_->ap.reset(); impl_->ev.on_socket_error(e.what()); }
    }
    if (impl_->drop) { impl_->ap.reset(); impl_->connected = false; impl_->drop = false; }
}

bool Client::slot_connected() const { return impl_->ap && impl_->connected; }

void Client::location_checks(const std::vector<int64_t>& ids) {
    if (slot_connected()) impl_->ap->LocationChecks(std::list<int64_t>(ids.begin(), ids.end()));
}
void Client::scout(const std::vector<int64_t>& ids) {
    if (slot_connected()) impl_->ap->LocationScouts(std::list<int64_t>(ids.begin(), ids.end()));
}
void Client::goal() { if (slot_connected()) impl_->ap->StatusUpdate(APClient::ClientStatus::GOAL); }
int Client::slot_number() const { return slot_connected() ? impl_->ap->get_player_number() : 0; }
void Client::say(const std::string& text) { if (slot_connected()) impl_->ap->Say(text); }

void Client::set_deathlink(bool on) {
    impl_->deathlink = on;
    if (slot_connected()) impl_->ap->ConnectUpdate(false, 0, true, impl_->tags());
}

bool Client::deathlink_bounce(const std::string& cause) {
    if (!slot_connected() || !impl_->deathlink) return false;
    double now = (double)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count() / 1000.0;
    std::string me = alias();
    nlohmann::json data = {{"time", now}, {"source", me}, {"cause", cause.empty() ? me + " died" : cause}};
    return impl_->ap->Bounce(data, {}, {}, {"DeathLink"});
}

std::string Client::item_name(int64_t item) const {
    if (!impl_->ap) return "item " + std::to_string(item);
    std::string n = impl_->ap->get_item_name(item, kGameName);
    return n.empty() || n.rfind("Unknown", 0) == 0 || n.rfind("Item Id", 0) == 0 ? "item " + std::to_string(item) : n;
}

std::string Client::location_name(int64_t id) const {
    if (!impl_->ap) return {};
    std::string n = impl_->ap->get_location_name(id, kGameName);
    return n.rfind("Unknown", 0) == 0 || n.rfind("Location Id", 0) == 0 ? std::string() : n;
}

std::string Client::alias() const { return impl_->ap ? impl_->ap->get_player_alias(impl_->ap->get_player_number()) : impl_->slot; }
std::set<std::string> Client::same_game_players() const {
    std::set<std::string> names;
    if (!impl_->ap) return names;
    for (const auto& p : impl_->ap->get_players())
        if (p.team == impl_->ap->get_team_number() && impl_->ap->get_player_game(p.slot) == kGameName) names.insert(p.name);
    return names;
}
}  // namespace ap
