// Archipelia: the note over the Tracker's prompts about buying a hint: the question, the wait, the room's refusal, or why none is offered
#include "trk_page_state.h"

namespace ap::trk {
float draw_buy_line(ui::Ctx& c, const PState& s, float x0, float x1, float bottom) {
    const std::string text = buy_line(s);
    if (text.empty()) return bottom;
    const float h = ui::lu(c, 64), top = bottom - h;
    ui::plate(c, ImVec2(x0, top), ImVec2(x1, bottom), false, true);
    const bool ask = s.buy.phase == BuyPhase::Confirm;
    ui::text_mid_fit(c, c.f.body, ui::lu(c, 38 * ui::kType), x0 + ui::lu(c, 30), top + h * 0.5f, ask ? ui::kGoldHi : ui::kInk, text.c_str(), x1 - x0 - ui::lu(c, 60));
    return top - 6 * c.s;
}
}
