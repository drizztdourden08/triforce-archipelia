#pragma once

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/WorldProof.h (our own code).
// The apworld is a zip: this reads its <package>/archipelago.json (game, module folder, world version) from the bytes,
// inflating the one entry with our own decoder (lobby_inflate.h). Pure code: no file or network access.

#ifdef __cplusplus

#include <cstddef>
#include <functional>
#include <string>

namespace Archipelia::Lobby {

struct WorldManifest {
    std::string game;
    std::string module; // the package folder inside the zip
    std::string worldVersion;
};

// archipelago.json of an apworld held in memory. false (and `error`) when the zip or the manifest is unreadable.
bool ReadWorldManifest(const std::string& zipBytes, WorldManifest* out, std::string* error);

// The first entry of a zip held in memory whose name `match` accepts: its name and its bytes (stored or deflated, at most
// `maxBytes`). false (and `error`) when the zip is unreadable or holds no such entry.
bool ReadZipEntry(const std::string& zipBytes, const std::function<bool(const std::string&)>& match, size_t maxBytes,
                  std::string* name, std::string* data, std::string* error);

// One entry of a zip held in memory (its full path inside the zip), inflated, at most maxBytes. false (and `error`) when
// the zip is unreadable, has no such entry or the entry is larger. (An .apootrr patch is a zip: ap_seed_settings.h.)
bool ReadZipEntry(const std::string& zipBytes, const std::string& entry, size_t maxBytes, std::string* out, std::string* error);

} // namespace Archipelia::Lobby

#endif // __cplusplus
