// Archipelia: the WebSocket connection's worker: TCP (net/tcp_socket), TLS for wss:// (net/tls_channel, net/tls_cert),
// the opening handshake (net/ws_handshake) and the open session (net/ws_session, permessage-deflate in net/ws_deflate).
// Messages to send wait in a queue the worker drains, so only the worker touches the socket and the TLS context.
#include "ws_conn.h"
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
#include "win_net.h"
#include "sha256.h"
#include "tcp_socket.h"
#include "tls_channel.h"
#include "ws_handshake.h"
#include "ws_session.h"
#include "ws_target.h"
#include "../ap_log.h"
#include <atomic>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>

namespace ap { namespace net {
namespace {
const ULONGLONG kPingAfterMs = 10000;   // nothing heard for this long: a ping
const ULONGLONG kDeadAfterMs = 25000;   // nothing heard for this long (a ping unanswered): the connection is taken as lost
const size_t kMaxHead = 16384;          // the server's handshake answer may not be longer
}  // namespace

struct WsConn::Impl {
    WsOptions opt;
    WsTarget t;
    std::mutex mu;
    std::deque<WsEvent> events;
    std::deque<std::string> outbox;     // sent by the worker (WsConn::send queues)
    std::string fp;
    std::atomic<bool> stop{false}, open{false};
    // The worker thread and the WsConn share this Impl; whichever lets go last closes the events. abort_ev (manual reset)
    // ends every wait of the worker at once (abort()), so the WsConn's destructor never waits for a silent server; the
    // worker then closes its socket itself. wake_ev tells it a message waits in outbox.
    HANDLE abort_ev = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    HANDLE wake_ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);

    ~Impl() {
        if (abort_ev) CloseHandle(abort_ev);
        if (wake_ev) CloseHandle(wake_ev);
    }

    void push(WsEvent::Kind k, const std::string& text = "") { std::lock_guard<std::mutex> l(mu); events.push_back({k, text}); }

    void abort() {
        stop = true;
        SetEvent(abort_ev);
    }

    // The certificate as WinHTTP's attempts decided it before: a pin must match; else the system store, else the caller's
    // trust-on-first-use answer. Failures name the certificate (the lobby takes those as no ws:// fallback).
    bool certificate_ok(TlsChannel& tls, std::string& why) {
        const TlsPeer peer = tls.peer();
        const std::string f = peer.der.empty() ? std::string() : sha256_hex(peer.der);
        if (!opt.pin_sha256.empty()) {
            if (f != opt.pin_sha256) { why = "tls-certificate-rejected"; return false; }
        } else if (!peer.trusted) {
            ap::log("socket: " + t.where + ": certificate: " + peer.why);
            if (!opt.trust_on_first) { why = "the server's certificate was refused"; return false; }
            if (f.empty() || !opt.trust_on_first(f)) { why = "tls-certificate-rejected"; return false; }
        }
        std::lock_guard<std::mutex> l(mu);
        fp = f;
        return true;
    }

    // The upgrade request and the server's answer; what follows the answer (the first frames) stays in `in`.
    bool upgrade(ByteStream& io, TcpSocket& sock, std::string& in, DeflateParams& deflate, std::string& why) {
        const std::string key = ws_new_key(), request = ws_request(t.host_header, t.path, key);
        if (!io.write(request.data(), request.size(), why)) return false;
        size_t end;
        while ((end = in.find("\r\n\r\n")) == std::string::npos) {
            if (in.size() > kMaxHead) { why = "the server's answer is too long"; return false; }
            if (!read_wait(io, sock, in, why)) return false;
        }
        const std::string head = in.substr(0, end + 4);
        in.erase(0, end + 4);
        return ws_check_answer(head, key, deflate, why);
    }

    bool flush_outbox(WsSession& ws, std::string& why) {
        std::deque<std::string> out;
        { std::lock_guard<std::mutex> l(mu); out.swap(outbox); }
        for (const std::string& m : out)
            if (!ws.send_text(m, why)) return false;
        return true;
    }

    // The open connection until it ends: sends first (a write's wait may take the socket's read signal), then every frame
    // that has arrived, then a wait on the socket, the outbox, the abort or the idle clock. "" when Cancel ended it.
    std::string serve(ByteStream& io, TcpSocket& sock, WsSession& ws, std::string& in) {
        std::string why;
        ULONGLONG heard = GetTickCount64();
        bool pinged = false;
        for (;;) {
            if (!flush_outbox(ws, why)) return why;
            WsSession::State s = ws.take(in, [this](std::string&& m) { push(WsEvent::Text, m); }, why);
            if (s != WsSession::State::Open) return why;
            const Io r = io.read(in, why);
            if (r == Io::Data) { heard = GetTickCount64(); pinged = false; continue; }
            if (r == Io::Closed) return "the server closed the connection";
            if (r == Io::Failed) return why;
            const ULONGLONG quiet = GetTickCount64() - heard;
            if (quiet >= kDeadAfterMs) return "the server stopped answering";
            if (quiet >= kPingAfterMs && !pinged) {
                if (!ws.ping(why)) return why;
                pinged = true;
            }
            const ULONGLONG due = pinged ? kDeadAfterMs : kPingAfterMs;   // (the idle clock's next moment)
            if (sock.wait(wake_ev, (DWORD)(due > quiet ? due - quiet : 1)) == TcpSocket::Wake::Abort) return "";
        }
    }

    void run() {
        std::string why, in;
        const ULONGLONG t0 = GetTickCount64();
        ap::log("socket: connecting to " + t.where);
        TcpSocket sock(abort_ev);
        std::unique_ptr<TlsChannel> tls;   // (declared after the socket it uses: destroyed before it)
        ByteStream* io = &sock;
        DeflateParams deflate;
        bool ok = sock.connect(t.host, t.port, why);
        if (ok && t.secure) {
            tls.reset(new TlsChannel(sock));
            io = tls.get();
            ok = tls->handshake(t.host, why) && certificate_ok(*tls, why);
        }
        ok = ok && upgrade(*io, sock, in, deflate, why);
        WsSession ws(*io, deflate);
        if (ok && !ws.ready()) { why = "cannot start permessage-deflate"; ok = false; }
        const std::string ms = std::to_string(GetTickCount64() - t0) + " ms";
        if (!ok) {
            if (stop) return;
            if (why.empty()) why = "cannot connect";
            ap::log("socket: " + t.where + " failed after " + ms + ": " + why);
            push(WsEvent::Error, why);
            return;
        }
        open = true;
        ap::log("socket: " + t.where + " open in " + ms + (deflate.on ? " (permessage-deflate on)" : " (permessage-deflate off: the server declined)"));
        push(WsEvent::Open);
        why = serve(*io, sock, ws, in);
        open = false;
        if (stop) {   // (Cancel: the close frame and TLS's close_notify, best effort; the socket closes with sock)
            ws.send_close(1000);
            if (tls) tls->shutdown();
            return;
        }
        ws.send_close(1000);
        ap::log("socket: " + t.where + " closed: " + why);
        push(WsEvent::Closed);
    }
};

bool ws_supported() { return true; }

WsConn::WsConn(const std::string& uri, const WsOptions& options) : impl_(std::make_shared<Impl>()) {
    impl_->t = crack_ws_uri(uri);
    impl_->opt = options;
    if (!impl_->abort_ev || !impl_->wake_ev) throw std::runtime_error("cannot create the socket's events");
    std::thread([s = impl_] { s->run(); }).detach();   // the worker keeps the Impl alive until its call returns
}

// Never waits: the abort event ends the worker's connect, read or wait at once, and the worker lets go of the Impl.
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
    { std::lock_guard<std::mutex> l(impl_->mu); impl_->outbox.push_back(text); }
    SetEvent(impl_->wake_ev);
    return true;
}

std::string WsConn::fingerprint() const { std::lock_guard<std::mutex> l(impl_->mu); return impl_->fp; }
}}  // namespace ap::net
#endif
