// Archipelia: the stepper column drawn, and its mouse targets
#include "ap_stepper_draw.h"

namespace ap {
void stepper_draw(ui::Ctx& c, State& s, float x0, float x1, float y0) {
    const Mode mode = s.st.mode;
    const int n = step_count(mode);
    const float line = ui::lu(c, 120), r = ui::lu(c, 36), px = ui::lu(c, 50 * ui::kType);
    s.step_rects.assign(n, ImVec4(0, 0, 0, 0));
    for (int i = 1; i <= n; i++) {
        const float top = y0 + (i - 1) * line, cy = top + line * 0.5f, cx = x0 + r + ui::lu(c, 10);
        if (s.step_hover == i && !s.info.in_session) c.d->AddRectFilled(ImVec2(x0, top), ImVec2(x1, top + line), ui::rgba(255, 255, 255, 22), ui::lu(c, 24));   // (the pointer's step)
        const bool failed = s.info.failed == i, now = s.info.step == i, done = i < s.info.step;
        const ImU32 fill = failed ? ui::rgba(190, 50, 40) : now ? ui::kGoldHi : done ? ui::kGold : ui::rgba(75, 57, 34);
        const ImU32 ink = failed ? ui::kInkBright : now || done ? ui::kGoldInk : ui::kSoft;
        if (now) c.d->AddCircle(ImVec2(cx, cy), r + ui::lu(c, 8), ui::kInkBright, 0, ui::lu(c, 5));
        c.d->AddCircleFilled(ImVec2(cx, cy), r, fill);
        ui::text_mid_centre(c, c.f.body, px, cx, cy, ink, std::to_string(i).c_str());
        std::string t;
        ui::fit_text(step_label(mode, i), c.f.body, px, x1 - (cx + r + ui::lu(c, 30)), &t);
        ui::text_mid(c, c.f.body, px, cx + r + ui::lu(c, 24), cy, failed ? ui::rgba(255, 140, 120) : now ? ui::kInkBright : ui::kSoft, t.c_str());
        s.step_rects[i - 1] = ImVec4(x0, top, x1, top + line);
    }
}

int stepper_hit(const State& s, float mx, float my) {
    if (s.info.in_session) return 0;
    for (int i = 0; i < 3 && i < (int)s.step_rects.size(); i++) {
        const ImVec4& r = s.step_rects[i];
        if (mx >= r.x && mx <= r.z && my >= r.y && my <= r.w) return i + 1;
    }
    return 0;
}
}
