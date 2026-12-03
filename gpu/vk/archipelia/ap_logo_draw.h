// Archipelia: the app's own logo drawn as vectors (seven discs joined in a ring, a light outline round them), for the
// save cards. No image file.
#pragma once
#include "../vk_ui.h"

namespace ap {
namespace ui = ::mkwvk::ui;   // (as ap_layout.h: the Triforce UI is mkwvk::ui)
/// The logo `size` pixels wide round `centre`; refused: a red prohibition sign over it, the logo kept in colour
void logo_draw(ui::Ctx& c, ImVec2 centre, float size, bool refused);
}  // namespace ap
