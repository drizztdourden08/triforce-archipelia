// Archipelia: the lobby session's panel: the lobby's name, its facts, our worlds and their state, the other players
#include "ap_join_draft.h"
#include "ap_lobby_panel.h"

namespace ap {
namespace {
PanelLine::Tone state_tone(const std::string& state) {
    if (state == "ok") return PanelLine::Good;
    if (state == "refused" || state == "failed") return PanelLine::Bad;
    return PanelLine::Wait;
}

void worlds(State& s, const RoomView& r) {
    if (r.slots.empty()) return;
    pan(s, PanelLine::Heading, "Your worlds");
    for (const RoomSlot& w : r.slots) {
        pan(s, PanelLine::Item, w.game.empty() ? w.name : w.name + " (" + w.game + ")", w.state, state_tone(w.state));
        if (!w.reason.empty()) pan(s, PanelLine::Status, w.reason, "", state_tone(w.state));
    }
}
}

void lobby_panel(State& s, const ApView& v) {
    const JoinDraft& d = join_draft();
    const RoomView& r = v.lobby_room;
    std::string server = detect_auto(s.st) ? d.pick.server : draft_address(d, s.st);
    if (server.empty()) server = v.seat_server;   // (after a restart the draft is empty: the seat knows)
    std::string lobby = !d.pick.name.empty() ? d.pick.name : v.check.name;   // (the token is never shown)
    if (lobby.empty()) lobby = !r.name.empty() ? r.name : v.seat_name;
    s.panel = Panel();
    s.panel.title = lobby;
    if (!server.empty()) pan(s, PanelLine::Fact, "Server", server);
    pan(s, PanelLine::Fact, "Name", s.st.slot);
    if (!v.room.empty()) pan(s, PanelLine::Fact, "Room", v.link_lost ? v.room + " (not connected)" : v.room);
    if (r.reconnecting) pan(s, PanelLine::Fact, "Lobby", "not connected");
    else if (!r.phase.empty()) pan(s, PanelLine::Fact, "Lobby", r.stopped ? "stopped" : r.phase);
    worlds(s, r);
    if (r.others_approved >= 0 && r.others_pending >= 0)
        pan(s, PanelLine::Fact, "Other players",
            std::to_string(r.others_approved) + " approved, " + std::to_string(r.others_pending) + " waiting");
    if (!v.error.empty()) pan(s, PanelLine::Status, v.error, "", PanelLine::Bad);
}
}
