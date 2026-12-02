#pragma once

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/WorldProof.h (our own code).
// The world entry of `hello`: the apworld the game ships in its archipelia/ folder (picked through the builds manifest
// <manifestName>, ootrr.apworld.json by default), its SHA-256, and the Sigstore bundle (named by the manifest, GitHub artifact attestation of
// the file) that proves the bytes come from our release workflow. The game name, the module and the world version are read from the apworld's own archipelago.json,
// so they cannot drift from the file that is uploaded. No bundle = no proof: the member is "unlisted" on the server.

#ifdef __cplusplus

#include <filesystem>
#include <map>
#include <string>

#include "lobby_messages.h"
#include "lobby_uploads.h"
#include "lobby_zip.h"

namespace Archipelia::Lobby {

inline constexpr const char* kDefaultBuildsManifest = "ootrr.apworld.json";

struct LoadedWorld {
    bool found = false;
    std::string error;     // why the world cannot be used, empty when found
    std::string path;      // the apworld file, for messages
    WorldEntry entry;      // filled for hello (proofBundle null when hasProof is false)
    UploadFile file;       // the bytes to upload when the lobby asks for entry.sha256
    bool hasProof = false;
    std::string proofError; // a bundle was there but unusable (not JSON), empty otherwise
};

// Reads `archipeliaDir`/`manifestName` (the client-kit builds manifest), takes the build whose archipelagoVersion
// is `archipelagoVersion`, loads its `file` and checks the file against the manifest's sha256, then loads its `bundle`
// when that file exists (else the world is unproven). Missing manifest, build or file set `error`.
LoadedWorld LoadBundledWorld(const std::filesystem::path& archipeliaDir, const std::string& archipelagoVersion,
                             const std::string& manifestName = kDefaultBuildsManifest);

// Every build of the manifest that loads, by its Archipelago version, with the manifest's range: `minimumAp` (the floor of
// the world) and `maximumAp` (empty unless the manifest declares one). The builds are the versions tested; the client
// joins any engine in the range and sends the newest build not newer than it (lobby_versions.h). `error` is set when
// the manifest is unusable or no build loads (the first build's error).
struct LoadedBuilds {
    std::string error;
    std::string minimumAp, maximumAp;
    std::map<std::string, LoadedWorld> worlds;
};
LoadedBuilds LoadBundledBuilds(const std::filesystem::path& archipeliaDir,
                               const std::string& manifestName = kDefaultBuildsManifest);

} // namespace Archipelia::Lobby

#endif // __cplusplus
