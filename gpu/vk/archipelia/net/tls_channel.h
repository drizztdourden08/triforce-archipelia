// Archipelia: TLS for wss://, through Windows' own Schannel (SSPI) over the WebSocket's TCP socket: the handshake with
// the host name as SNI, then records encrypted and decrypted on the worker thread that owns both. The certificate is
// left to the caller (manual validation: net/tls_cert). Windows only.
#pragma once
#include "tcp_socket.h"
#include "tls_cert.h"
#include <string>

namespace ap {
namespace net {

class TlsChannel : public ByteStream {
public:
    explicit TlsChannel(TcpSocket& sock);
    ~TlsChannel() override;
    TlsChannel(const TlsChannel&) = delete;
    TlsChannel& operator=(const TlsChannel&) = delete;

    bool handshake(const std::string& host, std::string& why);
    TlsPeer peer();                      // the server's certificate, checked against the system store for the host
    Io read(std::string& out, std::string& why) override;
    bool write(const char* p, size_t n, std::string& why) override;
    void shutdown();                     // close_notify, best effort

private:
    bool negotiate(bool first, std::string& why);    // InitializeSecurityContext until the handshake is done
    Io decrypt(std::string& out, std::string& why);  // every whole record in raw_

    TcpSocket& sock_;
    std::wstring host_;
    CredHandle cred_ = {};
    CtxtHandle ctx_ = {};
    bool have_cred_ = false, have_ctx_ = false, closed_ = false;
    SecPkgContext_StreamSizes sizes_ = {};
    std::string raw_;                    // received and not decrypted yet
};

}  // namespace net
}  // namespace ap
