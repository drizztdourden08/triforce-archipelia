// Archipelia: the received items kept on disk (see trk_received.h)
#include "trk_received.h"
#include <cctype>
#include <sstream>
#include "../ap_settings.h"

namespace ap::trk {
namespace {
constexpr const char* kFile = "received.txt";
constexpr const char* kHeader = "received-items 1";
}

std::filesystem::path run_dir(const Paths& paths, const std::string& seed_key) {
    std::string name;
    for (char c : seed_key) name += (std::isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.') ? c : '_';
    if (name.empty() || name == "." || name == "..") name = "_";
    return paths.root / "tracker" / "runs" / name;
}

void received_save(const std::filesystem::path& dir, const std::vector<std::string>& names) {
    std::string text = std::string(kHeader) + "\ncount " + std::to_string(names.size()) + "\n";
    for (const std::string& n : names) text += n + "\n";
    write_text_atomic(dir / kFile, text);   // (a failed write leaves the old file: the next arrival writes it again)
}

std::vector<std::string> received_load(const std::filesystem::path& dir) {
    std::string text;
    if (!read_text_file(dir / kFile, text)) return {};
    std::istringstream in(text);
    std::string line;
    if (!std::getline(in, line) || line != kHeader) return {};
    if (!std::getline(in, line) || line.rfind("count ", 0) != 0) return {};
    size_t count = 0;
    try {
        size_t used = 0;
        count = std::stoull(line.substr(6), &used);
        if (used != line.size() - 6) return {};
    } catch (...) { return {}; }
    std::vector<std::string> names;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        names.push_back(line);
    }
    return names.size() == count ? names : std::vector<std::string>();
}
}
