// Archipelia: the lobby port's mapping of the lobby module's browse state to the service's view types (ap_service.h).
// Pure functions: no sockets, no state.
#pragma once
#include <vector>

#include "../ap_errors.h"
#include "../ap_service.h"
#include "lobby_browser.h"

namespace ap {

struct BrowseView {
    std::vector<LobbyRow> lobbies;
    std::vector<ServerLine> servers;
    LobbyCheckView check;
};

ErrorInfo ToErrorInfo(const Archipelia::Lobby::Problem& p);
// Our slots, admission, ready, the lobby's phase and the others' counts, from the session's view (lobby.state).
RoomView MapRoom(const Archipelia::Lobby::LobbyView& view);
// One row per lobby and one line per server without a row (MakeList), plus the lobby.info of the target.
BrowseView MapBrowse(const std::vector<Archipelia::Lobby::ServerListing>& listings,
                     const Archipelia::Lobby::LobbyCheck& check);
}
