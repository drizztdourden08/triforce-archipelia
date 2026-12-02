// Archipelia: step 2, Options: the Randomizer's settings in one line, DeathLink, Connect after the restart (both modes)
#include "ap_screens.h"
#include "rando/rando_global.h"

namespace ap {
namespace {
/// The Randomizer tab's state: the preset the values match or Custom, the settings string, and OOTRR's refusal when there is one
struct Summary {
    std::string line, preset, string_state, problem;
    PanelLine::Tone tone = PanelLine::Normal;
};

Summary rando_summary() {
    Summary r;
    const rando::view::View* sv = rando::service_view();
    if (!sv) return r.line = "Randomizer settings: not available", r;
    const rando::view::Snapshot n = sv->snapshot();
    if (!n.loaded) return r.line = "Randomizer settings: reading them...", r;
    r.preset = "Custom";
    for (const rando::view::Preset& p : n.presets)
        if (p.id == n.preset) r.preset = p.name;
    using rando::view::Make;
    r.string_state = n.make == Make::Ready ? "ready" : n.make == Make::Making ? "being made" :
                     n.make == Make::Error ? "refused" : "not made yet";
    r.tone = n.make == Make::Ready ? PanelLine::Good : n.make == Make::Error ? PanelLine::Bad : PanelLine::Wait;
    if (n.make == Make::Error) r.problem = n.text;
    r.line = "Randomizer settings: " + r.preset + ", string " + r.string_state;
    return r;
}
}

void options_rows(State& s, const ApView&) {
    const Summary m = rando_summary();
    add(s, Row::Info, m.line, "", 0);
    add(s, Row::Button, "Open Randomizer tab", "", OPT_RANDO);
    add(s, Row::Toggle, "DeathLink", "", OPT_DEATHLINK, s.st.deathlink);
    add(s, Row::Toggle, "Reconnect when the game starts", "", OPT_AUTO, s.st.auto_connect);
    s.panel.title = "Randomizer";
    if (!m.preset.empty()) {
        pan(s, PanelLine::Fact, "Preset", m.preset);
        pan(s, PanelLine::Fact, "Settings string", m.string_state, m.tone);
    }
    if (!m.problem.empty()) pan(s, PanelLine::Text, m.problem, "", PanelLine::Bad);
}

void options_act(State& s, const ApView&, int id, int) {
    s.failed_note.clear();
    switch (id) {
    case OPT_RANDO: if (host() && host()->open_randomizer) host()->open_randomizer(); break;
    case OPT_DEATHLINK: s.st.deathlink = !s.st.deathlink, save_settings(s); break;
    case OPT_AUTO: s.st.auto_connect = !s.st.auto_connect, save_settings(s); break;
    default: break;
    }
}
}
