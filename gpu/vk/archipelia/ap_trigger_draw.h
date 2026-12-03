// Archipelia: the trigger glyph on the action line's Back and Next buttons
#pragma once
#include "ap_screens.h"
namespace ap {
/// The left (Back) or right (Next) trigger's icon inside the button a..b, at its outer end: the game's ZL / ZR icon, else a cap
/// "LT" / "RT". Nothing while the keyboard is the last input used (it has no trigger)
void trigger_draw(ui::Ctx& c, bool right, ImVec2 a, ImVec2 b);
}
