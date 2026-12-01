// Archipelia: SHA-256 (FIPS 180-4), portable, no OS headers, so the tests build it with gcc/g++.
// Deviation from docs/archipelia/design.md (BCrypt): the pure-logic files must not include <windows.h>.
#pragma once
#include <string>

namespace ap {
std::string sha256_hex(const std::string& data);   // 64 lowercase hex characters
std::string sha256_raw(const std::string& data);   // 32 bytes
}
