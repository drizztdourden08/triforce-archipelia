// Archipelia: the prompt bar both our pages draw (the Archipelia page, the Randomizer page): one set of words in one order, a
// prompt shown only while its input does something there
#pragma once
#include "ap_page.h"

namespace ap {
struct PromptsOn {
    bool change = false;               // Left and Right step the cursor's row
    bool prev = false, next = false;   // the page's previous and next section (PgUp and PgDn, the left and right triggers)
    bool scroll = false;               // the right panel is taller than its box (the right stick, the wheel over it)
};
/// Choose, Change, Previous, Next, Select, Category, Back, Scroll (those on); while a text is typed: Done, Cancel
void prompts_draw(ui::Ctx& c, const PromptsOn& on, bool typing);
}
