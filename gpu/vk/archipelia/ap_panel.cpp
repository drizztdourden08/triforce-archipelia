// Archipelia: pan(), the line a screen appends to the detail panel
#include "ap_screens.h"

namespace ap {
void pan(State& s, PanelLine::Kind kind, const std::string& label, const std::string& value, PanelLine::Tone tone, const std::string& note) {
    PanelLine l;
    l.kind = kind, l.label = label, l.value = value, l.tone = tone, l.note = note;
    s.panel.lines.push_back(l);
}
}
