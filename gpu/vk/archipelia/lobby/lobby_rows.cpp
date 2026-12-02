// Archipelia: the Auto list of the Join lobby page. See lobby_rows.h.

#include "lobby_rows.h"

namespace Archipelia::Lobby {

ListView MakeList(const std::vector<ServerListing>& listings) {
    ListView view;
    for (const ServerListing& listing : listings) {
        const std::string title = listing.serverName.empty() ? listing.address : listing.serverName;
        if (listing.state == ServerListing::State::Ok && !listing.lobbies.empty()) {
            for (const BrowsedLobby& lobby : listing.lobbies) {
                ListRow row;
                row.name = lobby.name;
                row.server = listing.address;
                row.serverName = title;
                row.token = lobby.joinToken;
                row.engineAp = lobby.engineAp;
                row.admission = lobby.admission;
                row.seatsFree = lobby.seats.free;
                row.seatsTotal = lobby.seats.total;
                row.joinable = lobby.joinable;
                view.rows.push_back(row);
            }
            continue;
        }
        ListLine line;
        line.title = title;
        if (listing.state == ServerListing::State::Waiting) {
            line.state = ListLine::State::Waiting;
        } else if (listing.state == ServerListing::State::Failed) {
            line.state = ListLine::State::Failed;
            line.failure = listing.failure;
        } else {
            line.state = ListLine::State::Empty;
        }
        view.lines.push_back(line);
    }
    return view;
}

std::string FollowPick(const std::vector<ServerListing>& listings, const std::string& server, const std::string& token,
                       const std::string& name) {
    std::string byName;
    for (const ServerListing& listing : listings) {
        if (listing.address != server) continue;
        for (const BrowsedLobby& lobby : listing.lobbies) {
            if (!token.empty() && lobby.joinToken == token) return token;
            if (byName.empty() && lobby.name == name) byName = lobby.joinToken;
        }
    }
    return byName;
}

} // namespace Archipelia::Lobby
