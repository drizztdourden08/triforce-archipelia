// Archipelia: SHA-1 (FIPS 180-4), portable, for the WebSocket handshake's Sec-WebSocket-Accept (RFC 6455 section 4.2.2)
// and nothing else: SHA-1 is not used for any security decision here.
#pragma once
#include <string>

namespace ap {
std::string sha1_raw(const std::string& data);   // 20 bytes
}
