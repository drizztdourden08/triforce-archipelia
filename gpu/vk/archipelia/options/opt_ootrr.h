#pragma once

// Archipelia: new file (no SoH counterpart). Design 2c of docs/archipelia/design.md: the player YAML of an OOTRR seat is
// tiny. The options are the randomizer's own (a preset and a settings string), so there is no option panel to fill; the
// YAML is rendered through the ported schema and writer so it is checked like every other player YAML.
#ifdef __cplusplus

#include <string>

namespace Archipelia {

// name: <slot>, game: <game>, <game>: { preset: ..., settings_string: ..., ootrr_plando: {} }. Empty preset or
// settings string are left out. On failure returns "" and `error` says why (a slot or game the writer refuses).
std::string BuildOotrrPlayerYaml(const std::string& slot, const std::string& game, const std::string& preset,
                                 const std::string& settingsString, std::string& error);

} // namespace Archipelia

#endif
