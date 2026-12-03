// Archipelia: see ws_frame.h.
#include "ws_frame.h"
#include <cstdint>
#include <random>

namespace ap {
namespace net {
namespace {
const uint64_t kMaxFrame = 256u << 20;   // a frame larger than this ends the connection
}  // namespace

std::string ws_frame(int op, bool compressed, const std::string& payload) {
    std::string f;
    const uint64_t n = payload.size();
    f += (char)(0x80 | (compressed ? 0x40 : 0) | (op & 0x0f));
    if (n < 126) {
        f += (char)(0x80 | n);
    } else if (n <= 0xffff) {
        f += (char)(0x80 | 126);
        f += (char)(n >> 8);
        f += (char)(n & 0xff);
    } else {
        f += (char)(0x80 | 127);
        for (int i = 7; i >= 0; i--) f += (char)(n >> (i * 8));
    }
    std::random_device rd;   // (the system's random source: the key must not be predictable)
    const uint32_t r = rd();
    const char key[4] = {(char)(r >> 24), (char)(r >> 16), (char)(r >> 8), (char)r};
    f.append(key, 4);
    const size_t at = f.size();
    f += payload;
    for (size_t i = 0; i < payload.size(); i++) f[at + i] ^= key[i & 3];
    return f;
}

FrameRead ws_take_frame(const std::string& buf, size_t& pos, WsFrame& out, std::string& why) {
    const size_t n = buf.size() - pos;
    const unsigned char* p = reinterpret_cast<const unsigned char*>(buf.data()) + pos;
    if (n < 2) return FrameRead::Need;
    if (p[0] & 0x30) { why = "the server sent a frame with RSV2 or RSV3 set"; return FrameRead::Bad; }
    if (p[1] & 0x80) { why = "the server sent a masked frame"; return FrameRead::Bad; }
    const int op = p[0] & 0x0f;
    uint64_t len = p[1] & 0x7f;
    size_t head = 2;
    if (len == 126) {
        if (n < 4) return FrameRead::Need;
        len = (uint64_t)p[2] << 8 | p[3];
        head = 4;
    } else if (len == 127) {
        if (n < 10) return FrameRead::Need;
        len = 0;
        for (int i = 0; i < 8; i++) len = len << 8 | p[2 + i];
        head = 10;
    }
    const bool control = op >= 8;
    if (op != kWsCont && op != kWsText && op != kWsBinary && op != kWsClose && op != kWsPing && op != kWsPong) {
        why = "the server sent an unknown frame type (" + std::to_string(op) + ")";
        return FrameRead::Bad;
    }
    if (control && (len > 125 || !(p[0] & 0x80) || (p[0] & 0x40))) {
        why = "the server sent a bad control frame";
        return FrameRead::Bad;
    }
    if (len > kMaxFrame) { why = "the server sent a frame larger than 256 MB"; return FrameRead::Bad; }
    if (n - head < len) return FrameRead::Need;
    out.fin = (p[0] & 0x80) != 0;
    out.rsv1 = (p[0] & 0x40) != 0;
    out.op = op;
    out.payload.assign(reinterpret_cast<const char*>(p) + head, (size_t)len);
    pos += head + (size_t)len;
    return FrameRead::Frame;
}

}  // namespace net
}  // namespace ap
