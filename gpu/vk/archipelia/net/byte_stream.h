// Archipelia: what the WebSocket reads and writes through: the TCP socket itself (ws://, net/tcp_socket) or the TLS
// channel over it (wss://, net/tls_channel). Portable (no OS headers).
#pragma once
#include <cstddef>
#include <string>

namespace ap {
namespace net {

// A read's outcome: bytes appended, nothing has arrived yet, the peer closed the connection, an error (why says which)
enum class Io { Data, Empty, Closed, Failed };

class ByteStream {
public:
    virtual ~ByteStream() = default;
    virtual Io read(std::string& out, std::string& why) = 0;             // appends what has arrived; never waits
    virtual bool write(const char* p, size_t n, std::string& why) = 0;   // all of it; waits for room, ends on abort
};

}  // namespace net
}  // namespace ap
