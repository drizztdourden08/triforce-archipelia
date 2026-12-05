// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyMode.cpp (our own code). Dropped: the
// Archipelago client hand-off, CVars, the frame hook and ErrorTexts (ap_service does those); kept: the join plan, the
// saved seat, the pins, the resume rule. The resume edge cases are in lobby_mode_resume.cpp.
#include "lobby_mode.h"

#include <map>
#include <memory>

#include "../ap_log.h"
#include "lobby_mode_internal.h"
#include "lobby_seat.h"
#include "lobby_versions.h"
#include "lobby_worldproof.h"

namespace Archipelia::Lobby::LobbyMode {

using namespace Detail;

namespace {

constexpr const char* kClientId = "triforce-archipelia";
constexpr const char* kClientIdUnsigned = "triforce-archipelia-unsigned"; // no Sigstore proof: not a registry id
constexpr const char* kClientName = "Triforce Archipelia";

std::map<std::string, std::string> sPins; // address -> certificate fingerprint trusted for this process

const char* PlatformArch() {
#if defined(__x86_64__) || defined(_M_X64)
    return "x64";
#elif defined(__aarch64__) || defined(_M_ARM64)
    return "arm64";
#else
    return "other";
#endif
}

ClientInfo BuildClientInfo(const JoinRequest& request, bool signedBuild) {
    ClientInfo info;
    info.id = signedBuild ? kClientId : kClientIdUnsigned;
    info.name = signedBuild ? kClientName : std::string(kClientName) + " (unsigned apworld)";
    info.version = request.clientVersion;
    info.build = request.clientBuild;
    info.os = "windows";
    info.arch = PlatformArch();
    return info;
}

// Keeps the saved seat equal to the lobby's: written after welcome, deleted when the token died or we left.
void SyncSeat() {
    ModeState& s = S();
    const std::string token = s.client.Token();
    if (!token.empty()) {
        Seat::Save(token, s.client.View().memberId, s.address, s.seatKey, s.last.lobby.joinToken, s.client.View().lobbyName);
        s.hadSeat = true;
    } else if (s.client.ForgetToken()) {
        const std::optional<Problem> why = s.client.View().failure;
        const std::string reason = why ? why->code + ": " + why->message : std::string("the session ended");
        if (Seat::Forget()) {
            ap::log("saved lobby seat cleared, the lobby said so (" + reason + ")");
        }
    }
}

// The plan of the hello for this request, or an empty pointer with `error` set. Every tested build goes to `builds`; the
// version and the build are chosen when lobby.info.reply names the engine (lobby_sessionmessages.cpp), so the declared
// version starts as the newest build's, a placeholder.
std::shared_ptr<HelloData> BuildPlan(const JoinRequest& request, const LobbyRef& lobby, const LoadedBuilds& loaded,
                                     const UploadFile& yamlFile, std::string* error) {
    auto plan = std::make_shared<HelloData>();
    plan->lobbyCode = lobby.code;
    plan->joinToken = lobby.joinToken;
    plan->seat = request.seat;
    plan->displayName = request.displayName.empty() ? request.slot : request.displayName;
    plan->capabilities = { "slots.yaml", "worlds.upload" };
    plan->slots.push_back({ request.slot, request.game, yamlFile.sha256, yamlFile.size });
    plan->minimumAp = loaded.minimumAp;
    plan->maximumAp = loaded.maximumAp;
    for (const auto& entry : loaded.worlds) {
        const LoadedWorld& world = entry.second;
        // Why a world is unlisted: no bundle file, or one that is not JSON.
        if (!world.hasProof) {
            ap::log("lobby world proof for AP " + entry.first + ": " + (world.proofError.empty() ? "bundle missing" : world.proofError) +
                    ", client id " + BuildClientInfo(request, false).id);
        }
        plan->builds[entry.first] = { BuildClientInfo(request, world.hasProof), { world.entry } };
    }
    const auto newest = PickBuild(plan->builds, "999.999.999");
    plan->archipelagoVersion = newest->first;
    plan->client = newest->second.client;
    plan->worlds = newest->second.worlds;
    *error = ValidateHello(*plan);
    return error->empty() ? plan : nullptr;
}

} // namespace

bool Start(const JoinRequest& request) {
    ModeState& s = S();
    s.error.clear();
    s.started = false;
    s.failureHandled = false;
    if (!s.rejoining) {
        s.freshRejoins = 0;
    }
    s.rejoining = false;
    s.last = request;
    Seat::SetFile(request.seatsFile);

    LobbyRef lobby = request.lobby;
    if (lobby.ByToken()) {
        if (!IsJoinToken(lobby.joinToken)) {
            s.error = "That is not a join token. Pick the lobby again in the list, or use its code.";
            return false;
        }
        lobby.code.clear();
    } else {
        const std::optional<std::string> normalized = NormalizeLobbyCode(lobby.code);
        if (!normalized) {
            s.error = "That is not a lobby code. A code has 8 letters and digits, like K7QM-4XT2.";
            return false;
        }
        lobby.code = *normalized;
    }
    const std::string seatKey = SeatKey(lobby);
    if (request.slot.empty() || request.yaml.empty() || request.address.empty() || request.game.empty()) {
        s.error = "The server address, the slot name and the player YAML are required.";
        return false;
    }

    const LoadedBuilds loaded = LoadBundledBuilds(request.archipeliaDir, request.manifestName.empty()
                                                                             ? std::string(kDefaultBuildsManifest)
                                                                             : request.manifestName);
    if (loaded.worlds.empty()) {
        s.error = loaded.error;
        return false;
    }
    for (const auto& entry : loaded.worlds) {
        if (entry.second.entry.game != request.game) {
            s.error = "The bundled apworld is for " + entry.second.entry.game + ", not " + request.game + ".";
            return false;
        }
    }
    const UploadFile yamlFile = MakeUploadFile(UploadKind::Yaml, request.yaml);
    const std::shared_ptr<HelloData> plan = BuildPlan(request, lobby, loaded, yamlFile, &s.error);
    if (!plan) {
        return false;
    }

    LobbyClient::Config config;
    config.address = request.address;
    config.plan = plan;
    for (const auto& entry : loaded.worlds) { // the lobby asks for the file by sha256: any build's world can be sent
        config.files.push_back(entry.second.file);
    }
    config.files.push_back(yamlFile);
    config.preflight = true;
    // A saved seat for this very lobby is resumed (hello.resume): no lobby.info, no new member.
    const Seat::SavedSeat seat = Seat::Matching(request.address, seatKey);
    config.resumeToken = seat.token;
    config.resumeMemberId = seat.memberId;
    s.seatKey = seatKey;
    s.hadSeat = !seat.token.empty();
    Seat::Remember(seat.token, seat.memberId);
    const auto pin = sPins.find(request.address);
    if (pin != sPins.end()) {
        config.pinnedFingerprint = pin->second;
    }
    s.client.Start(std::move(config));
    s.started = true;
    s.address = request.address; // its fingerprint is remembered once the TLS connection is up (Poll)
    return true;
}

JoinTarget CurrentTarget() {
    return { S().last.address, S().last.lobby };
}

void Leave() {
    ModeState& s = S();
    if (s.started) {
        ap::log("sending leave to the lobby: the player chose to leave");
        s.client.Leave();
    }
    s.started = false;
    s.error.clear();
    s.notices.clear();
    if (Seat::Forget()) { // leaving ends the membership, with or without a running session
        ap::log("saved lobby seat cleared: the player chose to leave");
    }
}

void Detach() {
    ModeState& s = S();
    if (s.started) {
        ap::log("closing the lobby connection without leave: the saved seat stays");
        s.client.Detach();
    }
    s.started = false;
    s.error.clear();
    s.notices.clear();
}

std::vector<std::string> TakeNotices() {
    std::vector<std::string> out;
    out.swap(S().notices);
    return out;
}

bool HasSavedSeat(const std::string& seatsFile, const std::string& address, const LobbyRef& lobby) {
    Seat::SetFile(seatsFile);
    const std::string key = SeatKey(lobby);
    return !key.empty() && !Seat::Matching(address, key).token.empty();
}

void Poll() {
    ModeState& s = S();
    if (!s.started) {
        return;
    }
    s.client.Pump();
    SyncSeat();
    const LobbyView view = s.client.View();
    if (view.phase == LobbyPhase::Ready || view.phase == LobbyPhase::Started) {
        s.freshRejoins = 0;
    }
    if (view.phase == LobbyPhase::Failed) {
        s.rejoining = true; // read by Start when HandleFailedSession joins again
        HandleFailedSession(view);
        s.rejoining = false;
    }
    if (!s.started) {
        return; // the session was replaced by a failed fresh join
    }
    std::string& pin = sPins[s.address];
    if (pin.empty()) {
        pin = s.client.Fingerprint();
    }
}

LobbyView State() {
    Poll();
    return S().client.View();
}

std::optional<StartedRoom> TakeRoom() {
    return S().client.TakeRoom();
}

void FetchFile(const StartedFile& file) {
    S().client.FetchFile(file);
}

std::optional<int> FileState() {
    const std::optional<FileFetch::State> state = S().client.FetchState();
    return state ? std::optional<int>(static_cast<int>(*state)) : std::nullopt;
}

const std::string& FetchedBytes() {
    static const std::string none;
    const FileFetch* fetch = S().client.Fetch();
    return fetch && fetch->state() == FileFetch::State::Done ? fetch->bytes() : none;
}

const std::string& FetchError() {
    static const std::string none;
    const FileFetch* fetch = S().client.Fetch();
    return fetch && fetch->state() == FileFetch::State::Failed ? fetch->error() : none;
}

std::string LastError() {
    ModeState& s = S();
    if (!s.error.empty()) {
        return s.error;
    }
    const LobbyView view = State();
    return view.failure ? view.failure->message : std::string();
}

} // namespace Archipelia::Lobby::LobbyMode
