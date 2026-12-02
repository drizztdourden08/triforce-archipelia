// Archipelia: runs `ootrr ap-build "<patch>" "<game>/romfs" "<mods folder>" "Archipelia <seed_key>" --host nx2navi`
// (OOTRR refuses a "~" in the name), renames the folder to "~Archipelia <seed_key>" and writes next-mod.txt on exit 0.
// Captures the output. No game data is handled here: ootrr reads the owner's own romfs.
#pragma once
#include <memory>
#include <string>
#include <vector>
#include "ap_paths.h"
#include "ap_proc.h"

namespace ap {
std::string build_folder_name(const std::string& seed_key);               // "Archipelia <seed_key>": what OOTRR accepts
std::string mod_folder_name(const std::string& seed_key);                 // "~Archipelia <seed_key>": what the mod switch knows
std::vector<std::string> build_args(const std::string& patch, const std::string& game_folder,
                                    const std::string& mods_folder, const std::string& seed_key);
bool mod_installed(const std::string& mods_folder, const std::string& seed_key);   // its "~Archipelia <seed_key>" folder is in the mods folder
std::string active_seed_key(const std::string& mods_folder);                  // the seed key of the "~Archipelia <seed_key>" folder in the mods folder (a "-" one is off); empty when none
std::string seed_key_of_patch(const std::string& patch_name);             // the file stem of "<seed_key>.apootrr"

class Build {
public:
    // false with `error` set when the exe is missing or cannot start
    bool start(const Paths& paths, const std::string& patch_file, const std::string& game_folder,
               const std::string& mods_folder, const std::string& seed_key, std::string& error);
    // pumps the output; returns true while running. When it turns false, ok() says how it ended.
    bool poll(std::string& new_output);
    bool ok() const { return ok_; }
    const std::string& error() const { return error_; }
    const std::string& log() const { return log_; }
private:
    bool rename_built(std::string& error) const;   // "Archipelia <key>" to "~Archipelia <key>" in the mods folder
    std::unique_ptr<Process> proc_;
    Paths paths_;
    std::string mods_folder_, seed_key_, log_, error_;
    bool ok_ = false;
};
}
