// Archipelia: which lobby servers the Join lobby page browses. See lobby_sources.h.

#include "lobby_sources.h"

namespace Archipelia::Lobby {

namespace {

constexpr int kDefaultLocalPort = 38290;

std::string Trim(const std::string& text) {
    const char* space = " \t\r\n";
    const size_t first = text.find_first_not_of(space);
    if (first == std::string::npos) return std::string();
    return text.substr(first, text.find_last_not_of(space) - first + 1);
}

} // namespace

Detect EffectiveDetect(Where where, Detect detect) {
    return where == Where::Remote ? Detect::Manual : detect;
}

SourcePlan PlanSources(Where where, Detect detect, int localPort, const std::vector<DiscoveredServer>& heard) {
    SourcePlan plan;
    if (EffectiveDetect(where, detect) != Detect::Auto) return plan;
    if (where == Where::Local) {
        const int port = (localPort >= 1 && localPort <= 65535) ? localPort : kDefaultLocalPort;
        plan.servers.push_back("localhost:" + std::to_string(port));
        return plan;
    }
    plan.scan = true;
    for (const DiscoveredServer& server : heard) {
        if (server.compatible) plan.servers.push_back(server.address);
    }
    return plan;
}

std::string ManualAddress(Where where, const std::string& typed) {
    const std::string text = Trim(typed);
    if (where != Where::Local) return text;
    if (text.empty()) return "localhost";
    if (text[0] == ':') return "localhost" + text;
    return text;
}

} // namespace Archipelia::Lobby
