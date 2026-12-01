// Archipelia: one log hook for the client files. The menu or the host glue may set a sink (the host log);
// the default writes to stderr. Thread-safe enough: set once before start().
#pragma once
#include <functional>
#include <string>

namespace ap {
void set_log_sink(std::function<void(const std::string&)> sink);
void log(const std::string& line);
}
