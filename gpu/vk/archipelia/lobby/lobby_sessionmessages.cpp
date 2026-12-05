// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbySessionMessages.cpp (our own code).
#include "lobby_session_internal.h"

#include <algorithm>
#include <memory>
#include <optional>
#include <utility>

#include "lobby_versions.h"

// Transitions for the connection and lobby messages. The upload messages are in lobby_sessionuploads.cpp.

namespace Archipelia::Lobby::Detail {

namespace {

// Why the plan cannot join a lobby whose engine is `engine`, or no value when it can: the world's version is a minimum
// (and a maximum only when the manifest declares one), the builds are the versions it was tested on.
std::optional<Problem> EngineProblem(const HelloData& plan, const std::string& engine) {
    std::string why;
    if (!plan.minimumAp.empty() && CompareVersions(engine, plan.minimumAp) < 0) {
        why = "needs Archipelago " + plan.minimumAp + " or newer";
    } else if (!plan.maximumAp.empty() && CompareVersions(engine, plan.maximumAp) > 0) {
        why = "needs Archipelago " + plan.maximumAp + " or older";
    } else if (PickBuild(plan.builds, engine) == plan.builds.end()) {
        why = "has no build for Archipelago " + engine;
    } else {
        return std::nullopt;
    }
    Problem p;
    p.code = "version-mismatch";
    p.lobbyAp = engine;
    p.field = "archipelago.version";
    p.message = "This lobby runs Archipelago " + engine + ". " + plan.client.name + " " + plan.client.version + " " + why +
                ". Switch the lobby to a version in that range and join again.";
    return p;
}

// The lobby failed to generate or host the multiworld. This is not the end of the session: the host can fix the cause
// and start again (the lobby goes back to locked, then generating), so the failure is only recorded in
// LobbyState::lastFailure, with the server's reason as the text (lobby.failed message), and the session stays in its
// phase, connected, to take a later lobby.started. `stage` is what failed (generate, host), kept in Problem::field.
// `reason` empty = the server gave none (a failed lobby.state or lobby.progress): a plain sentence, which never
// replaces a failure already recorded. The lobby.failed that follows such a state carries the reason and replaces it.
void RecordGenerationFailure(LobbyState& st, const std::string& stage, const std::string& reason) {
    if (reason.empty() && st.lastFailure) {
        return;
    }
    Problem p;
    p.code = "generation-failed";
    p.field = stage;
    p.message = reason.empty() ? std::string("The lobby failed to start the multiworld") +
                                     (stage.empty() ? std::string(".") : " (" + stage + ").")
                               : reason;
    st.lastFailure = std::move(p);
}

} // namespace

void OnInfoReply(Step& s, const InfoReply& m) {
    LobbyState& st = s.state;
    if (st.phase != LobbyPhase::Info) {
        return;
    }
    st.lobbyName = m.lobbyName;
    st.lobbyAp = m.engineAp;
    st.serverPhase = m.phase;
    st.limits = m.limits;
    const HelloData& plan = *st.plan;
    if (!plan.builds.empty()) {
        if (std::optional<Problem> problem = EngineProblem(plan, m.engineAp)) {
            Fail(s, std::move(*problem), false, false);
            return;
        }
        // declare the lobby's own version, with the client entry and world of the newest build not newer than it
        const auto build = PickBuild(plan.builds, m.engineAp);
        auto settled = std::make_shared<HelloData>(plan);
        settled->archipelagoVersion = m.engineAp;
        settled->client = build->second.client;
        settled->worlds = build->second.worlds;
        settled->builds.clear();
        st.plan = std::move(settled);
    } else if (m.engineAp != plan.archipelagoVersion) {
        Problem p;
        p.code = "version-mismatch";
        p.lobbyAp = m.engineAp;
        p.field = "archipelago.version";
        p.message = "This lobby runs Archipelago " + m.engineAp + ". " + plan.client.name + " " + plan.client.version +
                    " is joined on Archipelago " + plan.archipelagoVersion + ". Switch to Archipelago " + plan.archipelagoVersion +
                    " and join again.";
        Fail(s, std::move(p), false, false);
        return;
    }
    SendHello(s);
}

void OnWelcome(Step& s, const Welcome& m) {
    LobbyState& st = s.state;
    if (st.phase != LobbyPhase::Hello) {
        return;
    }
    LogWelcome(m);
    st.welcomed = true;
    st.token = m.token;
    st.forgetToken = false;
    st.memberId = m.memberId;
    st.resumed = m.resumed;
    st.admission = m.admission;
    st.trust = m.trust;
    st.serverPhase = m.phase;
    st.lobbyName = m.lobbyName;
    st.lobbyAp = m.engineAp;
    st.limits = m.limits;
    st.attempts = 0;
    st.reconnecting = false;
    st.problem.reset();
    if (m.admission == Admission::Refused || m.admission == Admission::Removed) {
        Problem p;
        p.code = ToString(m.admission);
        p.message = "The host did not accept this player.";
        Fail(s, std::move(p), true, false);
        return;
    }
    QueueUploads(st, m.need); // started by the first lobby.state, as RotP does
    Settle(st);
}

void OnError(Step& s, const ErrorMsg& m) {
    LobbyState& st = s.state;
    LogError(m);
    if (m.fatal) {
        const bool tokenDead = m.code == "resume-invalid" || m.code == "refused" || m.code == "lobby-closed" ||
                               m.code == "lobby-not-found";
        if (m.code == "refused") {
            st.admission = Admission::Refused;
        }
        Fail(s, ProblemOf(m), tokenDead, false);
        return;
    }
    if (HandleUploadError(s, m)) {
        return;
    }
    if (m.re && st.readySeq != 0 && *m.re == st.readySeq && !st.readyRetried) {
        st.readyRetried = true;
        st.readySeq = Seq(st);
        Emit(s, EncodeReady(true, st.readySeq));
        return;
    }
    st.problem = ProblemOf(m);
}

void OnAdmission(Step& s, const AdmissionMsg& m) {
    LobbyState& st = s.state;
    st.admission = m.state;
    if (m.state == Admission::Refused || m.state == Admission::Removed) {
        Problem p;
        p.code = ToString(m.state);
        p.message = m.reason.empty() ? "The host did not accept this player." : m.reason;
        Fail(s, std::move(p), true, false);
        return;
    }
    MaybeReady(s);
    Settle(st);
}

void OnLobbyState(Step& s, const LobbyStateMsg& m) {
    LobbyState& st = s.state;
    if (!st.welcomed) {
        return;
    }
    st.stateSeen = true;
    st.serverPhase = m.phase;
    st.othersApproved = m.othersApproved;
    st.othersPending = m.othersPending;
    const auto own = std::find_if(m.members.begin(), m.members.end(),
                                  [&](const StateMember& member) { return member.id == st.memberId; });
    if (own != m.members.end()) {
        st.ownReady = own->ready;
        st.admission = own->admission;
        st.slots.clear();
        for (const StateSlot& slot : own->slots) {
            st.slots.push_back({ slot.name, slot.game, slot.status, slot.reason });
        }
        if (own->admission == Admission::Refused || own->admission == Admission::Removed) {
            Problem p;
            p.code = ToString(own->admission);
            p.message = "The host did not accept this player.";
            Fail(s, std::move(p), true, false);
            return;
        }
    }
    if (m.phase == ServerPhase::Closed) {
        Problem p;
        p.code = "lobby-closed";
        p.message = "This lobby has ended.";
        Fail(s, std::move(p), true, false);
        return;
    }
    if (m.phase == ServerPhase::Failed) {
        // The server sends this state just before lobby.failed, which carries the reason and replaces the plain
        // sentence recorded here. After a resume no lobby.failed follows and the sentence stays.
        RecordGenerationFailure(st, std::string(), std::string());
    }
    if (!st.uploadsStarted) {
        StartUploads(s);
    }
    MaybeReady(s);
    Settle(st);
}

void OnProgress(Step& s, const ProgressMsg& m) {
    LobbyState& st = s.state;
    st.serverPhase = m.phase;
    st.progressStep = m.step;
    st.progress = m.fraction;
    st.generationFailure.clear();
    if (m.phase == ServerPhase::Failed) {
        RecordGenerationFailure(st, m.step, std::string());
    } else {
        st.lastFailure.reset(); // the host started again: a new attempt
    }
}

void OnStarted(Step& s, const StartedMsg& m) {
    LobbyState& st = s.state;
    if (!st.active || st.phase == LobbyPhase::Failed) {
        return;
    }
    StartedRoom room;
    room.address = m.address;
    room.localAddress = m.localAddress;
    room.tls = m.tls;
    room.password = m.password;
    room.seed = m.seed;
    room.roomUrl = m.roomUrl;
    room.slotName = st.plan->slots.empty() ? std::string() : st.plan->slots.front().name;
    for (const StartedSlot& slot : m.slots) { // our slot, when the lobby renamed or reordered them
        const bool ours = std::any_of(st.plan->slots.begin(), st.plan->slots.end(),
                                      [&](const SlotEntry& mine) { return mine.name == slot.name; });
        if (ours) {
            room.slotName = slot.name;
            room.files = slot.files;
            break;
        }
    }
    st.room = std::move(room);
    st.serverPhase = ServerPhase::Hosting;
    st.roomHosting = true;
    st.roomStopped = false;
    st.generationFailure.clear();
    st.lastFailure.reset();
    st.reconnecting = false;
    st.current.reset();
    st.phase = LobbyPhase::Started;
    Order(s, Effect::Kind::RoomReady);
}

void OnLobbyFailed(Step& s, const FailedMsg& m) {
    s.state.serverPhase = ServerPhase::Failed;
    s.state.generationFailure = m.message.empty() ? m.stage : m.message;
    RecordGenerationFailure(s.state, m.stage, s.state.generationFailure);
}

void OnRoomStatus(Step& s, const RoomStatusMsg& m) {
    LobbyState& st = s.state;
    const bool wasStopped = st.roomStopped;
    st.roomHosting = m.hosting;
    st.roomStopped = !m.hosting; // a stopped room keeps the seat: on resume the lobby sends room.status, then lobby.started (D-205), which joins it
    if (!st.room || !m.hosting) {
        return;
    }
    const bool moved = !m.address.empty() && m.address != st.room->address;
    if (moved) {
        st.room->address = m.address;
        st.room->localAddress.clear(); // the old loopback port no longer applies
    }
    if (moved && !wasStopped) { // a running room that moved: joined at its new address (a resumed one joins on its lobby.started)
        Order(s, Effect::Kind::RoomReady);
    }
}

} // namespace Archipelia::Lobby::Detail
