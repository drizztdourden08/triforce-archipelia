// Archipelia: see ws_target.h.
#ifdef _WIN32
#include "ws_target.h"
#include <cctype>
#include <stdexcept>

namespace ap { namespace net {
namespace {
std::wstring widen(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}
}  // namespace

WsTarget crack_ws_uri(const std::string& uri) {
    WinHttpApi& a = api();
    if (!a.ok) throw std::runtime_error("Windows' internet library (winhttp.dll) could not be loaded");
    // WinHttpCrackUrl knows only http and https: ws and wss are cracked as those (same host, port and path)
    WsTarget t;
    std::string u = uri;
    size_t p = u.find("://");
    if (p == std::string::npos) { u = "ws://" + u; p = 2; }
    std::string scheme = u.substr(0, p);
    for (char& ch : scheme) ch = (char)tolower((unsigned char)ch);
    if (scheme == "ws" || scheme == "http") t.secure = false;
    else if (scheme == "wss" || scheme == "https") t.secure = true;
    else throw std::runtime_error("unsupported address " + uri + " (use ws:// or wss://)");
    std::wstring w = widen((t.secure ? "https" : "http") + u.substr(p));
    URL_COMPONENTS c = {};
    c.dwStructSize = sizeof c;
    c.dwSchemeLength = c.dwHostNameLength = c.dwUrlPathLength = c.dwExtraInfoLength = (DWORD)-1;
    if (!a.crack(w.c_str(), (DWORD)w.size(), 0, &c) || !c.lpszHostName || !c.dwHostNameLength)
        throw std::runtime_error("bad address: " + uri + " (error " + std::to_string((unsigned long)GetLastError()) + ")");
    t.host.assign(c.lpszHostName, c.dwHostNameLength);
    t.path.assign(c.lpszUrlPath ? std::wstring(c.lpszUrlPath, c.dwUrlPathLength) : L"/");
    if (c.lpszExtraInfo) t.path.append(c.lpszExtraInfo, c.dwExtraInfoLength);
    if (t.path.empty()) t.path = L"/";
    t.port = c.nPort ? c.nPort : (t.secure ? 443 : 80);
    t.where = (t.secure ? "wss://" : "ws://") + u.substr(p + 3);
    return t;
}

}}  // namespace ap::net
#endif
