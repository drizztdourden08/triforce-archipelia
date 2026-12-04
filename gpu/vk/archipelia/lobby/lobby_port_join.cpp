// Archipelia: the lobby port's join half: join by reference or target, the started room and the patch fetch.
#include "lobby_port_impl.h"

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
namespace LM = Archipelia::Lobby::LobbyMode;

namespace {
constexpr const char* kClientVersion = "0.9.0";
constexpr const char* kPatchSuffix = ".apootrr";

bool EndsWith(const std::string& s, const std::string& tail) {
    return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

// "<address>/<ref>" -> {address, ref}; a text with no slash after the optional scheme is only a ref. The ref (a code or a
// join token) holds no slash, so it is the last segment: the address may have a path (wss://host:38290/archipelia/lobby, I-80)
void SplitReference(const std::string& text, std::string* address, std::string* ref) {
    const size_t scheme = text.find("://");
    const size_t from = scheme == std::string::npos ? 0 : scheme + 3;
    const size_t slash = text.rfind('/');
    if (slash == std::string::npos || slash < from) {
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

std::string SafeName(const std::string& name) {
    return std::filesystem::path(name).filename().string();
}
} // namespace

void LobbyPortImpl::join(const std::string& url_or_code) {
    std::string address, ref;
    SplitReference(url_or_code, &address, &ref);
    if (address.empty()) {
        address = L::ManualAddress(Where(), settings_.lobby_url);
    }
    L::LobbyRef lobby;
    (L::IsJoinToken(ref) ? lobby.joinToken : lobby.code) = ref;
    Begin(address, lobby, std::string());
}

void LobbyPortImpl::join_target(const LobbyTarget& t) {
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

void LobbyPortImpl::Begin(const std::string& address, const L::LobbyRef& lobby, const std::string& seat) {
    failure_.reset();
    started_.reset();
    std::string error;
    const std::string yaml = Archipelia::BuildOotrrPlayerYaml(settings_.slot, kGameName, settings_.preset,
                                                              settings_.settings_string, error);
    if (yaml.empty()) {
        failure_ = OwnError("bad-options", error);
        return;
    }
    LM::JoinRequest request;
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
    joined_ = LM::Start(request);
    if (!joined_) {
        failure_ = OwnError("join-refused", LM::LastError());
    }
}

void LobbyPortImpl::OnRoom(const L::StartedRoom& room) {
    room_ = room;
    const std::string server = RoomServer(room, address_);
    const auto patch = std::find_if(room.files.begin(), room.files.end(),
                                    [](const L::StartedFile& f) { return EndsWith(f.name, kPatchSuffix); });
    if (patch == room.files.end()) {
        failure_ = OwnError("no-patch", "The lobby started, but it gave no " + std::string(kPatchSuffix) + " file for your seat.");
        return;
    }
    patch_file_ = *patch;
    if (!patch_name_.empty() && patch_name_ == SafeName(patch->name)) { // the room moved: same patch, new address
        started_ = LobbyStarted{ server, room.slotName, room.password, patch_name_ };
        return;
    }
    server_ = server;
    fetching_ = true;
    LM::FetchFile(*patch);
}


void LobbyPortImpl::PumpFetch() {
    if (!fetching_) {
        return;
    }
    const std::optional<int> state = LM::FileState();
    if (!state || *state == static_cast<int>(L::FileFetch::State::Running)) {
        return;
    }
    fetching_ = false;
    if (*state == static_cast<int>(L::FileFetch::State::Failed)) {
        failure_ = OwnError("patch-failed", LM::FetchError());
        return;
    }
    const std::string name = SafeName(patch_file_.name);
    if (name.empty() || !write_text_atomic(std::filesystem::path(patches_) / name, LM::FetchedBytes())) {
        failure_ = OwnError("patch-write-failed", "Could not save the patch file " + name + " in " + patches_ + ".");
        return;
    }
    patch_name_ = name;
    started_ = LobbyStarted{ server_, room_.slotName, room_.password, name };
}

} // namespace ap
