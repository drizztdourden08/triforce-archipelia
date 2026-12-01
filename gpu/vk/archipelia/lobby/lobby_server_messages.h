#pragma once

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyMessages.h (our own code).
// Archipelia lobby protocol v1: the typed server frames (the client frames: lobby_messages.h).

#ifdef __cplusplus

#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "lobby_messages.h"

namespace Archipelia::Lobby {

// ---------------------------------------------------------------------------------------------------------------------
// Server frames
// ---------------------------------------------------------------------------------------------------------------------

struct HeldSeat {
    std::string name;
    bool free = false;
};

struct OpenSeats {
    int total = 0;
    int free = 0;
};

struct InfoReply {
    std::string lobbyName;
    std::string engineAp;
    ServerPhase phase = ServerPhase::Open;
    bool joinable = false;
    std::string admission; // "open" or "host-approval"
    bool allowUnlisted = false;
    std::vector<HeldSeat> seats;      // seats the host held for named players; empty when it holds none
    std::optional<OpenSeats> open;    // absent on a server older than 1.5.0
    Limits limits;
};

struct Welcome {
    std::string lobbyId;
    std::string lobbyName;
    std::string engineAp;
    ServerPhase phase = ServerPhase::Open;
    std::string memberId;
    std::string token; // secret: never log
    Admission admission = Admission::Pending;
    Trust trust = Trust::Verified;
    bool resumed = false;
    std::vector<std::string> need;
    Limits limits;
};

struct ErrorMsg {
    std::optional<int> re;
    std::string code;
    std::string message;
    bool fatal = false;
    std::string field;
    std::string slot;
    int retryAfter = 0;
    std::string lobbyAp;
};

struct AdmissionMsg {
    Admission state = Admission::Pending;
    std::string reason;
};

struct StateSlot {
    std::string name;
    std::string game;
    SlotStatus status = SlotStatus::Uploading;
    std::string reason;
};

struct StateMember {
    std::string id;
    Admission admission = Admission::Pending;
    bool ready = false;
    std::vector<StateSlot> slots;
};

struct LobbyStateMsg {
    int64_t rev = 0;
    ServerPhase phase = ServerPhase::Open;
    std::vector<StateMember> members;
    int othersApproved = -1; // -1 when the frame has no `others`
    int othersPending = -1;
};

struct ProgressMsg {
    ServerPhase phase = ServerPhase::Generating;
    std::string step;
    double fraction = 0;
};

// A per-slot output file of the generation (a patch file): fetched with file.get (lobby_files).
struct StartedFile {
    std::string fileId;
    std::string name;
    int64_t size = 0;
    std::string sha256;
};

struct StartedSlot {
    std::string name;
    std::string game;
    int team = 0;
    std::vector<StartedFile> files;
};

struct StartedMsg {
    std::string seed;
    std::string engineAp;
    std::string address; // "host:port"
    std::string host;
    int port = 0;
    RoomTls tls = RoomTls::Auto;
    std::string password; // secret: never log; empty = no password
    std::string localAddress; // optional, 127.0.0.1:<port>
    std::string roomUrl;
    std::vector<StartedSlot> slots;
};

struct FailedMsg {
    std::string stage;
    std::string message;
};

struct RoomStatusMsg {
    bool hosting = false; // false = "stopped"
    std::string address;  // optional
};

struct SlotsOkMsg {
    std::vector<std::string> need;
};

struct UploadReadyMsg {
    std::string sha256;
    int64_t offset = 0;
};

struct UploadDoneMsg {
    std::string sha256;
    bool ok = false;
};

// One lobby of a lobby.browse.reply: a lobby the host chose to show on the network.
struct BrowsedLobby {
    std::string name;
    std::string joinToken;
    std::string engineAp;
    std::string admission; // "open" or "host-approval"
    bool allowUnlisted = false;
    bool joinable = false;
    OpenSeats seats;
};

struct BrowseReply {
    std::string serverName;
    std::string serverVersion;
    std::vector<BrowsedLobby> lobbies;
};

// What a probe connection (lobby.browse or lobby.info) can get back. A server older than 1.5.0 answers lobby.browse
// with a fatal bad-message error and a close; that is an Error here, and the caller says "this server cannot list".
struct ProbeOutcome {
    enum class Kind { Browse, Info, Error, Ignored, Invalid };
    Kind kind = Kind::Ignored;
    BrowseReply browse;
    InfoReply info;
    ErrorMsg error;
    std::string problem; // Invalid: which field is wrong
};

ProbeOutcome ParseProbeFrame(const std::string& text);

using ServerMessage = std::variant<InfoReply, Welcome, ErrorMsg, AdmissionMsg, LobbyStateMsg, ProgressMsg, StartedMsg,
                                   FailedMsg, RoomStatusMsg, SlotsOkMsg, UploadReadyMsg, UploadDoneMsg>;

struct ParseOutcome {
    enum class Kind { Message, Ignored, Invalid };
    Kind kind = Kind::Ignored;
    ServerMessage message; // valid when kind == Message
    std::string problem;   // valid when kind == Invalid: which field is wrong
};

// Text frame -> message. Unknown types, lobby.browse.reply (ParseProbeFrame reads it) and file.chunk/file.done are
// Ignored.
ParseOutcome ParseServerMessage(const std::string& text);
ParseOutcome ParseServerMessage(const nlohmann::json& frame);

} // namespace Archipelia::Lobby

#endif // __cplusplus

