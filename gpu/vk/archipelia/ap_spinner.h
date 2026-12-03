// Archipelia: the spinner: a gold arc turning round a faint ring, drawn with the Triforce UI's draw list; shown wherever the page waits
#pragma once
#include "../vk_ui.h"

namespace ap {
namespace ui = ::mkwvk::ui;   // (as ap_layout.h: the Triforce UI is mkwvk::ui)
/// A spinner centred on `centre`, `radius` pixels (the arc's own width is a fifth of it). The turn comes from the clock: a frame
/// drawn later shows it further round, so the page must be redrawn while one is visible (ap_page_tick's return keeps it so)
void spinner_draw(ui::Ctx& c, ImVec2 centre, float radius);
}  // namespace ap
