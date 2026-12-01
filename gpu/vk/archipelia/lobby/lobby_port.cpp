// Archipelia: new file (no SoH counterpart). The adapter that makes the lobby client a ap::LobbyPort (ap_lobby_port.h,
// P2a): the service codes against the port, this file implements it over lobby_mode, lobby_browser, lobby_discovery
// and lobby_files. Service thread only; poll() is called every 20 ms tick.
//
// Join references: a browsed row's `url` is "<address>/<joinToken>"; join() also takes a typed lobby code, alone (the
// address is then settings.lobby_url) or as "<address>/<CODE>".
// TLS trust: the transport trusts a certificate on first use and pins its fingerprint for the process (lobby_mode),
// a changed one is refused (tls-certificate-rejected); the service has no TLS question to answer.
// ready(): the session sends `ready` by itself once every own slot is ok; ready(false) is not supported by the lobby
// client and is ignored.
#include "../ap_lobby_port.h"

#include <algorithm>
#include <filesystem>

#include "../ap_client.h"
#include "../ap_settings.h"
#include "../options/opt_ootrr.h"
#include "lobby_address.h"
#include "lobby_browser.h"
#include "lobby_discovery.h"
#include "lobby_files.h"
#include "lobby_mode.h"
#include "lobby_seat.h"

namespace ap {

namespace {

namespace Mode = Archipelia::Lobby::LobbyMode;
namespace L = Archipelia::Lobby;

// What the lobby must run, and what this build calls itself in hello.client. The Archipelago version is the OOTRR
// apworld's minimum; the client version is the Triforce build (P4 sets both from the release).
constexpr const char* kArchipelagoVersion = "0.6.7";
constexpr const char* kClientVersion = "0.9.0";
constexpr const char* kPatchSuffix = ".apootrr";

ErrorInfo ToErrorInfo(const L::Problem& p) {
    ErrorInfo e;
    e.code = p.code;
    e.message = p.message;
    e.field = p.field;
    e.slot = p.slot;
    e.lobby_ap = p.lobbyAp;
    e.retry_after = p.retryAfter;
    return e;
}

ErrorInfo Own(const std::string& code, const std::string& message) {
    ErrorInfo e;
    e.code = code;
    e.message = message;
    return e;
}

bool EndsWith(const std::string& s, const std::string& tail) {
    return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

// "<address>/<ref>" -> {address, ref}; a text with no slash after the optional scheme is only a ref.
void SplitReference(const std::string& text, std::string* address, std::string* ref) {
    const size_t scheme = text.find("://");
    const size_t from = scheme == std::string::npos ? 0 : scheme + 3;
    const size_t slash = text.find('/', from);
    if (slash == std::string::npos) {
        address->clear();
        *ref = text;
        return;
    }
    *address = text.substr(0, slash);
    *ref = text.substr(slash + 1);
}

std::string RoomServer(const L::StartedRoom& room, const std::string& lobbyAddress) {
    const std::optional<L::LobbyAddress> parsed = L::ParseLobbyAddress(lobbyAddress);
    const bool loopback = parsed && L::IsLoopbackHost(parsed->host);
    const std::string& address = loopback && !room.localAddress.empty() ? room.localAddress : room.address;
    switch (room.tls) {
        case L::RoomTls::Yes: return "wss://" + address;
        case L::RoomTls::No: return "ws://" + address;
        default: return address;
    }
}

class Port : public LobbyPort {
public:
    void configure(const ApSettings& settings, const std::string& seats_json_path, const std::string& patches_dir) override {
        settings_ = settings;
        seats_ = seats_json_path;
        patches_ = patches_dir;
    }

    void poll() override {
        if (browsing_) {
            L::LobbyBrowser::Instance().Touch();
            L::LobbyBrowser::Instance().Tick();
        }
        L::LobbyBrowser::Instance().IdleCheck();
        if (!joined_) {
            return;
        }
        Mode::Poll();
        for (const std::string& n : Mode::TakeNotices()) {
            notice_ = n;
        }
        while (const std::optional<L::StartedRoom> room = Mode::TakeRoom()) {
            OnRoom(*room);
        }
        PumpFetch();
    }

    void browse(bool on) override {
        browsing_ = on;
        if (on) {
            L::LobbyDiscovery::Instance().Start(true);
        } else {
            L::LobbyDiscovery::Instance().Stop();
            L::LobbyBrowser::Instance().SetServers({});
        }
        if (on) {
            L::LobbyBrowser::Instance().Touch();
        }
    }

    void join(const std::string& url_or_code) override {
        failure_.reset();
        started_.reset();
        std::string address, ref;
        SplitReference(url_or_code, &address, &ref);
        if (address.empty()) {
            address = settings_.lobby_url;
        }
        std::string error;
        const std::string yaml = Archipelia::BuildOotrrPlayerYaml(settings_.slot, kGameName, settings_.preset,
                                                                  settings_.settings_string, error);
        if (yaml.empty()) {
            failure_ = Own("bad-options", error);
            return;
        }
        Mode::JoinRequest request;
        request.address = address;
        (L::IsJoinToken(ref) ? request.lobby.joinToken : request.lobby.code) = ref;
        request.slot = settings_.slot;
        request.yaml = yaml;
        request.game = kGameName;
        request.archipelagoVersion = kArchipelagoVersion;
        request.clientVersion = kClientVersion;
        request.archipeliaDir = std::filesystem::path(patches_).parent_path().string();
        request.seatsFile = seats_;
        address_ = address;
        fetching_ = false;
        patch_name_.clear();
        joined_ = Mode::Start(request);
        if (!joined_) {
            failure_ = Own("join-refused", Mode::LastError());
        }
    }

    std::string saved_seat() override {
        L::Seat::SetFile(seats_);
        const L::Seat::SavedSeat seat = L::Seat::Current();
        if (seat.token.empty() || seat.address.empty() || !L::NormalizeLobbyCode(seat.code)) {
            return std::string();
        }
        return seat.address + "/" + seat.code;
    }

    void ready(bool) override {} // the session sends ready itself (see the top of the file)

    void leave() override {
        if (joined_) {
            Mode::Leave();
        }
        joined_ = false;
        fetching_ = false;
        failure_.reset();
        started_.reset();
        patch_name_.clear();
    }

    LobbyReport report() const override {
        LobbyReport r;
        r.lobbies = Rows();
        if (failure_) {
            r.stage = Stage::Failed;
            r.error = failure_;
            r.status = failure_->message;
            return r;
        }
        if (!joined_) {
            r.stage = Stage::Browsing;
            r.status = browsing_ ? "Looking for lobbies" : "";
            return r;
        }
        const L::LobbyView view = Mode::State();
        r.approval_needed = view.phase == L::LobbyPhase::Pending && view.admission == L::Admission::Pending;
        switch (view.phase) {
            case L::LobbyPhase::Idle:
            case L::LobbyPhase::Info:
            case L::LobbyPhase::Hello:
            case L::LobbyPhase::Uploading:
                r.stage = Stage::Joining;
                r.status = std::string("Joining ") + view.lobbyName;
                break;
            case L::LobbyPhase::Pending:
                r.stage = Stage::Waiting;
                r.status = view.slotWait.empty() ? "Waiting for the host" : view.slotWait;
                break;
            case L::LobbyPhase::Ready:
                r.stage = Stage::Ready;
                r.status = "Ready, waiting for the host to start";
                break;
            case L::LobbyPhase::Started:
                r.stage = Stage::Fetching;
                r.status = "Fetching your patch file";
                break;
            case L::LobbyPhase::Failed:
                r.stage = Stage::Failed;
                if (view.failure) {
                    r.error = ToErrorInfo(*view.failure);
                    r.status = view.failure->message;
                }
                break;
        }
        if (!notice_.empty() && r.stage != Stage::Failed) {
            r.status += " (" + notice_ + ")";
        }
        return r;
    }

    std::optional<LobbyStarted> take_started() override {
        std::optional<LobbyStarted> out = started_;
        started_.reset();
        return out;
    }

private:
    // Rows: browsed servers (settings.lobby_url and the LAN beacons), one row per lobby that can be joined.
    std::vector<LobbyRow> Rows() const {
        std::vector<LobbyRow> rows;
        if (!browsing_) {
            return rows;
        }
        L::LobbyBrowser& browser = L::LobbyBrowser::Instance();
        std::vector<std::string> servers;
        std::vector<bool> lan;
        if (!settings_.lobby_url.empty()) {
            servers.push_back(settings_.lobby_url);
            lan.push_back(false);
        }
        for (const L::DiscoveredServer& d : L::LobbyDiscovery::Instance().Servers()) {
            if (d.compatible && std::find(servers.begin(), servers.end(), d.address) == servers.end()) {
                servers.push_back(d.address);
                lan.push_back(true);
            }
        }
        browser.SetServers(servers);
        const std::vector<L::ServerListing> listings = browser.Listings();
        for (size_t i = 0; i < listings.size() && i < lan.size(); ++i) {
            if (listings[i].state != L::ServerListing::State::Ok) {
                continue;
            }
            for (const L::BrowsedLobby& lobby : listings[i].lobbies) {
                if (!lobby.joinable) {
                    continue;
                }
                LobbyRow row;
                row.name = lobby.name;
                row.url = listings[i].address + "/" + lobby.joinToken;
                row.host = listings[i].serverName;
                row.players = std::max(0, lobby.seats.total - lobby.seats.free);
                row.lan = lan[i];
                rows.push_back(std::move(row));
            }
        }
        return rows;
    }

    void OnRoom(const L::StartedRoom& room) {
        room_ = room;
        const std::string server = RoomServer(room, address_);
        const auto patch = std::find_if(room.files.begin(), room.files.end(),
                                        [](const L::StartedFile& f) { return EndsWith(f.name, kPatchSuffix); });
        if (patch == room.files.end()) {
            failure_ = Own("no-patch", "The lobby started, but it gave no " + std::string(kPatchSuffix) + " file for your seat.");
            return;
        }
        patch_file_ = *patch;
        if (!patch_name_.empty() && patch_name_ == SafeName(patch->name)) { // the room moved: same patch, new address
            started_ = LobbyStarted{ server, room.slotName, room.password, patch_name_ };
            return;
        }
        server_ = server;
        fetching_ = true;
        Mode::FetchFile(*patch);
    }

    static std::string SafeName(const std::string& name) {
        return std::filesystem::path(name).filename().string();
    }

    void PumpFetch() {
        if (!fetching_) {
            return;
        }
        const std::optional<int> state = Mode::FileState();
        if (!state || *state == static_cast<int>(L::FileFetch::State::Running)) {
            return;
        }
        fetching_ = false;
        if (*state == static_cast<int>(L::FileFetch::State::Failed)) {
            failure_ = Own("patch-failed", Mode::FetchError());
            return;
        }
        const std::string name = SafeName(patch_file_.name);
        if (name.empty() || !write_text_atomic(std::filesystem::path(patches_) / name, Mode::FetchedBytes())) {
            failure_ = Own("patch-write-failed", "Could not save the patch file " + name + " in " + patches_ + ".");
            return;
        }
        patch_name_ = name;
        started_ = LobbyStarted{ server_, room_.slotName, room_.password, name };
    }

    ApSettings settings_;
    std::string seats_, patches_, address_, server_, notice_, patch_name_;
    bool browsing_ = false, joined_ = false, fetching_ = false;
    std::optional<ErrorInfo> failure_;
    std::optional<LobbyStarted> started_;
    L::StartedRoom room_;
    L::StartedFile patch_file_;
};

} // namespace

std::unique_ptr<LobbyPort> make_lobby_port() {
    return std::make_unique<Port>();
}

} // namespace ap
