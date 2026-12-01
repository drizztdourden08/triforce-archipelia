// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Options/YamlScalar.cpp (our own code).
// Quoted scalars of the YAML subset: the escapes of a "..." text and the end of a quoted text.
#include "opt_yamlscalar.h"

namespace Archipelia {

namespace {

bool IsDec(char c) {
    return c >= '0' && c <= '9';
}

bool IsHex(char c) {
    return IsDec(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

bool ReadHex(const std::string& text, size_t at, size_t count, char32_t& value) {
    if (at + count > text.size()) {
        return false;
    }
    value = 0;
    for (size_t i = at; i < at + count; i++) {
        if (!IsHex(text[i])) {
            return false;
        }
        const char c = text[i];
        value = value * 16 + static_cast<char32_t>(IsDec(c) ? c - '0' : (c | 0x20) - 'a' + 10);
    }
    return true;
}

struct SimpleEscape {
    char letter;
    char32_t value;
};

const SimpleEscape kSimpleEscapes[] = {
    { '0', 0 },   { 'a', 7 },     { 'b', 8 },      { 't', 9 },      { '\t', 9 },      { 'n', 10 },
    { 'v', 11 },  { 'f', 12 },    { 'r', 13 },     { 'e', 27 },     { ' ', ' ' },     { '"', '"' },
    { '/', '/' }, { '\\', '\\' }, { 'N', 0x85 },   { '_', 0xA0 },   { 'L', 0x2028 },   { 'P', 0x2029 },
};

// \xHH, \uHHHH and \UHHHHHHHH ; a high surrogate must be followed by a \u low surrogate.
bool ParseHexEscape(const std::string& text, size_t i, char32_t& value, size_t& length, std::string& error) {
    const char c = text[i + 1];
    const size_t count = c == 'x' ? 2 : (c == 'u' ? 4 : 8);
    if (!ReadHex(text, i + 2, count, value)) {
        error = std::string("bad \\") + c + " escape in a quoted text";
        return false;
    }
    length = 2 + count;
    if (value >= 0xD800 && value <= 0xDBFF) {
        char32_t low = 0;
        if (text.compare(i + length, 2, "\\u") != 0 || !ReadHex(text, i + length + 2, 4, low) || low < 0xDC00 ||
            low > 0xDFFF) {
            error = "a lone surrogate escape in a quoted text";
            return false;
        }
        value = 0x10000 + ((value - 0xD800) << 10) + (low - 0xDC00);
        length += 6;
    } else if ((value >= 0xDC00 && value <= 0xDFFF) || value > 0x10FFFF) {
        error = "an escape that is not a Unicode character in a quoted text";
        return false;
    }
    return true;
}

bool ParseEscape(const std::string& text, size_t& i, std::string& out, std::string& error) {
    const char c = text[i + 1];
    char32_t value = 0;
    size_t length = 2;
    bool known = false;
    for (const SimpleEscape& escape : kSimpleEscapes) {
        if (escape.letter == c) {
            value = escape.value;
            known = true;
        }
    }
    if (!known && (c == 'x' || c == 'u' || c == 'U')) {
        if (!ParseHexEscape(text, i, value, length, error)) {
            return false;
        }
        known = true;
    }
    if (!known) {
        error = std::string("unknown escape \\") + c + " in a quoted text";
        return false;
    }
    AppendUtf8(value, out);
    i += length;
    return true;
}

} // namespace

size_t EndOfQuoted(const std::string& text, size_t start) {
    const char quote = text[start];
    for (size_t i = start + 1; i < text.size(); i++) {
        if (quote == '"' && text[i] == '\\') {
            i++;
        } else if (text[i] == quote) {
            if (quote == '\'' && i + 1 < text.size() && text[i + 1] == '\'') {
                i++;
            } else {
                return i + 1;
            }
        }
    }
    return std::string::npos;
}

bool ParseQuotedScalar(const std::string& text, size_t start, size_t& end, std::string& out, std::string& error) {
    end = EndOfQuoted(text, start);
    if (end == std::string::npos) {
        error = "a quoted text that does not close on its line (multi line texts are not supported)";
        return false;
    }
    const char quote = text[start];
    out.clear();
    size_t i = start + 1;
    while (i < end - 1) {
        if (quote == '\'') {
            out += text[i];
            i += text[i] == '\'' ? 2 : 1;
        } else if (text[i] == '\\') {
            if (!ParseEscape(text, i, out, error)) {
                return false;
            }
        } else {
            out += text[i++];
        }
    }
    return true;
}

} // namespace Archipelia
