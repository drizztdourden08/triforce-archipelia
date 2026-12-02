// Archipelia: the one Randomizer service of the process (see rando_global.h)
#include "rando_global.h"
#include "../ap_paths.h"
#include "../ap_service.h"
#include "../ap_settings.h"
#include "rando_page.h"
#include "rando_service.h"

namespace ap::rando {
namespace {
std::mutex g_mu;
std::unique_ptr<Service> g_service;
}

void service_start(const std::string& game_folder, const std::string& ootrr_exe) {
    std::lock_guard<std::mutex> l(g_mu);
    if (g_service || ootrr_exe.empty()) return;
    const Paths paths = make_paths(game_folder, ootrr_exe);
    const ApSettings old = load_settings(paths.settings_ini);   // (preset and settings_string: read once, for the first values)
    g_service = std::make_unique<Service>(paths.root, ootrr_exe, old.preset, old.settings_string);
    g_service->start();
}

void service_stop() {
    std::lock_guard<std::mutex> l(g_mu);
    page_set_view(nullptr);   // (the page holds the view: it lets go before the service goes)
    g_service.reset();
}

view::View* service_view() {
    std::lock_guard<std::mutex> l(g_mu);
    return g_service.get();
}

PlayerOptions player_options() {
    std::lock_guard<std::mutex> l(g_mu);
    if (g_service) return g_service->player_options();
    PlayerOptions o;
    o.error = "The randomizer is not available.";
    return o;
}

void tab_open(const std::string& game_folder, const std::string& mods_folder) {
    if (!available(game_folder)) return;
    start(game_folder, mods_folder);   // (the Archipelia service; it starts this one, and is a no-op when it already runs)
    page_set_view(service_view());
    page_open();
}
}
