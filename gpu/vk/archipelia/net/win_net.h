// Archipelia: the Windows headers of the socket layer, in the order they need: winsock2 before windows.h, then the
// certificate store, SSPI and Schannel. Windows only (net/tcp_socket, net/tls_channel, net/tls_cert, net/ws_conn).
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <wincrypt.h>
#ifndef SECURITY_WIN32
#define SECURITY_WIN32
#endif
#include <security.h>
#include <schannel.h>
