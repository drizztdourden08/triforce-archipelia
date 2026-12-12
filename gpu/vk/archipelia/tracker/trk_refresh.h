// Archipelia: the Tracker's worker (docs/archipelia/tracker.md, Live). One thread: exports the seed's logic world with OOTRR
// (trk_export.h), then recomputes access (and, once per seed, spheres) whenever the store changed. The feed (trk_feed.h)
// opens a seed and pokes it; nothing here runs on the menu or the service thread
#pragma once
#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include "trk_types.h"

namespace ap::trk {
class Refresher {
public:
    ~Refresher();
    /// a new seed is in the store (generation `gen`): build its world from `settings` and `seed`
    /// watch: the save in play says what is checked (trk_watch.h): a local seed, or an Archipelago seed listed with no room
    void open(uint64_t gen, Source source, bool watch, std::string settings, std::string seed, std::filesystem::path ootrr_exe,
              std::filesystem::path cache_dir);
    void poke();   // the store changed: recompute

private:
    struct Job {
        uint64_t gen;
        Source source;
        bool watch;
        std::string settings, seed;
        std::filesystem::path exe, cache;
    };
    void run();
    std::mutex mu_;
    std::condition_variable cv_;
    std::optional<Job> job_;
    bool poked_ = false, stop_ = false;
    std::thread th_;
};

Refresher& refresher();   // the one worker of the process (its thread starts with the first open)
}
