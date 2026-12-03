// Archipelia: permessage-deflate (RFC 7692) for one WebSocket connection, with miniz (third_party/miniz): raw deflate,
// each message ended by a sync flush whose 00 00 ff ff is taken off before sending and put back before inflating; the
// context carries from message to message unless the server's answer turned that off. Portable.
#pragma once
#include <cstddef>
#include <memory>
#include <string>

namespace ap {
namespace net {

// What the handshake agreed (net/ws_handshake). Bits: the LZ77 window each side may use, 8 to 15.
struct DeflateParams {
    bool on = false;
    bool server_no_takeover = false, client_no_takeover = false;
    int server_bits = 15, client_bits = 15;
};

class WsDeflate {
public:
    explicit WsDeflate(const DeflateParams& p);
    ~WsDeflate();
    WsDeflate(const WsDeflate&) = delete;
    WsDeflate& operator=(const WsDeflate&) = delete;

    bool ready() const;                                  // both miniz streams started
    // Whether a message of this size goes out compressed. miniz's window is always 32 KB: under a smaller client window
    // a message is compressed only when it fits that window, from a fresh context; a longer one goes plain (RSV1 clear),
    // which the RFC allows for any message.
    bool compresses(size_t size) const;
    bool compress(const std::string& in, std::string& out);
    bool inflate(const std::string& in, std::string& out, std::string& why);

private:
    struct Streams;
    DeflateParams p_;
    std::unique_ptr<Streams> z_;
};

}  // namespace net
}  // namespace ap
