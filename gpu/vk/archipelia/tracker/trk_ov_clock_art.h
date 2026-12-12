// Archipelia: the clocks' small signs (see trk_ov_clocks.h), drawn with the draw list: the game's files have no picture for them
#pragma once
#include "trk_ov_blocks.h"

namespace ap::trk::ov {
/// A sun (a day's minutes, 06:00 to 18:00) or a moon, filling a square of side `side` around `mid`, with a dark edge
void draw_sky_sign(const Pen& p, ImVec2 mid, float side, bool day);
/// A round clock face with the hour and minute hands of `minutes` since midnight
void draw_face_sign(const Pen& p, ImVec2 mid, float side, int minutes);
}
