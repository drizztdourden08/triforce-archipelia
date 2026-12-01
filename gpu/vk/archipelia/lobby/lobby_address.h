#pragma once

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyTransport.{h,cpp} (our own code).
// The pure address part of the lobby transport: what a user types, split into scheme, host and port.

#ifdef __cplusplus

#include <optional>
#include <string>

namespace Archipelia::Lobby {

struct LobbyAddress {
    std::string scheme; // "", "ws" or "wss"
    std::string host;   // without brackets
    int port = 0;
};

// host, host:port, [v6]:port, ws://host[:port][/], wss://... The default port is 38290. nullopt when unusable.
std::optional<LobbyAddress> ParseLobbyAddress(const std::string& text);
bool IsLoopbackHost(const std::string& host);

} // namespace Archipelia::Lobby

#endif // __cplusplus
