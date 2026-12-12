// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/WorldProof.cpp (our own code).
#include "lobby_zip.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>

#include <nlohmann/json.hpp>

#include "lobby_inflate.h"

namespace Archipelia::Lobby {

namespace {

constexpr size_t kMaxManifestBytes = 1 << 20;
constexpr uint32_t kEndSignature = 0x06054b50;
constexpr uint32_t kCentralSignature = 0x02014b50;
constexpr uint32_t kLocalSignature = 0x04034b50;

uint32_t Le(const std::string& z, size_t at, size_t bytes) {
    if (at + bytes > z.size()) {
        throw std::runtime_error("The zip file is not valid.");
    }
    uint32_t value = 0;
    for (size_t i = 0; i < bytes; ++i) {
        value |= static_cast<uint32_t>(static_cast<unsigned char>(z[at + i])) << (8 * i);
    }
    return value;
}

size_t FindEnd(const std::string& z) {
    if (z.size() >= 22) {
        const size_t lowest = z.size() > 22 + 65535 ? z.size() - (22 + 65535) : 0;
        for (size_t at = z.size() - 21; at-- > lowest;) { // from size-22 down to lowest
            if (Le(z, at, 4) == kEndSignature) {
                return at;
            }
        }
    }
    throw std::runtime_error("The zip file is not valid.");
}

std::string Inflate(const std::string& z, size_t at, uint32_t method, uint32_t packed, uint32_t unpacked, size_t maxBytes) {
    if (at + packed > z.size() || unpacked > maxBytes) {
        throw std::runtime_error("A zip entry is damaged or too large.");
    }
    if (method == 0) {
        return z.substr(at, packed);
    }
    if (method != 8) {
        throw std::runtime_error("The zip file uses an unsupported compression.");
    }
    std::string out, error;
    if (!InflateRaw(reinterpret_cast<const uint8_t*>(z.data() + at), packed, unpacked, &out, &error) || out.size() != unpacked) {
        throw std::runtime_error("A zip entry could not be decompressed.");
    }
    return out;
}

// The manifest is <package>/archipelago.json: one folder level, as Archipelago requires of an apworld.
bool IsManifestName(const std::string& name) {
    const std::string tail = "/archipelago.json";
    return name.size() > tail.size() && name.compare(name.size() - tail.size(), tail.size(), tail) == 0 &&
           std::count(name.begin(), name.end(), '/') == 1;
}

// The first entry whose name `match` accepts, inflated (at most maxBytes): true and `name`/`data` filled; false when no
// entry matches. Throws on a damaged zip.
template <typename Match>
bool FindEntry(const std::string& z, Match match, size_t maxBytes, std::string* name, std::string* data) {
    const size_t end = FindEnd(z);
    const uint32_t entries = Le(z, end + 10, 2);
    size_t at = Le(z, end + 16, 4);
    for (uint32_t i = 0; i < entries; ++i) {
        if (Le(z, at, 4) != kCentralSignature) {
            break;
        }
        const uint32_t method = Le(z, at + 10, 2);
        const uint32_t packed = Le(z, at + 20, 4);
        const uint32_t unpacked = Le(z, at + 24, 4);
        const uint32_t nameLength = Le(z, at + 28, 2);
        const uint32_t extraLength = Le(z, at + 30, 2);
        const uint32_t commentLength = Le(z, at + 32, 2);
        const size_t local = Le(z, at + 42, 4);
        if (at + 46 + nameLength > z.size()) {
            break;
        }
        *name = z.substr(at + 46, nameLength);
        at += 46 + nameLength + extraLength + commentLength;
        if (!match(*name)) {
            continue;
        }
        if (Le(z, local, 4) != kLocalSignature) {
            throw std::runtime_error("The zip file is not valid.");
        }
        const size_t data_at = local + 30 + Le(z, local + 26, 2) + Le(z, local + 28, 2);
        *data = Inflate(z, data_at, method, packed, unpacked, maxBytes);
        return true;
    }
    return false;
}

} // namespace

bool ReadWorldManifest(const std::string& z, WorldManifest* out, std::string* error) {
    try {
        std::string name, text;
        if (!FindEntry(z, IsManifestName, kMaxManifestBytes, &name, &text)) {
            throw std::runtime_error("The apworld has no <package>/archipelago.json.");
        }
        const nlohmann::json manifest = nlohmann::json::parse(text, nullptr, false);
        if (!manifest.is_object() || !manifest.contains("game") || !manifest.at("game").is_string() ||
            !manifest.contains("world_version") || !manifest.at("world_version").is_string()) {
            throw std::runtime_error("archipelago.json of the apworld has no game or world_version.");
        }
        out->game = manifest.at("game").get<std::string>();
        out->worldVersion = manifest.at("world_version").get<std::string>();
        out->module = name.substr(0, name.find('/'));
        return true;
    } catch (const std::exception& e) {
        *error = e.what();
        return false;
    }
}

bool ReadZipEntry(const std::string& z, const std::function<bool(const std::string&)>& match, size_t maxBytes,
                  std::string* name, std::string* data, std::string* error) {
    try {
        if (FindEntry(z, match, maxBytes, name, data)) {
            return true;
        }
        *error = "The zip file has no such entry.";
    } catch (const std::exception& e) {
        *error = e.what();
    }
    return false;
}

bool ReadZipEntry(const std::string& z, const std::string& entry, size_t maxBytes, std::string* out, std::string* error) {
    try {
        std::string name;
        if (FindEntry(z, [&entry](const std::string& n) { return n == entry; }, maxBytes, &name, out)) {
            return true;
        }
        *error = "The zip file has no " + entry + ".";
    } catch (const std::exception& e) {
        *error = e.what();
    }
    return false;
}

} // namespace Archipelia::Lobby
