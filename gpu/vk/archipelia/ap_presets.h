// Archipelia: the preset ids offered on the options screen, read from the pinned OOTRR's presets (path from ap_paths).
#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace ap {
// A presets.json object (its keys), a presets.json array (strings, or objects with "id" or "name"), or a folder (the
// *.json stems). Empty when the path is empty or unreadable; `error` then says why (empty path: no error text).
std::vector<std::string> list_presets(const std::filesystem::path& presets, std::string* error = nullptr);
}
