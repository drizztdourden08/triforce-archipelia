// Archipelia: wswrap::WS for apclientpp (the interface its header expects from "wswrap.hpp"), on top of net/ws_conn.
// Written against the apclientpp public header (MIT, black-sliver, commit 7f33a3849887983378258c2fe8fc3887f687c430).
#ifndef _WSWRAP_HPP
#define _WSWRAP_HPP

#define WSWRAP_VERSION 10200
#define WSWRAP_SEND_EXCEPTIONS

#ifdef _WIN32
// apclient.hpp calls GetTickCount64 and expects wswrap.hpp to bring in <windows.h>, as the original (asio) one does.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#include <chrono>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include "ws_conn.h"

namespace wswrap {

class WS {
public:
    WS(const std::string& uri, std::function<void()> onopen, std::function<void()> onclose,
       std::function<void(const std::string&)> onmessage, std::function<void(const std::string&)> onerror,
       const std::string& cert_store = "")
        : onopen_(std::move(onopen)), onclose_(std::move(onclose)), onmessage_(std::move(onmessage)),
          onerror_(std::move(onerror)) {
        // A connection that cannot start (bad address, no WinHTTP) is reported through onerror on the next poll, as the
        // original wswrap reports its failures: apclientpp swallows a throw from here (it only printf's it), so the
        // caller's socket error handler never ran and the page stayed on "Connecting".
        try { conn_.reset(new ap::net::WsConn(uri, options(cert_store))); }
        catch (const std::exception& ex) { start_error_ = ex.what(); }
    }

    void send(const std::string& data) {
        if (!conn_ || !open_ || !conn_->send(data)) throw std::runtime_error("websocket is not open");
    }

    // runs the queued callbacks on the caller
    void poll() {
        if (!start_error_.empty()) {
            std::string why;
            why.swap(start_error_);
            if (onerror_) onerror_(why);
            return;
        }
        ap::net::WsEvent e;
        while (conn_ && conn_->poll(e)) {
            switch (e.kind) {
            case ap::net::WsEvent::Open: open_ = true; last_open_ = std::chrono::steady_clock::now(); if (onopen_) onopen_(); break;
            case ap::net::WsEvent::Text: if (onmessage_) onmessage_(e.text); break;
            case ap::net::WsEvent::Closed: open_ = false; if (onclose_) onclose_(); break;
            case ap::net::WsEvent::Error: open_ = false; if (onerror_) onerror_(e.text); break;
            }
        }
    }

    // how long the connection has been open: apclientpp resets its reconnect back-off after it was ok for this long
    unsigned long get_ok_connect_interval() const {
        if (!open_) return 0;
        return (unsigned long)std::chrono::duration_cast<std::chrono::milliseconds>(
                   std::chrono::steady_clock::now() - last_open_).count();
    }

private:
    // cert_store: "" the system store; a 64 hex character string is taken as a certificate pin (sha256)
    static ap::net::WsOptions options(const std::string& cert_store) {
        ap::net::WsOptions o;
        if (cert_store.size() == 64) o.pin_sha256 = cert_store;
        return o;
    }

    std::function<void()> onopen_, onclose_;
    std::function<void(const std::string&)> onmessage_, onerror_;
    std::unique_ptr<ap::net::WsConn> conn_;
    std::string start_error_;   // the constructor's failure, delivered once by poll()
    bool open_ = false;
    std::chrono::steady_clock::time_point last_open_;
};

}  // namespace wswrap
#endif
