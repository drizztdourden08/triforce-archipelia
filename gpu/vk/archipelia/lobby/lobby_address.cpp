// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyTransport.cpp (our own code).
#include "lobby_address.h"

#include <algorithm>
#include <cctype>

#include "lobby_messages.h"

namespace Archipelia::Lobby {

namespace {

std::string Lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

} // namespace

std::optional<LobbyAddress> ParseLobbyAddress(const std::string& text) {
    std::string rest = text;
    rest.erase(std::remove_if(rest.begin(), rest.end(), [](unsigned char c) { return std::isspace(c) != 0; }), rest.end());
    LobbyAddress out;
    const std::string lower = Lower(rest);
    for (const char* scheme : { "wss://", "ws://" }) {
        const std::string prefix = scheme;
        if (lower.compare(0, prefix.size(), prefix) == 0) {
            out.scheme = prefix.substr(0, prefix.size() - 3);
            rest = rest.substr(prefix.size());
            break;
        }
    }
    rest = rest.substr(0, rest.find('/'));
    std::string portText;
    if (!rest.empty() && rest.front() == '[') {
        const size_t close = rest.find(']');
        if (close == std::string::npos) {
            return std::nullopt;
        }
        out.host = rest.substr(1, close - 1);
        if (close + 1 < rest.size()) {
            if (rest[close + 1] != ':') {
                return std::nullopt;
            }
            portText = rest.substr(close + 2);
        }
    } else {
        const size_t colon = rest.find(':');
        out.host = rest.substr(0, colon);
        if (colon != std::string::npos) {
            portText = rest.substr(colon + 1);
        }
    }
    out.port = kDefaultPort;
    if (!portText.empty()) {
        if (portText.size() > 5 || !std::all_of(portText.begin(), portText.end(), [](unsigned char c) { return std::isdigit(c) != 0; })) {
            return std::nullopt;
        }
        out.port = std::stoi(portText);
    }
    if (out.host.empty() || out.port < 1 || out.port > 65535) {
        return std::nullopt;
    }
    return out;
}

bool IsLoopbackHost(const std::string& host) {
    const std::string h = Lower(host);
    return h == "localhost" || h == "::1" || h.rfind("127.", 0) == 0;
}

} // namespace Archipelia::Lobby
