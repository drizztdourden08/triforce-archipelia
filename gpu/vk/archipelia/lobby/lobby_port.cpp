// Archipelia: new file (no SoH counterpart). The adapter that makes the lobby client a ap::LobbyPort (ap_lobby_port.h,
// P2a): the service codes against the port, this file implements it over lobby_mode, lobby_browser, lobby_discovery
// and lobby_files. Service thread only; poll() is called every 20 ms tick.
//
// Joins: join_target() takes the page's target (a browsed row's server and token, or a typed address and code, plus the
// seat); join() takes "<address>/<ref>" or a lobby code alone (the address is then the Manual address, settings.lobby_url),
// which is what a restart rejoins. The browse lists, the lobby.info check and the saved seat are rebuilt every poll()
// from settings_ (Lobby on, Detection), so a change applies at once (the mapping is in lobby_port_report.cpp).
// TLS trust: the transport trusts a certificate on first use and pins its fingerprint for the process (lobby_mode),
// a changed one is refused (tls-certificate-rejected); the service has no TLS question to answer.
// Ready: the session sends `ready` by itself once every own slot is ok; the port has no ready call.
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
#include "lobby_port_report.h"
#include "lobby_seat.h"
#include "lobby_sources.h"

namespace ap {

namespace {

namespace Mode = Archipelia::Lobby::LobbyMode;
namespace L = Archipelia::Lobby;

// What this build calls itself in hello.client: the Triforce build (P4 sets it from the release). The Archipelago
// version it declares is the lobby's own, within the range of the builds manifest (lobby_versions.h).
constexpr const char* kClientVersion = "0.9.0";
constexpr const char* kPatchSuffix = ".apootrr";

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
            Browse();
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
            L::LobbyBrowser::Instance().Touch();
            return;
        }
        L::LobbyDiscovery::Instance().Stop();
        L::LobbyBrowser::Instance().SetServers({});
        L::LobbyBrowser::Instance().Check("", L::LobbyRef());
        browse_ = BrowseView();
        scan_error_.clear();
        scanning_ = false;
    }

    void target(const LobbyTarget& t) override {
        target_ = t;
        RefreshSeat();
    }

    void join(const std::string& url_or_code) override {
        std::string address, ref;
        SplitReference(url_or_code, &address, &ref);
        if (address.empty()) {
            address = L::ManualAddress(Where(), settings_.lobby_url);
        }
        L::LobbyRef lobby;
        (L::IsJoinToken(ref) ? lobby.joinToken : lobby.code) = ref;
        Begin(address, lobby, std::string());
    }

    void join_target(const LobbyTarget& t) override {
        L::LobbyRef lobby;
        if (!t.token.empty()) {
            lobby.joinToken = t.token;
        } else if (const std::optional<std::string> code = L::NormalizeLobbyCode(t.code)) {
            lobby.code = *code;
        } else {
            lobby.code = t.code;
        }
        Begin(t.address, lobby, t.seat);
    }

    void forget_seat() override {
        if (!joined_) {
            L::Seat::SetFile(seats_);
            Mode::Leave();
        }
        RefreshSeat();
    }

    std::string saved_seat() override {
        L::Seat::SetFile(seats_);
        const L::Seat::SavedSeat seat = L::Seat::Current();
        if (seat.token.empty() || seat.address.empty() || !L::NormalizeLobbyCode(seat.code)) {
            return std::string();
        }
        return seat.address + "/" + seat.code;
    }


    void leave() override {
        if (joined_) {
            Mode::Leave();
        }
        joined_ = false;
        fetching_ = false;
        failure_.reset();
        started_.reset();
        patch_name_.clear();
        RefreshSeat();
    }

    LobbyReport report() const override {
        LobbyReport r;
        r.lobbies = browse_.lobbies;
        r.servers = browse_.servers;
        r.check = browse_.check;
        r.scan_error = scan_error_;
        r.scanning = scanning_;
        r.saved_seat = saved_seat_;
        if (failure_) {
            r.stage = Stage::Failed;
            r.error = failure_;
            r.status = failure_->message;
            return r;
        }
        if (!joined_) {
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
        r.joined = r.stage != Stage::Failed;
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
    L::Where Where() const {
        switch (settings_.lobby_where) {
            case LobbyWhere::Lan: return L::Where::Lan;
            case LobbyWhere::Remote: return L::Where::Remote;
            default: return L::Where::Local;
        }
    }

    L::Detect Detect() const {
        return settings_.lobby_detect == LobbyDetect::Manual ? L::Detect::Manual : L::Detect::Auto;
    }

    L::LobbyRef TargetRef() const {
        L::LobbyRef ref;
        if (!target_.token.empty()) {
            ref.joinToken = target_.token;
        } else if (const std::optional<std::string> code = L::NormalizeLobbyCode(target_.code)) {
            ref.code = *code;
        }
        return ref;
    }

    void RefreshSeat() {
        const L::LobbyRef ref = TargetRef();
        saved_seat_ = !target_.address.empty() && !seats_.empty() && (ref.ByToken() || !ref.code.empty()) &&
                      Mode::HasSavedSeat(seats_, target_.address, ref);
    }

    // The lists of the Join step: plan the sources from the settings, run the scan the plan asks for, browse its servers.
    void Browse() {
        L::LobbyDiscovery& discovery = L::LobbyDiscovery::Instance();
        L::LobbyBrowser& browser = L::LobbyBrowser::Instance();
        const L::SourcePlan plan = L::PlanSources(Where(), Detect(), settings_.local_port, discovery.Servers());
        if (plan.scan && !discovery.Running()) {
            discovery.Start(true);
        } else if (!plan.scan && discovery.Running()) {
            discovery.Stop();
        }
        browser.Touch();
        browser.SetServers(plan.servers);
        const L::LobbyRef ref = TargetRef();
        browser.Check(ref.ByToken() || !ref.code.empty() ? target_.address : std::string(), ref);
        browser.Tick();
        browse_ = MapBrowse(browser.Listings(), browser.CheckState());
        scan_error_ = plan.scan ? discovery.Error() : std::string();
        scanning_ = plan.scan && discovery.Running();
    }

    void Begin(const std::string& address, const L::LobbyRef& lobby, const std::string& seat) {
        failure_.reset();
        started_.reset();
        std::string error;
        const std::string yaml = Archipelia::BuildOotrrPlayerYaml(settings_.slot, kGameName, settings_.preset,
                                                                  settings_.settings_string, error);
        if (yaml.empty()) {
            failure_ = Own("bad-options", error);
            return;
        }
        Mode::JoinRequest request;
        request.address = address;
        request.lobby = lobby;
        request.slot = settings_.slot;
        request.seat = seat;
        request.yaml = yaml;
        request.game = kGameName;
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
    bool browsing_ = false, joined_ = false, fetching_ = false, saved_seat_ = false, scanning_ = false;
    std::string scan_error_;
    LobbyTarget target_;
    BrowseView browse_;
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
