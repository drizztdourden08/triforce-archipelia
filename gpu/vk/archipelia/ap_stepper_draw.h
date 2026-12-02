// Archipelia: the stepper column (docs/archipelia/tab-design.md 4.3): a numbered disc and a label per step
#pragma once
#include "ap_screens.h"
namespace ap {
/// Draws the steps of s.st.mode from y0 between x0 and x1 (pixels); s.step_rects get each line's place
void stepper_draw(ui::Ctx& c, State& s, float x0, float x1, float y0);
/// The step (1 or 2) a click at mx, my chooses: only before a join; 0 when none
int stepper_hit(const State& s, float mx, float my);
}
