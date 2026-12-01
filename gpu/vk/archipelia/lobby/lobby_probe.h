#pragma once

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyProbe.h (our own code).
// A probe asks a lobby server one question on a connection of its own and closes it: lobby.browse ("which lobbies
// does this server show?") or lobby.info ("what is this lobby like?"). It never joins anything, sends no hello and
// holds no token. LobbyBrowser (the list of lobbies) runs probes; the join itself is LobbyClient.
//
// The connection is the same LobbyTransport as the join (wss first, ws as the fallback, trust on first use). Result()
// polls the transport on the caller's thread and gives up after kTimeoutMs.

#ifdef __cplusplus

#include <chrono>
#include <memory>
#include <string>

#include "lobby_messages.h"
#include "lobby_session.h"
#include "lobby_transport.h"

namespace Archipelia::Lobby {

struct ProbeResult {
    enum class State { Running, Done, Failed };
    State state = State::Running;
    ProbeOutcome answer; // Done: Kind::Browse or Kind::Info
    // Failed: the protocol's error code and message, or one of this client's own: connection-failed, closed-early,
    // tls-certificate-rejected, bad-frame, probe-timeout, and browse-unsupported (a server older than 1.5.0, which
    // answers lobby.browse with bad-message).
    Problem failure;
};

class LobbyProbe {
  public:
    static constexpr int kTimeoutMs = 6000;

    // Starts at once. `address` is host[:port] (ws:// and wss:// accepted).
    static std::unique_ptr<LobbyProbe> Browse(const std::string& address);
    static std::unique_ptr<LobbyProbe> Info(const std::string& address, const LobbyRef& lobby);

    // Running until the server answered, the connection failed or kTimeoutMs passed.
    ProbeResult Result();

  private:
    LobbyProbe() = default;
    void Begin(const std::string& address, nlohmann::json question, bool browse);
    void Text(const std::string& text);
    void Closed(const TransportClose& info);
    void Fail(const std::string& code, const std::string& message, const std::string& field = std::string());
    void Finish(ProbeResult next);

    ProbeResult mResult;
    bool mBrowse = false;
    nlohmann::json mQuestion;
    std::chrono::steady_clock::time_point mStarted;
    std::unique_ptr<LobbyTransport> mTransport;
};

} // namespace Archipelia::Lobby

#endif // __cplusplus
