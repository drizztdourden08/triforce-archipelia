// Archipelia: the Randomizer page's right panel: what the line under the cursor means and the choices it has, the current one marked
#include <algorithm>
#include "../ap_layout.h"
#include "../ap_panel_draw.h"
#include "rando_internal.h"

namespace ap::rando {
namespace {
using L = PanelLine;

L text(const std::string& t, L::Tone tone = L::Normal) {
    L l;
    l.kind = L::Text, l.label = t, l.tone = tone;
    return l;
}
L heading(const std::string& t) {
    L l;
    l.kind = L::Heading, l.label = t;
    return l;
}
L fact(const std::string& k, const std::string& v) {
    L l;
    l.kind = L::Fact, l.label = k, l.value = v;
    return l;
}
// A choice: the current one is checked and green; its meaning (the schema's tip for it) under its name
L item(const std::string& label, const std::string& tip, bool current, bool usable) {
    L l;
    l.kind = L::Item, l.label = label, l.pick = current ? L::Picked : L::Unpicked;
    l.value = usable ? tip : "OOTRR cannot apply this yet";
    if (current && l.value.empty()) l.value = "Selected";
    l.tone = !usable ? L::Wait : current ? L::Good : L::Normal;
    return l;
}

/// The setting's lines; `focus` gets the index of the line the trim keeps in view (the current choice, or the cursor's switch)
void setting_lines(const Setting& st, const std::string& cursor_option, std::vector<L>& out, int& focus) {
    if (!st.tip.empty()) out.push_back(text(st.tip));
    if (st.avail == Avail::Held) out.push_back(text("Held at its value while another setting decides it.", L::Wait));
    switch (st.kind) {
    case Kind::Toggle:
        out.push_back(heading("Values"));
        focus = (int)out.size() + (st.on ? 0 : 1);
        out.push_back(item("On", "", st.on, true));
        out.push_back(item("Off", "", !st.on, true));
        break;
    case Kind::Choice:
        out.push_back(heading("Choices"));
        for (int i = 0; i < (int)st.options.size(); i++) {
            const Option& o = st.options[i];
            if (i == st.chosen) focus = (int)out.size();
            out.push_back(item(o.label, o.tip, i == st.chosen, o.usable));
        }
        break;
    case Kind::Number:
        out.push_back(heading("Range"));
        out.push_back(fact("From", number_text(st.min, st.times)));
        out.push_back(fact("To", number_text(st.max, st.times)));
        out.push_back(fact("Step", number_text(st.step, st.times)));
        out.push_back(fact("Now", number_text(st.value, st.times)));
        break;
    case Kind::Multi:
        out.push_back(heading("Items"));
        for (const Option& o : st.options) {
            const bool here = o.id == cursor_option;
            if (here) focus = (int)out.size();
            L l = item(o.label, o.tip, here, o.usable);   // (the check marks what is on; green marks the cursor's entry)
            l.pick = o.on ? L::Picked : L::Unpicked;
            out.push_back(std::move(l));
        }
        break;
    case Kind::List:
        out.push_back(fact("Chosen", value_text(st)));
        break;
    }
}
}

Panel help_panel(ui::Ctx& c, const RState& s, float w, float h, HelpFocus* out) {
    Panel p;
    *out = HelpFocus{};
    if (s.focus == Focus::Side || s.sel < 0 || s.sel >= (int)s.lines.size()) return p;
    const Line& line = s.lines[s.sel];
    const Setting* st = line.act == Act::Setting ? setting_of(s, line.id) : nullptr;
    int focus = 0;
    if (st) p.title = st->label, setting_lines(*st, line.option, p.lines, focus);
    else if (!line.tip.empty()) p.title = line.row.label, p.lines.push_back(text(line.tip));
    // How far the lines scroll for the highlighted one to show whole (the title stays above them, as panel_draw lays it out)
    const float title = p.title.empty() ? 0 : ui::para(c, c.f.strong, 24 * c.s, ImVec2(0, 0), ui::kInkBright, p.title.c_str(), w, false) + ui::lu(c, space::kParaGap);
    const float room = h - ui::lu(c, space::kBoxTop + space::kBoxBottom) - title;
    float used = 0;
    for (int i = 0; i <= focus && i < (int)p.lines.size(); i++) used += panel_line_height(c, p.lines[i], w, i == 0);
    out->follow = std::max(0.0f, used - room) / ui::lu(c, 1);
    out->key = std::to_string(s.side) + '/' + std::to_string((int)s.focus) + '/' + std::to_string(s.sel) + '/' + line.id + '/' + line.option + '/' +
               (st ? value_text(*st) : std::string());
    return p;
}
}
