// Archipelia: data package cache. Ported from X:/archipelia-soh ApDataPackageStore.cpp (ours); spdlog replaced by ap::log.
// apclientpp asks the store for each played game right after RoomInfo and saves every package it downloads.
#include <apclient.hpp>
#include "ap_datapackage.h"
#include "ap_log.h"
#include <fstream>
#include <string>
#include <utility>

namespace ap {
namespace {
class FileStore final : public APDataPackageStore {
public:
    explicit FileStore(std::filesystem::path dir) : dir_(std::move(dir)) {}

    bool load(const std::string& game, const std::string& checksum, nlohmann::json& data) override {
        auto path = path_for(game, checksum);
        if (path.empty()) return false;
        try {
            std::ifstream file(path, std::ios::binary);
            if (file.fail()) return false;   // not cached yet
            data = nlohmann::json::parse(file);
            return true;
        } catch (const std::exception& e) {
            log("unreadable data package cache " + path.string() + ": " + e.what());
            return false;
        }
    }

    bool save(const std::string& game, const nlohmann::json& data) override {
        if (!data.is_object()) return false;
        auto it = data.find("checksum");
        std::string checksum = it != data.end() && it->is_string() ? it->get<std::string>() : std::string();
        auto path = path_for(game, checksum);
        if (path.empty()) return false;
        try {
            std::error_code ec;
            std::filesystem::create_directories(path.parent_path(), ec);
            if (ec) { log("cannot create " + path.parent_path().string() + ": " + ec.message()); return false; }
            auto temp = path;
            temp += ".tmp";
            {
                std::ofstream file(temp, std::ios::binary);
                file << data.dump();
                if (!file) return false;
            }
            std::filesystem::rename(temp, path, ec);   // a half written file is never read back
            return !ec;
        } catch (const std::exception& e) {
            log("cannot save the data package of " + game + ": " + e.what());
            return false;
        }
    }

private:
    static std::string safe(std::string s) {
        for (char& c : s) {
            bool ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-' || c == '_' || c == '.' || c == ' ';
            if (!ok) c = '_';
        }
        return s;
    }
    std::filesystem::path path_for(const std::string& game, const std::string& checksum) const {
        std::string g = safe(game);
        if (g.empty() || g.front() == '.') return {};
        if (checksum.empty()) return dir_ / (g + ".json");   // servers before 0.4 announce no checksum
        return dir_ / g / (safe(checksum) + ".json");
    }
    std::filesystem::path dir_;
};
}  // namespace

std::unique_ptr<::APDataPackageStore> make_data_package_store(const std::filesystem::path& dir) {
    return std::make_unique<FileStore>(dir);
}
}  // namespace ap
