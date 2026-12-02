// Archipelia: WinHTTP WebSocket (winhttp_api.h loads winhttp.dll when first used; ws_target.h cracks the address).
#include "ws_conn.h"
#include "sha256.h"
#include <stdexcept>

#ifndef _WIN32
namespace ap { namespace net {
struct WsConn::Impl {};
bool ws_supported() { return false; }
WsConn::WsConn(const std::string&, const WsOptions&) { throw std::runtime_error("not available yet"); }
WsConn::~WsConn() {}
bool WsConn::poll(WsEvent&) { return false; }
bool WsConn::send(const std::string&) { return false; }
std::string WsConn::fingerprint() const { return ""; }
}}  // namespace ap::net
#else
#include "winhttp_api.h"
#include "ws_target.h"
#include <wincrypt.h>
#include "../ap_log.h"
#include <atomic>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

namespace ap { namespace net {
using Api = WinHttpApi;

struct WsConn::Impl {
    WsOptions opt;
    WsTarget t;
    std::mutex mu;
    std::deque<WsEvent> events;
    std::string fp;
    std::atomic<bool> stop{false}, open{false};
    // The worker thread and the WsConn share this Impl; whichever lets go last closes what is left (~Impl). The worker
    // blocks in synchronous WinHTTP calls on req (the upgrade request) and ws; abort() closes those two under hmu to end
    // the call at once, so the WsConn's destructor never waits for a silent server (WinHTTP's own timeouts are 30 s).
    std::mutex hmu;
    HINTERNET session = nullptr, conn = nullptr, req = nullptr, ws = nullptr;

    ~Impl() { for (HINTERNET h : {req, ws, conn, session}) if (h) api().close(h); }

    void push(WsEvent::Kind k, const std::string& text = "") { std::lock_guard<std::mutex> l(mu); events.push_back({k, text}); }

    // Keeps a handle the worker is about to block on where abort() finds it; false (and closed) once stopping.
    bool hold(HINTERNET& slot, HINTERNET h) {
        std::lock_guard<std::mutex> l(hmu);
        if (stop) { api().close(h); return false; }
        slot = h;
        return true;
    }
    void drop(HINTERNET& slot) {
        HINTERNET h;
        { std::lock_guard<std::mutex> l(hmu); h = slot; slot = nullptr; }
        if (h) api().close(h);
    }

    void abort() {
        std::lock_guard<std::mutex> l(hmu);
        stop = true;
        if (req) { api().close(req); req = nullptr; }   // fails a pending send or receive of the upgrade request
        if (ws) {                                        // the close frame, then the reader's receive fails
            api().ws_shutdown(ws, WINHTTP_WEB_SOCKET_SUCCESS_CLOSE_STATUS, nullptr, 0);
            api().close(ws);
            ws = nullptr;
        }
    }

    // Sends the upgrade request (kept in req). relaxed: accept any certificate, the caller checks the fingerprint.
    HINTERNET attempt(bool relaxed, std::string& why) {
        Api& a = api();
        HINTERNET r = a.request(conn, L"GET", t.path.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                t.secure ? WINHTTP_FLAG_SECURE : 0);
        if (!r) { why = "cannot open the request"; return nullptr; }
        if (!hold(req, r)) return nullptr;
        a.set_option(r, WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET, nullptr, 0);
        if (relaxed) {
            DWORD f = SECURITY_FLAG_IGNORE_UNKNOWN_CA | SECURITY_FLAG_IGNORE_CERT_CN_INVALID |
                      SECURITY_FLAG_IGNORE_CERT_DATE_INVALID | SECURITY_FLAG_IGNORE_CERT_WRONG_USAGE;
            a.set_option(r, WINHTTP_OPTION_SECURITY_FLAGS, &f, sizeof f);
        }
        if (a.send(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, nullptr, 0, 0, 0) && a.receive(r, nullptr)) return r;
        DWORD e = GetLastError();
        why = e == ERROR_WINHTTP_SECURE_FAILURE ? "secure"
            : e == ERROR_WINHTTP_CANNOT_CONNECT ? "the server refused the connection (is it running?)"
            : e == ERROR_WINHTTP_TIMEOUT ? "the server did not answer in time"
            : e == ERROR_WINHTTP_NAME_NOT_RESOLVED ? "the server's name could not be found"
            : "error " + std::to_string((unsigned long)e);
        drop(req);
        return nullptr;
    }

    std::string cert_fingerprint(HINTERNET r) {
        PCERT_CONTEXT cert = nullptr;
        DWORD size = sizeof cert;
        if (!api().query_option(r, WINHTTP_OPTION_SERVER_CERT_CONTEXT, &cert, &size) || !cert) return "";
        std::string der(reinterpret_cast<const char*>(cert->pbCertEncoded), cert->cbCertEncoded);
        CertFreeCertificateContext(cert);
        return sha256_hex(der);
    }

    bool handshake(std::string& why) {
        bool pinned = !opt.pin_sha256.empty();
        HINTERNET r = attempt(pinned, why);
        bool relaxed = pinned;
        if (!r && t.secure && !pinned && why == "secure" && opt.trust_on_first) { r = attempt(true, why); relaxed = true; }
        if (!r) { if (why == "secure") why = "the server's certificate was refused"; return false; }
        if (t.secure && relaxed) {
            std::string f = cert_fingerprint(r);
            bool good = pinned ? f == opt.pin_sha256 : (!f.empty() && opt.trust_on_first(f));
            if (!good) { drop(req); why = "tls-certificate-rejected"; return false; }
        }
        if (t.secure) { std::lock_guard<std::mutex> l(mu); fp = cert_fingerprint(r); }
        HINTERNET w = api().upgrade(r, 0);
        drop(req);
        if (!w) { why = "the server did not upgrade to a WebSocket"; return false; }
        return hold(ws, w);
    }

    void run() {
        Api& a = api();
        std::string why;
        ULONGLONG t0 = GetTickCount64();
        ap::log("socket: connecting to " + t.where);
        session = a.open(L"Triforce Archipelia", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (!session) why = "cannot start WinHTTP (error " + std::to_string((unsigned long)GetLastError()) + ")";
        else if (!(conn = a.connect(session, t.host.c_str(), t.port, 0)))
            why = "cannot open a connection (error " + std::to_string((unsigned long)GetLastError()) + ")";
        if (!conn || stop || !handshake(why)) {
            if (stop) return;
            if (why.empty()) why = "cannot connect";
            ap::log("socket: " + t.where + " failed after " + std::to_string(GetTickCount64() - t0) + " ms: " + why);
            push(WsEvent::Error, why);
            return;
        }
        open = true;
        ap::log("socket: " + t.where + " open (handshake ok, " + std::to_string(GetTickCount64() - t0) + " ms)");
        push(WsEvent::Open);
        HINTERNET sock;
        { std::lock_guard<std::mutex> l(hmu); sock = ws; }   // (abort() may have closed it already: the receive fails)
        std::string msg;
        std::vector<char> buf(65536);
        while (!stop && sock) {
            DWORD got = 0;
            WINHTTP_WEB_SOCKET_BUFFER_TYPE type;
            if (a.ws_receive(sock, buf.data(), (DWORD)buf.size(), &got, &type) != NO_ERROR) break;
            if (type == WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE) break;
            msg.append(buf.data(), got);
            if (type == WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE) { push(WsEvent::Text, msg); msg.clear(); }
            else if (type == WINHTTP_WEB_SOCKET_BINARY_MESSAGE_BUFFER_TYPE) msg.clear();
        }
        open = false;
        if (!stop) { ap::log("socket: " + t.where + " closed"); push(WsEvent::Closed); }
    }
};

bool ws_supported() { return true; }

WsConn::WsConn(const std::string& uri, const WsOptions& options) : impl_(std::make_shared<Impl>()) {
    impl_->t = crack_ws_uri(uri);
    impl_->opt = options;
    std::thread([s = impl_] { s->run(); }).detach();   // the worker keeps the Impl alive until its call returns
}

// Never waits: closing the session handle did not end a pending upgrade request, so joining the worker here held the
// caller (the Archipelago service thread) until WinHTTP's 30 s timeout, with every command posted to it unanswered.
WsConn::~WsConn() { impl_->abort(); }

bool WsConn::poll(WsEvent& out) {
    std::lock_guard<std::mutex> l(impl_->mu);
    if (impl_->events.empty()) return false;
    out = impl_->events.front();
    impl_->events.pop_front();
    return true;
}

bool WsConn::send(const std::string& text) {
    if (!impl_->open) return false;
    return api().ws_send(impl_->ws, WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE, (PVOID)text.data(), (DWORD)text.size()) == NO_ERROR;
}

std::string WsConn::fingerprint() const { std::lock_guard<std::mutex> l(impl_->mu); return impl_->fp; }
}}  // namespace ap::net
#endif
