// Archipelia: an open WebSocket over a byte stream: messages out (compressed when permessage-deflate is on, net/ws_deflate)
// and frames in, put back together into messages and inflated, pings answered, the close handshake. The worker in
// ws_conn.cpp is its one user, on its own thread. Portable.
#pragma once
#include "byte_stream.h"
#include "ws_deflate.h"
#include "ws_frame.h"
#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace ap {
namespace net {

class WsSession {
public:
    enum class State { Open, Closed, Failed };   // Closed: the server closed (answered); Failed: a protocol error (why)

    WsSession(ByteStream& io, const DeflateParams& deflate);
    bool ready() const;                          // false when the agreed compression could not be started
    bool deflate_on() const { return z_ != nullptr; }

    bool send_text(const std::string& text, std::string& why);
    bool ping(std::string& why);
    void send_close(uint16_t code);              // once, best effort
    // Every whole frame at the front of `in` (taken off it): each text message goes to on_text, in order.
    State take(std::string& in, const std::function<void(std::string&&)>& on_text, std::string& why);

private:
    State handle(WsFrame& f, const std::function<void(std::string&&)>& on_text, std::string& why);
    bool control(int op, const std::string& payload, std::string& why);

    ByteStream& io_;
    std::unique_ptr<WsDeflate> z_;
    std::string msg_;                            // the message being put together
    int msg_op_ = -1;                            // its type, -1 when none
    bool msg_z_ = false, close_sent_ = false;
};

}  // namespace net
}  // namespace ap
