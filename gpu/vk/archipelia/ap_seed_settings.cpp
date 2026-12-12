// Archipelia: an Archipelago seed's settings beside its mod (see ap_seed_settings.h)
#include "ap_seed_settings.h"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <nlohmann/json.hpp>
#include "ap_build.h"
#include "ap_settings.h"   // write_text_atomic
#include "lobby/lobby_zip.h"

namespace ap {
namespace fs = std::filesystem;
using nlohmann::json;

static constexpr size_t kMaxPatchJson = 64u << 20;   // patch.json: about 120 KB for a slot; far below this

std::string seed_settings_path(const std::string& mods_folder, const std::string& seed_key) {
    return (fs::path(mods_folder) / mod_folder_name(seed_key) / "ootrr" / "settings.json").string();
}

bool patch_json_text(const std::string& patch_bytes, std::string& text, std::string& error) {
    return Archipelia::Lobby::ReadZipEntry(patch_bytes, "patch.json", kMaxPatchJson, &text, &error);
}

bool patch_json_of_file(const std::string& file, std::string& text, std::string& error) {
    std::ifstream f(fs::path(file), std::ios::binary);
    if (!f) { error = "the patch " + file + " could not be read"; return false; }
    const std::string bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    return patch_json_text(bytes, text, error);
}

bool patch_settings_of(const std::string& patch_json, const std::string& seed_key, std::string& settings, std::string& error) {
    const json root = json::parse(patch_json, nullptr, false);
    if (root.is_discarded() || !root.is_object()) { error = "the patch's patch.json could not be read"; return false; }
    if (!seed_key.empty() && (!root.contains("seed_key") || !root["seed_key"].is_string() || root["seed_key"].get<std::string>() != seed_key)) {
        error = "the patch is not the seed " + seed_key + "'s";
        return false;
    }
    if (!root.contains("settings") || !root["settings"].is_string() || root["settings"].get<std::string>().empty()) {
        error = "the patch has no settings string";
        return false;
    }
    settings = root["settings"].get<std::string>();
    return true;
}

bool patch_settings_string(const std::string& patch_bytes, const std::string& seed_key, std::string& settings, std::string& error) {
    std::string text;
    return patch_json_text(patch_bytes, text, error) && patch_settings_of(text, seed_key, settings, error);
}

/// The patches folder's .apootrr of that seed and its settings string; empty when there is none
static fs::path find_patch(const std::string& patches_folder, const std::string& seed_key, std::string& settings) {
    std::error_code ec;
    for (fs::directory_iterator it(patches_folder, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec) || it->path().extension() != ".apootrr") continue;
        std::string text, why;
        if (patch_json_of_file(it->path().string(), text, why) && patch_settings_of(text, seed_key, settings, why)) return it->path();
    }
    return {};
}

std::string seed_patch_file(const std::string& patches_folder, const std::string& picked, const std::string& seed_key) {
    const fs::path named = fs::path(patches_folder) / (picked.empty() ? seed_key + ".apootrr" : picked);
    std::string text, settings, why;
    if (patch_json_of_file(named.string(), text, why) && patch_settings_of(text, seed_key, settings, why)) return named.string();
    const fs::path found = seed_key.empty() ? fs::path() : find_patch(patches_folder, seed_key, settings);
    return (found.empty() ? named : found).string();
}

bool find_patch_settings(const std::string& patches_folder, const std::string& seed_key, std::string& settings, std::string& error) {
    if (!find_patch(patches_folder, seed_key, settings).empty()) return true;
    error = "no patch of the seed " + seed_key + " in " + patches_folder;
    return false;
}

bool decoded_settings_text(const std::string& output, std::string& text, std::string& error) {
    const size_t a = output.find('{'), b = output.rfind('}');
    const json root = a != std::string::npos && b != std::string::npos && b > a ? json::parse(output.substr(a, b - a + 1), nullptr, false) : json();
    if (root.is_discarded() || !root.is_object() || !root.contains("settings") || !root["settings"].is_object()) {
        error = "the randomizer's decoded settings could not be read";
        return false;
    }
    text = root["settings"].dump(2) + "\n";
    return true;
}

bool SeedSettings::start(const std::string& ootrr_exe, const std::string& patches_folder, const std::string& seed_key, std::string& error) {
    if (ootrr_exe.empty()) { error = "ARCHIPELIA_OOTRR_EXE is not set"; return false; }
    std::string settings;
    if (!find_patch_settings(patches_folder, seed_key, settings, error)) return false;
    output_.clear();
    proc_ = Process::spawn(ootrr_exe, {"settings-dump", "--decode", settings, "--compact"}, error);
    return proc_ != nullptr;
}

bool SeedSettings::finish(std::string& said) {
    int code = 0;
    const bool done = proc_->finished(code);
    output_ += proc_->read();   // (after finished(): everything the child wrote is in the pipe)
    if (!done) return false;
    proc_.reset();
    std::string text, error;
    if (code != 0) error = "ootrr settings-dump --decode failed (exit " + std::to_string(code) + ")";
    else if (decoded_settings_text(output_, text, error) && !write_text_atomic(path_, text)) error = "cannot write " + path_;
    said = error.empty() ? "The seed's settings are written beside its mod (" + path_ + ")."
                         : "The seed's settings could not be written beside its mod: " + error + ".";
    return true;
}

bool SeedSettings::pump(const std::string& ootrr_exe, const std::string& patches_folder, const std::string& mods_folder,
                        const std::string& seed_key, std::string& said) {
    if (proc_) return finish(said);
    if (seed_key.empty() || tried_ == seed_key || !mod_installed(mods_folder, seed_key)) return false;
    path_ = seed_settings_path(mods_folder, seed_key);
    std::error_code ec;
    if (fs::exists(path_, ec)) { tried_ = seed_key; return false; }
    std::string error;
    const bool started = start(ootrr_exe, patches_folder, seed_key, error);
    if (started) { tried_ = seed_key; return false; }
    if (told_ == seed_key + error) return false;   // (the patch may still be on its way: tried again, said once)
    told_ = seed_key + error;
    said = "The seed's settings could not be read from its patch: " + error + ".";
    return true;
}
}  // namespace ap
