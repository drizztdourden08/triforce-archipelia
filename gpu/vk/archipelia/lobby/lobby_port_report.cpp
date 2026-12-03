// Archipelia: see lobby_port_report.h.
#include "lobby_port_report.h"

#include "lobby_rows.h"

namespace ap {
namespace L = Archipelia::Lobby;

ErrorInfo ToErrorInfo(const L::Problem& p) {
    ErrorInfo e;
    e.code = p.code;
    e.message = p.message;
    e.field = p.field;
    e.slot = p.slot;
    e.lobby_ap = p.lobbyAp;
    e.retry_after = p.retryAfter;
    return e;
}

namespace {
const char* SlotText(L::SlotStatus s) {
    switch (s) {
        case L::SlotStatus::Uploading: return "uploading";
        case L::SlotStatus::Checking: return "checking";
        case L::SlotStatus::WaitingConsent: return "waiting for the host";
        case L::SlotStatus::Ok: return "ok";
        case L::SlotStatus::Refused: return "refused";
    }
    return "";
}
}

RoomView MapRoom(const L::LobbyView& view) {
    RoomView r;
    r.phase = L::ToString(view.serverPhase);
    r.admission = L::ToString(view.admission);
    r.name = view.lobbyName;
    r.ready = view.phase == L::LobbyPhase::Ready || view.phase == L::LobbyPhase::Started;
    for (const L::OwnSlot& s : view.slots) r.slots.push_back({s.name, s.game, SlotText(s.status), s.reason});
    r.others_approved = view.othersApproved;
    r.others_pending = view.othersPending;
    return r;
}

namespace {
LobbyRow ToRow(const L::ListRow& r) {
    LobbyRow row;
    row.name = r.name;
    row.server = r.server;
    row.server_name = r.serverName;
    row.token = r.token;
    row.engine_ap = r.engineAp;
    row.admission = r.admission;
    row.seats_free = r.seatsFree;
    row.seats_total = r.seatsTotal;
    row.joinable = r.joinable;
    return row;
}

ServerLine ToLine(const L::ListLine& l) {
    ServerLine line;
    line.title = l.title;
    switch (l.state) {
        case L::ListLine::State::Waiting: line.state = ServerLine::State::Waiting; break;
        case L::ListLine::State::Empty: line.state = ServerLine::State::Empty; break;
        case L::ListLine::State::Failed:
            line.state = ServerLine::State::Failed;
            line.text = lobby_error_text(ToErrorInfo(l.failure));
            line.unreachable = l.failure.code == "connection-failed" || l.failure.code == "probe-timeout";
            break;
    }
    return line;
}

LobbyCheckView ToCheck(const L::LobbyCheck& c) {
    LobbyCheckView v;
    switch (c.state) {
        case L::LobbyCheck::State::Idle: return v;
        case L::LobbyCheck::State::Checking: v.state = LobbyCheckView::State::Checking; return v;
        case L::LobbyCheck::State::Failed:
            v.state = LobbyCheckView::State::Failed;
            v.error = lobby_error_text(ToErrorInfo(c.failure));
            return v;
        case L::LobbyCheck::State::Ok: break;
    }
    v.state = LobbyCheckView::State::Ok;
    v.name = c.info.lobbyName;
    v.engine_ap = c.info.engineAp;
    v.admission = c.info.admission;
    v.joinable = c.info.joinable;
    if (c.info.open) {
        v.seats_free = c.info.open->free;
        v.seats_total = c.info.open->total;
    }
    for (const L::HeldSeat& seat : c.info.seats) {
        if (seat.free) v.free_seats.push_back(seat.name);
    }
    return v;
}
}  // namespace

BrowseView MapBrowse(const std::vector<L::ServerListing>& listings, const L::LobbyCheck& check) {
    BrowseView out;
    const L::ListView list = L::MakeList(listings);
    for (const L::ListRow& r : list.rows) out.lobbies.push_back(ToRow(r));
    for (const L::ListLine& l : list.lines) out.servers.push_back(ToLine(l));
    out.check = ToCheck(check);
    return out;
}
}  // namespace ap
