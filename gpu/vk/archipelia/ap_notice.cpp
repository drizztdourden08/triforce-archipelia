// Archipelia: the toasts: what the service says to the player (an item received, a join refused ...), over the menu and the game
#include <algorithm>
#include <chrono>
#include <deque>
#include "ap_badge.h"
#include "ap_screens.h"

namespace ap {
namespace {
struct Toast { std::string text; int64_t at_ms; };
std::deque<Toast> toasts;
constexpr int64_t kShowMs = 4500;
constexpr size_t kMost = 4;

int64_t now_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

/// What the service has said since the last look, and what has been up long enough gone
void poll() {
    if (!page_started()) return;
    const int64_t now = now_ms();
    for (std::string& t : take_notices()) {
        toasts.push_back({std::move(t), now});
        if (toasts.size() > kMost) toasts.pop_front();
    }
    while (!toasts.empty() && now - toasts.front().at_ms > kShowMs) toasts.pop_front();
}
}

bool notice_showing() {
    poll();
    return !toasts.empty() || badge_showing();   // (and the room's plate at the title: ap_badge.h)
}

void notice_draw(ui::Ctx& c) {
    poll();
    badge_draw(c);
    const float s = c.s, h = 46 * s, gap = 8 * s;
    float y = 20 * s;
    for (const Toast& t : toasts) {
        std::string text;
        const float room = c.w * 0.7f, px = 17 * s;
        ui::fit_text(t.text.c_str(), c.f.body, px, room, &text);
        const float w = ui::size_of(c.f.body, px, text.c_str()).x + 56 * s;
        const ImVec2 a((c.w - w) * 0.5f, y), b(a.x + w, y + h);
        ui::plate(c, a, b, true);
        c.d->AddRect(a, b, ui::alpha(ui::kGoldHi, 0.9f), 0, 0, std::max(1.5f, 1.6f * s));
        ui::text_mid_centre(c, c.f.body, px, (a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f, ui::kInkBright, text.c_str());
        y += h + gap;
    }
}
}
