// Archipelia: see ws_session.h.
#include "ws_session.h"
#include <utility>

namespace ap {
namespace net {
namespace {
const size_t kMaxMessage = 256u << 20;   // a message (its frames together) larger than this ends the connection
}  // namespace

WsSession::WsSession(ByteStream& io, const DeflateParams& deflate) : io_(io), z_(deflate.on ? new WsDeflate(deflate) : nullptr) {}

bool WsSession::ready() const { return !z_ || z_->ready(); }

bool WsSession::control(int op, const std::string& payload, std::string& why) {
    const std::string f = ws_frame(op, false, payload);
    return io_.write(f.data(), f.size(), why);
}

bool WsSession::send_text(const std::string& text, std::string& why) {
    const bool packed = z_ && z_->compresses(text.size());
    std::string body;
    if (packed && !z_->compress(text, body)) { why = "a message could not be compressed"; return false; }
    const std::string f = ws_frame(kWsText, packed, packed ? body : text);
    return io_.write(f.data(), f.size(), why);
}

bool WsSession::ping(std::string& why) { return control(kWsPing, "", why); }

void WsSession::send_close(uint16_t code) {
    if (close_sent_) return;
    close_sent_ = true;
    std::string payload, ignored;
    payload += (char)(code >> 8);
    payload += (char)(code & 0xff);
    control(kWsClose, payload, ignored);
}

WsSession::State WsSession::take(std::string& in, const std::function<void(std::string&&)>& on_text, std::string& why) {
    size_t pos = 0;
    State s = State::Open;
    WsFrame f;
    while (s == State::Open) {
        const FrameRead r = ws_take_frame(in, pos, f, why);
        if (r == FrameRead::Need) break;
        if (r == FrameRead::Bad) { send_close(1002); s = State::Failed; break; }
        s = handle(f, on_text, why);
    }
    in.erase(0, pos);
    return s;
}

WsSession::State WsSession::handle(WsFrame& f, const std::function<void(std::string&&)>& on_text, std::string& why) {
    switch (f.op) {
    case kWsPing:
        return control(kWsPong, f.payload, why) ? State::Open : State::Failed;
    case kWsPong:
        return State::Open;
    case kWsClose:   // (answered with the server's own code, then the worker ends the connection)
        if (!close_sent_) {
            std::string ignored;
            close_sent_ = true;
            control(kWsClose, f.payload.size() >= 2 ? f.payload.substr(0, 2) : std::string(), ignored);
        }
        why = f.payload.size() >= 2 ? "the server closed the connection (code " +
                                          std::to_string((unsigned char)f.payload[0] << 8 | (unsigned char)f.payload[1]) + ")"
                                    : "the server closed the connection";
        return State::Closed;
    case kWsText:
    case kWsBinary:
        if (msg_op_ != -1) { why = "the server started a message inside another"; send_close(1002); return State::Failed; }
        if (f.rsv1 && !z_) { why = "the server sent a compressed message without permessage-deflate"; send_close(1002); return State::Failed; }
        msg_op_ = f.op;
        msg_z_ = f.rsv1;
        msg_.swap(f.payload);
        break;
    default:   // (kWsCont: the frame decoder lets no other type through)
        if (msg_op_ == -1 || f.rsv1) { why = "the server sent a stray continuation frame"; send_close(1002); return State::Failed; }
        msg_ += f.payload;
        if (msg_.size() > kMaxMessage) { why = "the server sent a message larger than 256 MB"; send_close(1009); return State::Failed; }
        break;
    }
    if (!f.fin) return State::Open;
    std::string text;
    if (!msg_z_) text.swap(msg_);
    else if (!z_->inflate(msg_, text, why)) { send_close(1002); return State::Failed; }
    const int op = msg_op_;
    msg_op_ = -1;
    msg_z_ = false;
    msg_.clear();
    if (op == kWsText) on_text(std::move(text));   // (a binary message is dropped, as before)
    return State::Open;
}

}  // namespace net
}  // namespace ap
