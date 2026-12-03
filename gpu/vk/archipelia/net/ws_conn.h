// Archipelia: one WebSocket connection, our own client: Winsock, Schannel TLS with the system CA store for wss://, and
// permessage-deflate (RFC 7692, miniz) when the server agrees. No OS headers here. On non-Windows the class compiles to a
// stub whose constructor throws "not available yet" (ws_conn.cpp).
// The connect, the reads and the writes run on a worker thread; poll() hands the events to the caller's thread and send()
// queues for it. The destructor never waits for that thread: it sets its abort event and lets it finish on its own.
#pragma once
#include <functional>
#include <memory>
#include <string>

namespace ap {
namespace net {

struct WsOptions {
    std::string pin_sha256;                                  // hex sha256 of the server certificate; empty: system CA store
    std::function<bool(const std::string&)> trust_on_first;  // called on the worker thread with the fingerprint when
                                                             // pin_sha256 is empty and the system store refused the cert
};

struct WsEvent {
    enum Kind { Open, Text, Closed, Error } kind = Open;
    std::string text;                                        // Text: the message; Error: the reason
};

bool ws_supported();   // false where the socket layer does not exist (everything but Windows)

class WsConn {
public:
    WsConn(const std::string& uri, const WsOptions& options);   // throws std::runtime_error: a bad URI
    ~WsConn();
    WsConn(const WsConn&) = delete;
    WsConn& operator=(const WsConn&) = delete;

    bool poll(WsEvent& out);                                 // next event, false when none
    bool send(const std::string& text);                      // queued for the worker; false when not open
    std::string fingerprint() const;                         // sha256 hex of the certificate seen ("" for ws://)

private:
    struct Impl;
    std::shared_ptr<Impl> impl_;                            // shared with the worker thread, which may outlive this
};

}  // namespace net
}  // namespace ap
