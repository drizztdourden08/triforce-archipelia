// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbySession.cpp (our own code).
#include "lobby_session.h"

#include <algorithm>
#include <string>
#include <utility>

#include "lobby_session_internal.h"

// The connection half of the session: what happens when the transport opens and when it closes. A session that holds a token
// is opened again for as long as it runs, after the lobby started too (I-110: Archipelia closed and opened again): only a
// refusal, the player's own leave or Cancel ends it.

namespace Archipelia::Lobby {

using json = nlohmann::json;

namespace {

constexpr int kRateLimitWaitSec = 60;
constexpr int kMaxBackoffSec = 15;

} // namespace

using namespace Detail;

Step OnConnected(const LobbyState& in) {
    Step s{ in, {} };
    LobbyState& st = s.state;
    if (!st.active || st.phase == LobbyPhase::Failed || !st.plan) {
        return s;
    }
    st.nextSeq = 1;
    st.welcomed = false;
    st.stateSeen = false;
    st.uploadsStarted = false;
    st.uploadsDone = false;
    st.queue.clear();
    st.current.reset();
    st.readySeq = 0;
    st.readySent = false;
    st.readyRetried = false;
    st.ownReady = false;
    st.reconnecting = false;
    st.forgetToken = false;
    // lobby.info first for a new member, and for a resume whose Archipelago version is still open (plan->builds)
    if (st.preflight && (st.token.empty() || !st.plan->builds.empty())) {
        Emit(s, EncodeLobbyInfo(*st.plan, Seq(st)));
        st.phase = LobbyPhase::Info;
    } else {
        SendHello(s);
    }
    return s;
}

Step OnClosed(const LobbyState& in, int closeCode, bool opened) {
    struct CloseRule {
        int code;
        const char* problem;
        bool forget;
    };
    static const CloseRule kRules[] = {
        { 4400, "bad-message", false },      { 4401, "protocol-unsupported", false }, { 4403, "forbidden", true },
        { 4404, "lobby-not-found", true },   { 4409, "version-mismatch", false },     { 4410, "lobby-closed", true },
        { 4412, "resume-replaced", false },
    };
    Step s{ in, {} };
    LobbyState& st = s.state;
    if (!st.active || st.phase == LobbyPhase::Failed) {
        return s;
    }
    for (const CloseRule& rule : kRules) {
        if (rule.code == closeCode) {
            Problem p;
            p.code = rule.problem;
            p.message = "The lobby closed the connection (" + std::to_string(closeCode) + ").";
            Fail(s, std::move(p), rule.forget);
            return s;
        }
    }
    const bool limited = closeCode == 4429; // the rate-limited error may have been lost: wait a full window
    Problem p;
    if (limited) {
        p.code = "rate-limited";
        p.message = "Too many attempts. Wait a minute and try again.";
        p.retryAfter = kRateLimitWaitSec;
    }
    if (st.token.empty()) { // nothing to resume: the join is over
        if (!limited) {
            p.code = opened ? "closed-early" : "connection-failed";
            p.message = opened ? "The lobby closed the connection before the join finished."
                               : "Could not connect to the lobby server.";
        }
        Fail(s, std::move(p), false);
        return s;
    }
    st.reconnecting = true;
    st.welcomed = false;
    st.current.reset();
    const int backoff = std::min(kMaxBackoffSec, 1 << std::min(st.attempts, 4)); // 1, 2, 4, 8, then the cap
    st.attempts += 1;
    Order(s, Effect::Kind::ReconnectIn, limited ? kRateLimitWaitSec : backoff);
    return s;
}

} // namespace Archipelia::Lobby
