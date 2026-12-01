// Archipelia: one log hook for the client files. The service sets the sink to the game's log (triforce_log.txt) when
// its thread starts (install_host_log, ap_log_host.cpp); without one (the tests) lines go to stderr.
#pragma once
#include <functional>
#include <string>

namespace ap {
void set_log_sink(std::function<void(const std::string&)> sink);
void log(const std::string& line);   // thread-safe; the line gets the "archipelia: " prefix
void install_host_log();             // ap_log_host.cpp: the sink is the renderer's logf (the game's log)
}
