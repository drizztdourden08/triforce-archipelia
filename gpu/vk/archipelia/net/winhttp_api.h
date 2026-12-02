// Archipelia: winhttp.dll, loaded when first used (as vk_mods.cpp does). Windows only; ws_conn.cpp is its one user.
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winhttp.h>

namespace ap { namespace net {

struct WinHttpApi {
    decltype(&WinHttpOpen) open = nullptr;
    decltype(&WinHttpConnect) connect = nullptr;
    decltype(&WinHttpOpenRequest) request = nullptr;
    decltype(&WinHttpSendRequest) send = nullptr;
    decltype(&WinHttpReceiveResponse) receive = nullptr;
    decltype(&WinHttpCloseHandle) close = nullptr;
    decltype(&WinHttpCrackUrl) crack = nullptr;
    decltype(&WinHttpSetOption) set_option = nullptr;
    decltype(&WinHttpQueryOption) query_option = nullptr;
    decltype(&WinHttpWebSocketCompleteUpgrade) upgrade = nullptr;
    decltype(&WinHttpWebSocketSend) ws_send = nullptr;
    decltype(&WinHttpWebSocketReceive) ws_receive = nullptr;
    decltype(&WinHttpWebSocketShutdown) ws_shutdown = nullptr;
    bool ok = false;
    WinHttpApi() {
        HMODULE m = LoadLibraryA("winhttp.dll");
        if (!m) return;
        bool all = true;
#define GET(f, n) f = reinterpret_cast<decltype(f)>(GetProcAddress(m, n)); all = all && f
        GET(open, "WinHttpOpen"); GET(connect, "WinHttpConnect"); GET(request, "WinHttpOpenRequest");
        GET(send, "WinHttpSendRequest"); GET(receive, "WinHttpReceiveResponse"); GET(close, "WinHttpCloseHandle");
        GET(crack, "WinHttpCrackUrl"); GET(set_option, "WinHttpSetOption"); GET(query_option, "WinHttpQueryOption");
        GET(upgrade, "WinHttpWebSocketCompleteUpgrade"); GET(ws_send, "WinHttpWebSocketSend");
        GET(ws_receive, "WinHttpWebSocketReceive"); GET(ws_shutdown, "WinHttpWebSocketShutdown");
#undef GET
        ok = all;
    }
};

inline WinHttpApi& api() { static WinHttpApi a; return a; }

}}  // namespace ap::net
