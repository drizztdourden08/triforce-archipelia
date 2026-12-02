// Archipelia: the Randomizer page's backdrop, from the shared bounds (ap_layout.h)
#include "rando_layout.h"
#include "rando_page.h"

namespace ap::rando {
void backdrop(const ui::Ctx& c, float* x0, float* x1) { ap::page_backdrop(c, x0, x1); }
}
