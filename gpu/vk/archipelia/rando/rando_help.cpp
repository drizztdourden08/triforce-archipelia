// Archipelia: the Randomizer page's right panel: what the line under the cursor means and the choices it has, the current one marked
#include <algorithm>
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
// A choice: the current one is marked and green; its meaning (the schema's tip for it) under its name
L item(const std::string& label, const std::string& tip, bool current, bool usable) {
    L l;
    l.kind = L::Item, l.label = (current ? "> " : "") + label;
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
            L l = item(std::string(o.on ? "[x] " : "[ ] ") + o.label, o.tip, here, o.usable);
            if (o.on && o.usable && !here) l.tone = L::Good;
            out.push_back(std::move(l));
        }
        break;
    case Kind::List:
        out.push_back(fact("Chosen", value_text(st)));
        break;
    }
}

/// The height a line takes, near what panel_draw gives it (a little over)
float height_of(ui::Ctx& c, const L& l, float width) {
    const float px = ui::lu(c, 44 * ui::kType), pad = ui::lu(c, 36);
    switch (l.kind) {
    case L::Heading: return ui::lu(c, 24) + px * 1.3f;
    case L::Text: return ui::para(c, c.f.body, px, ImVec2(0, 0), ui::kInk, l.label.c_str(), width, false) + 8 * c.s;
    case L::Item: {
        const float vh = l.value.empty() ? 0 : ui::para(c, c.f.body, px, ImVec2(0, 0), ui::kSoft, l.value.c_str(), width - 2 * pad, false);
        return ui::lu(c, 84) * 0.78f + vh + ui::lu(c, 66);
    }
    default: return px * 1.45f;
    }
}
}

Panel help_panel(ui::Ctx& c, const RState& s, float w, float h) {
    Panel p;
    if (s.focus == Focus::Side || s.sel < 0 || s.sel >= (int)s.lines.size()) return p;
    const Line& line = s.lines[s.sel];
    const Setting* st = line.act == Act::Setting ? setting_of(s, line.id) : nullptr;
    int focus = 0;
    if (st) p.title = st->label, setting_lines(*st, line.option, p.lines, focus);
    else if (!line.tip.empty()) p.title = line.row.label, p.lines.push_back(text(line.tip));
    // A long list drops its first lines until the highlighted one fits (the description stays while everything up to it fits)
    const float room = h - ui::lu(c, 76) - 40 * c.s;
    float used = 0;
    for (int i = 0; i <= focus && i < (int)p.lines.size(); i++) used += height_of(c, p.lines[i], w);
    int first = 0;
    while (used > room && first < focus) used -= height_of(c, p.lines[first++], w);
    p.lines.erase(p.lines.begin(), p.lines.begin() + first);
    return p;
}
}
