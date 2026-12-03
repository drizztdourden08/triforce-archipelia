// Archipelia: settings.ini (key=value lines) and seats.json (opaque text owned by the lobby code).
#pragma once
#include <filesystem>
#include <string>
#include <vector>
#include "ap_service.h"

namespace ap {
// Keys written: mode, lobby_where, lobby_detect, server, slot, lobby_url, lobby_code, local_port, deathlink, reconnect (the old key auto_connect is ignored: it reads as the default, On). The password is never written. An old file's preset and
// settings_string are still read (into ApSettings), only to seed randomizer.json once; they are not written back.
std::string settings_to_text(const ApSettings& s);
ApSettings settings_from_text(const std::string& text);        // unknown keys and bad values are ignored
ApSettings load_settings(const std::filesystem::path& ini);    // defaults when missing
bool save_settings(const std::filesystem::path& ini, const ApSettings& s);

bool read_text_file(const std::filesystem::path& p, std::string& out);
bool write_text_atomic(const std::filesystem::path& p, const std::string& text);   // .tmp then rename, makes the folder

// files named *.apootrr in the folder, sorted
std::vector<std::string> list_patches(const std::filesystem::path& folder);
}
