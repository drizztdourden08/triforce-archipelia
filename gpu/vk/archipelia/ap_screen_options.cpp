// Archipelia: the Options screen (the connection's settings), and the Patch pick of server mode
#include "ap_screens.h"
#include "rando/rando_global.h"

namespace ap {
namespace {
/// The Randomizer tab's state in one line: the preset the values match or Custom, and the settings string; `problem` gets OOTRR's refusal
std::string rando_summary(std::string& problem) {
    const rando::view::View* sv = rando::service_view();
    if (!sv) return "Randomizer settings: not available";
    const rando::view::Snapshot n = sv->snapshot();
    if (!n.loaded) return "Randomizer settings: reading them...";
    std::string name = "Custom";
    for (const rando::view::Preset& p : n.presets)
        if (p.id == n.preset) name = p.name;
    using rando::view::Make;
    const char* str = n.make == Make::Ready ? "string ready" : n.make == Make::Making ? "making the string" :
                      n.make == Make::Error ? "OOTRR refuses them" : "string not made yet";
    if (n.make == Make::Error) problem = n.text;
    return "Randomizer settings: " + name + ", " + str;
}
}

void options_rows(State& s, const ApView& v) {
    s.rows.clear(), s.side.clear(), s.side_title.clear();
    std::string rando_problem;
    const bool lobby = s.st.mode == Mode::Lobby;
    if (v.seed_offline) {   // a seed is on and no room is connected: its checks wait
        add(s, Row::Info, "Not connected to the multiworld room: your checks are sent when you rejoin", "", 0);
        add(s, Row::Button, lobby ? "Rejoin the saved seat" : "Connect with the saved server", "", OPT_REJOIN, false, !v.can_rejoin);
    }
    add(s, Row::Cycle, "Connect through", lobby ? "Archipelia lobby" : "Archipelago server", OPT_MODE);
    if (lobby) {
        add(s, Row::Field, "Lobby address", s.st.lobby_url, OPT_LOBBY);
        add(s, Row::Field, "Slot name", s.st.slot, OPT_SLOT);
        add(s, Row::Info, rando_summary(rando_problem), "", 0);
        add(s, Row::Button, "Open Randomizer tab", "", OPT_RANDO);
    } else {
        add(s, Row::Field, "Server", s.st.server, OPT_SERVER);
        add(s, Row::Field, "Slot name", s.st.slot, OPT_SLOT);
        add(s, Row::Field, "Password", std::string(s.st.password.size(), '*'), OPT_PASSWORD);
        if (s.patch >= (int)v.patches.size()) s.patch = 0;
        add(s, Row::Cycle, "Patch", v.patches.empty() ? "None found" : v.patches[s.patch], OPT_PATCH);
    }
    add(s, Row::Toggle, "DeathLink", "", OPT_DEATHLINK, s.st.deathlink);
    add(s, Row::Toggle, "Reconnect when the game starts", "", OPT_AUTO, s.st.auto_connect);
    if (lobby) add(s, Row::Button, "Find games", "", OPT_FIND);
    else {
        add(s, Row::Button, "Build the seed", "", OPT_BUILD, false, v.patches.empty());
        add(s, Row::Button, "Connect", "", OPT_CONNECT);
    }
    if (!v.error.empty()) s.side_title = "Problem", s.side.push_back(v.error);
    else if (!rando_problem.empty()) s.side_title = "Randomizer", s.side.push_back(rando_problem);
    else if (!s.failed_note.empty()) s.side_title = "Note", s.side.push_back(s.failed_note);
}

void options_act(State& s, const ApView& v, int id, int dir) {
    s.failed_note.clear();
    switch (id) {
    case OPT_MODE: s.st.mode = s.st.mode == Mode::Lobby ? Mode::Server : Mode::Lobby, save_settings(s); break;
    case OPT_RANDO: if (host() && host()->open_randomizer) host()->open_randomizer(); break;
    case OPT_PATCH:
        if (!v.patches.empty()) s.patch = (s.patch + (dir ? dir : 1) + (int)v.patches.size()) % (int)v.patches.size();
        break;
    case OPT_DEATHLINK: s.st.deathlink = !s.st.deathlink, save_settings(s); break;
    case OPT_AUTO: s.st.auto_connect = !s.st.auto_connect, save_settings(s); break;
    case OPT_LOBBY: begin_edit(s, id, s.st.lobby_url, false); break;
    case OPT_SERVER: begin_edit(s, id, s.st.server, false); break;
    case OPT_SLOT: begin_edit(s, id, s.st.slot, false); break;
    case OPT_PASSWORD: begin_edit(s, id, s.st.password, true); break;
    case OPT_FIND: browse(true); break;
    case OPT_BUILD:
        if (v.patches.empty()) s.failed_note = "Copy an .apootrr file into the game's archipelia/patches folder first.";
        else pick_patch(v.patches[s.patch]), build();
        break;
    case OPT_CONNECT: connect(); break;
    case OPT_REJOIN: rejoin(); break;
    default: break;
    }
}

void options_done(State& s, const ApView&) {
    const std::string& t = s.edit.text;
    switch (s.edit.id) {
    case OPT_LOBBY: s.st.lobby_url = t; break;
    case OPT_SERVER: s.st.server = t; break;
    case OPT_SLOT: if (t.empty()) { s.failed_note = "The slot name cannot be empty."; return; } s.st.slot = t; break;
    case OPT_PASSWORD: s.st.password = t; break;
    default: return;
    }
    save_settings(s);
}
}
