#pragma once

// Archipelia: a raw DEFLATE (RFC 1951) decoder: stored, fixed Huffman and dynamic Huffman blocks. Pure code, no zlib.

#ifdef __cplusplus

#include <cstddef>
#include <cstdint>
#include <string>

namespace Archipelia::Lobby {

// Inflates the raw DEFLATE stream in[0, size) into *out. false (and `error`) on malformed data, on a stream that ends
// early, or when the output would pass maxOut bytes. Never reads outside the input.
bool InflateRaw(const uint8_t* in, size_t size, size_t maxOut, std::string* out, std::string* error);

} // namespace Archipelia::Lobby

#endif // __cplusplus
