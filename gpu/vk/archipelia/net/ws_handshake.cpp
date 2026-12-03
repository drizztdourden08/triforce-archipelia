// Archipelia: see ws_handshake.h.
#include "ws_handshake.h"
#include "base64.h"
#include "sha1.h"
#include <cctype>
#include <cstdint>
#include <map>
#include <random>
#include <set>
#include <vector>

namespace ap {
namespace net {
namespace {
const char* const kGuid = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";   // RFC 6455's, for Sec-WebSocket-Accept

std::string lower(std::string s) {
    for (char& c : s) c = (char)tolower((unsigned char)c);
    return s;
}

std::string trim(const std::string& s) {
    const size_t a = s.find_first_not_of(" \t");
    if (a == std::string::npos) return "";
    return s.substr(a, s.find_last_not_of(" \t") - a + 1);
}

std::vector<std::string> split(const std::string& s, char c) {   // (one part at least)
    std::vector<std::string> out(1);
    for (char ch : s) {
        if (ch == c) out.emplace_back();
        else out.back() += ch;
    }
    return out;
}

bool window_bits(std::string v, int& bits) {   // 8 to 15, quoted or not (RFC 7692 section 7.1.2)
    if (v.size() >= 2 && v.front() == '"' && v.back() == '"') v = v.substr(1, v.size() - 2);
    if (v.empty() || v.size() > 2 || !isdigit((unsigned char)v[0]) || (v.size() == 2 && !isdigit((unsigned char)v[1]))) return false;
    bits = std::stoi(v);
    return bits >= 8 && bits <= 15;
}

// The server's Sec-WebSocket-Extensions: permessage-deflate once with the parameters it may answer, nothing else
bool parse_extensions(const std::string& header, DeflateParams& d, std::string& why) {
    for (const std::string& ext : split(header, ',')) {
        const std::vector<std::string> parts = split(ext, ';');
        const std::string name = lower(trim(parts[0]));
        if (name.empty()) continue;
        if (name != "permessage-deflate" || d.on) {
            why = "the server answered with an extension it was not offered (" + name + ")";
            return false;
        }
        d.on = true;
        std::set<std::string> seen;
        for (size_t i = 1; i < parts.size(); i++) {
            const std::string p = trim(parts[i]);
            const size_t eq = p.find('=');
            const std::string key = lower(trim(p.substr(0, eq)));
            const std::string value = eq == std::string::npos ? "" : trim(p.substr(eq + 1));
            bool ok = seen.insert(key).second;
            if (key == "server_no_context_takeover") { d.server_no_takeover = true; ok = ok && eq == std::string::npos; }
            else if (key == "client_no_context_takeover") { d.client_no_takeover = true; ok = ok && eq == std::string::npos; }
            else if (key == "server_max_window_bits") ok = ok && window_bits(value, d.server_bits);
            else if (key == "client_max_window_bits") ok = ok && window_bits(value, d.client_bits);
            else ok = false;
            if (!ok) {
                why = "the server answered permessage-deflate with a bad parameter (" + p + ")";
                return false;
            }
        }
    }
    return true;
}
}  // namespace

std::string ws_new_key() {
    std::random_device rd;
    std::string raw;
    for (int i = 0; i < 4; i++) {
        const uint32_t r = rd();
        for (int b = 0; b < 4; b++) raw += (char)(r >> (b * 8));
    }
    return base64_encode(raw);
}

std::string ws_request(const std::string& host_header, const std::string& path, const std::string& key) {
    return "GET " + path + " HTTP/1.1\r\n"
           "Host: " + host_header + "\r\n"
           "Upgrade: websocket\r\n"
           "Connection: Upgrade\r\n"
           "Sec-WebSocket-Key: " + key + "\r\n"
           "Sec-WebSocket-Version: 13\r\n"
           "Sec-WebSocket-Extensions: permessage-deflate; client_max_window_bits\r\n"
           "User-Agent: Triforce Archipelia\r\n"
           "\r\n";
}

bool ws_check_answer(const std::string& head, const std::string& key, DeflateParams& deflate, std::string& why) {
    const size_t eol = head.find("\r\n");
    const std::string status = head.substr(0, eol);
    const size_t sp = status.find(' ');
    if (status.compare(0, 5, "HTTP/") != 0 || sp == std::string::npos || status.compare(sp + 1, 3, "101") != 0) {
        why = "the server did not upgrade to a WebSocket (" + (status.empty() ? std::string("no answer") : status) + ")";
        return false;
    }
    std::map<std::string, std::string> h;   // (a header given twice: its values joined with ", ")
    for (size_t at = eol + 2; at < head.size();) {
        size_t end = head.find("\r\n", at);
        if (end == std::string::npos) end = head.size();
        const std::string line = head.substr(at, end - at);
        at = end + 2;
        const size_t colon = line.find(':');
        if (colon == std::string::npos) continue;
        std::string& slot = h[lower(trim(line.substr(0, colon)))];
        slot = slot.empty() ? trim(line.substr(colon + 1)) : slot + ", " + trim(line.substr(colon + 1));
    }
    if (lower(h["upgrade"]) != "websocket" || lower(h["connection"]).find("upgrade") == std::string::npos) {
        why = "the server's answer is not a WebSocket upgrade";
        return false;
    }
    if (h["sec-websocket-accept"] != base64_encode(sha1_raw(key + kGuid))) {
        why = "the server's Sec-WebSocket-Accept does not match the key";
        return false;
    }
    deflate = DeflateParams();
    return parse_extensions(h["sec-websocket-extensions"], deflate, why);
}

}  // namespace net
}  // namespace ap
