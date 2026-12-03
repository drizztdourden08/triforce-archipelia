// Archipelia: the one Randomizer service of the process (started with the Archipelia service) and the tab's opening
#pragma once
#include <string>
#include "rando_options.h"
#include "rando_view.h"

namespace ap::rando {
void service_start(const std::string& game_folder, const std::string& ootrr_exe);   // once; reads an old settings.ini's preset and string for the first values
void service_stop();                                                                // the exit (ap::stop)
view::View* service_view();                                                         // null before service_start
PlayerOptions player_options();                                                     // before service_start: not ready, an error
/// The Randomizer tab chosen (menu thread): starts the services when needed, gives the page its view, opens the page
void tab_open(const std::string& game_folder, const std::string& mods_folder);
}
