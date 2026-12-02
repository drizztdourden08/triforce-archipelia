// Archipelia: step 1, Options: the Randomizer's settings in one line, DeathLink, Connect after the restart (both modes)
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

void options_rows(State& s, const ApView&) {
    std::string rando_problem;
    add(s, Row::Info, rando_summary(rando_problem), "", 0);
    add(s, Row::Button, "Open Randomizer tab", "", OPT_RANDO);
    add(s, Row::Toggle, "DeathLink", "", OPT_DEATHLINK, s.st.deathlink);
    add(s, Row::Toggle, "Connect after the restart", "", OPT_AUTO, s.st.auto_connect);
    if (!rando_problem.empty()) s.side_title = "Randomizer", s.side.push_back(rando_problem);
}

void options_act(State& s, const ApView&, int id, int) {
    s.failed_note.clear();
    switch (id) {
    case OPT_MODE:   // (held while a session runs)
        if (!s.info.in_session) s.st.mode = s.st.mode == Mode::Lobby ? Mode::Server : Mode::Lobby, s.pre_join = Pre::Options, save_settings(s);
        break;
    case OPT_RANDO: if (host() && host()->open_randomizer) host()->open_randomizer(); break;
    case OPT_DEATHLINK: s.st.deathlink = !s.st.deathlink, save_settings(s); break;
    case OPT_AUTO: s.st.auto_connect = !s.st.auto_connect, save_settings(s); break;
    default: break;
    }
}
}
