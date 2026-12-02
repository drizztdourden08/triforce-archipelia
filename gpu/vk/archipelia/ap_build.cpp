// Archipelia: seed build.
#include "ap_build.h"
#include "ap_settings.h"

namespace ap {
namespace fs = std::filesystem;

// Archipelia: OOTRR allows only alphanumerics, space and _ - ! . in the name, so it builds under the plain name and
// poll() renames the folder to our "~" name.
std::string build_folder_name(const std::string& seed_key) { return "Archipelia " + seed_key; }
std::string mod_folder_name(const std::string& seed_key) { return "~" + build_folder_name(seed_key); }

std::vector<std::string> build_args(const std::string& patch, const std::string& game_folder,
                                    const std::string& mods_folder, const std::string& seed_key) {
    return {"ap-build", patch, (fs::path(game_folder) / "romfs").string(), mods_folder, build_folder_name(seed_key),
            "--host", "nx2navi"};
}

bool mod_installed(const std::string& mods_folder, const std::string& seed_key) {
    std::error_code ec;
    return fs::is_directory(fs::path(mods_folder) / mod_folder_name(seed_key), ec);
}
std::string active_seed_key(const std::string& mods_folder) {
    const std::string prefix = mod_folder_name("");
    std::error_code ec;
    for (const fs::directory_entry& e : fs::directory_iterator(mods_folder, ec)) {
        const std::string name = e.path().filename().string();
        if (e.is_directory(ec) && name.size() > prefix.size() && name.compare(0, prefix.size(), prefix) == 0) return name.substr(prefix.size());
    }
    return std::string();
}
std::string seed_key_of_patch(const std::string& name) { return fs::path(name).stem().string(); }

bool Build::start(const Paths& paths, const std::string& patch_file, const std::string& game_folder,
                  const std::string& mods_folder, const std::string& seed_key, std::string& error) {
    paths_ = paths; mods_folder_ = mods_folder; seed_key_ = seed_key; log_.clear(); error_.clear(); ok_ = false;
    if (paths.ootrr_exe.empty()) { error = "ARCHIPELIA_OOTRR_EXE is not set"; return false; }
    proc_ = Process::spawn(paths.ootrr_exe.string(), build_args(patch_file, game_folder, mods_folder, seed_key), error);
    return proc_ != nullptr;
}

bool Build::rename_built(std::string& error) const {
    std::error_code ec;
    const fs::path from = fs::path(mods_folder_) / build_folder_name(seed_key_), to = fs::path(mods_folder_) / mod_folder_name(seed_key_);
    if (!fs::is_directory(from, ec)) { error = "ootrr built no folder " + from.string(); return false; }
    fs::remove_all(to, ec);   // an earlier build of the same seed
    if (ec) { error = "cannot replace " + to.string() + ": " + ec.message(); return false; }
    fs::rename(from, to, ec);
    if (ec) { error = "cannot rename " + from.string() + " to " + to.string() + ": " + ec.message(); return false; }
    return true;
}

bool Build::poll(std::string& out) {
    out.clear();
    if (!proc_) return false;
    int code = 0;
    bool done = proc_->finished(code);
    out = proc_->read();   // after finished(): everything the child wrote is in the pipe
    log_ += out;
    if (!done) return true;
    proc_.reset();
    if (code != 0) { error_ = "ootrr ap-build failed (exit " + std::to_string(code) + ")"; return false; }
    if (!rename_built(error_)) return false;
    if (write_text_atomic(paths_.next_mod, mod_folder_name(seed_key_) + "\n")) ok_ = true;
    else error_ = "cannot write " + paths_.next_mod.string();
    return false;
}
}  // namespace ap
