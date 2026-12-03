// Archipelia: step 2, Options: DeathLink, Connect after the restart (both modes), and the Randomizer's settings read only (ap_options_draw.cpp)
#include "ap_options_lines.h"
#include "ap_screens.h"
#include "rando/rando_global.h"

namespace ap {
namespace {
/// The Randomizer tab's state at the right: the preset the values match or Custom, the settings string, and OOTRR's refusal
void rando_panel(State& s) {
    const rando::view::View* sv = rando::service_view();
    s.panel.title = "Randomizer";
    if (!sv) return pan(s, PanelLine::Text, "The Randomizer settings are not available.");
    const rando::view::Snapshot n = sv->snapshot();
    if (!n.loaded) return pan(s, PanelLine::Text, "Reading the Randomizer settings...");
    std::string preset = "Custom";
    for (const rando::view::Preset& p : n.presets)
        if (p.id == n.preset) preset = p.name;
    using rando::view::Make;
    const bool ok = n.make == Make::Ready, bad = n.make == Make::Error;
    pan(s, PanelLine::Fact, "Preset", preset);
    pan(s, PanelLine::Fact, "Settings string", ok ? "ready" : n.make == Make::Making ? "being made" : bad ? "refused" : "not made yet",
        ok ? PanelLine::Good : bad ? PanelLine::Bad : PanelLine::Wait);
    if (bad) pan(s, PanelLine::Text, n.text, "", PanelLine::Bad);
}
}

void options_rows(State& s, const ApView&) {
    add(s, Row::Toggle, "DeathLink", "", OPT_DEATHLINK, s.st.deathlink);
    add(s, Row::Toggle, "Reconnect when the game starts", "", OPT_AUTO, s.st.auto_connect);
    options_lines(s);
    rando_panel(s);
}

void options_act(State& s, const ApView&, int id, int) {
    s.failed_note.clear();
    switch (id) {
    case OPT_DEATHLINK: s.st.deathlink = !s.st.deathlink, save_settings(s); break;
    case OPT_AUTO: s.st.auto_connect = !s.st.auto_connect, save_settings(s); break;
    default: break;
    }
}
}
