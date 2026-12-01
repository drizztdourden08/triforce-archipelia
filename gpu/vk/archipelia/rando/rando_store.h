// Archipelia: <archipelia>/randomizer.json = {version, ootrr, values{id: value}}: the Randomizer page's values (the launcher's own
// choices.json keeps its own). settings.ini keeps only connection keys; an old preset or string there seeds this file once.
#pragma once
#include <filesystem>
#include <string>
#include <vector>
#include "rando_codec.h"
#include "rando_schema.h"

namespace ap::rando {
struct Stored {
    int version = 1;
    std::string ootrr;               // the OOTRR release the values were made for
    json values = json::object();    // id -> value, as the page keeps them (adopt() them against the schema in use)
};

// False when the file is missing or is not a randomizer.json.
bool read_store(const std::filesystem::path& file, Stored& out);
bool write_store(const std::filesystem::path& file, const Stored& s);    // atomic: .tmp then rename

// The first start's values from an old settings.ini: its preset when this schema has it, else its settings string read by OOTRR.
// False when it had neither (or the string could not be read: warnings then holds why).
bool seed_from_old(const Schema& s, Codec& codec, const std::string& preset, const std::string& settings_string,
                   json& values, std::vector<std::string>& warnings);
}
