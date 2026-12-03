// Archipelia: the Options step's read-only list of the Randomizer's settings
#pragma once
#include "ap_screens.h"
namespace ap {
/// Fills s.view_lines from the Randomizer service's snapshot: each page's heading, each section's title, each setting with its value
/// as the Randomizer page shows it (rando::value_text). Hidden settings are left out; a held one is dimmed
void options_lines(State& s);
/// The whole Options step over x0..x1, y0..y1 (pixels): the toggles, then a container with the settings (s.view_lines scrolled by
/// s.view_scroll, clamped here) and a hint at the bottom (ap_options_draw.cpp)
void options_draw(ui::Ctx& c, State& s, float x0, float x1, float y0, float y1);
}
