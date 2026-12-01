// Archipelia: the value logic of the Randomizer page, pure (ported from RandoSchema.cs). The values are a json object id -> value.
// A setting whose dependencies do not hold is left out (Hidden) or held at its "disabled" value (Held); what goes to OOTRR is the
// effective values that differ from the defaults.
#pragma once
#include <optional>
#include <string>
#include <tuple>
#include <vector>
#include "rando_schema.h"

namespace ap::rando {
enum class State { Hidden, Held, Open };

json defaults(const Schema& s);                                            // every setting at its default
// The defaults with a preset's values over them. False (error set) for an unknown preset.
bool with_preset(const Schema& s, const std::string& id, json& out, std::string& error);
json adopt(const Schema& s, const json& saved);                            // saved map against this schema: unknown dropped, refused -> default
std::optional<json> clean(const Setting& s, const json& v);                // the value as the setting takes it, or nullopt
std::optional<int64_t> whole(const json& v);                               // 5 or 5.0 -> 5
int64_t snap(const Setting& s, int64_t v);                                 // highest value on the step not above v (not below min)
int64_t max_of(const Setting& s, const json& values);                      // max_by applied
bool deps_hold(const Setting& s, const json& values);
State state_of(const Setting& s, const json& values);
json effective(const Schema& s, const json& values);                       // held settings at their held values, max_by applied
json for_ootrr(const Schema& s, const json& values);                       // the settings.json OOTRR's generate takes
std::string matching_preset(const Schema& s, const json& values);          // preset id the values equal, "" for Custom

// What a map asks for that this release cannot apply: (setting label, value asked, value it gets).
std::vector<std::tuple<std::string, std::string, std::string>> gaps(const Schema& s, const json& asked);
std::string show(const Setting& s, const json& v);                         // a value as a row shows it: On/Off, label, labels, 1.5x
}
