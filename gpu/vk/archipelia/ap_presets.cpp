// Archipelia: preset list.
#include "ap_presets.h"
#include "ap_settings.h"
#include <algorithm>
#include <nlohmann/json.hpp>

namespace ap {
namespace fs = std::filesystem;

std::vector<std::string> list_presets(const fs::path& presets, std::string* error) {
    std::vector<std::string> out;
    if (presets.empty()) return out;
    std::error_code ec;
    if (fs::is_directory(presets, ec)) {
        for (fs::directory_iterator it(presets, ec), end; !ec && it != end; it.increment(ec))
            if (it->path().extension() == ".json") out.push_back(it->path().stem().string());
        std::sort(out.begin(), out.end());
        return out;
    }
    std::string text;
    if (!read_text_file(presets, text)) { if (error) *error = "cannot read " + presets.string(); return out; }
    auto j = nlohmann::json::parse(text, nullptr, false);
    if (j.is_object()) {
        for (auto it = j.begin(); it != j.end(); ++it) out.push_back(it.key());
    } else if (j.is_array()) {
        for (const auto& e : j) {
            if (e.is_string()) out.push_back(e.get<std::string>());
            else if (e.is_object() && e.contains("id") && e["id"].is_string()) out.push_back(e["id"].get<std::string>());
            else if (e.is_object() && e.contains("name") && e["name"].is_string()) out.push_back(e["name"].get<std::string>());
        }
    } else if (error) {
        *error = presets.string() + " is not valid JSON";
    }
    return out;
}
}  // namespace ap
