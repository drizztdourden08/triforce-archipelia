// Archipelia: see ws_deflate.h.
#include "ws_deflate.h"
// (miniz's stream API only: no zlib names, which would clash with WsDeflate's; the build compiles miniz.c with these too)
#ifndef MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#endif
#ifndef MINIZ_NO_STDIO
#define MINIZ_NO_STDIO
#endif
#ifndef MINIZ_NO_TIME
#define MINIZ_NO_TIME
#endif
#ifndef MINIZ_NO_ARCHIVE_APIS
#define MINIZ_NO_ARCHIVE_APIS
#endif
#include "miniz.h"

namespace ap {
namespace net {
namespace {
const size_t kMaxMessage = 256u << 20;   // an inflated message larger than this ends the connection
const char kTail[4] = {'\x00', '\x00', '\xff', '\xff'};   // the empty stored block a sync flush ends with
}  // namespace

struct WsDeflate::Streams {
    mz_stream def = {}, inf = {};
    bool def_ok = false, inf_ok = false;
};

WsDeflate::WsDeflate(const DeflateParams& p) : p_(p), z_(new Streams) {
    // (raw deflate: a negative window; miniz takes 15 only, the inflater reads any smaller window's stream as well)
    z_->def_ok = mz_deflateInit2(&z_->def, MZ_DEFAULT_LEVEL, MZ_DEFLATED, -MZ_DEFAULT_WINDOW_BITS, 8, MZ_DEFAULT_STRATEGY) == MZ_OK;
    z_->inf_ok = mz_inflateInit2(&z_->inf, -MZ_DEFAULT_WINDOW_BITS) == MZ_OK;
}

WsDeflate::~WsDeflate() {
    if (z_->def_ok) mz_deflateEnd(&z_->def);
    if (z_->inf_ok) mz_inflateEnd(&z_->inf);
}

bool WsDeflate::ready() const { return z_->def_ok && z_->inf_ok; }

bool WsDeflate::compresses(size_t size) const {
    return size > 0 && (p_.client_bits >= 15 || size <= ((size_t)1 << p_.client_bits));
}

bool WsDeflate::compress(const std::string& in, std::string& out) {
    mz_stream& s = z_->def;
    // a fresh context when the server asked for one, and under a small window, where a back reference into an earlier
    // message could reach further than the window allows
    if (p_.client_no_takeover || p_.client_bits < 15) mz_deflateReset(&s);
    out.assign(mz_deflateBound(&s, (mz_ulong)in.size()) + 16, '\0');
    size_t have = 0;
    s.next_in = reinterpret_cast<const unsigned char*>(in.data());
    s.avail_in = (unsigned int)in.size();
    for (;;) {
        if (have == out.size()) out.resize(out.size() * 2);
        s.next_out = reinterpret_cast<unsigned char*>(&out[have]);
        s.avail_out = (unsigned int)(out.size() - have);
        int r = mz_deflate(&s, MZ_SYNC_FLUSH);
        have = out.size() - s.avail_out;
        if (r != MZ_OK && r != MZ_BUF_ERROR) return false;
        if (s.avail_in == 0 && s.avail_out != 0) break;   // (all read, and the flush fit)
    }
    if (have < 4 || out.compare(have - 4, 4, kTail, 4) != 0) return false;
    out.resize(have - 4);
    return true;
}

bool WsDeflate::inflate(const std::string& in, std::string& out, std::string& why) {
    mz_stream& s = z_->inf;
    if (p_.server_no_takeover) mz_inflateReset(&s);
    std::string src = in;
    src.append(kTail, 4);
    s.next_in = reinterpret_cast<const unsigned char*>(src.data());
    s.avail_in = (unsigned int)src.size();
    out.clear();
    for (;;) {
        const size_t have = out.size(), room = 65536;
        const unsigned int in_before = s.avail_in;
        out.resize(have + room);
        s.next_out = reinterpret_cast<unsigned char*>(&out[have]);
        s.avail_out = (unsigned int)room;
        int r = mz_inflate(&s, MZ_SYNC_FLUSH);
        const size_t got = room - s.avail_out;
        out.resize(have + got);
        if (r == MZ_STREAM_END) { mz_inflateReset(&s); break; }   // (a final block: the next message is a new stream)
        if (r == MZ_BUF_ERROR) break;                             // (everything read and handed out)
        if (r != MZ_OK) { why = "a compressed message could not be inflated"; return false; }
        if (out.size() > kMaxMessage) { why = "a message larger than 256 MB"; return false; }
        if (!got && s.avail_in == in_before) break;
    }
    return true;
}

}  // namespace net
}  // namespace ap
