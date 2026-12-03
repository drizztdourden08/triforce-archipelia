// Archipelia: the WebSocket's TCP connection (Winsock). The socket is non-blocking under WSAEventSelect and every wait
// also watches the connection's abort event, so a Cancel ends a connect, a read or a write at once; the worker that owns
// the socket then closes it. Windows only.
#pragma once
#include "byte_stream.h"
#include "win_net.h"
#include <string>

namespace ap {
namespace net {

class TcpSocket : public ByteStream {
public:
    static constexpr DWORD kWaitMs = 15000;   // a connect, a handshake read or a stalled write gives up after this

    explicit TcpSocket(HANDLE abort);         // abort: a manual-reset event the owner sets to end every wait
    ~TcpSocket() override;
    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    bool connect(const std::string& host, unsigned short port, std::string& why);   // each address the name has, in turn
    Io read(std::string& out, std::string& why) override;
    bool write(const char* p, size_t n, std::string& why) override;

    enum class Wake { Socket, Other, Abort, Timeout };
    Wake wait(HANDLE other, DWORD ms);        // the socket has news, other (may be null) was set, abort, or ms passed

private:
    bool attempt(const addrinfo* a, std::string& why);
    void close();

    HANDLE abort_;
    WSAEVENT ev_ = WSA_INVALID_EVENT;
    SOCKET s_ = INVALID_SOCKET;
};

// Reads from `from` (the socket, or the TLS channel over it) until something arrives: false on a close, an error, the
// abort or kWaitMs of silence, with why set.
bool read_wait(ByteStream& from, TcpSocket& sock, std::string& out, std::string& why);

}  // namespace net
}  // namespace ap
