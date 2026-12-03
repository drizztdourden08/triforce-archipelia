// Archipelia: the help of an option row of the tab (docs/archipelia/tab-design.md 5.4): what the option means and every value it has,
// the current one marked, as the Randomizer page's help panel shows it (rando/rando_help.cpp)
#pragma once
#include <string>
#include <vector>
#include "ap_screens.h"
namespace ap {
struct HelpValue { std::string label, tip; };
struct OptionHelp {
    std::string title, tip, how;   // how: the keys that change it
    std::vector<HelpValue> values;
    int current = 0;
    bool held = false;             // (another option decides it now)
};
/// The row under the cursor of the step being built, when it is a value row (Toggle or Cycle) and the cursor is not in the list
const Row* focused_option(const State& s);
/// The help of the option row `id`; false when it has none
bool option_help(const State& s, const ApView& v, int id, OptionHelp& out);
/// The help as the right panel: title, description, "Values" and one Item per value (the current one "> " and Good)
void help_panel_lines(State& s, const OptionHelp& h);
/// The help as rows of the left column (the Join step): a Heading, the description, one Info per value (the current one green), the keys
void help_rows(State& s, const OptionHelp& h);
}
