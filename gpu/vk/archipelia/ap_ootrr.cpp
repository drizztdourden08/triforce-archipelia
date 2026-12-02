// Archipelia: finds the pinned OOTRR program (ap_ootrr.h).
#include "ap_ootrr.h"
#include "ap_ootrr_pin.h"
#include "ap_paths.h"
#include <fstream>
#include <mutex>
#include <sstream>

namespace ap {
namespace fs = std::filesystem;
namespace {
#ifdef _WIN32
constexpr const char* kExeName = "ootrr.exe";
constexpr const char* kPinnedSha = kOotrrSha256Windows;
#else
constexpr const char* kExeName = "ootrr";
constexpr const char* kPinnedSha = kOotrrSha256Linux;
#endif

std::string trim(const std::string& s) {
    const char* ws = " \t\r\n";
    const size_t a = s.find_first_not_of(ws);
    return a == std::string::npos ? "" : s.substr(a, s.find_last_not_of(ws) - a + 1);
}

fs::path folder_of(const fs::path& game_folder) { return game_folder / "randomizer" / "ootrr" / kOotrrVersion; }

std::string read_stamp(const fs::path& game_folder) {
    std::ifstream in(folder_of(game_folder) / ".triforce-ootrr", std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}
}  // namespace

fs::path installed_ootrr(const fs::path& game_folder, const std::string& stamp_text, const std::string& pinned_sha256) {
    if (trim(stamp_text) != pinned_sha256) return {};
    const fs::path exe = folder_of(game_folder) / kExeName;
    std::error_code ec;
    return fs::exists(exe, ec) ? exe : fs::path();
}

std::string ootrr_exe(const std::string& game_folder) {
    if (std::string env = env_ootrr_exe(); !env.empty()) return env;
    static std::mutex mu;
    static std::string cached_for, cached;
    static bool have = false;
    std::lock_guard<std::mutex> l(mu);
    if (have && cached_for == game_folder) return cached;
    have = true, cached_for = game_folder;
    cached = game_folder.empty() ? "" : installed_ootrr(game_folder, read_stamp(game_folder), kPinnedSha).string();
    return cached;
}
}  // namespace ap
