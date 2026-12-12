// Archipelia: the logic world of a seed, from OOTRR itself: `ootrr ap-export --settings @<file> --seed <seed> --out <file>`
// writes the bundle (format "ootrr-ap-bundle") the apworld fills from. Cached under <archipelia>/tracker/ by settings,
// seed and the exe's size and time, as the apworld caches it (archipelago/ootrr/__init__.py export_custom). No game data
#pragma once
#include <filesystem>
#include <memory>
#include <string>
#include "../ap_proc.h"
#include "trk_world.h"

namespace ap::trk {
class Export {
public:
    /// Starts the export, or finds it cached. false with `error` when there is no OOTRR or it cannot start
    bool start(const std::filesystem::path& ootrr_exe, const std::filesystem::path& cache_dir, const std::string& settings,
               const std::string& seed, std::string& error);
    /// true while running; when it turns false, ok() says whether bundle() holds the world
    bool poll();
    bool running() const { return proc_ != nullptr; }   // (after start(): false when the world was in the cache)
    bool ok() const { return ok_; }
    const std::string& error() const { return error_; }
    const Bundle& bundle() const { return bundle_; }

private:
    void load();
    std::unique_ptr<Process> proc_;
    std::filesystem::path out_, held_;
    std::string log_, error_;
    Bundle bundle_;
    bool ok_ = false;
};
}
