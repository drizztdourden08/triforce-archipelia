// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/WorldProof.cpp (our own code).
#include "lobby_worldproof.h"

#include <algorithm>
#include <fstream>
#include <iterator>

namespace Archipelia::Lobby {

namespace {

namespace fs = std::filesystem;

bool ReadFile(const fs::path& path, std::string* out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return false;
    }
    out->assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return !file.bad();
}

// The builds manifest names its files; they must sit in the archipelia/ folder itself, never elsewhere.
bool IsPlainFileName(const std::string& name) {
    return !name.empty() && name != "." && name != ".." && name.find_first_of("/\\:") == std::string::npos;
}

// The build of the manifest for `archipelagoVersion`, null when there is none. `listed` gets the versions it has.
const nlohmann::json* FindBuild(const nlohmann::json& manifest, const std::string& archipelagoVersion,
                                std::string* listed) {
    const nlohmann::json* found = nullptr;
    if (!manifest.contains("builds") || !manifest.at("builds").is_array()) {
        return nullptr;
    }
    for (const nlohmann::json& build : manifest.at("builds")) {
        if (!build.is_object() || !build.contains("archipelagoVersion") || !build.at("archipelagoVersion").is_string()) {
            continue;
        }
        const std::string version = build.at("archipelagoVersion").get<std::string>();
        *listed += (listed->empty() ? "" : ", ") + version;
        if (found == nullptr && version == archipelagoVersion) {
            found = &build;
        }
    }
    return found;
}

std::string StringField(const nlohmann::json& object, const char* key) {
    return object.contains(key) && object.at(key).is_string() ? object.at(key).get<std::string>() : std::string();
}

} // namespace

LoadedWorld LoadBundledWorld(const fs::path& archipeliaDir, const std::string& archipelagoVersion,
                             const std::string& manifestName) {
    LoadedWorld world;
    const fs::path indexPath = archipeliaDir / manifestName;
    std::string indexText;
    if (!ReadFile(indexPath, &indexText) || indexText.empty()) {
        world.error = "The builds manifest " + manifestName + " is missing from " +
                      archipeliaDir.string() + ". Reinstall the game or its archipelia folder.";
        return world;
    }
    const nlohmann::json index = nlohmann::json::parse(indexText, nullptr, false);
    if (!index.is_object()) {
        world.error = "The builds manifest " + manifestName + " is not valid JSON.";
        return world;
    }
    std::string listed;
    const nlohmann::json* build = FindBuild(index, archipelagoVersion, &listed);
    if (build == nullptr) {
        world.error = "The builds manifest has no apworld for Archipelago " + archipelagoVersion + " (it lists: " +
                      (listed.empty() ? "nothing" : listed) + ").";
        return world;
    }
    const std::string fileName = StringField(*build, "file");
    const std::string wantedSha = StringField(*build, "sha256");
    const std::string bundleName = StringField(*build, "bundle");
    if (!IsPlainFileName(fileName) || wantedSha.empty() || (!bundleName.empty() && !IsPlainFileName(bundleName))) {
        world.error = std::string("The builds manifest entry for Archipelago ") + archipelagoVersion +
                      " has no usable file or sha256.";
        return world;
    }

    const fs::path path = archipeliaDir / fileName;
    world.path = path.string();
    std::string bytes;
    if (!ReadFile(path, &bytes) || bytes.empty()) {
        world.error = "The apworld " + fileName + " named by the builds manifest is missing from " +
                      archipeliaDir.string() + ".";
        return world;
    }
    if (Sha256Hex(bytes.data(), bytes.size()) != wantedSha) {
        world.error = "The apworld " + fileName + " does not match the sha256 of the builds manifest. Reinstall it.";
        return world;
    }
    WorldManifest manifest;
    if (!ReadWorldManifest(bytes, &manifest, &world.error)) {
        return world;
    }
    world.file = MakeUploadFile(UploadKind::World, std::move(bytes));
    world.entry.game = manifest.game;
    world.entry.module = manifest.module;
    world.entry.worldVersion = manifest.worldVersion;
    world.entry.sha256 = world.file.sha256;
    world.entry.size = world.file.size;

    std::string bundleText;
    // No bundle file = no proof: the world is unlisted (the lobby may still take it with allowUnlisted).
    if (!bundleName.empty() && ReadFile(archipeliaDir / bundleName, &bundleText)) {
        nlohmann::json bundle = nlohmann::json::parse(bundleText, nullptr, false);
        if (bundle.is_object()) {
            world.entry.proofBundle = std::move(bundle);
            world.hasProof = true;
        } else {
            world.proofError = "The Sigstore bundle " + bundleName + " is not valid JSON.";
        }
    }
    world.found = true;
    return world;
}

LoadedBuilds LoadBundledBuilds(const fs::path& archipeliaDir, const std::string& manifestName) {
    LoadedBuilds out;
    std::string indexText;
    if (!ReadFile(archipeliaDir / manifestName, &indexText) || indexText.empty()) {
        out.error = "The builds manifest " + manifestName + " is missing from " + archipeliaDir.string() +
                    ". Reinstall the game or its archipelia folder.";
        return out;
    }
    const nlohmann::json index = nlohmann::json::parse(indexText, nullptr, false);
    if (!index.is_object()) {
        out.error = "The builds manifest " + manifestName + " is not valid JSON.";
        return out;
    }
    out.minimumAp = StringField(index, "minimumAp");
    out.maximumAp = StringField(index, "maximumAp");
    if (!index.contains("builds") || !index.at("builds").is_array()) {
        out.error = "The builds manifest lists no builds.";
        return out;
    }
    for (const nlohmann::json& build : index.at("builds")) {
        const std::string version = build.is_object() ? StringField(build, "archipelagoVersion") : std::string();
        if (version.empty()) {
            continue;
        }
        LoadedWorld world = LoadBundledWorld(archipeliaDir, version, manifestName);
        if (world.found) {
            out.worlds.emplace(version, std::move(world));
        } else if (out.error.empty()) {
            out.error = world.error;
        }
    }
    if (!out.worlds.empty()) {
        out.error.clear();
    } else if (out.error.empty()) {
        out.error = "The builds manifest lists no usable build.";
    }
    return out;
}

} // namespace Archipelia::Lobby
