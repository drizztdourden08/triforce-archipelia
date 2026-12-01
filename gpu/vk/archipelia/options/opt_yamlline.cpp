// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Options/YamlParse.cpp (our own code).
#include "opt_yamlline.h"

#include "opt_yamlscalar.h"

namespace Archipelia {

// Cuts a trailing comment: a '#' at the start or after a space, outside quotes. Quotes only open at the start of
// a token, so an apostrophe inside a plain text is left alone.
std::string StripYamlComment(const std::string& line) {
    char quote = 0;
    for (size_t i = 0; i < line.size(); i++) {
        const char c = line[i];
        const char before = i == 0 ? ' ' : line[i - 1];
        if (quote == 0) {
            if ((c == '"' || c == '\'') && std::string(" \t[{,").find(before) != std::string::npos) {
                quote = c;
            } else if (c == '#' && (before == ' ' || before == '\t')) {
                return line.substr(0, i);
            }
        } else if (c == '\\' && quote == '"') {
            i++;
        } else if (c == quote) {
            if (quote == '\'' && i + 1 < line.size() && line[i + 1] == '\'') {
                i++;
            } else {
                quote = 0;
            }
        }
    }
    return line;
}

bool IsYamlSeqEntry(const std::string& text) {
    return text[0] == '-' && (text.size() == 1 || text[1] == ' ');
}

// The index of the ':' that ends the key of a "key: value" line, or npos when the line is not a mapping entry.
size_t FindYamlKeyColon(const std::string& text) {
    const char first = text[0];
    if (first == '[' || first == '{' || first == '#' || StartsYamlReserved(text)) {
        return std::string::npos;
    }
    size_t from = 0;
    if (first == '"' || first == '\'') {
        const size_t end = EndOfQuoted(text, 0);
        if (end == std::string::npos) {
            return std::string::npos;
        }
        const size_t colon = text.find_first_not_of(' ', end);
        const bool isKey = colon != std::string::npos && text[colon] == ':' &&
                           (colon + 1 == text.size() || text[colon + 1] == ' ');
        return isKey ? colon : std::string::npos;
    }
    while ((from = text.find(':', from)) != std::string::npos) {
        if (from + 1 == text.size() || text[from + 1] == ' ') {
            return from;
        }
        from++;
    }
    return std::string::npos;
}

} // namespace Archipelia
