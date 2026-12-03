// Archipelia: see tls_cert.h.
#ifdef _WIN32
#include "tls_cert.h"
#include <cstdio>

namespace ap {
namespace net {
namespace {
std::string hex(DWORD e) {
    char b[16];
    snprintf(b, sizeof b, "0x%08lX", (unsigned long)e);
    return b;
}

// The chain to a root of the system store, then the SSL policy for a server of this name (dates, usage, name).
bool system_trusts(PCCERT_CONTEXT cert, const std::wstring& host, std::string& why) {
    char server_auth[] = szOID_PKIX_KP_SERVER_AUTH;
    LPSTR usage[] = {server_auth};
    CERT_CHAIN_PARA para = {};
    para.cbSize = sizeof para;
    para.RequestedUsage.dwType = USAGE_MATCH_TYPE_OR;
    para.RequestedUsage.Usage.cUsageIdentifier = 1;
    para.RequestedUsage.Usage.rgpszUsageIdentifier = usage;
    PCCERT_CHAIN_CONTEXT chain = nullptr;
    if (!CertGetCertificateChain(nullptr, cert, nullptr, cert->hCertStore, &para, 0, nullptr, &chain) || !chain) {
        why = "no certificate chain (" + hex(GetLastError()) + ")";
        return false;
    }
    std::wstring name = host;
    SSL_EXTRA_CERT_CHAIN_POLICY_PARA ssl = {{sizeof(SSL_EXTRA_CERT_CHAIN_POLICY_PARA)}, AUTHTYPE_SERVER, 0, &name[0]};
    CERT_CHAIN_POLICY_PARA policy = {};
    policy.cbSize = sizeof policy;
    policy.pvExtraPolicyPara = &ssl;
    CERT_CHAIN_POLICY_STATUS status = {};
    status.cbSize = sizeof status;
    bool ok = CertVerifyCertificateChainPolicy(CERT_CHAIN_POLICY_SSL, chain, &policy, &status) && status.dwError == 0;
    if (!ok) why = "not trusted by Windows (" + hex(status.dwError ? status.dwError : GetLastError()) + ")";
    CertFreeCertificateChain(chain);
    return ok;
}
}  // namespace

TlsPeer tls_peer(CtxtHandle* ctx, const std::wstring& host) {
    TlsPeer p;
    PCCERT_CONTEXT cert = nullptr;
    if (QueryContextAttributesW(ctx, SECPKG_ATTR_REMOTE_CERT_CONTEXT, &cert) != SEC_E_OK || !cert) {
        p.why = "the server sent no certificate";
        return p;
    }
    p.der.assign(reinterpret_cast<const char*>(cert->pbCertEncoded), cert->cbCertEncoded);
    p.trusted = system_trusts(cert, host, p.why);
    CertFreeCertificateContext(cert);
    return p;
}

}  // namespace net
}  // namespace ap
#endif
