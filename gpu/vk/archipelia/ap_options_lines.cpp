// Archipelia: the Options step's randomizer details for the panel: the lines come from the Randomizer service's snapshot (its schema is not copied here)
#include "ap_options_lines.h"
#include "rando/rando_global.h"
#include "rando/rando_internal.h"

namespace ap {
namespace {
using rando::view::Make;

/// The preset the values match (or Custom) and the settings string's state, with OOTRR's refusal
void state_lines(State& s, const rando::view::Snapshot& n) {
    std::string preset = "Custom";
    for (const rando::view::Preset& p : n.presets)
        if (p.id == n.preset) preset = p.name;
    const bool ok = n.make == Make::Ready, bad = n.make == Make::Error;
    pan(s, PanelLine::Fact, "Preset", preset);
    pan(s, PanelLine::Fact, "Settings string", ok ? "ready" : n.make == Make::Making ? "being made" : bad ? "refused" : "not made yet",
        ok ? PanelLine::Good : bad ? PanelLine::Bad : PanelLine::Wait);
    if (bad) pan(s, PanelLine::Text, n.text, "", PanelLine::Bad);
}

/// One page's lines: its heading, then its sections; nothing when every setting of it is hidden
void page_lines(State& s, const rando::view::Page& p) {
    const size_t before = s.panel.lines.size();
    pan(s, PanelLine::Heading, p.heading.empty() ? p.title : p.heading);
    bool any = false;
    for (const rando::view::Section& sec : p.sections) {
        const size_t at = s.panel.lines.size();
        if (!sec.title.empty()) pan(s, PanelLine::Section, sec.title);
        bool shown = false;
        for (const rando::view::Setting& st : sec.settings) {
            if (st.avail == rando::view::Avail::Hidden) continue;
            pan(s, PanelLine::Fact, st.label, rando::value_text(st), st.avail == rando::view::Avail::Held ? PanelLine::Wait : PanelLine::Normal);
            shown = any = true;
        }
        if (!shown) s.panel.lines.resize(at);
    }
    if (!any) s.panel.lines.resize(before);
}
}

void options_panel(State& s) {
    s.panel.title = "Randomizer options";
    const rando::view::View* sv = rando::service_view();
    if (!sv) return pan(s, PanelLine::Text, "The Randomizer settings are not available.");
    const rando::view::Snapshot n = sv->snapshot();
    if (!n.loaded) return pan(s, PanelLine::Text, "Reading the Randomizer settings...");
    state_lines(s, n);
    for (const rando::view::Page& p : n.pages) page_lines(s, p);
}
}
