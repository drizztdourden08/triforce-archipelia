// Archipelia: a rule's values with Python's rules, as OOTRR's apworld has them (logic.py num, same, member, compare, arith)
#include <cmath>
#include <optional>
#include "trk_rule.h"

namespace ap::trk {
namespace {
std::optional<double> num(const Value& v) {
    if (v.k == Value::Bool) return v.b ? 1.0 : 0.0;
    if (v.k == Value::Int) return (double)v.i;
    if (v.k == Value::Float) return v.f;
    return std::nullopt;
}

bool same(const Value& a, const Value& b) {
    const auto x = num(a), y = num(b);
    if (x && y) return *x == *y;
    if (a.k != b.k) return false;
    if (a.k == Value::Str) return a.s == b.s;
    if (a.k == Value::None) return true;
    if (a.k != Value::List || a.l.size() != b.l.size()) return false;
    for (size_t i = 0; i < a.l.size(); i++)
        if (!same(a.l[i], b.l[i])) return false;
    return true;
}

bool member(const Value& a, const Value& b) {   // (a constant object is a list of its keys: from_json)
    if (b.k == Value::List) {
        for (const Value& x : b.l)
            if (same(a, x)) return true;
        return false;
    }
    if (b.k == Value::Str) return a.k == Value::Str && b.s.find(a.s) != std::string::npos;
    return false;
}

Value of_int(int64_t i) { Value v; v.k = Value::Int, v.i = i; return v; }
Value of_float(double f) { Value v; v.k = Value::Float, v.f = f; return v; }
int64_t floor_div(int64_t a, int64_t b) { const int64_t q = a / b; return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q; }
}

Value from_json(const nlohmann::json& j) {
    Value v;
    if (j.is_boolean()) v.k = Value::Bool, v.b = j.get<bool>();
    else if (j.is_number_integer()) v.k = Value::Int, v.i = j.get<int64_t>();
    else if (j.is_number()) v.k = Value::Float, v.f = j.get<double>();
    else if (j.is_string()) v.k = Value::Str, v.s = j.get<std::string>();
    else if (j.is_array()) {
        v.k = Value::List;
        for (const auto& x : j) v.l.push_back(from_json(x));
    } else if (j.is_object()) {
        v.k = Value::List;
        for (auto it = j.begin(); it != j.end(); ++it) { Value key; key.k = Value::Str, key.s = it.key(); v.l.push_back(key); }
    }
    return v;
}

bool truthy(const Value& v) {
    switch (v.k) {
    case Value::Bool: return v.b;
    case Value::Int: return v.i != 0;
    case Value::Float: return v.f != 0;
    case Value::Str: return !v.s.empty();
    case Value::List: return !v.l.empty();
    default: return false;
    }
}

bool compare(const std::string& op, const Value& a, const Value& b) {
    if (op == "==") return same(a, b);
    if (op == "!=") return !same(a, b);
    if (op == "in") return member(a, b);
    if (op == "not in") return !member(a, b);
    const auto x = num(a), y = num(b);
    if (!x || !y) {
        if (a.k != Value::Str || b.k != Value::Str) return false;
        const int c = a.s.compare(b.s);
        return op == "<" ? c < 0 : op == "<=" ? c <= 0 : op == ">" ? c > 0 : c >= 0;
    }
    return op == "<" ? *x < *y : op == "<=" ? *x <= *y : op == ">" ? *x > *y : *x >= *y;
}

Value arith(const std::string& op, const Value& a, const Value& b) {
    if (a.k == Value::Int && b.k == Value::Int) {
        if (op == "+") return of_int(a.i + b.i);
        if (op == "-") return of_int(a.i - b.i);
        if (op == "*") return of_int(a.i * b.i);
        if (b.i == 0) return Value{};
        if (op == "//") return of_int(floor_div(a.i, b.i));
        if (op == "%") return of_int(a.i - b.i * floor_div(a.i, b.i));
        return of_float((double)a.i / (double)b.i);
    }
    if (a.k == Value::Str && b.k == Value::Str && op == "+") { Value v; v.k = Value::Str, v.s = a.s + b.s; return v; }
    const auto x = num(a), y = num(b);
    if (!x || !y) return Value{};
    if (op == "+") return of_float(*x + *y);
    if (op == "-") return of_float(*x - *y);
    if (op == "*") return of_float(*x * *y);
    if (*y == 0.0) return Value{};
    if (op == "/") return of_float(*x / *y);
    if (op == "//") return of_float(std::floor(*x / *y));
    return of_float(*x - *y * std::floor(*x / *y));
}
}
