// Archipelia: the value logic of the Randomizer page (see rando_values.h).
#include "rando_values.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace ap::rando {
namespace {
const json kNull;
const json& get(const json& values, const std::string& id) {
    if (!values.is_object()) return kNull;
    auto it = values.find(id);
    return it == values.end() ? kNull : *it;
}
bool has(const std::vector<std::string>& v, const std::string& x) { return std::find(v.begin(), v.end(), x) != v.end(); }
bool has_choice(const Setting& s, const std::string& id) {
    return std::any_of(s.choices.begin(), s.choices.end(), [&](const Choice& c) { return c.id == id; });
}
bool holds(const Dep& d, const json& values) {
    const json& v = get(values, d.on);
    bool any = std::any_of(d.values.begin(), d.values.end(), [&](const json& x) { return x == v; });
    return d.negate ? !any : any;
}
}

json defaults(const Schema& s) {
    json o = json::object();
    for (const auto& st : s.settings) o[st.id] = st.default_value;
    return o;
}

bool with_preset(const Schema& s, const std::string& id, json& out, std::string& error) {
    const Preset* p = s.preset(id);
    if (!p) { error = "The randomizer has no preset " + id + "."; return false; }
    json o = defaults(s);
    for (const auto& kv : p->settings.items())
        if (const Setting* st = s.find(kv.key())) {
            auto ok = clean(*st, kv.value());
            o[kv.key()] = ok ? *ok : st->default_value;
        }
    out = std::move(o);
    return true;
}

json adopt(const Schema& s, const json& saved) {
    json o = defaults(s);
    if (!saved.is_object()) return o;
    for (const auto& kv : saved.items())
        if (const Setting* st = s.find(kv.key())) if (auto ok = clean(*st, kv.value())) o[kv.key()] = *ok;
    return o;
}

std::optional<int64_t> whole(const json& v) {
    if (v.is_number_integer()) return v.get<int64_t>();   // (unsigned beyond int64 does not occur in these settings)
    if (v.is_number_float()) {
        double d = v.get<double>();
        if (std::fabs(d - std::round(d)) < 1e-9 && std::fabs(d) < 1e15) return (int64_t)std::llround(d);
    }
    return std::nullopt;
}

std::optional<json> clean(const Setting& s, const json& v) {
    if (s.kind == "toggle") {
        if (!v.is_boolean()) return std::nullopt;
        bool on = v.get<bool>();
        return s.is_live(on ? "true" : "false") ? std::optional<json>(on) : std::nullopt;
    }
    if (s.kind == "choice") {
        if (!v.is_string()) return std::nullopt;
        const std::string id = v.get<std::string>();
        return has_choice(s, id) && s.is_live(id) ? std::optional<json>(id) : std::nullopt;
    }
    if (s.kind == "multi") {
        if (!v.is_array()) return std::nullopt;
        std::vector<std::string> picked;
        for (const auto& x : v) {
            if (!x.is_string() || !has_choice(s, x.get<std::string>())) return std::nullopt;
            if (!has(picked, x.get<std::string>())) picked.push_back(x.get<std::string>());
        }
        json o = json::array();   // in the order OOTRR lists them, so maps compare equal whichever order they were ticked in
        for (const auto& c : s.choices) if (has(picked, c.id)) o.push_back(c.id);
        return o;
    }
    if (s.kind == "number") {
        auto n = whole(v);
        if (!n || *n < s.min || *n > s.max || (*n - s.min) % s.step != 0) return std::nullopt;
        return json(*n);
    }
    if (s.kind == "list") {
        if (!v.is_array() || (int64_t)v.size() > std::max(0, s.max_items)) return std::nullopt;
        json o = json::array();
        for (const auto& x : v) {
            if (!x.is_string()) return std::nullopt;
            const std::string& t = x.get_ref<const std::string&>();
            if (t.empty() || t.size() > 200) return std::nullopt;
            o.push_back(t);
        }
        return o;
    }
    return std::nullopt;
}

int64_t snap(const Setting& s, int64_t v) {
    int64_t step = std::max<int64_t>(1, s.step);
    return std::max(s.min, s.min + (int64_t)std::floor((v - s.min) / (double)step) * step);
}

int64_t max_of(const Setting& s, const json& values) {
    if (s.max_by.empty()) return s.max;
    auto by = whole(get(values, s.max_by));
    return by ? std::min(s.max, *by) : s.max;
}

bool deps_hold(const Setting& s, const json& values) {
    return std::all_of(s.deps.begin(), s.deps.end(), [&](const Dep& d) { return holds(d, values); });
}

State state_of(const Setting& s, const json& values) {
    return deps_hold(s, values) ? State::Open : s.has_disabled ? State::Held : State::Hidden;
}

json effective(const Schema& s, const json& values) {
    json o = values.is_object() ? values : json::object();
    for (int pass = 0; pass < 4; pass++) {   // a held value can make another's dependency fail: a few passes settle it
        bool changed = false;
        for (const auto& st : s.settings)
            if (st.has_disabled && !deps_hold(st, o) && get(o, st.id) != st.disabled) { o[st.id] = st.disabled; changed = true; }
        if (!changed) break;
    }
    // a number no higher than another's value (max_by) comes down to it, on its own step, when that one is lower now
    for (const auto& st : s.settings)
        if (st.kind == "number" && !st.max_by.empty())
            if (auto n = whole(get(o, st.id)); n && *n > max_of(st, o)) o[st.id] = snap(st, max_of(st, o));
    return o;
}

json for_ootrr(const Schema& s, const json& values) {
    json eff = effective(s, values), o = json::object();
    for (const auto& st : s.settings)   // a setting left out (Hidden) means nothing: it is not told, so it is its default
        if (!st.legacy && state_of(st, eff) != State::Hidden && get(eff, st.id) != st.default_value) o[st.id] = get(eff, st.id);
    return o;
}

std::string matching_preset(const Schema& s, const json& values) {
    json eff = effective(s, values);
    for (const auto& p : s.presets) {
        json mine;
        std::string err;
        if (!with_preset(s, p.id, mine, err)) continue;
        json want = effective(s, mine);
        bool same = std::all_of(s.settings.begin(), s.settings.end(), [&](const Setting& st) {
            bool both_hidden = state_of(st, eff) == State::Hidden && state_of(st, want) == State::Hidden;   // what either leaves out does not count
            return both_hidden || get(eff, st.id) == get(want, st.id);
        });
        if (same) return p.id;
    }
    return "";
}

std::vector<std::tuple<std::string, std::string, std::string>> gaps(const Schema& s, const json& asked) {
    std::vector<std::tuple<std::string, std::string, std::string>> o;
    if (!asked.is_object()) return o;
    for (const auto& kv : asked.items())
        if (const Setting* st = s.find(kv.key()); st && !st->legacy && !clean(*st, kv.value()))
            o.emplace_back(st->label, show(*st, kv.value()), show(*st, st->default_value));
    return o;
}

std::string show(const Setting& s, const json& v) {
    if (s.kind == "toggle") return v.is_boolean() && v.get<bool>() ? "On" : "Off";
    if (s.kind == "choice") {
        std::string id = v.is_string() ? v.get<std::string>() : "";
        for (const auto& c : s.choices) if (c.id == id) return c.label;
        return id;
    }
    if (s.kind == "multi" || s.kind == "list") {
        std::vector<std::string> labels;
        if (v.is_array())
            for (const auto& x : v) {
                if (!x.is_string() || x.get<std::string>().empty()) continue;
                std::string label = x.get<std::string>();
                for (const auto& c : s.choices) if (c.id == label) { label = c.label; break; }
                labels.push_back(label);
            }
        if (labels.empty()) return "None";
        if (labels.size() <= 3) { std::string o; for (size_t i = 0; i < labels.size(); i++) o += (i ? ", " : "") + labels[i]; return o; }
        return labels[0] + ", " + labels[1] + " and " + std::to_string(labels.size() - 2) + " more";
    }
    if (s.kind == "number") {
        auto n = whole(v);
        if (!n) return v.dump();
        if (s.times <= 0) return std::to_string(*n);
        char buf[48];
        std::snprintf(buf, sizeof buf, "%.2f", *n / (double)s.times);
        std::string t = buf;
        while (!t.empty() && t.back() == '0') t.pop_back();
        if (!t.empty() && t.back() == '.') t.pop_back();
        return t + "x";
    }
    return v.dump();
}
}
