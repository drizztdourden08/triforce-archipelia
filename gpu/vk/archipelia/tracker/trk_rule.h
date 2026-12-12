// Archipelia: an OOTRR compiled rule evaluated (port of archipelago/ootrr/logic.py ev, value, deps; MIT, OOTRR).
// A rule is true, false, or [tag, ...]: h (has n), and, or, c (constant), not, any, all, ageis, tod, i (count), d (distinct
// held), age, neg, bin, cmp, if, list. Values follow Python's rules as the apworld evaluates them (trk_value.cpp)
#pragma once
#include <cstdint>
#include <set>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

namespace ap::trk {
struct Value {
    enum Kind { None, Bool, Int, Float, Str, List } k = None;
    bool b = false;
    int64_t i = 0;
    double f = 0;
    std::string s;
    std::vector<Value> l;
};
Value from_json(const nlohmann::json& j);
bool truthy(const Value& v);
bool compare(const std::string& op, const Value& a, const Value& b);
Value arith(const std::string& op, const Value& a, const Value& b);   // None: undefined (a division by zero, a bad type)

/// What a time-of-day rule asks the search: whether `region` is reached by age `age` at a time in `flag`
class TodAsk {
public:
    virtual ~TodAsk() = default;
    virtual bool reach_tod(int region, int age, int flag) = 0;
};

constexpr int kNoAge = -1;   // the goal is asked with no age
struct RuleCtx {
    const std::vector<int>* cnt;
    int age;          // 0 adult, 1 child (logic.py AGES), kNoAge
    int tod;          // the time-of-day flags assumed (0: ask the search)
    int region;
    TodAsk* q;        // null: no search to ask
};

bool ev(const nlohmann::json& n, const RuleCtx& c);
Value value(const nlohmann::json& n, const RuleCtx& c);
/// the items a rule reads (into `out`); `tod` set when it asks the time of day
void deps(const nlohmann::json& n, std::set<int>& out, bool& tod);
}
