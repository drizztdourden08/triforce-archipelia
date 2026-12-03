// Archipelia: the Options step's randomizer details, read only, as the right panel's lines
#pragma once
#include "ap_screens.h"
namespace ap {
/// The panel of the "Randomizer options" button: the preset and the settings string, then every setting with its value as the
/// Randomizer page shows it (rando::value_text), grouped by page and section (taken from the Randomizer service's snapshot). A hidden
/// setting is left out; a held one is dimmed
void options_panel(State& s);
}
