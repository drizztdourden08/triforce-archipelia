// Archipelia: the client's log lines into the game's log (triforce_log.txt) through the renderer's logf (vk_main.cpp),
// which hands them to the host's log. Kept out of ap_log.cpp so the tests that build the client alone link without it.
#include "ap_log.h"

namespace mkwvk { void logf(const char* fmt, ...); }

namespace ap {
void install_host_log() {
    set_log_sink([](const std::string& line) { ::mkwvk::logf("%s", line.c_str()); });
}
}  // namespace ap
