// Archipelia: where our files live under <game>/archipelia/, and the pinned OOTRR exe.
#pragma once
#include <filesystem>
#include <string>

namespace ap {
struct Paths {
    std::filesystem::path root, settings_ini, seats_json, patches, rooms, next_mod, data_packages;
    std::filesystem::path ootrr_exe;   // from env ARCHIPELIA_OOTRR_EXE; empty when unset
    std::filesystem::path presets;     // presets.json or a presets folder next to the exe; empty when not found (P4 records the real one)
};
Paths make_paths(const std::string& game_folder, const std::string& ootrr_exe_env);   // pure: no disk access beyond exists()
std::string env_ootrr_exe();                                                           // getenv("ARCHIPELIA_OOTRR_EXE")
}
