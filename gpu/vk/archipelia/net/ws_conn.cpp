// Archipelia: WinHTTP WebSocket. winhttp.dll is loaded when first used, as vk_mods.cpp does. The only file with
// Windows code in net/.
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
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#include <wincrypt.h>
#include <atomic>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

namespace ap { namespace net {
namespace {
struct Api {
    decltype(&WinHttpOpen) open = nullptr;
    decltype(&WinHttpConnect) connect = nullptr;
    decltype(&WinHttpOpenRequest) request = nullptr;
    decltype(&WinHttpSendRequest) send = nullptr;
    decltype(&WinHttpReceiveResponse) receive = nullptr;
    decltype(&WinHttpCloseHandle) close = nullptr;
    decltype(&WinHttpCrackUrl) crack = nullptr;
    decltype(&WinHttpSetOption) set_option = nullptr;
    decltype(&WinHttpQueryOption) query_option = nullptr;
    decltype(&WinHttpWebSocketCompleteUpgrade) upgrade = nullptr;
    decltype(&WinHttpWebSocketSend) ws_send = nullptr;
    decltype(&WinHttpWebSocketReceive) ws_receive = nullptr;
    decltype(&WinHttpWebSocketClose) ws_close = nullptr;
    bool ok = false;
    Api() {
        HMODULE m = LoadLibraryA("winhttp.dll");
        if (!m) return;
        bool all = true;
#define GET(f, n) f = reinterpret_cast<decltype(f)>(GetProcAddress(m, n)); all = all && f
        GET(open, "WinHttpOpen"); GET(connect, "WinHttpConnect"); GET(request, "WinHttpOpenRequest");
        GET(send, "WinHttpSendRequest"); GET(receive, "WinHttpReceiveResponse"); GET(close, "WinHttpCloseHandle");
        GET(crack, "WinHttpCrackUrl"); GET(set_option, "WinHttpSetOption"); GET(query_option, "WinHttpQueryOption");
        GET(upgrade, "WinHttpWebSocketCompleteUpgrade"); GET(ws_send, "WinHttpWebSocketSend");
        GET(ws_receive, "WinHttpWebSocketReceive"); GET(ws_close, "WinHttpWebSocketClose");
#undef GET
        ok = all;
    }
};
Api& api() { static Api a; return a; }

std::wstring widen(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}
}  // namespace

struct WsConn::Impl {
    WsOptions opt;
    std::wstring host, path;
    INTERNET_PORT port = 0;
    bool secure = false;
    std::mutex mu;
    std::deque<WsEvent> events;
    std::string fp;
    std::atomic<bool> stop{false}, open{false};
    HINTERNET session = nullptr, conn = nullptr, ws = nullptr;
    std::thread worker;

    void push(WsEvent::Kind k, const std::string& t = "") { std::lock_guard<std::mutex> l(mu); events.push_back({k, t}); }

    // Sends the upgrade request. relaxed: accept any certificate, the caller checks the fingerprint.
    HINTERNET attempt(bool relaxed, std::string& why) {
        Api& a = api();
        HINTERNET r = a.request(conn, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                secure ? WINHTTP_FLAG_SECURE : 0);
        if (!r) { why = "cannot open the request"; return nullptr; }
        a.set_option(r, WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET, nullptr, 0);
        if (relaxed) {
            DWORD f = SECURITY_FLAG_IGNORE_UNKNOWN_CA | SECURITY_FLAG_IGNORE_CERT_CN_INVALID |
                      SECURITY_FLAG_IGNORE_CERT_DATE_INVALID | SECURITY_FLAG_IGNORE_CERT_WRONG_USAGE;
            a.set_option(r, WINHTTP_OPTION_SECURITY_FLAGS, &f, sizeof f);
        }
        if (a.send(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, nullptr, 0, 0, 0) && a.receive(r, nullptr)) return r;
        DWORD e = GetLastError();
        why = e == ERROR_WINHTTP_SECURE_FAILURE ? "secure" : "error " + std::to_string((unsigned long)e);
        a.close(r);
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
        if (!r && secure && !pinned && why == "secure" && opt.trust_on_first) { r = attempt(true, why); relaxed = true; }
        if (!r) { if (why == "secure") why = "the server's certificate was refused"; return false; }
        if (secure && relaxed) {
            std::string f = cert_fingerprint(r);
            bool good = pinned ? f == opt.pin_sha256 : (!f.empty() && opt.trust_on_first(f));
            if (!good) { api().close(r); why = "tls-certificate-rejected"; return false; }
        }
        if (secure) { std::lock_guard<std::mutex> l(mu); fp = cert_fingerprint(r); }
        ws = api().upgrade(r, 0);
        api().close(r);
        if (!ws) { why = "the server did not upgrade to a WebSocket"; return false; }
        return true;
    }

    void run() {
        Api& a = api();
        std::string why;
        session = a.open(L"Triforce Archipelia", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
        if (session) conn = a.connect(session, host.c_str(), port, 0);
        if (!conn || stop || !handshake(why)) { if (!stop) push(WsEvent::Error, why.empty() ? "cannot connect" : why); return; }
        open = true;
        push(WsEvent::Open);
        std::string msg;
        std::vector<char> buf(65536);
        while (!stop) {
            DWORD got = 0;
            WINHTTP_WEB_SOCKET_BUFFER_TYPE type;
            if (a.ws_receive(ws, buf.data(), (DWORD)buf.size(), &got, &type) != NO_ERROR) break;
            if (type == WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE) break;
            msg.append(buf.data(), got);
            if (type == WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE) { push(WsEvent::Text, msg); msg.clear(); }
            else if (type == WINHTTP_WEB_SOCKET_BINARY_MESSAGE_BUFFER_TYPE) msg.clear();
        }
        open = false;
        if (!stop) push(WsEvent::Closed);
    }
};

bool ws_supported() { return true; }

WsConn::WsConn(const std::string& uri, const WsOptions& options) : impl_(new Impl) {
    Api& a = api();
    if (!a.ok) throw std::runtime_error("Windows' internet library (winhttp.dll) could not be loaded");
    std::string u = uri;
    if (u.find("://") == std::string::npos) u = "ws://" + u;
    std::wstring w = widen(u);
    URL_COMPONENTS c = {};
    c.dwStructSize = sizeof c;
    c.dwSchemeLength = c.dwHostNameLength = c.dwUrlPathLength = c.dwExtraInfoLength = (DWORD)-1;
    if (!a.crack(w.c_str(), (DWORD)w.size(), 0, &c) || !c.lpszHostName) throw std::runtime_error("bad address: " + uri);
    impl_->secure = c.nScheme == INTERNET_SCHEME_HTTPS || w.compare(0, 4, L"wss:") == 0;
    impl_->host.assign(c.lpszHostName, c.dwHostNameLength);
    impl_->path.assign(c.lpszUrlPath ? std::wstring(c.lpszUrlPath, c.dwUrlPathLength) : L"/");
    if (c.lpszExtraInfo) impl_->path.append(c.lpszExtraInfo, c.dwExtraInfoLength);
    if (impl_->path.empty()) impl_->path = L"/";
    impl_->port = c.nPort ? c.nPort : (impl_->secure ? 443 : 80);
    impl_->opt = options;
    impl_->worker = std::thread([this] { impl_->run(); });
}

WsConn::~WsConn() {
    impl_->stop = true;
    Api& a = api();
    if (impl_->ws) a.ws_close(impl_->ws, WINHTTP_WEB_SOCKET_SUCCESS_CLOSE_STATUS, nullptr, 0);   // wakes the reader
    if (impl_->session) a.close(impl_->session);                                               // aborts a pending connect
    if (impl_->worker.joinable()) impl_->worker.join();
    if (impl_->ws) a.close(impl_->ws);
    if (impl_->conn) a.close(impl_->conn);
}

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
