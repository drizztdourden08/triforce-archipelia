// Archipelia: the prompt bar both our pages draw (ap_prompts.h)
#include "ap_prompts.h"

namespace ap {
void prompts_draw(ui::Ctx& c, const PromptsOn& on, bool typing) {
    if (typing) {
        static const ui::Prompt done[] = {{ui::kConfirm, "Done"}, {ui::kBack, "Cancel"}};
        ui::prompt_bar(c, done, 2);
        return;
    }
    ui::Prompt list[8];
    int n = 0;
    list[n++] = {ui::kUpDown, "Choose"};
    if (on.change) list[n++] = {ui::kLeftRight, "Change"};
    if (on.prev) list[n++] = {ui::kPrevSect, "Previous"};
    if (on.next) list[n++] = {ui::kNextSect, "Next"};
    list[n++] = {ui::kConfirm, "Select"};
    list[n++] = {ui::kTabs, "Category"};
    list[n++] = {ui::kBack, "Back"};
    if (on.scroll) list[n++] = {ui::kKey, "Scroll", c.pad ? "R-stick" : "Wheel"};   // (the keys' Home and End: its ends)
    ui::prompt_bar(c, list, n);
}
}
