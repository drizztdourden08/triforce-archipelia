// Archipelia: the reach search (see trk_search.h; logic.py Search, explore)
#include "trk_search.h"

namespace ap::trk {
Search::Search(const World& w) : w_(w), cnt_(w.items.size(), 0), visited_(w.loc_name.size(), false) {
    const size_t n = w.nexits + w.loc_name.size(), r = w.region_name.size();
    for (int a = 0; a < 2; a++) reached_[a].assign(r, false), tods_[a].assign(r, 0), open_[a].assign(n, false), queued_[a].assign(n, false);
    for (int a = 0; a < 2; a++) reach(a, w.root);
}

void Search::add(int i, int k) {
    if (i < 0 || i >= (int)cnt_.size()) return;
    cnt_[i] += k;
    dirty_ = true;
    for (int s : w_.users[i])
        for (int a = 0; a < 2; a++) push(a, s, false);
}

void Search::push(int a, int s, bool op) {
    if (op) open_[a][s] = true;
    if (open_[a][s] && !queued_[a][s]) queued_[a][s] = true, queue_[a].push_back(s);
}

bool Search::wanted(int l) const {
    if (visited_[l]) return false;
    if (w_.loc_event[l] >= 0) return true;
    if (!place_) return false;
    const auto it = place_->find(l);
    return it != place_->end() && it->second >= 0 && it->second < (int)w_.adv.size() && w_.adv[it->second];
}

void Search::reach(int a, int r) {
    if (reached_[a][r]) return;
    reached_[a][r] = true;
    dirty_ = true;
    tods_[a][r] = w_.region_time[r];
    for (int e : w_.region_exits[r])
        if (!reached_[a][w_.exit_to[e]]) push(a, e, true);
    for (int l : w_.region_locs[r])
        if (wanted(l)) push(a, w_.nexits + l, true);
}

bool Search::test(const nlohmann::json& rule, int a, int region) {
    if (rule.is_boolean()) return rule.get<bool>();
    return ev(rule, RuleCtx{&cnt_, a, 0, region, this});
}

void Search::step(int a, int s) {
    if (!open_[a][s]) return;
    const int ne = w_.nexits;
    if (s < ne) {
        const int to = w_.exit_to[s];
        if (reached_[a][to]) { open_[a][s] = false; return; }
        if (test(w_.exit_rule[s], a, w_.exit_from[s])) open_[a][s] = false, reach(a, to);
        return;
    }
    const int l = s - ne;
    if (visited_[l]) { open_[a][s] = false; return; }
    if (!test(w_.loc_rule[l], a, w_.loc_region[l])) return;
    visited_[l] = true;
    open_[0][s] = open_[1][s] = false;
    dirty_ = true;
    if (w_.loc_event[l] >= 0) add(w_.loc_event[l], 1);
    else if (place_) {
        const auto it = place_->find(l);
        if (it != place_->end()) add(it->second, 1);
    }
}

bool Search::requeue_tod() {
    bool any = false;
    for (int s : w_.tod_users)
        for (int a = 0; a < 2; a++)
            if (open_[a][s] && !queued_[a][s]) push(a, s, false), any = true;
    return any;
}

void Search::settle(const std::map<int, int>& place) {
    place_ = &place;
    const int ne = w_.nexits;
    for (int l : w_.real) {
        if (!wanted(l)) continue;
        const int r = w_.loc_region[l];
        for (int a = 0; a < 2; a++)
            if (reached_[a][r] && !open_[a][ne + l]) push(a, ne + l, true);
    }
    for (;;) {
        for (bool moved = true; moved;) {
            moved = false;
            for (int a = 0; a < 2 && !moved; a++) {
                if (queue_[a].empty()) continue;
                const int s = queue_[a].back();
                queue_[a].pop_back();
                queued_[a][s] = false;
                step(a, s);
                moved = true;
            }
        }
        if (dirty_ && !w_.tod_users.empty()) {
            dirty_ = false;
            if (requeue_tod()) continue;
        }
        break;
    }
}

void Search::enter(int age, int region) {
    static const std::map<int, int> nothing;
    reach(age, region);
    settle(place_ ? *place_ : nothing);
}

bool Search::won() const { return ev(w_.goal, RuleCtx{&cnt_, kNoAge, 0, w_.root, nullptr}); }

bool Search::loc_access(int l) {
    const int r = w_.loc_region[l];
    for (int a = 0; a < 2; a++)
        if (reached_[a][r] && test(w_.loc_rule[l], a, r)) return true;
    return false;
}

bool Search::reach_tod(int region, int a, int flag) {
    if (!reached_[a][region]) return false;
    if (tods_[a][region] & flag) return true;
    return expand_tod(region, a, flag);
}

bool Search::expand_tod(int goal, int a, int flag) {
    std::vector<int> t = tods_[a], q;
    for (int r = 0; r < (int)t.size(); r++)
        if (t[r] & flag) q.insert(q.end(), w_.region_exits[r].begin(), w_.region_exits[r].end());
    bool hit = false;
    for (size_t k = 0; k < q.size(); k++) {
        const int x = q[k], to = w_.exit_to[x];
        if (!reached_[a][to] || (flag & ~t[to]) == 0) continue;
        const nlohmann::json& rule = w_.exit_rule[x];
        const bool ok = rule.is_boolean() ? rule.get<bool>() : ev(rule, RuleCtx{&cnt_, a, flag, w_.exit_from[x], nullptr});
        if (!ok) continue;
        t[to] |= flag;
        if (to == goal) { hit = true; break; }
        q.insert(q.end(), w_.region_exits[to].begin(), w_.region_exits[to].end());
    }
    tods_[a] = t;
    return hit;
}

Search explore(const World& w, const std::map<int, int>& place, const std::vector<std::pair<int, int>>& extra) {
    Search s(w);
    for (const auto& [i, n] : w.start) s.add(i, n);   // (logic.py adds the start to cnt directly: add() also queues its users)
    for (const auto& [i, n] : extra) s.add(i, n);
    s.settle(place);
    return s;
}
}
