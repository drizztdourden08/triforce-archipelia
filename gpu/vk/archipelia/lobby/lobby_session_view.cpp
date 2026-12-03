// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbySession.cpp (our own code).
#include "lobby_session.h"

#include <string>

// Names and views of the session state: what a screen may read of it.

namespace Archipelia::Lobby {

const char* ToString(LobbyPhase value) {
    switch (value) {
        case LobbyPhase::Idle:
            return "Idle";
        case LobbyPhase::Info:
            return "Info";
        case LobbyPhase::Hello:
            return "Hello";
        case LobbyPhase::Uploading:
            return "Uploading";
        case LobbyPhase::Pending:
            return "Pending";
        case LobbyPhase::Ready:
            return "Ready";
        case LobbyPhase::Started:
            return "Started";
        case LobbyPhase::Failed:
            return "Failed";
    }
    return "Idle";
}

std::string SlotWaitNote(const std::vector<OwnSlot>& slots) {
    std::string note;
    for (const OwnSlot& slot : slots) {
        switch (slot.status) {
            case SlotStatus::WaitingConsent:
                return "waiting for the host to allow this world";
            case SlotStatus::Checking:
                note = "the host is checking the world";
                break;
            case SlotStatus::Refused:
                if (note.empty()) {
                    note = slot.reason.empty() ? "the host refused this slot" : "the host refused this slot: " + slot.reason;
                }
                break;
            case SlotStatus::Uploading:
            case SlotStatus::Ok:
                break;
        }
    }
    return note;
}

LobbyView ViewOf(const LobbyState& st) {
    LobbyView v;
    v.phase = st.phase;
    v.admission = st.admission;
    v.trust = st.trust;
    v.serverPhase = st.serverPhase;
    v.lobbyName = st.lobbyName;
    v.lobbyAp = st.lobbyAp;
    v.memberId = st.memberId;
    v.hasToken = !st.token.empty();
    v.reconnecting = st.reconnecting;
    v.uploadsTotal = st.uploadsTotal;
    v.uploadsFinished = st.uploadsFinished;
    v.slots = st.slots;
    v.slotWait = st.admission == Admission::Approved ? SlotWaitNote(st.slots) : std::string();
    v.othersApproved = st.othersApproved;
    v.othersPending = st.othersPending;
    v.progressStep = st.progressStep;
    v.progress = st.progress;
    v.generationFailure = st.generationFailure;
    v.roomAddress = st.room ? st.room->address : std::string();
    v.roomHosting = st.roomHosting, v.roomStopped = st.roomStopped;
    v.problem = st.problem;
    v.failure = st.failure;
    v.lastFailure = st.lastFailure;
    return v;
}

} // namespace Archipelia::Lobby
