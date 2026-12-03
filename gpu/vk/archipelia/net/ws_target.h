// Archipelia: a ws:// or wss:// address (http:// and https:// are taken as those; no scheme is ws://) taken apart for
// the socket: the host to look up and name in TLS, the port, the path, and the Host header. Portable.
#pragma once
#include <string>

namespace ap {
namespace net {

struct WsTarget {
    std::string host;          // for the name lookup and TLS's server name (an IPv6 address without its brackets)
    std::string host_header;   // the Host header: the host as written, with the port when it is not the scheme's own
    std::string path;          // the path and the query, "/" at least
    std::string where;         // the address as logged
    unsigned short port = 0;
    bool secure = false;
};

WsTarget crack_ws_uri(const std::string& uri);   // throws std::runtime_error: a bad or unsupported address

}  // namespace net
}  // namespace ap
