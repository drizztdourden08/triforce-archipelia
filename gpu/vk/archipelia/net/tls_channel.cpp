// Archipelia: see tls_channel.h.
#ifdef _WIN32
#include "tls_channel.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace ap {
namespace net {
namespace {
const unsigned long kFlags = ISC_REQ_SEQUENCE_DETECT | ISC_REQ_REPLAY_DETECT | ISC_REQ_CONFIDENTIALITY |
                             ISC_REQ_EXTENDED_ERROR | ISC_REQ_ALLOCATE_MEMORY | ISC_REQ_STREAM;

std::string hex(SECURITY_STATUS st) {
    char b[16];
    snprintf(b, sizeof b, "0x%08lX", (unsigned long)st);
    return b;
}

std::wstring widen(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}
}  // namespace

TlsChannel::TlsChannel(TcpSocket& sock) : sock_(sock) {}

TlsChannel::~TlsChannel() {
    if (have_ctx_) DeleteSecurityContext(&ctx_);
    if (have_cred_) FreeCredentialsHandle(&cred_);
}

bool TlsChannel::handshake(const std::string& host, std::string& why) {
    host_ = widen(host);
    SCHANNEL_CRED sc = {};
    sc.dwVersion = SCHANNEL_CRED_VERSION;
    sc.dwFlags = SCH_CRED_MANUAL_CRED_VALIDATION | SCH_CRED_NO_DEFAULT_CREDS;   // (the system's protocols and ciphers)
    TimeStamp expiry;
    SECURITY_STATUS st = AcquireCredentialsHandleW(nullptr, const_cast<wchar_t*>(UNISP_NAME_W), SECPKG_CRED_OUTBOUND, nullptr,
                                                   &sc, nullptr, nullptr, &cred_, &expiry);
    if (st != SEC_E_OK) { why = "cannot start TLS (" + hex(st) + ")"; return false; }
    have_cred_ = true;
    if (!negotiate(true, why)) return false;
    st = QueryContextAttributesW(&ctx_, SECPKG_ATTR_STREAM_SIZES, &sizes_);
    if (st != SEC_E_OK || !sizes_.cbMaximumMessage) { why = "cannot read the TLS record sizes (" + hex(st) + ")"; return false; }
    return true;
}

// The client's side of the handshake (and of a TLS 1.3 post-handshake message, from decrypt): each token Schannel makes
// is sent, each answer read into raw_; what Schannel leaves unread (SECBUFFER_EXTRA) stays in raw_ for the next step.
bool TlsChannel::negotiate(bool first, std::string& why) {
    int incomplete_creds = 0;
    for (;;) {
        SecBuffer in[2] = {{(unsigned long)raw_.size(), SECBUFFER_TOKEN, raw_.empty() ? nullptr : &raw_[0]},
                           {0, SECBUFFER_EMPTY, nullptr}};
        SecBuffer out[1] = {{0, SECBUFFER_TOKEN, nullptr}};
        SecBufferDesc in_desc = {SECBUFFER_VERSION, 2, in}, out_desc = {SECBUFFER_VERSION, 1, out};
        unsigned long attrs = 0;
        SECURITY_STATUS st = InitializeSecurityContextW(&cred_, first ? nullptr : &ctx_, const_cast<wchar_t*>(host_.c_str()),
                                                        kFlags, 0, 0, first ? nullptr : &in_desc, 0, &ctx_, &out_desc,
                                                        &attrs, nullptr);
        if (first) have_ctx_ = !FAILED(st);
        first = false;
        if (out[0].pvBuffer) {   // (a failure's alert too: ISC_REQ_EXTENDED_ERROR)
            bool sent = !out[0].cbBuffer || sock_.write(static_cast<const char*>(out[0].pvBuffer), out[0].cbBuffer, why);
            FreeContextBuffer(out[0].pvBuffer);
            if (!sent && !FAILED(st)) return false;
        }
        if (st == SEC_E_INCOMPLETE_MESSAGE) {   // (raw_ kept whole: more of the same record is coming)
            if (!read_wait(sock_, sock_, raw_, why)) return false;
            continue;
        }
        if (in[1].BufferType == SECBUFFER_EXTRA && in[1].cbBuffer) raw_.erase(0, raw_.size() - in[1].cbBuffer);
        else raw_.clear();
        if (st == SEC_E_OK) return true;
        if (st == SEC_I_INCOMPLETE_CREDENTIALS && ++incomplete_creds < 3) continue;   // (no client certificate: go on)
        if (st != SEC_I_CONTINUE_NEEDED) {
            why = "the secure connection could not be made (" + hex(st) + ")";
            return false;
        }
        if (raw_.empty() && !read_wait(sock_, sock_, raw_, why)) return false;
    }
}

TlsPeer TlsChannel::peer() { return tls_peer(&ctx_, host_); }

// DecryptMessage works in place: the record's plaintext is copied out, what follows the record (EXTRA) becomes raw_.
Io TlsChannel::decrypt(std::string& out, std::string& why) {
    const size_t before = out.size();
    while (!raw_.empty() && !closed_) {
        SecBuffer b[4] = {{(unsigned long)raw_.size(), SECBUFFER_DATA, &raw_[0]},
                          {0, SECBUFFER_EMPTY, nullptr}, {0, SECBUFFER_EMPTY, nullptr}, {0, SECBUFFER_EMPTY, nullptr}};
        SecBufferDesc desc = {SECBUFFER_VERSION, 4, b};
        SECURITY_STATUS st = DecryptMessage(&ctx_, &desc, 0, nullptr);
        if (st == SEC_E_INCOMPLETE_MESSAGE) break;
        if (st != SEC_E_OK && st != SEC_I_RENEGOTIATE && st != SEC_I_CONTEXT_EXPIRED) {
            why = "the secure connection failed (" + hex(st) + ")";
            return Io::Failed;
        }
        std::string extra;
        for (const SecBuffer& x : b) {
            if (x.BufferType == SECBUFFER_DATA && x.cbBuffer) out.append(static_cast<const char*>(x.pvBuffer), x.cbBuffer);
            if (x.BufferType == SECBUFFER_EXTRA && x.cbBuffer) extra.assign(static_cast<const char*>(x.pvBuffer), x.cbBuffer);
        }
        raw_.swap(extra);
        if (st == SEC_I_CONTEXT_EXPIRED) closed_ = true;   // (the server's close_notify)
        else if (st == SEC_I_RENEGOTIATE && !negotiate(false, why)) return Io::Failed;   // (a TLS 1.3 session ticket, a key update)
    }
    if (out.size() > before) return Io::Data;
    return closed_ ? Io::Closed : Io::Empty;
}

Io TlsChannel::read(std::string& out, std::string& why) {
    for (;;) {
        Io r = decrypt(out, why);
        if (r != Io::Empty) return r;
        r = sock_.read(raw_, why);
        if (r != Io::Data) return r;
    }
}

bool TlsChannel::write(const char* p, size_t n, std::string& why) {
    std::string rec;
    while (n > 0) {
        const size_t part = std::min<size_t>(n, sizes_.cbMaximumMessage);
        rec.assign(sizes_.cbHeader + part + sizes_.cbTrailer, '\0');
        memcpy(&rec[sizes_.cbHeader], p, part);
        SecBuffer b[4] = {{sizes_.cbHeader, SECBUFFER_STREAM_HEADER, &rec[0]},
                          {(unsigned long)part, SECBUFFER_DATA, &rec[sizes_.cbHeader]},
                          {sizes_.cbTrailer, SECBUFFER_STREAM_TRAILER, &rec[sizes_.cbHeader + part]},
                          {0, SECBUFFER_EMPTY, nullptr}};
        SecBufferDesc desc = {SECBUFFER_VERSION, 4, b};
        SECURITY_STATUS st = EncryptMessage(&ctx_, 0, &desc, 0);
        if (st != SEC_E_OK) { why = "cannot encrypt (" + hex(st) + ")"; return false; }
        if (!sock_.write(rec.data(), (size_t)b[0].cbBuffer + b[1].cbBuffer + b[2].cbBuffer, why)) return false;
        p += part;
        n -= part;
    }
    return true;
}

void TlsChannel::shutdown() {
    if (!have_ctx_ || closed_) return;
    DWORD type = SCHANNEL_SHUTDOWN;
    SecBuffer token = {sizeof type, SECBUFFER_TOKEN, &type};
    SecBufferDesc token_desc = {SECBUFFER_VERSION, 1, &token};
    if (ApplyControlToken(&ctx_, &token_desc) != SEC_E_OK) return;
    SecBuffer out = {0, SECBUFFER_TOKEN, nullptr};
    SecBufferDesc out_desc = {SECBUFFER_VERSION, 1, &out};
    unsigned long attrs = 0;
    InitializeSecurityContextW(&cred_, &ctx_, const_cast<wchar_t*>(host_.c_str()), kFlags, 0, 0, nullptr, 0, &ctx_, &out_desc,
                               &attrs, nullptr);
    std::string ignored;
    if (out.pvBuffer && out.cbBuffer) sock_.write(static_cast<const char*>(out.pvBuffer), out.cbBuffer, ignored);
    if (out.pvBuffer) FreeContextBuffer(out.pvBuffer);
    closed_ = true;
}

}  // namespace net
}  // namespace ap
#endif
