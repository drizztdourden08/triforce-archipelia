// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Options/YamlScalar.cpp (our own code).
#include "opt_yamlscalar.h"

#include <cmath>
#include <cstdlib>

namespace Archipelia {

namespace {

bool IsDigit(char c) {
    return c >= '0' && c <= '9';
}

bool AllOf(const std::string& text, size_t from, bool (*test)(char)) {
    if (from >= text.size()) {
        return false;
    }
    for (size_t i = from; i < text.size(); i++) {
        if (!test(text[i])) {
            return false;
        }
    }
    return true;
}

bool IsOctalDigit(char c) {
    return c >= '0' && c <= '7';
}

bool IsHexDigit(char c) {
    return IsDigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

bool OneOf(const std::string& text, std::initializer_list<const char*> words) {
    for (const char* word : words) {
        if (text == word) {
            return true;
        }
    }
    return false;
}

// [-+]?(digits)?.(digits)?([eE][-+]?digits)?  with a dot and at least one digit before the exponent
bool IsFloat(const std::string& text) {
    size_t i = text[0] == '-' || text[0] == '+' ? 1 : 0;
    size_t digits = 0;
    while (i < text.size() && IsDigit(text[i])) {
        i++, digits++;
    }
    if (i >= text.size() || text[i] != '.') {
        return false;
    }
    i++;
    while (i < text.size() && IsDigit(text[i])) {
        i++, digits++;
    }
    if (digits == 0) {
        return false;
    }
    if (i < text.size() && (text[i] == 'e' || text[i] == 'E')) {
        i++;
        if (i < text.size() && (text[i] == '-' || text[i] == '+')) {
            i++;
        }
        if (i >= text.size() || !AllOf(text, i, IsDigit)) {
            return false;
        }
        return true;
    }
    return i == text.size();
}


} // namespace

Json ResolveYamlScalar(const std::string& text) {
    if (text.empty() || text == "~" || OneOf(text, { "null", "Null", "NULL" })) {
        return nullptr;
    }
    if (OneOf(text, { "true", "True", "TRUE", "yes", "Yes", "YES", "on", "On", "ON" })) {
        return true;
    }
    if (OneOf(text, { "false", "False", "FALSE", "no", "No", "NO", "off", "Off", "OFF" })) {
        return false;
    }
    const bool signedNumber = text[0] == '-' || text[0] == '+';
    const std::string digits = signedNumber ? text.substr(1) : text;
    if (!digits.empty() && AllOf(digits, 0, IsDigit)) {
        const bool leadingZero = digits.size() > 1 && digits[0] == '0';
        if (leadingZero && !AllOf(digits, 1, IsOctalDigit)) {
            return text;
        }
        const double magnitude = std::strtod(digits.c_str(), nullptr);
        if (magnitude >= 9.2e18) {
            return std::strtod(text.c_str(), nullptr);
        }
        const long long value = std::strtoll(digits.c_str(), nullptr, leadingZero ? 8 : 10);
        return static_cast<int64_t>(text[0] == '-' ? -value : value);
    }
    if (digits.size() > 2 && digits[0] == '0' && (digits[1] == 'x' || digits[1] == 'X') && AllOf(digits, 2, IsHexDigit) &&
        digits.size() <= 17) {
        const long long value = static_cast<long long>(std::strtoull(digits.c_str() + 2, nullptr, 16));
        return static_cast<int64_t>(text[0] == '-' ? -value : value);
    }
    if (IsFloat(text)) {
        return std::strtod(text.c_str(), nullptr);
    }
    return text;
}


std::string TrimYaml(const std::string& text) {
    const size_t begin = text.find_first_not_of(" \t");
    if (begin == std::string::npos) {
        return "";
    }
    return text.substr(begin, text.find_last_not_of(" \t") - begin + 1);
}

bool StartsYamlReserved(const std::string& text) {
    return text.find_first_of("&*!|>") == 0;
}

std::string YamlReservedMessage(const std::string& text) {
    if (text[0] == '|' || text[0] == '>') {
        return "block scalars (| and >) are not supported";
    }
    return "anchors, aliases and tags are not supported";
}


} // namespace Archipelia
