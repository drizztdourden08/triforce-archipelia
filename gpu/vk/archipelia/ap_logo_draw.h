// Archipelia: the app's own logo drawn as vectors (seven discs joined in a ring, a light outline round them), for the
// save cards. No image file.
#pragma once
#include "../vk_ui.h"

namespace ap {
namespace ui = ::mkwvk::ui;   // (as ap_layout.h: the Triforce UI is mkwvk::ui)
/// The logo `size` pixels wide round `centre`; refused: a small red prohibition sign at its left, the logo kept whole and in colour
void logo_draw(ui::Ctx& c, ImVec2 centre, float size, bool refused);
/// How far the drawn logo `size` pixels wide reaches from its centre, sideways (to align its edge with text)
float logo_reach(float size);
}  // namespace ap
