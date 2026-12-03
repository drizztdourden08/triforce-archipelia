// Archipelia: WebSocket frames (RFC 6455 section 5) as a client writes and reads them: the client's frames are masked
// with a fresh random key, the server's never are. RSV1 marks a compressed message's first frame (RFC 7692). Portable.
#pragma once
#include <cstddef>
#include <string>

namespace ap {
namespace net {

enum WsOp { kWsCont = 0, kWsText = 1, kWsBinary = 2, kWsClose = 8, kWsPing = 9, kWsPong = 10 };

struct WsFrame {
    bool fin = false, rsv1 = false;
    int op = 0;
    std::string payload;
};

enum class FrameRead { Frame, Need, Bad };

std::string ws_frame(int op, bool compressed, const std::string& payload);   // one whole (final) frame, masked
// One frame from buf at pos (moved past it): Need when it has not all arrived, Bad (why) when it breaks the protocol.
FrameRead ws_take_frame(const std::string& buf, size_t& pos, WsFrame& out, std::string& why);

}  // namespace net
}  // namespace ap
