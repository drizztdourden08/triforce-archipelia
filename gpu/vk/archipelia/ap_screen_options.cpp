// Archipelia: the Options screen (the connection's settings), and the Patch pick of server mode
#include "ap_screens.h"

namespace ap {
namespace {
/// The choice dir steps to over "none" and the list: its index (-1 none)
int step(int now, int n, int dir) { return n ? (now + 1 + dir + (n + 1)) % (n + 1) - 1 : -1; }
int index_of(const std::vector<std::string>& v, const std::string& id) {
    for (size_t i = 0; i < v.size(); i++)
        if (v[i] == id) return (int)i;
    return -1;
}
}

void options_rows(State& s, const ApView& v) {
    s.rows.clear(), s.side.clear(), s.side_title.clear();
    const bool lobby = s.st.mode == Mode::Lobby;
    add(s, Row::Cycle, "Connect through", lobby ? "Archipelia lobby" : "Archipelago server", OPT_MODE);
    if (lobby) {
        add(s, Row::Field, "Lobby address", s.st.lobby_url, OPT_LOBBY);
        if (!v.presets.empty()) {
            const int i = index_of(v.presets, s.st.preset);
            add(s, Row::Cycle, "Preset", i < 0 ? "None" : v.presets[i], OPT_PRESET);
        }
        add(s, Row::Field, "Settings string", s.st.settings_string, OPT_STRING);
    } else {
        add(s, Row::Field, "Server", s.st.server, OPT_SERVER);
        add(s, Row::Field, "Slot name", s.st.slot, OPT_SLOT);
        add(s, Row::Field, "Password", std::string(s.st.password.size(), '*'), OPT_PASSWORD);
        if (s.patch >= (int)v.patches.size()) s.patch = 0;
        add(s, Row::Cycle, "Patch", v.patches.empty() ? "None found" : v.patches[s.patch], OPT_PATCH);
    }
    add(s, Row::Toggle, "DeathLink", "", OPT_DEATHLINK, s.st.deathlink);
    add(s, Row::Toggle, "Connect after the restart", "", OPT_AUTO, s.st.auto_connect);
    if (lobby) add(s, Row::Button, "Find games", "", OPT_FIND);
    else {
        add(s, Row::Button, "Build the seed", "", OPT_BUILD, false, v.patches.empty());
        add(s, Row::Button, "Connect", "", OPT_CONNECT);
    }
    if (!v.error.empty()) s.side_title = "Problem", s.side.push_back(v.error);
    else if (!s.failed_note.empty()) s.side_title = "Note", s.side.push_back(s.failed_note);
}

void options_act(State& s, const ApView& v, int id, int dir) {
    s.failed_note.clear();
    switch (id) {
    case OPT_MODE: s.st.mode = s.st.mode == Mode::Lobby ? Mode::Server : Mode::Lobby, save_settings(s); break;
    case OPT_PRESET: {
        const int i = step(index_of(v.presets, s.st.preset), (int)v.presets.size(), dir ? dir : 1);
        s.st.preset = i < 0 ? "" : v.presets[i], save_settings(s);
        break;
    }
    case OPT_PATCH:
        if (!v.patches.empty()) s.patch = (s.patch + (dir ? dir : 1) + (int)v.patches.size()) % (int)v.patches.size();
        break;
    case OPT_DEATHLINK: s.st.deathlink = !s.st.deathlink, save_settings(s); break;
    case OPT_AUTO: s.st.auto_connect = !s.st.auto_connect, save_settings(s); break;
    case OPT_LOBBY: begin_edit(s, id, s.st.lobby_url, false); break;
    case OPT_STRING: begin_edit(s, id, s.st.settings_string, false); break;
    case OPT_SERVER: begin_edit(s, id, s.st.server, false); break;
    case OPT_SLOT: begin_edit(s, id, s.st.slot, false); break;
    case OPT_PASSWORD: begin_edit(s, id, s.st.password, true); break;
    case OPT_FIND: browse(true); break;
    case OPT_BUILD:
        if (v.patches.empty()) s.failed_note = "Copy an .apootrr file into the game's archipelia/patches folder first.";
        else pick_patch(v.patches[s.patch]), build();
        break;
    case OPT_CONNECT: connect(); break;
    default: break;
    }
}

void options_done(State& s, const ApView&) {
    const std::string& t = s.edit.text;
    switch (s.edit.id) {
    case OPT_LOBBY: s.st.lobby_url = t; break;
    case OPT_STRING: s.st.settings_string = t; break;
    case OPT_SERVER: s.st.server = t; break;
    case OPT_SLOT: s.st.slot = t; break;
    case OPT_PASSWORD: s.st.password = t; break;
    default: return;
    }
    save_settings(s);
}
}
