// Archipelia: the two clocks (see trk_ov_clocks.h)
#include "trk_ov_clocks.h"
#include <algorithm>
#include <ctime>
#include "trk_ov_clock_art.h"
#include "trk_ov_settings.h"

namespace ap::trk::ov {
namespace {
/// the PC's local time in minutes since midnight
int local_minutes() {
    const std::time_t now = std::time(nullptr);
    std::tm t{};
#ifdef _WIN32
    localtime_s(&t, &now);
#else
    localtime_r(&now, &t);
#endif
    return t.tm_hour * 60 + t.tm_min;
}

/// The widest digit's width, so the time keeps its width as the minutes change (each digit sits in a cell of that width)
float digit_cell(const Pen& p, float px) {
    float w = 0;
    for (char d = '0'; d <= '9'; d++) {
        const char text[2] = {d, 0};
        w = std::max(w, ui::size_of(p.digits, px, text).x);
    }
    return w;
}

/// "HH:MM": the digits' font has no colon, so two small dots stand for it
void draw_time(const Pen& p, float px, float cell, float right, float y, int minutes) {
    const float colon = cell * 0.5f, left = right - cell * 4 - colon;
    const int digits[4] = {minutes / 600, minutes / 60 % 10, minutes % 60 / 10, minutes % 10};
    for (int i = 0; i < 4; i++) {
        const float x = left + cell * i + (i >= 2 ? colon : 0);
        char text[2] = {char('0' + digits[i]), 0};
        edged_at(p, p.digits, px, x + (cell - ui::size_of(p.digits, px, text).x) * 0.5f, y, false, ui::kInk, text);
    }
    const float x = left + cell * 2 + colon * 0.5f, r = std::max(1.5f, px * 0.055f), off = px * 0.17f;
    for (float dy : {-off, off}) {
        p.c->d->AddCircleFilled(ImVec2(x, y + dy), r + 1.5f, IM_COL32(0, 0, 0, 170), 10);
        p.c->d->AddCircleFilled(ImVec2(x, y + dy), r, ui::kInk, 10);
    }
}
}

void draw_clocks(const Pen& p, int game_minutes, float right, float top) {
    const bool game = on(kGameClock) && game_minutes >= 0 && game_minutes < 1440, real = on(kRealClock);
    if (!game && !real) return;
    const float px = p.cell * 0.9f, side = p.cell * 0.85f, cell = digit_cell(p, px), width = cell * 4 + cell * 0.5f;
    const float sign = right - width - p.gap * 2 - side * 0.5f;
    float y = top + p.cell * 0.5f;
    if (game) {
        draw_sky_sign(p, ImVec2(sign, y), side, game_minutes >= 360 && game_minutes < 1080);
        draw_time(p, px, cell, right, y, game_minutes);
        y += p.cell + p.gap;
    }
    if (real) {
        const int minutes = local_minutes();
        draw_face_sign(p, ImVec2(sign, y), side, minutes);
        draw_time(p, px, cell, right, y, minutes);
    }
}
}
