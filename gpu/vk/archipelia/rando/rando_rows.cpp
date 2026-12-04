// Archipelia: the Randomizer page's rows: the sidebar's entries, the lines of the page chosen, the value texts
#include <cstdio>
#include "rando_internal.h"

namespace ap::rando {
namespace {
Line header(const std::string& title) {
    Line l;
    l.header = true, l.row.kind = Row::Info, l.row.label = title;
    return l;
}

Line info(const std::string& text) {
    Line l;
    l.row.kind = Row::Info, l.row.label = text;
    return l;
}

Line button(const std::string& label, const std::string& value, Act act, const std::string& id, const std::string& tip, bool dim = false) {
    Line l;
    l.row.kind = Row::Button, l.row.label = label, l.row.value = value, l.row.dim = dim;
    l.act = act, l.id = id, l.tip = tip;
    return l;
}

int ticked(const Setting& st) {
    int n = 0;
    for (const Option& o : st.options) n += o.on;
    return n;
}

Line setting_line(const Setting& st) {
    Line l;
    l.act = Act::Setting, l.id = st.id, l.tip = st.tip, l.kind = st.kind, l.held = st.avail == Avail::Held;
    l.row.label = st.label, l.row.dim = l.held, l.row.on = st.on, l.row.value = value_text(st);
    l.row.kind = st.kind == Kind::Toggle ? Row::Toggle : Row::Cycle;
    return l;
}

/// The string's state as the Copy button's value (the string itself is never shown: it is copied)
const char* make_text(Make m) {
    switch (m) {
    case Make::Idle: return "not made yet";
    case Make::Making: return "being made...";
    case Make::Ready: return "ready";
    case Make::Error: return "";
    }
    return "";
}

/// The presets (the one the values match "Current"; none matching, the header says so), then the string's two buttons and, when
/// OOTRR refused, its short reason under them
void preset_lines(RState& s) {
    const Snapshot& n = s.snap;
    s.lines.push_back(header(n.preset.empty() ? "Preset: custom values" : "Preset"));
    for (const Preset& p : n.presets) s.lines.push_back(button(p.name, p.id == n.preset ? "Current" : "", Act::Preset, p.id, p.tip));
    s.lines.push_back(header("Settings string"));
    s.lines.push_back(button("Copy the string", make_text(n.make), Act::Copy, "", "Copies the settings string to the clipboard.", n.make != Make::Ready));
    s.lines.push_back(button("Import a string", "", Act::Import, "", "Paste a settings string: its values replace yours. What OOTRR could not apply is listed."));
    if (n.make == Make::Error) s.lines.push_back(info("OOTRR: " + n.text));
}

void sub_lines(RState& s) {
    const Setting* st = setting_of(s, s.sub);
    if (!st) return;
    s.lines.push_back(header(st->label));
    for (const Option& o : st->options) {
        Line l;
        l.act = Act::Setting, l.id = st->id, l.option = o.id, l.tip = o.tip.empty() ? st->tip : o.tip, l.kind = Kind::Multi;
        l.row.kind = Row::Toggle, l.row.label = o.label, l.row.on = o.on, l.row.dim = !o.usable;
        s.lines.push_back(std::move(l));
    }
}
}

/// A number as "1.5x" (value / times, at most two decimals) or the plain integer
std::string number_text(int value, int times) {
    if (times <= 0) return std::to_string(value);
    char b[32];
    std::snprintf(b, sizeof b, "%.2f", (double)value / times);
    std::string t = b;
    while (!t.empty() && t.back() == '0') t.pop_back();
    if (!t.empty() && t.back() == '.') t.pop_back();
    return t + "x";
}

std::string value_text(const Setting& st) {
    switch (st.kind) {
    case Kind::Toggle: return st.on ? "On" : "Off";
    case Kind::Choice: return st.chosen >= 0 && st.chosen < (int)st.options.size() ? st.options[st.chosen].label : "-";
    case Kind::Number: return number_text(st.value, st.times);
    case Kind::Multi: { const int n = ticked(st); return n ? std::to_string(n) + " chosen" : "None"; }
    case Kind::List: return st.count ? std::to_string(st.count) + " chosen" : "None";
    }
    return "-";
}

const Setting* setting_of(const RState& s, const std::string& id) {
    for (const Page& p : s.snap.pages)
        for (const Section& sec : p.sections)
            for (const Setting& st : sec.settings)
                if (st.id == id) return &st;
    return nullptr;
}

const std::string& warning_of(const RState& s) {
    static const std::string none;
    const int p = s.side >= 0 && s.side < (int)s.entries.size() ? s.entries[s.side].page : -1;
    return p >= 0 && p < (int)s.snap.pages.size() ? s.snap.pages[p].warning : none;
}

void entries_build(RState& s) {
    s.entries.clear();
    s.entries.push_back(Entry{"", "Preset", -1});
    for (int i = 0; i < (int)s.snap.pages.size(); i++) s.entries.push_back(Entry{s.snap.pages[i].heading, s.snap.pages[i].title, i});
}

void lines_build(RState& s) {
    s.lines.clear();
    if (s.focus == Focus::Sub) return sub_lines(s);
    const int p = s.side >= 0 && s.side < (int)s.entries.size() ? s.entries[s.side].page : -1;
    if (p < 0) return preset_lines(s);
    for (const Section& sec : s.snap.pages[p].sections) {
        bool titled = false;
        for (const Setting& st : sec.settings) {
            if (st.avail == Avail::Hidden) continue;
            if (!titled) s.lines.push_back(header(sec.title)), titled = true;
            s.lines.push_back(setting_line(st));
        }
    }
}
}
