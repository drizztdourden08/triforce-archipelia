// Archipelia: the game's Load list's entries greyed and marked (see ap_load_marks.h).
#include "ap_load_marks.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include "ap_logo_draw.h"

namespace ap {
namespace {
constexpr int kPlaces = 16;
constexpr int kNone = 0, kRefused = 2;           // (host/archipelia/ap_loadorder.h AP_PLACE_*: 1 is the run's own)
constexpr int64_t kFreshNs = 150000000;          // (the host tells each frame the list runs: not told this long, it is shut)
// An entry's plate, drawn smaller than its hit box (ap_loadlist.c logs each box once an opening): the game's list at
// 1280 x 720 (X:/triforce-build/runs/load-order-46) has it 278 to 1005 px across and 125 px high, and its header's band
// ends 60 px down, over the entries that scroll under it. In the grid's units (3 a pixel there, y up from the middle)
constexpr float kPlateX0 = -1086, kPlateX1 = 1095, kPlateH = 375, kHeaderY = 900;

struct Place {
    std::atomic<int> x{0}, y{0}, mark{0};
};
Place places[kPlaces];
std::atomic<int> count{0};
std::atomic<int64_t> told_ns{0};

int64_t now_ns() {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
float low(int v) { return (float)((v >> 4 & 8191) - 4096); }
float high(int v) { return (float)((v >> 17 & 8191) - 4096); }
int what_of(int mark) { return mark >> 4 & 15; }
}  // namespace

void load_marks_set(int field, int value) {
    Place& p = places[value & (kPlaces - 1)];
    if (field == 0) p.x.store(value, std::memory_order_relaxed);
    else if (field == 1) p.y.store(value, std::memory_order_relaxed);
    else if (field == 2) p.mark.store(value, std::memory_order_relaxed);
    else if (field == 3) count.store(std::clamp(value, 0, kPlaces), std::memory_order_relaxed), told_ns.store(now_ns(), std::memory_order_release);
}

bool load_marks_showing() {
    const int64_t at = told_ns.load(std::memory_order_acquire);
    if (!at || now_ns() - at > kFreshNs) return false;
    for (int p = 0, n = count.load(std::memory_order_relaxed); p < n; p++)
        if (what_of(places[p].mark.load(std::memory_order_relaxed)) != kNone) return true;
    return false;
}

void load_marks_draw(ui::Ctx& c, const ::mkwvk::game_grid::Place& g) {
    if (!load_marks_showing() || g.w <= 0 || g.h <= 0) return;
    const float kx = g.w / 3840.0f, ky = g.h / 2160.0f;
    const auto px = [&](float u) { return g.x + (u + 1920.0f) * kx; };
    const auto py = [&](float u) { return g.y + (1080.0f - u) * ky; };
    c.d->PushClipRect(ImVec2(px(-1920), py(kHeaderY)), ImVec2(px(1920), py(-1080)), true);
    for (int p = 0, n = count.load(std::memory_order_relaxed); p < n; p++) {
        const int mark = places[p].mark.load(std::memory_order_relaxed), x = places[p].x.load(std::memory_order_relaxed);
        const int y = places[p].y.load(std::memory_order_relaxed), what = what_of(mark);
        const float alpha = (float)(mark >> 8 & 255) / 255.0f;
        if (what == kNone || alpha <= 0) continue;
        // (the plate's own size about the hit box's middle: the box is wider and taller than the plate drawn, load-check-47)
        const float bx0 = low(x), bx1 = high(x), mid = (low(y) + high(y)) * 0.5f;
        const float cx = bx1 - bx0 >= 1200 && bx1 - bx0 <= 3000 ? (bx0 + bx1) * 0.5f : (kPlateX0 + kPlateX1) * 0.5f;
        const float x0 = cx - (kPlateX1 - kPlateX0) * 0.5f, x1 = cx + (kPlateX1 - kPlateX0) * 0.5f;
        const float y0 = mid - kPlateH * 0.5f, y1 = mid + kPlateH * 0.5f;
        const ImVec2 a(px(x0), py(y1)), b(px(x1), py(y0));
        const int vtx0 = c.d->VtxBuffer.Size;
        // (refused: the whole entry, its picture too, under a flat grey that takes most of its colour; the game's own pixels
        // cannot be turned to grey shades from here, as ap_grey does to our own cards)
        if (what == kRefused) c.d->AddRectFilled(a, b, IM_COL32(80, 80, 80, 185), 12.0f * ky);
        const float h = b.y - a.y, size = h * 0.3f, inset = h * 0.08f;
        logo_draw(c, ImVec2(b.x - inset - logo_reach(size), a.y + inset + size * 0.5f), size, what == kRefused);
        if (alpha < 1)   // (as much as the game shows of its list: it fades in and out with it)
            for (int v = vtx0; v < c.d->VtxBuffer.Size; v++) c.d->VtxBuffer[v].col = ui::alpha(c.d->VtxBuffer[v].col, alpha);
    }
    c.d->PopClipRect();
}
}  // namespace ap
