// Archipelia: log hook.
#include "ap_log.h"
#include <cstdio>
#include <mutex>

namespace ap {
namespace {
std::mutex g_mu;
std::function<void(const std::string&)> g_sink;
}

void set_log_sink(std::function<void(const std::string&)> sink) {
    std::lock_guard<std::mutex> l(g_mu);
    g_sink = std::move(sink);
}

void log(const std::string& line) {
    std::lock_guard<std::mutex> l(g_mu);
    if (g_sink) g_sink("[Archipelia] " + line);
    else std::fprintf(stderr, "[Archipelia] %s\n", line.c_str());
}
}
