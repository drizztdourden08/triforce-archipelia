// Archipelia: the WebSocket opening handshake (RFC 6455 section 4) with the permessage-deflate offer of RFC 7692
// (`permessage-deflate; client_max_window_bits`, as websocketpp offers it for SoH): the request, and the check of the
// server's 101 answer with the parameters it chose. Portable.
#pragma once
#include "ws_deflate.h"
#include <string>

namespace ap {
namespace net {

std::string ws_new_key();   // Sec-WebSocket-Key: 16 random bytes, base64
std::string ws_request(const std::string& host_header, const std::string& path, const std::string& key);
// head: the answer up to and including its blank line. False (why) when it is not an upgrade this client can accept;
// deflate.on stays false when the server declined the extension.
bool ws_check_answer(const std::string& head, const std::string& key, DeflateParams& deflate, std::string& why);

}  // namespace net
}  // namespace ap
