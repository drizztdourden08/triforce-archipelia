// Archipelia: the Randomizer page's snapshot (see rando_snapshot.h)
#include "rando_snapshot.h"
#include <algorithm>
#include "rando_values.h"

namespace ap::rando {
namespace {
const json kNull;
const json& get(const json& v, const std::string& id) {
    auto it = v.is_object() ? v.find(id) : v.end();
    return v.is_object() && it != v.end() ? *it : kNull;
}

bool ticked(const json& v, const std::string& id) {
    return v.is_array() && std::any_of(v.begin(), v.end(), [&](const json& x) { return x.is_string() && x.get<std::string>() == id; });
}

view::Setting make_setting(const Setting& st, const json& eff, view::Avail avail) {
    view::Setting o;
    o.id = st.id, o.label = st.label, o.tip = st.tip, o.avail = avail;
    const json& v = get(eff, st.id);
    if (st.kind == "toggle") {
        o.kind = view::Kind::Toggle, o.on = v.is_boolean() && v.get<bool>();
    } else if (st.kind == "choice") {
        o.kind = view::Kind::Choice;
        const std::string now = v.is_string() ? v.get<std::string>() : "";
        for (const Choice& c : st.choices) {
            view::Option op;
            op.id = c.id, op.label = c.label, op.tip = c.tip, op.usable = st.is_live(c.id);
            if (c.id == now) o.chosen = (int)o.options.size();
            o.options.push_back(std::move(op));
        }
    } else if (st.kind == "multi") {
        o.kind = view::Kind::Multi;
        for (const Choice& c : st.choices) {
            view::Option op;
            op.id = c.id, op.label = c.label, op.tip = c.tip, op.usable = st.is_live(c.id), op.on = ticked(v, c.id);
            o.options.push_back(std::move(op));
        }
    } else if (st.kind == "number") {
        o.kind = view::Kind::Number;
        o.min = (int)st.min, o.max = (int)max_of(st, eff), o.step = (int)std::max<int64_t>(1, st.step), o.times = (int)st.times;
        auto n = whole(v);
        o.value = n ? (int)*n : o.min;
    } else {
        o.kind = view::Kind::List, o.count = v.is_array() ? (int)v.size() : 0;
    }
    return o;
}
}

view::Avail avail_of(const Setting& st, const json& values) {
    const State state = state_of(st, values);
    if (state == State::Hidden) return view::Avail::Hidden;
    if (state == State::Held) return view::Avail::Held;
    // (a toggle that cannot take both values here, or a setting OOTRR does not apply yet, is shown but not edited)
    if (st.unsupported || (st.kind == "toggle" && (!st.is_live("true") || !st.is_live("false")))) return view::Avail::Held;
    return view::Avail::Open;
}

view::Snapshot build_snapshot(const Schema& s, const std::vector<MenuPage>& menu, const json& values) {
    view::Snapshot out;
    out.loaded = true;
    const json eff = effective(s, values);
    for (const MenuPage& mp : menu) {
        if (mp.hidden) continue;
        view::Page page;
        page.id = mp.id, page.title = mp.title, page.heading = mp.heading, page.warning = mp.warning;
        for (const MenuSection& ms : mp.sections) {
            view::Section sec;
            sec.title = ms.label;
            for (const std::string& id : ms.ids) {
                const Setting* st = s.find(id);
                if (!st || st->legacy) continue;
                sec.settings.push_back(make_setting(*st, eff, avail_of(*st, eff)));
            }
            if (!sec.settings.empty()) page.sections.push_back(std::move(sec));
        }
        out.pages.push_back(std::move(page));
    }
    for (const Preset& p : s.presets) out.presets.push_back(view::Preset{p.id, p.name, p.tip});
    out.preset = matching_preset(s, values);
    return out;
}
}
