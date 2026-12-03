// Archipelia: see tcp_socket.h.
#ifdef _WIN32
#include "tcp_socket.h"
#include <algorithm>

namespace ap {
namespace net {
namespace {
bool started() {
    static const bool ok = [] { WSADATA d; return WSAStartup(MAKEWORD(2, 2), &d) == 0; }();
    return ok;
}

std::string connect_error(int e) {
    if (e == WSAECONNREFUSED) return "the server refused the connection (is it running?)";
    if (e == WSAETIMEDOUT) return "the server did not answer in time";
    if (e == WSAEHOSTUNREACH || e == WSAENETUNREACH) return "the server cannot be reached";
    return "cannot connect (error " + std::to_string(e) + ")";
}
}  // namespace

TcpSocket::TcpSocket(HANDLE abort) : abort_(abort) {}

TcpSocket::~TcpSocket() {
    close();
    if (ev_ != WSA_INVALID_EVENT) WSACloseEvent(ev_);
}

void TcpSocket::close() {
    if (s_ == INVALID_SOCKET) return;
    closesocket(s_);
    s_ = INVALID_SOCKET;
}

bool TcpSocket::connect(const std::string& host, unsigned short port, std::string& why) {
    if (!started()) { why = "cannot start Windows sockets"; return false; }
    addrinfo hints = {};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    addrinfo* list = nullptr;
    if (getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &list) != 0 || !list) {
        why = "the server's name could not be found";
        return false;
    }
    bool ok = false;
    for (const addrinfo* a = list; a && !ok; a = a->ai_next) {
        if (WaitForSingleObject(abort_, 0) == WAIT_OBJECT_0) { why = "cancelled"; break; }
        ok = attempt(a, why);
    }
    freeaddrinfo(list);
    return ok;
}

// One address: a non-blocking connect, then FD_CONNECT (with its error) or the abort or kWaitMs.
bool TcpSocket::attempt(const addrinfo* a, std::string& why) {
    close();
    if (ev_ == WSA_INVALID_EVENT && (ev_ = WSACreateEvent()) == WSA_INVALID_EVENT) {
        why = "cannot create a socket event (error " + std::to_string(WSAGetLastError()) + ")";
        return false;
    }
    WSAResetEvent(ev_);
    s_ = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
    if (s_ == INVALID_SOCKET) { why = "cannot open a socket (error " + std::to_string(WSAGetLastError()) + ")"; return false; }
    if (WSAEventSelect(s_, ev_, FD_CONNECT | FD_READ | FD_WRITE | FD_CLOSE) != 0) {   // (the socket is non-blocking from here)
        why = "cannot watch the socket (error " + std::to_string(WSAGetLastError()) + ")";
        return false;
    }
    BOOL nodelay = TRUE;   // (small messages go out at once, as a WebSocket client's should)
    setsockopt(s_, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&nodelay), sizeof nodelay);
    if (::connect(s_, a->ai_addr, (int)a->ai_addrlen) == 0) return true;
    if (WSAGetLastError() != WSAEWOULDBLOCK) { why = connect_error(WSAGetLastError()); return false; }
    const ULONGLONG end = GetTickCount64() + kWaitMs;
    for (;;) {
        ULONGLONG now = GetTickCount64();
        HANDLE hs[2] = {abort_, ev_};
        DWORD w = now >= end ? WAIT_TIMEOUT : WaitForMultipleObjects(2, hs, FALSE, (DWORD)(end - now));
        if (w == WAIT_OBJECT_0) { why = "cancelled"; return false; }
        if (w != WAIT_OBJECT_0 + 1) { why = "the server did not answer in time"; return false; }
        WSANETWORKEVENTS ne = {};
        if (WSAEnumNetworkEvents(s_, ev_, &ne) != 0) { why = connect_error(WSAGetLastError()); return false; }
        if (!(ne.lNetworkEvents & FD_CONNECT)) continue;
        if (ne.iErrorCode[FD_CONNECT_BIT] != 0) { why = connect_error(ne.iErrorCode[FD_CONNECT_BIT]); return false; }
        return true;
    }
}

Io TcpSocket::read(std::string& out, std::string& why) {
    char buf[32768];
    int r = recv(s_, buf, (int)sizeof buf, 0);
    if (r > 0) { out.append(buf, (size_t)r); return Io::Data; }
    if (r == 0) return Io::Closed;
    int e = WSAGetLastError();
    if (e == WSAEWOULDBLOCK) return Io::Empty;   // (and recv has asked for the next FD_READ)
    why = e == WSAECONNRESET ? "the server reset the connection" : "the connection was lost (error " + std::to_string(e) + ")";
    return Io::Failed;
}

bool TcpSocket::write(const char* p, size_t n, std::string& why) {
    while (n > 0) {
        int r = send(s_, p, (int)std::min<size_t>(n, 1u << 20), 0);
        if (r > 0) { p += r; n -= (size_t)r; continue; }
        int e = WSAGetLastError();
        if (e != WSAEWOULDBLOCK) { why = "the connection was lost (error " + std::to_string(e) + ")"; return false; }
        Wake w = wait(nullptr, kWaitMs);   // (FD_WRITE: room again; any other news just tries once more)
        if (w == Wake::Abort) { why = "cancelled"; return false; }
        if (w == Wake::Timeout) { why = "the server stopped reading"; return false; }
    }
    return true;
}

// The socket's event is manual-reset: WSAEnumNetworkEvents clears it. What it reported is not kept: the caller reads until
// recv says WSAEWOULDBLOCK (which asks for the next FD_READ) before it waits again, so no arrival is missed.
TcpSocket::Wake TcpSocket::wait(HANDLE other, DWORD ms) {
    HANDLE hs[3] = {abort_, ev_, other};
    DWORD w = WaitForMultipleObjects(other ? 3 : 2, hs, FALSE, ms);
    if (w == WAIT_OBJECT_0 + 1) {
        WSANETWORKEVENTS ne = {};
        WSAEnumNetworkEvents(s_, ev_, &ne);
        return Wake::Socket;
    }
    if (w == WAIT_OBJECT_0 + 2) return Wake::Other;
    if (w == WAIT_TIMEOUT) return Wake::Timeout;
    return Wake::Abort;   // (WAIT_FAILED too: nothing left to wait on)
}

bool read_wait(ByteStream& from, TcpSocket& sock, std::string& out, std::string& why) {
    for (;;) {
        Io r = from.read(out, why);
        if (r == Io::Data) return true;
        if (r == Io::Closed) { why = "the server closed the connection"; return false; }
        if (r == Io::Failed) return false;
        TcpSocket::Wake w = sock.wait(nullptr, TcpSocket::kWaitMs);
        if (w == TcpSocket::Wake::Abort) { why = "cancelled"; return false; }
        if (w == TcpSocket::Wake::Timeout) { why = "the server did not answer in time"; return false; }
    }
}

}  // namespace net
}  // namespace ap
#endif
