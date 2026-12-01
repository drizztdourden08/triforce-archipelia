// Archipelia: paths.
#include "ap_paths.h"
#include <cstdlib>

namespace ap {
namespace fs = std::filesystem;

std::string env_ootrr_exe() {
    const char* v = std::getenv("ARCHIPELIA_OOTRR_EXE");
    return v ? v : "";
}

Paths make_paths(const std::string& game_folder, const std::string& exe_env) {
    Paths p;
    p.root = fs::path(game_folder) / "archipelia";
    p.settings_ini = p.root / "settings.ini";
    p.seats_json = p.root / "seats.json";
    p.patches = p.root / "patches";
    p.rooms = p.root / "rooms";
    p.next_mod = p.root / "next-mod.txt";
    p.data_packages = p.root / "datapackages";
    if (exe_env.empty()) return p;
    p.ootrr_exe = fs::path(exe_env);
    std::error_code ec;
    fs::path dir = p.ootrr_exe.parent_path();
    for (const fs::path& c : {dir / "presets.json", dir / "data" / "presets.json", dir / "presets", dir / "data" / "presets"})
        if (fs::exists(c, ec)) { p.presets = c; break; }
    return p;
}
}  // namespace ap
