// Archipelia: host<->renderer byte channel (see docs/archipelia/design.md section 2b)
#include "ap_channel.h"
#include <atomic>
#include <deque>
#include <mutex>

namespace ap {
namespace {
std::mutex mu;
std::deque<unsigned char> down;   // service -> game: whole lines, each ended by '\n' (the byte 10)
std::string up_partial;           // game -> service: the line being received
std::deque<std::string> up_lines; // game -> service: whole lines
std::atomic<int> active{0};
}

int channel_take_down() {
    std::lock_guard<std::mutex> g(mu);
    if (down.empty()) return 0;
    const int b = down.front();
    down.pop_front();
    return b;
}

void channel_put_up(int byte) {
    if (byte < 1 || byte > 255) return;
    std::lock_guard<std::mutex> g(mu);
    if (byte == '\n') {
        up_lines.push_back(std::move(up_partial));
        up_partial.clear();
    } else {
        up_partial += (char)byte;
    }
}

int channel_active() { return active.load(std::memory_order_relaxed); }

void channel_set_active(bool on) { active.store(on ? 1 : 0, std::memory_order_relaxed); }

void channel_send(const std::string& line) {
    std::lock_guard<std::mutex> g(mu);
    for (const char ch : line)
        if (ch != '\n' && ch != '\0') down.push_back((unsigned char)ch);
    down.push_back('\n');
}

bool channel_take_line(std::string& line) {
    std::lock_guard<std::mutex> g(mu);
    if (up_lines.empty()) return false;
    line = std::move(up_lines.front());
    up_lines.pop_front();
    return true;
}

void channel_reset() {
    std::lock_guard<std::mutex> g(mu);
    down.clear();
    up_partial.clear();
    up_lines.clear();
}
}
