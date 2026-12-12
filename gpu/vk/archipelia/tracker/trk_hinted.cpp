// Archipelia: the hinted checks kept on disk (see trk_hinted.h)
#include "trk_hinted.h"
#include <sstream>
#include "../ap_settings.h"

namespace ap::trk {
namespace {
constexpr const char* kFile = "hinted.txt";
constexpr const char* kHeader = "hinted-locations 1";
}

void hinted_save(const std::filesystem::path& dir, const std::string& slot, const std::set<int64_t>& ids) {
    std::string text = std::string(kHeader) + "\nslot " + slot + "\ncount " + std::to_string(ids.size()) + "\n";
    for (int64_t id : ids) text += std::to_string(id) + "\n";
    write_text_atomic(dir / kFile, text);
}

std::set<int64_t> hinted_load(const std::filesystem::path& dir, const std::string& slot) {
    std::string text;
    if (slot.empty() || !read_text_file(dir / kFile, text)) return {};
    std::istringstream in(text);
    std::string line;
    const auto next = [&](const char* tag) {
        if (!std::getline(in, line)) return false;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        return line.rfind(tag, 0) == 0;
    };
    if (!next(kHeader) || line != kHeader) return {};
    if (!next("slot ") || line.substr(5) != slot) return {};
    size_t count = 0;
    try {
        if (!next("count ")) return {};
        size_t used = 0;
        count = std::stoull(line.substr(6), &used);
        if (used != line.size() - 6) return {};
    } catch (...) { return {}; }
    std::set<int64_t> ids;
    while (std::getline(in, line)) {
        try {
            size_t used = 0;
            const int64_t id = std::stoll(line, &used);
            if (used != line.size() && !(used + 1 == line.size() && line.back() == '\r')) return {};
            if (id > 0) ids.insert(id);
        } catch (...) { return {}; }
    }
    return ids.size() == count ? ids : std::set<int64_t>();
}
}
