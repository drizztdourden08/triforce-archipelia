// Archipelia: one WebSocket connection (WinHTTP, Schannel, system CA store). No OS headers here. On non-Windows
// the class compiles to a stub whose constructor throws "not available yet" (ws_conn.cpp).
// The connect and the reads run on a worker thread; poll() hands the events to the caller's thread. The destructor
// never waits for that thread: it cancels its pending call and lets it finish on its own.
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

bool ws_supported();   // false where WinHTTP does not exist (everything but Windows)

class WsConn {
public:
    WsConn(const std::string& uri, const WsOptions& options);   // throws std::runtime_error: bad URI, no WinHTTP
    ~WsConn();
    WsConn(const WsConn&) = delete;
    WsConn& operator=(const WsConn&) = delete;

    bool poll(WsEvent& out);                                 // next event, false when none
    bool send(const std::string& text);                      // false when not open
    std::string fingerprint() const;                         // sha256 hex of the certificate seen ("" for ws://)

private:
    struct Impl;
    std::shared_ptr<Impl> impl_;                            // shared with the worker thread, which may outlive this
};

}  // namespace net
}  // namespace ap
