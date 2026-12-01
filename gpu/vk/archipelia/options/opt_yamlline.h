#pragma once

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Options/YamlParse.cpp (our own code).
// Line helpers of the YAML reader (opt_yamlparse.cpp): comments, sequence entries, the colon of a key.
#ifdef __cplusplus

#include <string>

namespace Archipelia {

// Cuts a trailing comment: a '#' at the start or after a space, outside quotes.
std::string StripYamlComment(const std::string& line);
// True for "- item" and a lone "-".
bool IsYamlSeqEntry(const std::string& text);
// The index of the ':' that ends the key of a "key: value" line, or npos when the line is not a mapping entry.
size_t FindYamlKeyColon(const std::string& text);

} // namespace Archipelia

#endif
