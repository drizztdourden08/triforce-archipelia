// Archipelia: the spinner (see ap_spinner.h)
#include "ap_spinner.h"
#include <chrono>

namespace ap {
void spinner_draw(ui::Ctx& c, ImVec2 centre, float radius) {
    using clock = std::chrono::steady_clock;
    const double secs = std::chrono::duration<double>(clock::now().time_since_epoch()).count();
    const float turn = (float)(secs * 5.0), th = std::max(1.5f, radius * 0.22f), r = radius - th * 0.5f;   // (about 0.8 of a turn a second)
    c.d->AddCircle(centre, r, ui::alpha(ui::kGoldHi, 0.25f), 0, th);
    c.d->PathArcTo(centre, r, turn, turn + 4.0f, 24);   // (a bit over two thirds of the ring)
    c.d->PathStroke(ui::kGoldHi, 0, th);
}
}  // namespace ap
