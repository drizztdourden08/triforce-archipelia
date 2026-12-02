#pragma once

// Archipelia: which lobby servers the Join lobby page browses (pure code, no sockets).
// Lobby on Local / LAN / Remote and Detection Auto / Manual decide it: Local + Auto browses this machine's server,
// LAN + Auto browses every compatible server whose beacon was heard (and keeps the scan up), Manual and Remote browse
// nothing (the player types the address and the code).

#ifdef __cplusplus

#include <string>
#include <vector>

#include "lobby_discovery.h"

namespace Archipelia::Lobby {

enum class Where { Local, Lan, Remote };
enum class Detect { Auto, Manual };

// Remote has nothing that broadcasts across the internet: it is always Manual.
Detect EffectiveDetect(Where where, Detect detect);

struct SourcePlan {
    std::vector<std::string> servers; // host[:port] to browse (lobby.browse)
    bool scan = false;                // the beacon scan must run
};

// Local+Auto: {"localhost:<localPort>"}, no scan. Lan+Auto: the compatible heard servers' addresses in the order
// heard, scan. Manual (or Remote): no servers, no scan. A localPort outside 1..65535 is 38290.
SourcePlan PlanSources(Where where, Detect detect, int localPort, const std::vector<DiscoveredServer>& heard);

// The Manual address to join: Local with an empty host -> "localhost" (+ ":port" when given). Else the text trimmed.
std::string ManualAddress(Where where, const std::string& typed);

} // namespace Archipelia::Lobby

#endif // __cplusplus
