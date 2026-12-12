// Archipelia: an Archipelago seed's settings beside its mod, as the launcher's local seeds carry theirs:
// "<mods>/~Archipelia <seed_key>/ootrr/settings.json" ({"<setting id>": value}). The settings string comes from the
// .apootrr patch (a zip, its patch.json "settings"); `ootrr settings-dump --decode <string> --compact` turns it into values.
// The host reads the file (host/archipelia/ap_seedopts.h): a seed whose maps and compasses are removed holds none
// (host/archipelia/ap_mapcompass.h). The game reads only romfs and exefs under a mod, so the file lies there unread.
#pragma once
#include <memory>
#include <string>
#include "ap_proc.h"

namespace ap {
std::string seed_settings_path(const std::string& mods_folder, const std::string& seed_key);
// The one reader of a patch (.apootrr, a zip): patch.json's text from the zip's bytes, or from the file; false (and `error`)
bool patch_json_text(const std::string& patch_bytes, std::string& text, std::string& error);
bool patch_json_of_file(const std::string& file, std::string& text, std::string& error);
// patch.json's "settings" string from its text; with a seed_key, false (and `error`) when the patch is another seed's
bool patch_settings_of(const std::string& patch_json, const std::string& seed_key, std::string& settings, std::string& error);
// patch.json's "settings" string of an .apootrr held in memory; false (and `error`) when it is another seed's or has none
bool patch_settings_string(const std::string& patch_bytes, const std::string& seed_key, std::string& settings, std::string& error);
// The seed's .apootrr in the patches folder: `picked` when it is that seed's, else the one whose patch.json has the seed's
// key, whatever its name. None: the name it is looked for under (picked, or <seed_key>.apootrr), for the reader's error to say
std::string seed_patch_file(const std::string& patches_folder, const std::string& picked, const std::string& seed_key);
// patch_settings_string from the patches folder's .apootrr of that seed
bool find_patch_settings(const std::string& patches_folder, const std::string& seed_key, std::string& settings, std::string& error);
// the file's text from what `settings-dump --decode` printed (log lines around its JSON skipped); false (and `error`)
bool decoded_settings_text(const std::string& output, std::string& text, std::string& error);

class SeedSettings {
public:
    // Called every tick: when the seed's mod is in place without its settings file, reads its patch and starts the decode
    // (once per seed, tried again each time while its patch or the randomizer is missing: forget() after a build replaced the mod folder); polls a running one and writes the file when it ends.
    // `said`: a line for the console when it ends (written, or why not). Returns true when `said` was filled.
    bool pump(const std::string& ootrr_exe, const std::string& patches_folder, const std::string& mods_folder,
              const std::string& seed_key, std::string& said);
    void forget() { tried_.clear(); told_.clear(); }
    bool running() const { return proc_ != nullptr; }

private:
    bool start(const std::string& ootrr_exe, const std::string& patches_folder, const std::string& seed_key, std::string& error);
    bool finish(std::string& said);
    std::unique_ptr<Process> proc_;
    std::string tried_, told_, path_, output_;
};
}
