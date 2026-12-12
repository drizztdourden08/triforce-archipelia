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
#include "lobby_port_impl.h"

#include <algorithm>
#include <filesystem>

#include "../ap_client.h"
#include "../ap_log.h"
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
namespace LM = Archipelia::Lobby::LobbyMode;

static const char* const kUnreachable = "Archipelia cannot be reached. Trying again.";
static const char* const kRoomStopped =
    "The room is stopped. The host can resume it in Archipelia; you join it by yourself when it runs again.";

ErrorInfo OwnError(const std::string& code, const std::string& message) {
    ErrorInfo e;
    e.code = code;
    e.message = message;
    return e;
}

void LobbyPortImpl::configure(const ApSettings& settings, const std::string& seats_json_path, const std::string& patches_dir) {
    settings_ = settings;
    seats_ = seats_json_path;
    patches_ = patches_dir;
}

void LobbyPortImpl::poll() {
    if (browsing_) {
        Browse();
    }
    L::LobbyBrowser::Instance().IdleCheck();
    if (!joined_) {
        return;
    }
    NoteRoomStopped(LM::State().roomStopped); // State() polls the session
    for (const std::string& n : LM::TakeNotices()) {
        notice_ = n;
    }
    while (const std::optional<L::StartedRoom> room = LM::TakeRoom()) {
        OnRoom(*room);
    }
    PumpFetch();
}

// Logs the change once; the lobby pushes room.status, so no timer or poll is needed to see the room run again.
void LobbyPortImpl::NoteRoomStopped(bool stopped) {
    if (stopped == room_stopped_) return;
    room_stopped_ = stopped;
    log(stopped ? "the lobby room is stopped, keeping the seat and waiting for the host to resume it"
                : "the lobby room runs again");
}

void LobbyPortImpl::leave() {
    if (joined_) {
        LM::Leave();
    }
    EndSession();
}

void LobbyPortImpl::detach() {
    if (joined_) {
        LM::Detach();
    }
    EndSession();
}

void LobbyPortImpl::EndSession() {
    joined_ = false;
    fetching_ = false;
    room_stopped_ = false;
    failure_.reset();
    started_.reset();
    patch_name_.clear();
    RefreshSeat();
}

LobbyReport LobbyPortImpl::report() const {
    LobbyReport r;
    r.lobbies = browse_.lobbies;
    r.servers = browse_.servers;
    r.check = browse_.check;
    r.scan_error = scan_error_;
    r.scanning = scanning_;
    r.saved_seat = saved_seat_;
    r.seat_name = seat_name_, r.seat_server = seat_server_;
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
    const L::LobbyView view = LM::State();
    r.room = MapRoom(view);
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
    if (view.roomStopped && r.stage != Stage::Failed) { // the seat is kept: the room is joined when the host resumes it
        r.stage = Stage::Waiting;
        r.status = kRoomStopped;
    }
    r.room.stopped = view.roomStopped;
    r.room.reconnecting = view.reconnecting;
    if (view.reconnecting && r.stage != Stage::Failed) {
        r.status = kUnreachable;
    }
    r.joined = r.stage != Stage::Failed;
    if (!notice_.empty() && r.stage != Stage::Failed) {
        r.status += " (" + notice_ + ")";
    }
    return r;
}

std::optional<LobbyStarted> LobbyPortImpl::take_started() {
    std::optional<LobbyStarted> out = started_;
    started_.reset();
    return out;
}

std::unique_ptr<LobbyPort> make_lobby_port() {
    return std::make_unique<LobbyPortImpl>();
}

} // namespace ap
