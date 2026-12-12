// Archipelia: the panel header's names as the host gave them (see trk_panel_names.h)
#include <cstring>
#include <mutex>
#include "trk_panel_names.h"

namespace ap::trk {
namespace {
// (a chunk: bit 30 the mark, bits 28-29 the tab, bits 24-27 the chunk's number, bits 0-23 three bytes, low first; the name
// ends with the chunk that holds its NUL, so a name is at most 47 bytes)
constexpr int kTabs = 3, kChunks = 16, kBytes = 3;
constexpr const char* kFallback[kTabs] = {"Key Items", "Threads of Time", "Map"};
std::mutex g_mu;
std::string g_name[kTabs];                    // (what the host gave whole; empty: none)
char g_pending[kTabs][kChunks * kBytes + 1];
int g_next[kTabs];                            // (the chunk the tab's name waits for next)
}

std::string panel_name(int tab) {
    if (tab == 3) return "Tracker";
    if (tab < 0 || tab >= kTabs) return {};
    std::lock_guard<std::mutex> g(g_mu);
    return g_name[tab].empty() ? kFallback[tab] : g_name[tab];
}

void panel_name_put(int value) {
    const int tab = value >> 28 & 3, chunk = value >> 24 & 15;
    if (tab >= kTabs) return;
    std::lock_guard<std::mutex> g(g_mu);
    if (chunk == 0) g_next[tab] = 0;
    if (chunk != g_next[tab]) return;         // (a chunk lost: the name waits for its next beginning)
    bool ended = false;
    for (int i = 0; i < kBytes; i++) {
        const char c = (char)(value >> (8 * i) & 255);
        g_pending[tab][chunk * kBytes + i] = c;
        if (!c) { ended = true; break; }
    }
    if (ended) {
        g_name[tab] = g_pending[tab];
        g_next[tab] = 0;
    } else if (++g_next[tab] >= kChunks) {
        g_next[tab] = 0;                      // (no end within 47 bytes: not a name)
    }
}
}
