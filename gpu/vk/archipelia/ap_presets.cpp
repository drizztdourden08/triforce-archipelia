// Archipelia: preset list.
#include "ap_presets.h"
#include "ap_proc.h"
#include <algorithm>
#include <chrono>
#include <nlohmann/json.hpp>
#include <thread>

namespace ap {
namespace fs = std::filesystem;

std::vector<std::string> presets_from_dump(const std::string& json_text, std::string* error) {
    std::vector<std::string> out;
    auto j = nlohmann::json::parse(json_text, nullptr, false);
    if (j.is_discarded() || !j.is_object() || !j.contains("presets") || !j["presets"].is_array()) {
        if (error) *error = "settings-dump has no presets list";
        return out;
    }
    std::vector<std::pair<long long, std::string>> found;
    for (const auto& p : j["presets"]) {
        if (!p.is_object() || !p.contains("settings") || !p["settings"].is_object()) continue;
        if (!p.contains("id") || !p["id"].is_string() || p["id"].get<std::string>().empty()) continue;
        long long order = p.contains("order") && p["order"].is_number_integer() ? p["order"].get<long long>() : 0;
        found.emplace_back(order, p["id"].get<std::string>());
    }
    std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (auto& f : found) out.push_back(std::move(f.second));
    return out;
}

std::vector<std::string> load_presets(const fs::path& ootrr_exe, std::string* error) {
    if (ootrr_exe.empty()) return {};
    std::string err;
    auto proc = Process::spawn(ootrr_exe.string(), {"settings-dump", "--compact"}, err);
    if (!proc) { if (error) *error = err; return {}; }
    std::string text;
    int code = 0;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(15);
    for (;;) {
        text += proc->read();
        if (proc->finished(code)) { text += proc->read(); break; }
        if (std::chrono::steady_clock::now() >= deadline) { if (error) *error = "settings-dump timed out"; return {}; }
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    if (code != 0) { if (error) *error = "settings-dump exited with code " + std::to_string(code); return {}; }
    return presets_from_dump(text, error);
}
}  // namespace ap
