// Archipelia: persistent cache of the per-game data packages (location and item names). Ported from
// soh/soh/Network/Archipelia/Archipelago/ApDataPackageStore.{h,cpp} of X:/archipelia-soh (our code; provenance
// checked with `git log --follow --format=%an`). Include apclient.hpp before using the returned object.
#pragma once
#include <filesystem>
#include <memory>

class APDataPackageStore;   // apclientpp

namespace ap {
// Files are <dir>/<game>/<checksum>.json, like apclientpp's own store. Failures are logged and never thrown.
std::unique_ptr<::APDataPackageStore> make_data_package_store(const std::filesystem::path& dir);
}
