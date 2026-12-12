// Archipelia: the Tracker's worker (see trk_refresh.h)
#include "trk_refresh.h"
#include <chrono>
#include <memory>
#include <set>
#include "../ap_log.h"
#include "trk_export.h"
#include "trk_store.h"
#include "trk_sweep.h"
#include "trk_watch.h"
#include "trk_world.h"

namespace ap::trk {
namespace {
// OOTRR's export is a child process with no blocking wait (ap_proc.h): while one runs, its end is read this often
constexpr auto kExportPoll = std::chrono::milliseconds(100);

struct Seed {
    uint64_t gen = 0;
    Source source = Source::None;
    bool watch = false;
    Export exp;
    bool exporting = false, ready = false;
    std::vector<int> spheres;
};

void failed(const std::string& error) {
    log("the Tracker's logic export failed: " + error);
    store().set_status(error);
}

void export_done(Seed& s) {
    s.exporting = false;
    if (!s.exp.ok()) { failed(s.exp.error()); return; }
    s.ready = true;
    log("the Tracker's logic export is done: " + std::to_string(s.exp.bundle().world.loc_name.size()) + " locations, " +
        std::to_string(s.exp.bundle().free.size()) + " shuffled");
    if (!s.watch) return;
    if (s.source == Source::Local) {   // (a patch lists the shuffled locations only: a spoiler lists the fixed ones too)
        std::set<std::string> shuffled;
        const World& w = s.exp.bundle().world;
        for (int l : s.exp.bundle().free) shuffled.insert(w.loc_name[l]);
        store().keep_only(s.gen, shuffled);
    }
    watch_open(s.gen, s.exp.bundle());   // (the save in play says what is checked: trk_watch.h)
}

void recompute(Seed& s) {
    Store::Work work = store().take_work();
    if (work.gen != s.gen) return;   // (a newer seed: its job is on its way)
    const Bundle& b = s.exp.bundle();
    if (s.spheres.size() != work.locs.size()) s.spheres = compute_spheres(b, work);
    store().set_access(work.gen, compute_access(b, work), s.spheres);
}
}

Refresher::~Refresher() {
    {
        std::lock_guard<std::mutex> lk(mu_);
        stop_ = true;
    }
    cv_.notify_all();
    if (th_.joinable()) th_.join();
}

void Refresher::open(uint64_t gen, Source source, bool watch, std::string settings, std::string seed, std::filesystem::path exe,
                     std::filesystem::path cache) {
    {
        std::lock_guard<std::mutex> lk(mu_);
        job_ = Job{gen, source, watch, std::move(settings), std::move(seed), std::move(exe), std::move(cache)};
        if (!th_.joinable()) th_ = std::thread([this] { run(); });
    }
    cv_.notify_all();
}

void Refresher::poke() {
    {
        std::lock_guard<std::mutex> lk(mu_);
        poked_ = true;
    }
    cv_.notify_all();
}

void Refresher::run() {
    auto seed = std::make_unique<Seed>();
    for (;;) {
        std::optional<Job> job;
        {
            std::unique_lock<std::mutex> lk(mu_);
            const auto woken = [this] { return stop_ || poked_ || job_.has_value(); };
            if (seed->exporting) cv_.wait_for(lk, kExportPoll, woken);
            else cv_.wait(lk, woken);
            if (stop_) return;
            job.swap(job_);
            poked_ = false;
        }
        if (job) {
            seed = std::make_unique<Seed>();
            seed->gen = job->gen, seed->source = job->source, seed->watch = job->watch;
            std::string error;
            if (seed->exp.start(job->exe, job->cache, job->settings, job->seed, error)) {
                seed->exporting = true;
                log(std::string("the Tracker's logic export ") + (seed->exp.running() ? "started" : "is cached") + " in " + job->cache.string());
            } else failed(error);
        }
        if (seed->exporting && !seed->exp.poll()) export_done(*seed);
        if (seed->ready && (store().dirty() || seed->spheres.empty())) recompute(*seed);
    }
}

Refresher& refresher() {
    static Refresher r;
    return r;
}
}
