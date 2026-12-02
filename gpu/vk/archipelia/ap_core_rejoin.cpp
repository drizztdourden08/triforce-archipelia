// Archipelia: the service's rejoin of a saved room, and what is said while a seed is on and no room is connected.
#include "ap_core.h"
#include "ap_log.h"

namespace ap {

/// A saved lobby seat (with a code) in lobby mode, a saved server and slot in server mode
bool Core::can_rejoin() const {
    if (st_.mode == Mode::Lobby) return lobby_ && !lobby_->saved_seat().empty();
    return !st_.server.empty() && !st_.slot.empty();
}

void Core::rejoin_saved() {
    if (st_.mode == Mode::Lobby) resume_lobby();
    else if (!st_.server.empty() && !st_.slot.empty()) connect();
    else log("cannot reconnect: no saved server and slot");
}

void Core::rejoin() { rejoin_saved(); }

/// A seed is on and no room is connected: the player gets one line, once per stretch (the tab shows it all the while)
void Core::warn_offline() {
    if (active_seed_.empty() || warned_offline_) return;
    warned_offline_ = true;
    notice("Not connected to the multiworld room: your checks are sent when you rejoin from the Archipelia tab");
}

/// The checks the game made while no slot was connected go out now, those the room lacks
void Core::send_pending(const std::set<int64_t>& server_checked) {
    std::vector<int64_t> ids;
    for (int64_t id : pending_) if (!server_checked.count(id)) ids.push_back(id);
    pending_.clear();
    if (ids.empty() || !client_) return;
    log("sending " + std::to_string(ids.size()) + " checks made while not connected");
    client_->location_checks(ids);
}

/// A restart rejoins the seat it was in: the address and code saved with the seat, not the Lobby address field (that is
/// an address alone when the code was typed on the tab)
void Core::resume_lobby() {
    const std::string target = lobby_ ? lobby_->saved_seat() : std::string();
    if (target.empty()) {
        log("cannot rejoin the lobby after the restart: no saved seat with a lobby code in " + paths_.seats_json.string());
        return;
    }
    log("rejoining the saved lobby seat");
    join(target);
}
}  // namespace ap
