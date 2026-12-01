// Archipelia: the Randomizer page's service (docs/archipelia/randomizer-page.md). One worker thread reads OOTRR's settings dump, keeps
// <archipelia>/randomizer.json, and makes the settings string in the background (about a second after the last change). The page
// reads snapshot() (a copy) and calls the actions, which return at once. Everything is behind one mutex.
#pragma once
#include <atomic>
#include <condition_variable>
#include <chrono>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "rando_codec.h"
#include "rando_menu.h"
#include "rando_schema.h"
#include "rando_view.h"

namespace ap::rando {
/// What the lobby join (or any caller that sends the player's options) takes
struct PlayerOptions {
    std::string preset_id;         // the apworld's preset the values equal: send this alone ("" none)
    std::string settings_string;   // else this (ready)
    bool ready = false;            // preset_id or settings_string is there to send
    bool making = false;           // the string is not made yet (or the settings are not loaded): wait
    std::string error;             // OOTRR's refusal, or why the settings are not available: do not send
};

class Service : public view::View {
public:
    /// root: <game>/archipelia. old_preset / old_string: what an old settings.ini held (the first start's values)
    Service(std::filesystem::path root, std::string ootrr_exe, std::string old_preset, std::string old_string);
    ~Service() override;
    void start();                  // the worker
    void stop();

    view::Snapshot snapshot() const override;
    void set_value(const std::string& id, const std::string& value) override;
    void set_item(const std::string& id, const std::string& option, bool on) override;
    void apply_preset(const std::string& id) override;
    void import_string(const std::string& text) override;
    void copy_string() override;
    void open_picker(const std::string&) override {}   // (a later piece)

    PlayerOptions player_options() const;

private:
    using Clock = std::chrono::steady_clock;
    void run();
    bool load(std::string& error);                 // worker: the dump, the store, the first seeding
    void change_locked();                          // values changed: save, make the string again later, rebuild
    void rebuild_locked();
    void make_job(std::unique_lock<std::mutex>& lk);
    void import_job(std::unique_lock<std::mutex>& lk, const std::string& text);
    const Setting* editable_locked(const std::string& id) const;

    std::filesystem::path root_;
    std::string exe_, old_preset_, old_string_;
    std::unique_ptr<Codec> codec_;                 // (the worker's alone)
    std::atomic<bool> cancel_{false};              // set by stop(): ends a running OOTRR call, so closing never waits on it

    mutable std::mutex mu_;
    std::condition_variable cv_;
    std::thread worker_;
    bool quit_ = false, loaded_ = false;
    std::string load_error_;
    Schema schema_;                                // (read-only once loaded_)
    std::vector<MenuPage> menu_;
    json values_ = json::object();
    view::Snapshot snap_;
    view::Make make_ = view::Make::Idle;
    std::string make_text_;                        // the string (Ready) or OOTRR's refusal (Error)
    std::string note_;                             // an import's warnings or failure: shown until the next change
    bool make_pending_ = false, import_pending_ = false;
    Clock::time_point due_;
    std::string import_text_;
    unsigned long long gen_ = 0;                   // counts changes: a made string for an older one is dropped
};
}
