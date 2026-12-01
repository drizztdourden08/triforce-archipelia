// Archipelia: runs `ootrr ap-build "<patch>" "<game>/romfs" "<mods folder>" "~Archipelia <seed_key>" --host nx2navi`,
// captures the output, writes next-mod.txt on exit 0. No game data is handled here: ootrr reads the owner's own romfs.
#pragma once
#include <memory>
#include <string>
#include <vector>
#include "ap_paths.h"
#include "ap_proc.h"

namespace ap {
std::string mod_folder_name(const std::string& seed_key);                 // "~Archipelia <seed_key>"
std::vector<std::string> build_args(const std::string& patch, const std::string& game_folder,
                                    const std::string& mods_folder, const std::string& seed_key);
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
    std::unique_ptr<Process> proc_;
    Paths paths_;
    std::string seed_key_, log_, error_;
    bool ok_ = false;
};
}
