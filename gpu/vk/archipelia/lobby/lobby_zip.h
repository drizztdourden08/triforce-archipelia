#pragma once

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/WorldProof.h (our own code).
// The apworld is a zip: this reads its <package>/archipelago.json (game, module folder, world version) from the bytes,
// inflating the one entry with our own decoder (lobby_inflate.h). Pure code: no file or network access.

#ifdef __cplusplus

#include <string>

namespace Archipelia::Lobby {

struct WorldManifest {
    std::string game;
    std::string module; // the package folder inside the zip
    std::string worldVersion;
};

// archipelago.json of an apworld held in memory. false (and `error`) when the zip or the manifest is unreadable.
bool ReadWorldManifest(const std::string& zipBytes, WorldManifest* out, std::string* error);

} // namespace Archipelia::Lobby

#endif // __cplusplus
