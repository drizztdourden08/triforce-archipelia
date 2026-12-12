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

bool patch_settings_string(const std::string& patch_bytes, const std::string& seed_key, std::string& settings, std::string& error) {
    std::string text;
    if (!Archipelia::Lobby::ReadZipEntry(patch_bytes, "patch.json", kMaxPatchJson, &text, &error)) return false;
    const json root = json::parse(text, nullptr, false);
    if (root.is_discarded() || !root.is_object() || !root.contains("seed_key") || !root["seed_key"].is_string() ||
        root["seed_key"].get<std::string>() != seed_key) {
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

bool find_patch_settings(const std::string& patches_folder, const std::string& seed_key, std::string& settings, std::string& error) {
    std::error_code ec;
    for (fs::directory_iterator it(patches_folder, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec) || it->path().extension() != ".apootrr") continue;
        std::ifstream f(it->path(), std::ios::binary);
        const std::string bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        std::string why;
        if (patch_settings_string(bytes, seed_key, settings, why)) return true;
    }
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
    tried_ = seed_key;
    path_ = seed_settings_path(mods_folder, seed_key);
    std::error_code ec;
    if (fs::exists(path_, ec)) return false;
    std::string error;
    if (start(ootrr_exe, patches_folder, seed_key, error)) return false;
    said = "The seed's settings could not be read from its patch: " + error + ".";
    return true;
}
}  // namespace ap
