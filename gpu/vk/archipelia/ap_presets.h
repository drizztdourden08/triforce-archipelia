// Archipelia: the preset ids offered on the options screen, read from the pinned OOTRR's own `settings-dump`.
#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace ap {
// Pure: the dump's top-level "presets" array. Keeps entries whose "settings" is an object, orders them by integer "order"
// (missing = 0, stable) and returns their "id" strings (empty ids skipped). Invalid JSON or no array: empty, and `error` says why.
std::vector<std::string> presets_from_dump(const std::string& json_text, std::string* error = nullptr);

// Runs `<ootrr_exe> settings-dump --compact` (15 s at most) and returns presets_from_dump of its output. Blocks: call it off the
// render thread. An empty exe gives an empty list and no error; a failed run or a timeout gives an empty list and an error text.
std::vector<std::string> load_presets(const std::filesystem::path& ootrr_exe, std::string* error = nullptr);
}
