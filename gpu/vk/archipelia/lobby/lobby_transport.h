#pragma once

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyTransport.h (our own code), rebuilt on
// net/ws_conn.h (Winsock, Schannel, permessage-deflate) instead of websocketpp + asio + OpenSSL.
//
// TLS rules of the protocol: a bare address tries wss:// first and falls back to ws:// only when the TLS connection
// could not be made. A certificate that is not acceptable ends the attempt, with no fallback. Acceptable means:
// the system store accepts it, or its SHA-256 fingerprint equals the pinned one, or no fingerprint is pinned yet
// (trust on first use: Fingerprint() tells what to pin). ws_conn does the certificate checks.
//
// No thread of its own: ws_conn reads on a worker thread, Poll() hands its events to the caller's thread, where every
// callback of TransportEvents then runs.

#ifdef __cplusplus

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "lobby_address.h"

namespace Archipelia::Lobby {

struct TransportClose {
    int code = 0;               // WebSocket close code from the server, 0 when none (ws_conn does not report it)
    bool opened = false;        // the lobby handshake had completed
    std::string certRejected;   // non-empty: the TLS certificate was refused, this says why
};

struct TransportEvents {
    std::function<void()> onOpen;
    std::function<void(const std::string& text)> onText;
    std::function<void(const TransportClose& info)> onClosed;
};

class LobbyTransport {
  public:
    explicit LobbyTransport(TransportEvents events);
    ~LobbyTransport();
    LobbyTransport(const LobbyTransport&) = delete;
    LobbyTransport& operator=(const LobbyTransport&) = delete;

    // Starts a connection. A running one is closed first. pinnedFingerprint: lowercase hex SHA-256 of the certificate
    // trusted for this host, empty = trust on first use.
    void Connect(const std::string& address, const std::string& pinnedFingerprint);
    void Send(const std::string& text); // text frame, dropped when not open
    void Close();
    void Poll();                        // runs the callbacks of what happened since the last call

    std::string Fingerprint() const; // SHA-256 (hex) of the server certificate of the last TLS connection, else empty

  private:
    struct Impl;
    std::unique_ptr<Impl> mImpl;
};

} // namespace Archipelia::Lobby

#endif // __cplusplus
