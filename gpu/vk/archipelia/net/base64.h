// Archipelia: base64 (RFC 4648, standard alphabet, padded), portable.
#pragma once
#include <string>

namespace ap {
std::string base64_encode(const std::string& bytes);
bool base64_decode(const std::string& text, std::string& out);   // false on a character outside the alphabet
}
