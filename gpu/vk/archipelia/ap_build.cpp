// Archipelia: seed build.
#include "ap_build.h"
#include "ap_settings.h"

namespace ap {
namespace fs = std::filesystem;

std::string mod_folder_name(const std::string& seed_key) { return "~Archipelia " + seed_key; }

std::vector<std::string> build_args(const std::string& patch, const std::string& game_folder,
                                    const std::string& mods_folder, const std::string& seed_key) {
    return {"ap-build", patch, (fs::path(game_folder) / "romfs").string(), mods_folder, mod_folder_name(seed_key),
            "--host", "nx2navi"};
}

std::string seed_key_of_patch(const std::string& name) { return fs::path(name).stem().string(); }

bool Build::start(const Paths& paths, const std::string& patch_file, const std::string& game_folder,
                  const std::string& mods_folder, const std::string& seed_key, std::string& error) {
    paths_ = paths; seed_key_ = seed_key; log_.clear(); error_.clear(); ok_ = false;
    if (paths.ootrr_exe.empty()) { error = "ARCHIPELIA_OOTRR_EXE is not set"; return false; }
    proc_ = Process::spawn(paths.ootrr_exe.string(), build_args(patch_file, game_folder, mods_folder, seed_key), error);
    return proc_ != nullptr;
}

bool Build::poll(std::string& out) {
    out.clear();
    if (!proc_) return false;
    int code = 0;
    bool done = proc_->finished(code);
    out = proc_->read();   // after finished(): everything the child wrote is in the pipe
    log_ += out;
    if (!done) return true;
    if (code == 0 && write_text_atomic(paths_.next_mod, mod_folder_name(seed_key_) + "\n")) ok_ = true;
    else error_ = code == 0 ? "cannot write " + paths_.next_mod.string() : "ootrr ap-build failed (exit " + std::to_string(code) + ")";
    proc_.reset();
    return false;
}
}  // namespace ap
