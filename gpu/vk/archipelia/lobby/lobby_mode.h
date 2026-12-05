#pragma once

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyMode.h (our own code).
// Lobby mode: join an Archipelia lobby by its code or join token, upload the world and the player YAML, wait for the
// host, and when the lobby starts give the caller the room (TakeRoom) and the patch files of our slot (FetchFile).
// Unlike the SoH original it does not know the Archipelago client: ap_service takes the room and connects. Nothing
// here knows a game, a CVar or a window; what differs per game is in JoinRequest.
//
// Everything runs on the service thread. Poll() drives the network every 20 ms tick; State() polls first.

#ifdef __cplusplus

#include <optional>
#include <string>
#include <vector>

#include "lobby_session.h"

namespace Archipelia::Lobby::LobbyMode {

// Everything a join needs. `lobby` is a code (typed in) or a join token (picked from the browsed list of a server).
// `seat` is the name of a seat the lobby holds for this player (empty = any free seat).
struct JoinRequest {
    std::string address;      // host[:port], ws:// and wss:// accepted
    LobbyRef lobby;
    std::string slot, yaml, displayName, seat; // displayName empty = the slot name
    std::string game;         // the Archipelago game name of the world (ap::kGameName, "OOTRR")
    std::string clientVersion, clientBuild; // for hello.client (SemVer; build optional)
    std::string archipeliaDir; // <game>/archipelia: holds the builds manifest, the apworld and its bundle
    std::string manifestName;  // empty = kDefaultBuildsManifest ("ootrr.apworld.json")
    std::string seatsFile;     // seats.json path (the saved seat); empty = no seat is saved or resumed
};

// Joins. Returns false, and LastError() says why, when the arguments or the bundled apworld are unusable. When a seat
// was saved for this same address and lobby, the join resumes it with the saved member token.
bool Start(const JoinRequest& request);

// Where the last Start() joined: the server address and the lobby reference (code or join token) it used.
struct JoinTarget {
    std::string address;
    LobbyRef lobby;
};
JoinTarget CurrentTarget();

// True when a seat saved by an earlier run (or this one) can be resumed for this address and lobby.
bool HasSavedSeat(const std::string& seatsFile, const std::string& address, const LobbyRef& lobby);

// The player's own leave: sends `leave`, token dropped, saved seat deleted (one log line). Also forgets a saved seat when
// no session is running.
void Leave();

// Drops the session without a `leave`: the socket closes, the saved seat stays (Back, Cancel, a failed join).
void Detach();

// What the player should be told about the saved seat since the last call (a dead token cleared, a fresh join after a
// server restart, a closed lobby). Plain sentences, oldest first, each given once.
std::vector<std::string> TakeNotices();

// What the screen shows. Pumps the network first.
LobbyView State();

// Pumps the network. Call every tick.
void Poll();

// The started room, once per start (and again when the server moves the room). Its `files` are ours to fetch.
std::optional<StartedRoom> TakeRoom();
// Fetch one file of the started room over the lobby connection (see lobby_files.h); then read FileState()/FileFetched().
void FetchFile(const StartedFile& file);
// nullopt before FetchFile; Running, Done (FetchedBytes is the verified file) or Failed (FetchError says why).
std::optional<int> FileState(); // a FileFetch::State
const std::string& FetchedBytes();
const std::string& FetchError();

// Why Start refused, else the raw message of the join failure, else empty. The failure's code and fields are in
// State().failure (ap_errors turns them into a sentence).
std::string LastError();

} // namespace Archipelia::Lobby::LobbyMode

#endif // __cplusplus
