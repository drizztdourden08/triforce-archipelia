// Archipelia: a ws:// or wss:// address cracked for WinHTTP (which knows only http and https). Windows only.
#pragma once
#include "winhttp_api.h"
#include <string>

namespace ap { namespace net {

struct WsTarget {
    std::wstring host, path;
    std::string where;          // the address as logged
    INTERNET_PORT port = 0;
    bool secure = false;
};

WsTarget crack_ws_uri(const std::string& uri);   // throws std::runtime_error: no WinHTTP, bad or unsupported address

}}  // namespace ap::net
