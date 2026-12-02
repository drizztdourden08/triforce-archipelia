// Archipelia: where our files live under <game>/archipelia/, and the pinned OOTRR exe.
#pragma once
#include <filesystem>
#include <string>

namespace ap {
struct Paths {
    std::filesystem::path root, settings_ini, seats_json, patches, rooms, next_mod, data_packages, resume;   // resume: written when a build ends with a restart
    std::filesystem::path ootrr_exe;   // ootrr_exe(game_folder) (ap_ootrr.h); empty when none is found
};
Paths make_paths(const std::string& game_folder, const std::string& ootrr_exe_env);   // pure: no disk access beyond exists()
bool reconnect_pending(const std::string& game_folder);                                    // the resume marker is there
std::string env_ootrr_exe();                                                           // getenv("ARCHIPELIA_OOTRR_EXE"); ootrr_exe() adds the launcher's install
}
