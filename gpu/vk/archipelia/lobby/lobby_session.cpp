// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbySession.cpp (our own code).
#include "lobby_session.h"

#include <algorithm>
#include <type_traits>
#include <utility>

#include "lobby_session_internal.h"

// Phase transitions (the phase after the message, when it is not the one before):
//   OnConnected   Idle/any -> Info (fresh join with preflight) or Hello (resume, or no preflight)
//   lobby.info.reply   Info -> Hello (engine.ap is in the world range: it is declared, with the newest tested build not newer than it) or Failed version-mismatch
//   welcome       Hello -> Uploading (files in `need`) | Pending (nothing to send, not approved) | Ready (approved)
//                 Ready needs every own slot `ok` (lobby.state members.slots): while one is `waiting-consent` or
//                 `checking` (or still `uploading`, or `refused`) the phase stays Pending.
//   lobby.state   first one after welcome starts the uploads; Uploading -> Pending/Ready when the last file is done;
//                 Pending <-> Ready as the own slots change (checking -> ok makes it Ready);
//                 sends `ready` once (approved, uploads done, lobby open, own entry not ready); phase closed -> Failed
//   upload.ready  stream the chunks (effect); upload.done ok -> next file; not ok -> Failed upload-failed
//   admission     approved: Pending -> Ready (if uploads done and every own slot ok); refused or removed -> Failed
//   error         fatal -> Failed; non-fatal -> kept as the last problem (upload errors on the file in flight: one
//                 retry for a hash mismatch, else Failed upload-failed)
//   lobby.started any -> Started (effect RoomReady);   room.status with a new address -> RoomReady again
//   lobby.failed  no phase change: records LobbyState::lastFailure (code generation-failed, the server's reason as the
//                 text). A failed generation is not terminal, the host can start again, and the later lobby.started
//                 still takes the session to Started.
//   lobby.state   phase failed: records lastFailure with a plain sentence unless one is there; the lobby.failed that
//                 follows it replaces the text with the reason
//   lobby.progress phase failed: same as lobby.state; any other progress clears lastFailure (a new attempt)
//   slots.ok: bookkeeping only (it starts the new uploads)
//   OnClosed      Failed (closed early, rate limited, forbidden, ...) or a reconnect that resumes with the token

namespace Archipelia::Lobby {

using json = nlohmann::json;

namespace Detail {

bool IsTerminal(LobbyPhase phase) {
    return phase == LobbyPhase::Failed || phase == LobbyPhase::Started;
}

void Emit(Step& s, json frame) {
    Effect e;
    e.kind = Effect::Kind::Send;
    e.frame = std::move(frame);
    s.effects.push_back(std::move(e));
}

void Order(Step& s, Effect::Kind kind, int delaySec) {
    Effect e;
    e.kind = kind;
    e.delaySec = delaySec;
    s.effects.push_back(std::move(e));
}

int Seq(LobbyState& st) {
    return st.nextSeq++;
}

Problem ProblemOf(const ErrorMsg& m) {
    Problem p;
    p.code = m.code;
    p.message = m.message;
    p.field = m.field;
    p.slot = m.slot;
    p.lobbyAp = m.lobbyAp;
    p.retryAfter = m.retryAfter;
    return p;
}

// Ends the session and closes the socket; never sends `leave` (only the player's own Leave does). forget = the server said
// the stored token is useless from now on.
void Fail(Step& s, Problem problem, bool forget) {
    LobbyState& st = s.state;
    st.failure = std::move(problem);
    st.phase = LobbyPhase::Failed;
    st.reconnecting = false;
    st.current.reset();
    st.queue.clear();
    if (forget) {
        st.token.clear();
        st.forgetToken = true;
    }
    Order(s, Effect::Kind::Close);
}

// Phase follows from the facts: what is left to upload, then the admission, then the own slots.
void Settle(LobbyState& st) {
    if (IsTerminal(st.phase) || st.phase == LobbyPhase::Idle || !st.welcomed) {
        return;
    }
    if (!st.uploadsDone) {
        st.phase = LobbyPhase::Uploading;
    } else if (st.admission != Admission::Approved) {
        st.phase = LobbyPhase::Pending;
    } else if (st.slots.empty() || !std::all_of(st.slots.begin(), st.slots.end(),
                                                [](const OwnSlot& slot) { return slot.status == SlotStatus::Ok; })) {
        // approved, but no lobby.state yet or the host has not accepted every slot (SlotWaitNote says why)
        st.phase = LobbyPhase::Pending;
    } else {
        st.phase = LobbyPhase::Ready;
    }
}

void SendHello(Step& s) {
    LobbyState& st = s.state;
    LogHello(*st.plan);
    Emit(s, EncodeHello(*st.plan, st.token, Seq(st)));
    st.phase = LobbyPhase::Hello;
}

// `ready` is advisory: sent once per connection, when there is nothing left to wait for on our side.
void MaybeReady(Step& s) {
    LobbyState& st = s.state;
    if (!st.welcomed || !st.stateSeen || !st.uploadsDone || st.admission != Admission::Approved || st.readySent ||
        st.ownReady || st.serverPhase != ServerPhase::Open || IsTerminal(st.phase)) {
        return;
    }
    st.readySeq = Seq(st);
    st.readySent = true;
    Emit(s, EncodeReady(true, st.readySeq));
}

} // namespace Detail

using namespace Detail;

LobbyState NewSession(std::shared_ptr<const HelloData> plan, bool preflight) {
    LobbyState st;
    st.plan = std::move(plan);
    st.preflight = preflight;
    st.active = true;
    return st;
}

Step Abort(const LobbyState& in, Problem problem) {
    Step s{ in, {} };
    if (s.state.active && !IsTerminal(s.state.phase)) {
        Fail(s, std::move(problem), false);
    }
    return s;
}

Step OnBadFrame(const LobbyState& in, const std::string& field) {
    Step s{ in, {} };
    Problem p;
    p.code = "bad-frame";
    p.field = field;
    p.message = "The lobby sent a message this client could not read (" + field + ").";
    s.state.problem = std::move(p);
    return s;
}

Step Detach(const LobbyState& in) {
    Step s{ in, {} };
    LobbyState& st = s.state;
    st.phase = LobbyPhase::Idle;
    st.active = false;
    st.welcomed = false;
    st.reconnecting = false;
    st.current.reset();
    st.queue.clear();
    st.room.reset();
    Order(s, Effect::Kind::Close);
    return s;
}

Step Leave(const LobbyState& in) {
    Step s{ in, {} };
    LobbyState& st = s.state;
    if (st.welcomed || !st.token.empty()) {
        Emit(s, EncodeLeave());
    }
    st.token.clear();
    st.forgetToken = true;
    st.phase = LobbyPhase::Idle;
    st.active = false;
    st.welcomed = false;
    st.reconnecting = false;
    st.current.reset();
    st.queue.clear();
    st.room.reset();
    Order(s, Effect::Kind::Close);
    return s;
}

Step Reduce(const LobbyState& in, const ServerMessage& message) {
    Step s{ in, {} };
    if (!s.state.active || s.state.phase == LobbyPhase::Failed) {
        return s; // a late frame of a session that was left or has ended
    }
    std::visit([&s](const auto& m) {
        using T = std::decay_t<decltype(m)>;
        if constexpr (std::is_same_v<T, InfoReply>) OnInfoReply(s, m);
        else if constexpr (std::is_same_v<T, Welcome>) OnWelcome(s, m);
        else if constexpr (std::is_same_v<T, ErrorMsg>) OnError(s, m);
        else if constexpr (std::is_same_v<T, AdmissionMsg>) OnAdmission(s, m);
        else if constexpr (std::is_same_v<T, LobbyStateMsg>) OnLobbyState(s, m);
        else if constexpr (std::is_same_v<T, ProgressMsg>) OnProgress(s, m);
        else if constexpr (std::is_same_v<T, StartedMsg>) OnStarted(s, m);
        else if constexpr (std::is_same_v<T, FailedMsg>) OnLobbyFailed(s, m);
        else if constexpr (std::is_same_v<T, RoomStatusMsg>) OnRoomStatus(s, m);
        else if constexpr (std::is_same_v<T, SlotsOkMsg>) OnSlotsOk(s, m);
        else if constexpr (std::is_same_v<T, UploadReadyMsg>) OnUploadReady(s, m);
        else if constexpr (std::is_same_v<T, UploadDoneMsg>) OnUploadDone(s, m);
    }, message);
    return s;
}

} // namespace Archipelia::Lobby
