// Archipelia: see ws_target.h.
#include "ws_target.h"
#include <cctype>
#include <stdexcept>

namespace ap {
namespace net {

WsTarget crack_ws_uri(const std::string& uri) {
    const std::runtime_error bad("bad address: " + uri);
    WsTarget t;
    std::string u = uri;
    size_t p = u.find("://");
    if (p == std::string::npos) { u = "ws://" + u; p = 2; }
    std::string scheme = u.substr(0, p);
    for (char& ch : scheme) ch = (char)tolower((unsigned char)ch);
    if (scheme == "ws" || scheme == "http") t.secure = false;
    else if (scheme == "wss" || scheme == "https") t.secure = true;
    else throw std::runtime_error("unsupported address " + uri + " (use ws:// or wss://)");
    const std::string rest = u.substr(p + 3);
    const size_t cut = rest.find_first_of("/?#");
    std::string auth = rest.substr(0, cut);
    t.path = cut == std::string::npos ? "/" : rest.substr(cut);
    const size_t hash = t.path.find('#');   // (a fragment is never sent)
    if (hash != std::string::npos) t.path.erase(hash);
    if (t.path.empty() || t.path[0] != '/') t.path = "/" + t.path;
    const size_t at = auth.rfind('@');      // (user information is not used)
    if (at != std::string::npos) auth.erase(0, at + 1);
    std::string port;
    if (!auth.empty() && auth[0] == '[') {   // [IPv6]:port
        const size_t close = auth.find(']');
        if (close == std::string::npos) throw bad;
        t.host = auth.substr(1, close - 1);
        const std::string after = auth.substr(close + 1);
        if (!after.empty() && after[0] != ':') throw bad;
        if (!after.empty()) port = after.substr(1);
    } else {
        const size_t colon = auth.find(':');
        t.host = auth.substr(0, colon);
        if (colon != std::string::npos) port = auth.substr(colon + 1);
    }
    if (t.host.empty()) throw bad;
    const unsigned scheme_port = t.secure ? 443 : 80;
    unsigned number = scheme_port;
    if (!port.empty()) {
        if (port.size() > 5) throw bad;
        for (char ch : port)
            if (!isdigit((unsigned char)ch)) throw bad;
        number = (unsigned)std::stoul(port);
        if (number == 0 || number > 65535) throw bad;
    }
    t.port = (unsigned short)number;
    const std::string shown = t.host.find(':') != std::string::npos ? "[" + t.host + "]" : t.host;
    t.host_header = number == scheme_port ? shown : shown + ":" + std::to_string(number);
    t.where = (t.secure ? "wss://" : "ws://") + rest;
    return t;
}

}  // namespace net
}  // namespace ap
