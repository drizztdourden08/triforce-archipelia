#pragma once

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Options/YamlFlow.h (our own code).
#ifdef __cplusplus

#include <string>

#include "opt_jscompat.h"

namespace Archipelia {

// Parses a one line flow collection ([a, b], {k: v}, nested, quoted or plain scalars) that makes up all of
// 'text'. On failure returns false and 'error' holds the reason (without a line number).
bool ParseYamlFlow(const std::string& text, Json& out, std::string& error);

} // namespace Archipelia

#endif
