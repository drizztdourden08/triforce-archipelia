// Archipelia: APClient wrapper. Written against the apclientpp public header (MIT, black-sliver, commit
// 7f33a3849887983378258c2fe8fc3887f687c430); third_party/apclientpp is vendored by P4.
#include <apclient.hpp>
#include "ap_client.h"
#include "ap_datapackage.h"
#include "ap_hints.h"
#include "ap_log.h"
#include <chrono>
#include <random>

namespace ap {

struct Client::Impl {
    ClientEvents& ev;
    std::unique_ptr<APDataPackageStore> store;
    std::unique_ptr<APClient> ap;
    std::string slot, password, hints_key;
    bool deathlink = false, drop = false, connected = false;

    Impl(ClientEvents& e, const std::filesystem::path& dir) : ev(e), store(make_data_package_store(dir)) {}

    std::list<std::string> tags() const { return deathlink ? std::list<std::string>{"DeathLink"} : std::list<std::string>{}; }

    HintNames names() {
        return {[this](int p) { return ap->get_player_alias(p); },
                [this](int64_t i, int p) { return ap->get_item_name(i, ap->get_player_game(p)); },
                [this](int64_t l, int p) { return ap->get_location_name(l, ap->get_player_game(p)); }};
    }

    void hints_changed(const nlohmann::json& v) { if (ap) ev.on_hints(parse_hints(v, names())); }

    void wire() {
        APClient* c = ap.get();
        c->set_room_info_handler([this] {
            log("room info received, joining slot " + slot);
            connected = false;
            ap->ConnectSlot(slot, password, kItemsHandling, tags());
        });
        c->set_slot_connected_handler([this](const nlohmann::json& j) {
            log("slot " + slot + " connected");
            connected = true;
            std::set<int64_t> checked, missing;
            if (j.contains("checked_locations")) for (const auto& v : j["checked_locations"]) checked.insert(v.get<int64_t>());
            if (j.contains("missing_locations")) for (const auto& v : j["missing_locations"]) missing.insert(v.get<int64_t>());
            hints_key = "_read_hints_" + std::to_string(ap->get_team_number()) + "_" + std::to_string(ap->get_player_number());
            ap->SetNotify({hints_key});
            ap->Get({hints_key});
            ev.on_slot_connected(j.contains("slot_data") ? j["slot_data"] : nlohmann::json::object(), checked, missing);
        });
        c->set_slot_refused_handler([this](const std::list<std::string>& r) {
            std::string why;
            for (const auto& s : r) why += (why.empty() ? "" : ", ") + s;
            log("slot " + slot + " refused: " + why);
            ev.on_refused({r.begin(), r.end()});
        });
        c->set_socket_error_handler([this](const std::string& t) { connected = false; ev.on_socket_error(t); });
        c->set_socket_disconnected_handler([this] { connected = false; ev.on_disconnected(); });
        c->set_items_received_handler([this](const std::list<APClient::NetworkItem>& list) {
            std::vector<ReceivedItem> v;
            for (const auto& n : list) v.push_back({n.item, n.location, n.player});
            ev.on_items(v, list.empty() ? 0 : list.front().index);
        });
        c->set_location_checked_handler([this](const std::list<int64_t>& l) { ev.on_checked({l.begin(), l.end()}); });
        c->set_print_json_handler([this](const std::list<APClient::TextNode>& n) { ev.on_print(ap->render_json(n, APClient::RenderFormat::TEXT)); });
        c->set_bounced_handler([this](const nlohmann::json& d) {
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

namespace {
std::string make_uuid() {
    std::random_device rd;
    static const char* hex = "0123456789abcdef";
    std::string s;
    for (int i = 0; i < 32; i++) s += hex[rd() & 15];
    return s;
}
}

Client::Client(ClientEvents& ev, const std::filesystem::path& dir) : impl_(new Impl(ev, dir)) {}
Client::~Client() = default;

void Client::connect(const std::string& uri, const std::string& slot, const std::string& password, bool deathlink) {
    impl_->slot = slot; impl_->password = password; impl_->deathlink = deathlink; impl_->drop = false;
    log("connect: " + uri + " as slot " + slot);
    try {
        impl_->ap.reset(new APClient(make_uuid(), kGameName, uri, "", impl_->store.get()));
        impl_->wire();
    } catch (const std::exception& e) {
        impl_->ap.reset();
        impl_->ev.on_socket_error(e.what());
    }
}

void Client::disconnect() { impl_->drop = true; }   // the client is destroyed at the end of poll(), never inside a handler

void Client::poll() {
    if (impl_->ap && !impl_->drop) impl_->ap->poll();
    if (impl_->drop) { impl_->ap.reset(); impl_->connected = false; impl_->drop = false; }
}

bool Client::slot_connected() const { return impl_->ap && impl_->connected; }

void Client::location_checks(const std::vector<int64_t>& ids) {
    if (slot_connected()) impl_->ap->LocationChecks(std::list<int64_t>(ids.begin(), ids.end()));
}
void Client::goal() { if (slot_connected()) impl_->ap->StatusUpdate(APClient::ClientStatus::GOAL); }
void Client::say(const std::string& text) { if (slot_connected()) impl_->ap->Say(text); }

void Client::set_deathlink(bool on) {
    impl_->deathlink = on;
    if (slot_connected()) impl_->ap->ConnectUpdate(false, 0, true, impl_->tags());
}

void Client::deathlink_bounce(const std::string& cause) {
    if (!slot_connected() || !impl_->deathlink) return;
    double now = (double)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count() / 1000.0;
    std::string me = alias();
    nlohmann::json data = {{"time", now}, {"source", me}, {"cause", cause.empty() ? me + " died" : cause}};
    impl_->ap->Bounce(data, {}, {}, {"DeathLink"});
}

std::string Client::item_name(int64_t item) const {
    if (!impl_->ap) return "item " + std::to_string(item);
    std::string n = impl_->ap->get_item_name(item, kGameName);
    return n.empty() || n.rfind("Unknown", 0) == 0 || n.rfind("Item Id", 0) == 0 ? "item " + std::to_string(item) : n;
}

std::string Client::alias() const { return impl_->ap ? impl_->ap->get_player_alias(impl_->ap->get_player_number()) : impl_->slot; }
}  // namespace ap
