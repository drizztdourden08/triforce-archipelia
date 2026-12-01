#include "lobby_messages.h"

#include <algorithm>
#include <cctype>
#include <utility>

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyMessages.cpp (our own code).
// Client frames. The hello checks are in lobby_validate.cpp, the server frames are parsed in lobby_parse*.cpp.

namespace Archipelia::Lobby {

using json = nlohmann::json;

const char* ToString(UploadKind value) {
    return value == UploadKind::World ? "world" : "yaml";
}

std::optional<std::string> NormalizeLobbyCode(const std::string& input) {
    static const std::string kAlphabet = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
    std::string upper;
    for (char c : input) {
        if (!std::isspace(static_cast<unsigned char>(c))) {
            upper.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
        }
    }
    if (upper.size() == 9 && upper[4] == '-') {
        upper.erase(4, 1);
    }
    if (upper.size() != 8) {
        return std::nullopt;
    }
    for (char& c : upper) {
        c = c == 'I' || c == 'L' ? '1' : (c == 'O' ? '0' : c);
        if (kAlphabet.find(c) == std::string::npos) {
            return std::nullopt;
        }
    }
    return upper.substr(0, 4) + "-" + upper.substr(4);
}

bool IsJoinToken(const std::string& input) {
    return input.size() == 43 && std::all_of(input.begin(), input.end(), [](char c) {
               return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-';
           });
}

static json ProtocolOffer() {
    return { { "name", kProtocolName }, { "versions", json::array({ kProtocolVersion }) } };
}

// The protocol's LobbyRef: { code } or { joinToken }, never both.
static json RefJson(const LobbyRef& lobby) {
    return lobby.ByToken() ? json{ { "joinToken", lobby.joinToken } } : json{ { "code", lobby.code } };
}

json EncodeLobbyInfo(const LobbyRef& lobby, int seq) {
    return { { "type", "lobby.info" }, { "seq", seq }, { "protocol", ProtocolOffer() }, { "lobby", RefJson(lobby) } };
}

json EncodeLobbyInfo(const HelloData& data, int seq) {
    return EncodeLobbyInfo(data.Ref(), seq);
}

json EncodeLobbyBrowse(int seq) {
    return { { "type", "lobby.browse" }, { "seq", seq }, { "protocol", ProtocolOffer() } };
}

json EncodeHello(const HelloData& d, const std::string& resumeToken, int seq) {
    json client = { { "id", d.client.id }, { "name", d.client.name }, { "version", d.client.version },
                    { "platform", { { "os", d.client.os }, { "arch", d.client.arch } } } };
    if (!d.client.build.empty()) {
        client["build"] = d.client.build;
    }
    if (!d.client.homepage.empty()) {
        client["homepage"] = d.client.homepage;
    }
    json worlds = json::array();
    for (const WorldEntry& w : d.worlds) {
        json world = { { "game", w.game }, { "module", w.module }, { "worldVersion", w.worldVersion },
                       { "sha256", w.sha256 }, { "size", w.size } };
        if (!w.proofBundle.is_null()) {
            world["proof"] = { { "method", "github-attestation" }, { "bundle", w.proofBundle } };
        }
        worlds.push_back(std::move(world));
    }
    json slots = json::array();
    for (const SlotEntry& s : d.slots) {
        slots.push_back({ { "name", s.name }, { "game", s.game },
                          { "yaml", { { "sha256", s.yamlSha256 }, { "size", s.yamlSize } } } });
    }
    json hello = { { "type", "hello" }, { "seq", seq }, { "protocol", ProtocolOffer() },
                   { "lobby", RefJson(d.Ref()) },
                   { "resume", resumeToken.empty() ? json(nullptr) : json(resumeToken) },
                   { "client", std::move(client) }, { "player", { { "displayName", d.displayName } } },
                   { "archipelago", { { "version", d.archipelagoVersion } } }, { "capabilities", d.capabilities },
                   { "worlds", std::move(worlds) }, { "slots", std::move(slots) } };
    if (!d.seat.empty()) {
        hello["seat"] = d.seat;
    }
    return hello;
}

json EncodeReady(bool ready, int seq) {
    return { { "type", "ready" }, { "seq", seq }, { "ready", ready } };
}

json EncodeLeave() {
    return { { "type", "leave" } };
}

json EncodeUploadBegin(const std::string& sha256, UploadKind kind, int64_t size, int seq) {
    return { { "type", "upload.begin" }, { "seq", seq }, { "sha256", sha256 }, { "kind", ToString(kind) },
             { "size", size } };
}

json EncodeUploadChunk(const std::string& sha256, int64_t offset, const std::string& base64Data) {
    return { { "type", "upload.chunk" }, { "sha256", sha256 }, { "offset", offset }, { "data", base64Data } };
}

json EncodeFileGet(const std::string& fileId, int seq) {
    return { { "type", "file.get" }, { "seq", seq }, { "fileId", fileId } };
}

} // namespace Archipelia::Lobby

