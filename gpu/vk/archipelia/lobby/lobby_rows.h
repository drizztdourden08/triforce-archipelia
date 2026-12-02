#pragma once

// Archipelia: the Auto list of the Join lobby page, made from what the browsed servers answered (pure code).
// A server that answered with lobbies gives one row each; a server with none to show gives one line (waiting for the
// answer, failed, or empty). MakeList keeps the order of the listings.

#ifdef __cplusplus

#include <string>
#include <vector>

#include "lobby_browser.h"

namespace Archipelia::Lobby {

struct ListRow {
    std::string name, server, serverName, token, engineAp, admission; // token: the joinToken, never drawn
    int seatsFree = 0, seatsTotal = 0;
    bool joinable = false;
};

struct ListLine {
    enum class State { Waiting, Failed, Empty } state = State::Waiting;
    std::string title; // the server name, else the address
    Problem failure;   // Failed
};

struct ListView {
    std::vector<ListRow> rows;
    std::vector<ListLine> lines;
};

// Every listing gives rows or one line. A lobby that is not joinable is kept with joinable false.
ListView MakeList(const std::vector<ServerListing>& listings);

// The token of the picked lobby now: the same token if still listed, else the token of the same-named lobby on the
// same server (a rotation), else empty (the pick is gone).
std::string FollowPick(const std::vector<ServerListing>& listings, const std::string& server, const std::string& token,
                       const std::string& name);

} // namespace Archipelia::Lobby

#endif // __cplusplus
