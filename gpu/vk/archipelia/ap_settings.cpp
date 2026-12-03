// Archipelia: settings.ini and small file helpers.
#include "ap_settings.h"
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace ap {
namespace fs = std::filesystem;

namespace {
std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
bool truthy(const std::string& v) { return v == "1" || v == "true" || v == "yes" || v == "on"; }
const char* where_text(LobbyWhere w) { return w == LobbyWhere::Lan ? "lan" : w == LobbyWhere::Remote ? "remote" : "local"; }
}

std::string settings_to_text(const ApSettings& s) {
    std::ostringstream o;
    o << "mode=" << (s.mode == Mode::Lobby ? "lobby" : "server") << "\n"
      << "lobby_where=" << where_text(s.lobby_where) << "\n" << "lobby_detect=" << (s.lobby_detect == LobbyDetect::Manual ? "manual" : "auto") << "\n"
      << "lobby_code=" << s.lobby_code << "\n" << "local_port=" << s.local_port << "\n"
      << "server=" << s.server << "\n" << "slot=" << s.slot << "\n" << "lobby_url=" << s.lobby_url << "\n"
      // (Archipelia: the preset and settings string live in randomizer.json now; they are read below once, for that file's first values)
      << "deathlink=" << (s.deathlink ? 1 : 0) << "\n" << "reconnect=" << (s.auto_connect ? 1 : 0) << "\n";
    return o.str();
}

ApSettings settings_from_text(const std::string& text) {
    ApSettings s;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = trim(line.substr(0, eq)), v = trim(line.substr(eq + 1));
        if (k == "mode") { if (v == "lobby") s.mode = Mode::Lobby; else if (v == "server") s.mode = Mode::Server; }
        else if (k == "lobby_where") { if (v == "local") s.lobby_where = LobbyWhere::Local; else if (v == "lan") s.lobby_where = LobbyWhere::Lan; else if (v == "remote") s.lobby_where = LobbyWhere::Remote; }
        else if (k == "lobby_detect") { if (v == "auto") s.lobby_detect = LobbyDetect::Auto; else if (v == "manual") s.lobby_detect = LobbyDetect::Manual; }
        else if (k == "lobby_code") s.lobby_code = v;
        else if (k == "local_port") { char* end = nullptr; long n = std::strtol(v.c_str(), &end, 10); if (end && !*end && n >= 1 && n <= 65535) s.local_port = (int)n; }
        else if (k == "server") s.server = v;
        else if (k == "slot") { if (!v.empty()) s.slot = v; }   // (an empty name never replaces the default)
        else if (k == "lobby_url") s.lobby_url = v;
        else if (k == "preset") s.preset = v;
        else if (k == "settings_string") s.settings_string = v;
        else if (k == "deathlink") s.deathlink = truthy(v);
        else if (k == "reconnect") s.auto_connect = truthy(v);   // (the old key "auto_connect" is ignored: its Off was only the old default, so an old file reads as On)
    }
    return s;
}

bool read_text_file(const fs::path& p, std::string& out) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    std::ostringstream o;
    o << f.rdbuf();
    out = o.str();
    return true;
}

bool write_text_atomic(const fs::path& p, const std::string& text) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    fs::path tmp = p;
    tmp += ".tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        f << text;
        if (!f) return false;
    }
    fs::rename(tmp, p, ec);
    if (ec) { fs::remove(p, ec); ec.clear(); fs::rename(tmp, p, ec); }   // rename over an existing file on older libs
    return !ec;
}

ApSettings load_settings(const fs::path& ini) {
    std::string text;
    return read_text_file(ini, text) ? settings_from_text(text) : ApSettings{};
}

bool save_settings(const fs::path& ini, const ApSettings& s) { return write_text_atomic(ini, settings_to_text(s)); }

std::vector<std::string> list_patches(const fs::path& folder) {
    std::vector<std::string> out;
    std::error_code ec;
    for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(ec) && it->path().extension() == ".apootrr") out.push_back(it->path().filename().string());
    std::sort(out.begin(), out.end());
    return out;
}
}  // namespace ap
