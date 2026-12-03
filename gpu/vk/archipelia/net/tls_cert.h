// Archipelia: the server's certificate on a TLS channel: its DER bytes (the sha256 pin is taken over them) and whether
// Windows' own store trusts it for this host name (the chain and the SSL policy, the check WinHTTP made before). Schannel
// does not check it itself (manual validation, net/tls_channel), so a pinned or trusted-on-first-use certificate needs no
// second connection. Windows only.
#pragma once
#include "win_net.h"
#include <string>

namespace ap {
namespace net {

struct TlsPeer {
    std::string der;        // empty: the server sent no certificate
    bool trusted = false;   // the system store accepts it for the host
    std::string why;        // when not trusted: what the check said
};

TlsPeer tls_peer(CtxtHandle* ctx, const std::wstring& host);

}  // namespace net
}  // namespace ap
