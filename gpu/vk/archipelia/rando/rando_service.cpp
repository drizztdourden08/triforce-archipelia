// Archipelia: the Randomizer page's service (see rando_service.h)
#include "rando_service.h"
#include <algorithm>
#include <cstdlib>
#include "../ap_log.h"
#include "rando_clipboard.h"
#include "rando_snapshot.h"
#include "rando_store.h"
#include "rando_values.h"

namespace ap::rando {
namespace {
std::string joined(const std::vector<std::string>& v) {
    std::string o;
    for (const std::string& s : v) o += (o.empty() ? "" : "; ") + s;
    return o;
}
}

Service::Service(std::filesystem::path root, std::string ootrr_exe, std::string old_preset, std::string old_string)
    : root_(std::move(root)), exe_(std::move(ootrr_exe)), old_preset_(std::move(old_preset)), old_string_(std::move(old_string)) {}

Service::~Service() { stop(); }

void Service::start() { worker_ = std::thread([this] { run(); }); }

void Service::stop() {
    cancel_ = true;
    { std::lock_guard<std::mutex> l(mu_); quit_ = true; }
    cv_.notify_all();
    if (worker_.joinable()) worker_.join();
}

bool Service::load(std::string& error) {
    std::string out;
    if (!dump_settings(exe_, out, error, &cancel_)) return false;
    const size_t a = out.find('{'), b = out.rfind('}');
    json root = a != std::string::npos && b != std::string::npos && b > a ? json::parse(out.substr(a, b - a + 1), nullptr, false) : json();
    if (root.is_discarded() || !root.is_object()) { error = "The randomizer's settings could not be read."; return false; }
    Schema schema;
    if (!parse_schema(root, schema, error)) return false;
    std::vector<MenuPage> menu = parse_menu(root.contains("menu") ? root["menu"] : json());
    codec_ = std::make_unique<Codec>(exe_, root_ / "rando-work", &cancel_);

    const std::filesystem::path file = root_ / "randomizer.json";
    Stored stored;
    const bool had = read_store(file, stored);
    json values = had ? adopt(schema, stored.values) : defaults(schema);
    std::vector<std::string> warnings;
    if (!had) {
        json seeded;
        if (seed_from_old(schema, *codec_, old_preset_, old_string_, seeded, warnings)) values = seeded;   // (blocks: not under the lock)
    }
    std::lock_guard<std::mutex> l(mu_);
    schema_ = std::move(schema), menu_ = std::move(menu), values_ = std::move(values);
    loaded_ = true;
    if (!had) change_locked();   // (the first file is written; the string is made after a second)
    else if (matching_preset(schema_, values_).empty()) make_pending_ = true, due_ = Clock::now(), make_ = view::Make::Making;
    note_ = joined(warnings);
    rebuild_locked();
    return true;
}

void Service::run() {
    std::string error;
    const bool ok = load(error);
    std::unique_lock<std::mutex> lk(mu_);
    if (!ok) {
        load_error_ = error;
        ap::log("randomizer settings: " + error);
    }
    while (!quit_) {
        if (!loaded_) { cv_.wait(lk, [&] { return quit_; }); continue; }
        if (import_pending_) {
            const std::string text = std::move(import_text_);
            import_pending_ = false;
            import_job(lk, text);
        } else if (make_pending_) {
            if (Clock::now() >= due_) make_job(lk);
            else cv_.wait_until(lk, due_);
        } else {
            cv_.wait(lk);
        }
    }
}

void Service::make_job(std::unique_lock<std::mutex>& lk) {
    const json values = values_;
    const unsigned long long gen = gen_;
    make_pending_ = false;
    lk.unlock();
    const EncodeResult r = codec_->encode(schema_, values);
    lk.lock();
    if (gen != gen_ || make_pending_) return;   // (changed meanwhile: the next make is queued)
    make_ = r.ok ? view::Make::Ready : view::Make::Error;
    make_text_ = r.ok ? r.settings_string : r.error;
    rebuild_locked();
}

void Service::import_job(std::unique_lock<std::mutex>& lk, const std::string& text) {
    lk.unlock();
    const DecodeResult d = codec_->decode(schema_, text);
    lk.lock();
    if (d.ok) {
        values_ = d.values;
        change_locked();
        note_ = joined(d.warnings);
    } else {
        note_ = d.error;
        make_pending_ = true, due_ = Clock::now();   // (the string the values had comes back at once: it is kept)
    }
    rebuild_locked();
}

void Service::change_locked() {
    gen_++;
    note_.clear();
    make_ = view::Make::Making, make_text_.clear();
    make_pending_ = true, due_ = Clock::now() + std::chrono::seconds(1);
    Stored s;
    s.ootrr = std::to_string(schema_.version), s.values = values_;
    if (!write_store(root_ / "randomizer.json", s)) ap::log("cannot write " + (root_ / "randomizer.json").string());
    rebuild_locked();
    cv_.notify_all();
}

void Service::rebuild_locked() {
    snap_ = build_snapshot(schema_, menu_, values_);
    if (!note_.empty() && make_ != view::Make::Making) snap_.make = view::Make::Error, snap_.text = note_;
    else snap_.make = make_, snap_.text = make_text_;
}

view::Snapshot Service::snapshot() const {
    std::lock_guard<std::mutex> l(mu_);
    return snap_;
}

const Setting* Service::editable_locked(const std::string& id) const {
    if (!loaded_) return nullptr;
    const Setting* st = schema_.find(id);
    if (!st || st->legacy) return nullptr;
    return avail_of(*st, effective(schema_, values_)) == view::Avail::Open ? st : nullptr;
}

void Service::set_value(const std::string& id, const std::string& value) {
    std::lock_guard<std::mutex> l(mu_);
    const Setting* st = editable_locked(id);
    if (!st) return;
    json v;
    if (st->kind == "toggle") v = value == "1";
    else if (st->kind == "choice") v = value;
    else if (st->kind == "number") {
        char* end = nullptr;
        const long long n = std::strtoll(value.c_str(), &end, 10);
        if (value.empty() || *end) return;
        v = std::min<int64_t>(n, max_of(*st, effective(schema_, values_)));
    } else return;   // (a Multi: set_item; a List: its picker)
    const auto cleaned = clean(*st, v);
    if (!cleaned || (values_.contains(id) && values_[id] == *cleaned)) return;
    values_[id] = *cleaned;
    change_locked();
}

void Service::set_item(const std::string& id, const std::string& option, bool on) {
    std::lock_guard<std::mutex> l(mu_);
    const Setting* st = editable_locked(id);
    if (!st || st->kind != "multi") return;
    json now = values_.contains(id) && values_[id].is_array() ? values_[id] : json::array();
    json next = json::array();
    for (const auto& x : now) if (!(x.is_string() && x.get<std::string>() == option)) next.push_back(x);
    if (on) next.push_back(option);
    const auto cleaned = clean(*st, next);   // (OOTRR's order; an option it does not list is refused)
    if (!cleaned || (values_.contains(id) && values_[id] == *cleaned)) return;
    values_[id] = *cleaned;
    change_locked();
}

void Service::apply_preset(const std::string& id) {
    std::lock_guard<std::mutex> l(mu_);
    json v;
    std::string error;
    if (!loaded_ || !with_preset(schema_, id, v, error)) return;
    values_ = std::move(v);
    change_locked();
}

void Service::import_string(const std::string& text) {
    std::lock_guard<std::mutex> l(mu_);
    if (!loaded_) return;
    import_pending_ = true, import_text_ = text;
    note_.clear(), make_ = view::Make::Making, make_text_.clear();
    rebuild_locked();
    cv_.notify_all();
}

void Service::copy_string() {
    std::string text;
    {
        std::lock_guard<std::mutex> l(mu_);
        if (make_ != view::Make::Ready) return;
        text = make_text_;
    }
    if (!clipboard_set(text)) ap::log("the clipboard could not be written");
}

PlayerOptions Service::player_options() const {
    std::lock_guard<std::mutex> l(mu_);
    PlayerOptions o;
    if (!loaded_) {
        o.error = load_error_;
        o.making = load_error_.empty();
        return o;
    }
    if (!snap_.preset.empty()) {   // (a preset needs no string)
        o.preset_id = snap_.preset, o.ready = true;
        return o;
    }
    if (make_ == view::Make::Ready) o.settings_string = make_text_, o.ready = true;
    else if (make_ == view::Make::Error) o.error = make_text_;
    else o.making = true;   // (Making, or Idle with a string still to be made)
    return o;
}
}
