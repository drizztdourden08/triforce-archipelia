// Archipelia: the page's content column and its action line drawn (the page's frame is ap_page_draw.cpp)
#pragma once
#include "ap_screens.h"
namespace ap {
/// The List rows from s.first inside x0..x1, y0..y1 (scrolled so the cursor shows; a Heading never the cursor's); s.rects kept
void content_draw(ui::Ctx& c, State& s, float x0, float x1, float y0, float y1);
/// The height the List rows need over a width (pixels), the gaps between them included: how tall the Join step's top box must be
float content_height(ui::Ctx& c, const State& s, float width);
/// The action line over x0..x1, y0..y1 (ap_action_draw.cpp): the status wrapped at the left, the Action rows side by side at the right
void action_draw(ui::Ctx& c, State& s, float x0, float x1, float y0, float y1);
}
