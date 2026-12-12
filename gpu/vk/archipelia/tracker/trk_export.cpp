// Archipelia: the seed's logic world from `ootrr ap-export` (see trk_export.h)
#include "trk_export.h"
#include <fstream>
#include <iterator>
#include <nlohmann/json.hpp>
#include "../lobby/lobby_uploads.h"

namespace ap::trk {
namespace fs = std::filesystem;

namespace {
std::string build_of(const fs::path& exe) {
    std::error_code ec;
    const auto size = fs::file_size(exe, ec);
    if (ec) return {};
    const auto time = fs::last_write_time(exe, ec).time_since_epoch().count();
    return std::to_string(size) + ":" + std::to_string(static_cast<long long>(time));   /* libc++ file_clock counts in __int128 */
}

std::string last_line(const std::string& log) {
    size_t end = log.find_last_not_of("\r\n \t");
    if (end == std::string::npos) return {};
    const size_t start = log.find_last_of('\n', end);
    return log.substr(start == std::string::npos ? 0 : start + 1, end - (start == std::string::npos ? 0 : start + 1) + 1);
}
}

bool Export::start(const fs::path& exe, const fs::path& cache_dir, const std::string& settings, const std::string& seed,
                   std::string& error) {
    proc_.reset(), ok_ = false, error_.clear(), log_.clear();
    if (exe.empty()) { error = "No OOTRR app was found: the Tracker needs it for the seed's logic."; return false; }
    const std::string key_text = settings + '\0' + seed + '\0' + build_of(exe);
    const std::string key = Archipelia::Lobby::Sha256Hex(key_text.data(), key_text.size()).substr(0, 20);
    std::error_code ec;
    fs::create_directories(cache_dir, ec);
    out_ = cache_dir / (key + ".json");
    held_ = cache_dir / (key + ".settings");
    if (fs::is_regular_file(out_, ec)) { load(); return true; }
    {   // (a settings string that excludes many locations is too long for a command line)
        std::ofstream f(held_, std::ios::binary);
        f << settings;
        if (!f) { error = "Cannot write " + held_.string() + "."; return false; }
    }
    proc_ = Process::spawn(exe.string(), {"ap-export", "--settings", "@" + held_.string(), "--seed", seed, "--out", out_.string()}, error);
    if (!proc_) { fs::remove(held_, ec); return false; }
    return true;
}

bool Export::poll() {
    if (!proc_) return false;
    int code = 0;
    const bool done = proc_->finished(code);
    log_ += proc_->read();
    if (!done) return true;
    proc_.reset();
    std::error_code ec;
    fs::remove(held_, ec);
    if (code != 0 || !fs::is_regular_file(out_, ec)) {
        const std::string said = last_line(log_);
        error_ = "OOTRR could not export this seed's logic: " + (said.empty() ? "exit code " + std::to_string(code) : said);
        return false;
    }
    load();
    return false;
}

void Export::load() {
    std::ifstream f(out_, std::ios::binary);
    const std::string text{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
    const nlohmann::json raw = nlohmann::json::parse(text, nullptr, false);
    ok_ = parse_bundle(raw, bundle_, error_);
    if (!ok_) {   // (a damaged cache: the next start exports again)
        std::error_code ec;
        fs::remove(out_, ec);
    }
}
}
