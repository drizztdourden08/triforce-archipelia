// Archipelia: the Tracker's live store (see trk_store.h)
#include "trk_store.h"
#include <unordered_map>

namespace ap::trk {
void Store::touched_locked() {
    s_.counts = count(s_.locs);
    s_.version++;
    s_.updated_ms = now_ms();
}

void Store::begin(Source source, std::vector<Loc> locs, bool carry) {
    std::lock_guard<std::mutex> lk(mu_);
    std::unordered_map<std::string, const Loc*> before;
    if (carry)
        for (const Loc& l : s_.locs) before[l.name] = &l;
    for (Loc& l : locs) {
        l.checked = false, l.access = Access::Unknown, l.sphere = kNoSphere;
        const auto it = before.find(l.name);
        if (it == before.end()) continue;
        l.checked = it->second->checked, l.access = it->second->access, l.sphere = it->second->sphere;
    }
    if (!carry) hinted_.clear();
    for (Loc& l : locs) l.hinted = l.ap_id && hinted_.count(l.ap_id);
    s_.source = source, s_.locs = std::move(locs), s_.status.clear(), standing_.clear();
    if (!carry) held_.clear();
    gen_++, dirty_ = true;
    touched_locked();
}

void Store::end() {
    std::lock_guard<std::mutex> lk(mu_);
    s_.source = Source::None, s_.locs.clear(), s_.status.clear(), standing_.clear(), hinted_.clear();
    held_.clear();
    gen_++, dirty_ = false;
    touched_locked();
}

void Store::set_hinted(const std::set<int64_t>& ids) {
    std::lock_guard<std::mutex> lk(mu_);
    if (ids == hinted_) return;
    hinted_ = ids;
    for (Loc& l : s_.locs) l.hinted = l.ap_id && hinted_.count(l.ap_id);
    touched_locked();
}

void Store::set_checked_ids(const std::set<int64_t>& ids) {
    std::lock_guard<std::mutex> lk(mu_);
    for (Loc& l : s_.locs) {
        l.checked = l.ap_id && ids.count(l.ap_id);
        if (l.checked) l.access = Access::Checked;
        else if (l.access == Access::Checked) l.access = Access::Unknown;
    }
    dirty_ = true;
    touched_locked();
}

void Store::add_checked_ids(const std::vector<int64_t>& ids) {
    std::lock_guard<std::mutex> lk(mu_);
    std::unordered_map<int64_t, Loc*> by;
    for (Loc& l : s_.locs)
        if (l.ap_id) by[l.ap_id] = &l;
    bool any = false;
    for (int64_t id : ids) {
        auto it = by.find(id);
        if (it == by.end() || it->second->checked) continue;
        it->second->checked = true, it->second->access = Access::Checked, any = true;
    }
    if (any) dirty_ = true, touched_locked();
}

void Store::set_checked_names(uint64_t gen, const std::set<std::string>& names) {
    std::lock_guard<std::mutex> lk(mu_);
    if (gen != gen_) return;
    bool any = false;
    for (Loc& l : s_.locs) {
        const bool on = names.count(l.name) > 0;
        if (on == l.checked) continue;
        l.checked = on, l.access = on ? Access::Checked : Access::Unknown, any = true;
    }
    if (any) dirty_ = true, touched_locked();
}

std::map<std::string, int> Store::held() const {
    const std::lock_guard lock(mu_);
    return held_all(s_.source, held_, s_.locs);
}

std::map<std::string, int> held_all(Source source, const std::map<std::string, int>& received, const std::vector<Loc>& locs) {
    std::map<std::string, int> held;
    if (source != Source::Local) held = received;
    for (const Loc& l : locs)
        if (l.checked && l.own && !l.item.empty()) held[l.item]++;
    return held;
}

Counts Store::counts() const {
    const std::lock_guard lock(mu_);
    return s_.counts;
}

void Store::set_held(const std::map<std::string, int>& held) {
    std::lock_guard<std::mutex> lk(mu_);
    if (held == held_) return;
    held_ = held, dirty_ = true;
}

void Store::set_access(uint64_t gen, const std::vector<Access>& access, const std::vector<int>& spheres) {
    std::lock_guard<std::mutex> lk(mu_);
    if (gen != gen_ || access.size() != s_.locs.size() || spheres.size() != s_.locs.size()) return;
    for (size_t i = 0; i < s_.locs.size(); i++) {
        Loc& l = s_.locs[i];
        l.sphere = spheres[i];
        l.access = l.checked ? Access::Checked : access[i];
    }
    s_.status.clear();
    touched_locked();
}

void Store::set_standing(const std::string& text) {
    std::lock_guard<std::mutex> lk(mu_);
    if (standing_ == text) return;
    standing_ = text;
    touched_locked();
}

void Store::set_status(const std::string& status) {
    std::lock_guard<std::mutex> lk(mu_);
    if (s_.status == status) return;
    s_.status = status;
    touched_locked();
}

void Store::keep_only(uint64_t gen, const std::set<std::string>& names) {
    std::lock_guard<std::mutex> lk(mu_);
    if (gen != gen_) return;
    std::vector<Loc> kept;
    for (Loc& l : s_.locs)
        if (names.count(l.name)) kept.push_back(std::move(l));
    s_.locs = std::move(kept);
    dirty_ = true;
    touched_locked();
}

uint64_t Store::gen() const {
    std::lock_guard<std::mutex> lk(mu_);
    return gen_;
}

uint64_t Store::version() const {
    std::lock_guard<std::mutex> lk(mu_);
    return s_.version;
}

Source Store::source() const {
    std::lock_guard<std::mutex> lk(mu_);
    return s_.source;
}

Snapshot Store::snapshot() const {
    std::lock_guard<std::mutex> lk(mu_);
    Snapshot out = s_;
    if (!standing_.empty()) out.status = standing_ + (out.status.empty() ? "" : " " + out.status);
    return out;
}

bool Store::dirty() const {
    std::lock_guard<std::mutex> lk(mu_);
    return dirty_;
}

Store::Work Store::take_work() {
    std::lock_guard<std::mutex> lk(mu_);
    dirty_ = false;
    return Work{gen_, s_.source, s_.locs, held_};
}

Store& store() {
    static Store s;
    return s;
}
}
