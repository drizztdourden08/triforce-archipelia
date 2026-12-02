#pragma once

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyMessages.h (our own code).
// Archipelia lobby protocol v1 (X:/archipelia/packages/lobby-protocol/README.md): typed frames.
//
// Server frames are parsed into structs and checked for the fields this client reads (unknown fields are ignored, an
// unknown or not needed type is reported as Ignored, never as an error). Client frames are built as nlohmann json.
// Pure code: no I/O, no logging, no game headers. Encoders in lobby_messages.cpp, the hello checks in lobby_validate.cpp,
// the server frame types in lobby_server_messages.h, their parser in lobby_parse*.cpp.

#ifdef __cplusplus

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include <nlohmann/json.hpp>

namespace Archipelia::Lobby {

inline constexpr const char* kProtocolName = "archipelia-lobby";
inline constexpr int kProtocolVersion = 1;
inline constexpr int kDefaultPort = 38290;
inline constexpr const char* kLobbyPath = "/archipelia/lobby";
inline constexpr int64_t kPreWelcomeMaxBytes = 65536; // size limit of every frame before `welcome`

enum class ServerPhase { Open, Locked, Generating, Hosting, Closed, Failed }; // lobby.phase on the wire
enum class Admission { Pending, Approved, Refused, Removed };
enum class Trust { Verified, Unlisted };
enum class SlotStatus { Uploading, Checking, WaitingConsent, Ok, Refused };
enum class RoomTls { Yes, No, Auto };
enum class UploadKind { World, Yaml };

const char* ToString(ServerPhase value);
const char* ToString(Admission value);
const char* ToString(UploadKind value);

struct Limits {
    int64_t maxMessageBytes = 1048576;
    int64_t chunkBytes = 262144;
    int64_t maxWorldBytes = 67108864;
    int64_t maxYamlBytes = 262144;
    int64_t maxMemberBytes = 134217728;
};

// ---------------------------------------------------------------------------------------------------------------------
// Client frames
// ---------------------------------------------------------------------------------------------------------------------

struct ClientInfo {
    std::string id;       // [a-z0-9][a-z0-9-]{1,63}
    std::string name;
    std::string version;  // SemVer
    std::string build;    // optional
    std::string os;       // windows, macos, linux, android, web, other
    std::string arch;     // x64, arm64, other
    std::string homepage; // optional, https
};

struct WorldEntry {
    std::string game;
    std::string module;
    std::string worldVersion;
    std::string sha256;
    int64_t size = 0;
    nlohmann::json proofBundle; // Sigstore bundle; null = no proof (the member is "unlisted")
};

struct SlotEntry {
    std::string name;
    std::string game;
    std::string yamlSha256;
    int64_t yamlSize = 0;
};

// How a client names the lobby it asks about or joins: the lobby code, or the join token a browse reply gave (never
// both). A lobby the host shows on the network has a join token; a hidden one is reached by its code only.
struct LobbyRef {
    std::string code;      // "XXXX-XXXX"
    std::string joinToken; // 43 characters, base64url
    bool ByToken() const { return !joinToken.empty(); }
};

// What `hello` says for one tested build of the world: its client entry and its world.
struct VersionPlan {
    ClientInfo client;
    std::vector<WorldEntry> worlds;
};

// Everything `hello` and `lobby.info` say about this client. Immutable once a session starts, except that the session
// settles it when lobby.info.reply names the engine: archipelagoVersion becomes the engine's, client and worlds those of the
// newest build not newer than it, `builds` is cleared (lobby_sessionmessages.cpp, lobby_versions.h).
struct HelloData {
    std::string lobbyCode; // "XXXX-XXXX"; empty when joining by joinToken
    std::string joinToken; // set instead of lobbyCode to join a lobby found by lobby.browse
    ClientInfo client;
    std::string displayName;
    std::string archipelagoVersion; // X.Y.Z, must equal the lobby's engine.ap (a placeholder while `builds` is not empty)
    std::map<std::string, VersionPlan> builds; // tested builds by their Archipelago version; empty once settled
    std::string minimumAp, maximumAp;          // the world's range (maximumAp empty = none); checked while `builds` is not empty
    std::vector<std::string> capabilities;
    std::vector<WorldEntry> worlds;
    std::vector<SlotEntry> slots;
    std::string seat; // optional: a seat the host held for this player (lobby.info.reply seats)
    LobbyRef Ref() const { return LobbyRef{ lobbyCode, joinToken }; }
};

// "K7QM-4XT2" for any spelling the protocol accepts (case, one optional dash, Crockford aliases I/L/O); nullopt else.
std::optional<std::string> NormalizeLobbyCode(const std::string& input);

// True for a join token the protocol accepts: 43 characters of the base64url alphabet.
bool IsJoinToken(const std::string& input);

// Empty when the hello would pass the server's mandatory metadata check, else "<field>: <what is wrong>".
std::string ValidateHello(const HelloData& data);

nlohmann::json EncodeLobbyInfo(const HelloData& data, int seq);
nlohmann::json EncodeLobbyInfo(const LobbyRef& lobby, int seq); // a lobby.info probe, without a hello behind it
nlohmann::json EncodeLobbyBrowse(int seq);
nlohmann::json EncodeHello(const HelloData& data, const std::string& resumeToken, int seq);
nlohmann::json EncodeReady(bool ready, int seq);
nlohmann::json EncodeLeave();
nlohmann::json EncodeUploadBegin(const std::string& sha256, UploadKind kind, int64_t size, int seq);
nlohmann::json EncodeUploadChunk(const std::string& sha256, int64_t offset, const std::string& base64Data);
nlohmann::json EncodeFileGet(const std::string& fileId, int seq); // fetch one StartedFile (lobby_files)

} // namespace Archipelia::Lobby

#endif // __cplusplus
