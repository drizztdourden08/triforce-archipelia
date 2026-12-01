// Archipelia: randomizer.json (see rando_store.h).
#include "rando_store.h"
#include "../ap_settings.h"
#include "rando_values.h"

namespace ap::rando {
bool read_store(const std::filesystem::path& file, Stored& out) {
    std::string text;
    if (!read_text_file(file, text)) return false;
    json root = json::parse(text, nullptr, false);
    if (root.is_discarded() || !root.is_object() || !root.contains("values") || !root["values"].is_object()) return false;
    Stored s;
    s.version = root.contains("version") && root["version"].is_number_integer() ? root["version"].get<int>() : 1;
    s.ootrr = root.contains("ootrr") && root["ootrr"].is_string() ? root["ootrr"].get<std::string>() : "";
    s.values = root["values"];
    out = std::move(s);
    return true;
}

bool write_store(const std::filesystem::path& file, const Stored& s) {
    json root = {{"version", s.version}, {"ootrr", s.ootrr}, {"values", s.values}};
    return write_text_atomic(file, root.dump(2) + "\n");
}

bool seed_from_old(const Schema& s, Codec& codec, const std::string& preset, const std::string& settings_string,
                   json& values, std::vector<std::string>& warnings) {
    std::string err;
    if (!preset.empty() && s.preset(preset) && with_preset(s, preset, values, err)) return true;
    if (settings_string.empty()) return false;
    DecodeResult d = codec.decode(s, settings_string);
    if (!d.ok) { warnings.push_back(d.error); return false; }
    values = d.values;
    warnings = d.warnings;
    return true;
}
}
