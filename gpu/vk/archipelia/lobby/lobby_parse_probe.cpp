#include "lobby_parse_read.h"

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyParse.cpp (our own code).
// Probe frames: what a lobby.browse or lobby.info connection can get back.

namespace Archipelia::Lobby {

namespace Parsing {

BrowseReply ReadBrowseReply(const json& j) {
    const json& server = Req(j, "server", "");
    BrowseReply m;
    m.serverName = Str(server, "name", "server");
    m.serverVersion = Str(server, "version", "server");
    const json& lobbies = Req(j, "lobbies", "");
    if (!lobbies.is_array()) {
        throw BadField("lobbies");
    }
    for (const json& item : lobbies) {
        BrowsedLobby lobby;
        lobby.name = Str(item, "name", "lobbies");
        lobby.joinToken = Str(item, "joinToken", "lobbies");
        if (!IsJoinToken(lobby.joinToken)) {
            throw BadField("lobbies.joinToken");
        }
        lobby.engineAp = Str(Req(item, "engine", "lobbies"), "ap", "lobbies.engine");
        lobby.admission = Str(item, "admission", "lobbies");
        lobby.allowUnlisted = Bool(item, "allowUnlisted", "lobbies");
        lobby.joinable = Bool(item, "joinable", "lobbies");
        lobby.seats = ReadOpenSeats(Req(item, "seats", "lobbies"), "lobbies.seats");
        m.lobbies.push_back(std::move(lobby));
    }
    return m;
}
} // namespace Parsing

using json = nlohmann::json;
using namespace Parsing;

ProbeOutcome ParseProbeFrame(const std::string& text) {
    ProbeOutcome out;
    const json frame = json::parse(text, nullptr, false);
    if (frame.is_discarded() || !frame.is_object() || !frame.contains("type") || !frame.at("type").is_string()) {
        out.kind = ProbeOutcome::Kind::Invalid;
        out.problem = "frame";
        return out;
    }
    const std::string type = frame.at("type").get<std::string>();
    try {
        if (type == "lobby.browse.reply") {
            out.browse = ReadBrowseReply(frame);
            out.kind = ProbeOutcome::Kind::Browse;
        } else if (type == "lobby.info.reply") {
            out.info = ReadInfoReply(frame);
            out.kind = ProbeOutcome::Kind::Info;
        } else if (type == "error") {
            out.error = ReadError(frame);
            out.kind = ProbeOutcome::Kind::Error;
        }
    } catch (const BadField& e) {
        out.kind = ProbeOutcome::Kind::Invalid;
        out.problem = e.what();
    }
    return out;
}

} // namespace Archipelia::Lobby
