// Archipelia: finds the pinned OOTRR program the in-game tabs run.
#pragma once
#include <filesystem>
#include <string>

namespace ap {
// The program to run: env ARCHIPELIA_OOTRR_EXE when set and not empty (the launcher's Play, a test's own), else the launcher's
// install at <game>/randomizer/ootrr/<pin version>/ootrr(.exe) when its .triforce-ootrr stamp holds the pinned archive's SHA-256.
// Empty when neither. The disk is read once per game folder.
std::string ootrr_exe(const std::string& game_folder);
// Pure: the installed program's path when `stamp_text` (the stamp file's content) matches `pinned_sha256` and the exe exists.
std::filesystem::path installed_ootrr(const std::filesystem::path& game_folder, const std::string& stamp_text, const std::string& pinned_sha256);
}
