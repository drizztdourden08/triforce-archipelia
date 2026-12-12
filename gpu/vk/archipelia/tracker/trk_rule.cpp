// Archipelia: an OOTRR compiled rule evaluated (see trk_rule.h; logic.py ev, value, deps)
#include "trk_rule.h"

namespace ap::trk {
namespace {
const char* const kAges[2] = {"adult", "child"};

int cnt_of(const RuleCtx& c, const nlohmann::json& ix) {
    const int i = ix.get<int>();
    return i >= 0 && i < (int)c.cnt->size() ? (*c.cnt)[i] : 0;
}
Value of_bool(bool b) { Value v; v.k = Value::Bool, v.b = b; return v; }
Value of_int(int64_t i) { Value v; v.k = Value::Int, v.i = i; return v; }
}

bool ev(const nlohmann::json& n, const RuleCtx& c) {
    if (n.is_boolean()) return n.get<bool>();
    if (!n.is_array() || n.empty() || !n[0].is_string()) return false;
    const std::string& t = n[0].get_ref<const std::string&>();
    if (t == "h") return cnt_of(c, n[1]) >= n[2].get<int>();
    if (t == "and") {
        for (const auto& x : n[1])
            if (!ev(x, c)) return false;
        return true;
    }
    if (t == "or") {
        for (const auto& x : n[1])
            if (ev(x, c)) return true;
        return false;
    }
    if (t == "c") return truthy(from_json(n[1]));
    if (t == "not") return !ev(n[1], c);
    if (t == "any") {
        for (const auto& i : n[1])
            if (cnt_of(c, i) > 0) return true;
        return false;
    }
    if (t == "all") {
        for (const auto& i : n[1])
            if (cnt_of(c, i) <= 0) return false;
        return true;
    }
    if (t == "ageis") return c.age != kNoAge && n[1].get<std::string>() == kAges[c.age];
    if (t == "tod") {
        const int f = n[1].get<int>();
        if (c.tod != 0) return (c.tod & f) != 0;
        if (ev(n[2], c)) return true;
        if (!c.q) return false;
        if (c.age != kNoAge) return c.q->reach_tod(c.region, c.age, f);
        return c.q->reach_tod(c.region, 0, f) || c.q->reach_tod(c.region, 1, f);
    }
    return truthy(value(n, c));
}

Value value(const nlohmann::json& n, const RuleCtx& c) {
    if (n.is_boolean()) return of_bool(n.get<bool>());
    if (!n.is_array() || n.empty() || !n[0].is_string()) return Value{};
    const std::string& t = n[0].get_ref<const std::string&>();
    if (t == "c") return from_json(n[1]);
    if (t == "i") return of_int(cnt_of(c, n[1]));
    if (t == "d") {
        int64_t k = 0;
        for (const auto& i : n[1]) k += cnt_of(c, i) > 0;
        return of_int(k);
    }
    if (t == "age") {
        if (c.age == kNoAge) return of_bool(false);
        Value v; v.k = Value::Str, v.s = kAges[c.age];
        return v;
    }
    if (t == "neg") {
        Value v = value(n[1], c);
        if (v.k == Value::Int) return of_int(-v.i);
        if (v.k == Value::Float) { v.f = -v.f; return v; }
        return of_bool(false);
    }
    if (t == "bin") {
        const Value r = arith(n[1].get<std::string>(), value(n[2], c), value(n[3], c));
        return r.k == Value::None ? of_bool(false) : r;
    }
    if (t == "cmp") return of_bool(compare(n[1].get<std::string>(), value(n[2], c), value(n[3], c)));
    if (t == "if") return ev(n[1], c) ? value(n[2], c) : value(n[3], c);
    if (t == "list") {
        Value v; v.k = Value::List;
        for (const auto& x : n[1]) v.l.push_back(value(x, c));
        return v;
    }
    return of_bool(ev(n, c));
}

void deps(const nlohmann::json& n, std::set<int>& out, bool& tod) {
    if (!n.is_array() || n.empty() || !n[0].is_string()) return;
    const std::string& t = n[0].get_ref<const std::string&>();
    if (t == "h" || t == "i") out.insert(n[1].get<int>());
    else if (t == "any" || t == "all" || t == "d") {
        for (const auto& i : n[1]) out.insert(i.get<int>());
    } else if (t == "and" || t == "or" || t == "list") {
        for (const auto& x : n[1]) deps(x, out, tod);
    } else if (t == "tod") {
        tod = true;
        deps(n[2], out, tod);
    } else if (t == "not" || t == "neg") deps(n[1], out, tod);
    else if (t == "cmp" || t == "bin") deps(n[2], out, tod), deps(n[3], out, tod);
    else if (t == "if") deps(n[1], out, tod), deps(n[2], out, tod), deps(n[3], out, tod);
}
}
