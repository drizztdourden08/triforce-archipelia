// Archipelia: the Options step's read-only settings: the lines come from the Randomizer service's snapshot (its schema is not copied here)
#include "ap_options_lines.h"
#include "rando/rando_global.h"
#include "rando/rando_internal.h"

namespace ap {
namespace {
void text_line(State& s, const char* text) {
    ViewLine l;
    l.kind = ViewLine::Text, l.label = text;
    s.view_lines.push_back(l);
}

/// One page's lines: its heading, then its sections; nothing when every setting of it is hidden
void page_lines(State& s, const rando::view::Page& p) {
    const size_t before = s.view_lines.size();
    ViewLine h;
    h.kind = ViewLine::Page, h.label = p.heading.empty() ? p.title : p.heading;
    s.view_lines.push_back(h);
    bool any = false;
    for (const rando::view::Section& sec : p.sections) {
        const size_t at = s.view_lines.size();
        if (!sec.title.empty()) {
            ViewLine t;
            t.kind = ViewLine::Section, t.label = sec.title;
            s.view_lines.push_back(t);
        }
        bool shown = false;
        for (const rando::view::Setting& st : sec.settings) {
            if (st.avail == rando::view::Avail::Hidden) continue;
            ViewLine l;
            l.label = st.label, l.value = rando::value_text(st), l.dim = st.avail == rando::view::Avail::Held;
            s.view_lines.push_back(l), shown = any = true;
        }
        if (!shown) s.view_lines.resize(at);
    }
    if (!any) s.view_lines.resize(before);
}
}

void options_lines(State& s) {
    const rando::view::View* sv = rando::service_view();
    if (!sv) return text_line(s, "The Randomizer settings are not available.");
    const rando::view::Snapshot n = sv->snapshot();
    if (!n.loaded) return text_line(s, "Reading the Randomizer settings...");
    for (const rando::view::Page& p : n.pages) page_lines(s, p);
}
}
