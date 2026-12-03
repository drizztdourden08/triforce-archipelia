// Archipelia: an option's help laid out: as the right panel's lines
#include "ap_option_help.h"

namespace ap {
void help_panel_lines(State& s, const OptionHelp& h) {
    s.panel.title = h.title;
    if (!h.tip.empty()) pan(s, PanelLine::Text, h.tip);
    if (h.held) pan(s, PanelLine::Status, "Held at its value while another option decides it.", "", PanelLine::Wait);
    pan(s, PanelLine::Heading, "Values");
    for (int i = 0; i < (int)h.values.size(); i++) {
        const bool cur = i == h.current;
        const std::string& tip = h.values[(size_t)i].tip;
        pan(s, PanelLine::Item, h.values[(size_t)i].label, tip.empty() && cur ? "Selected" : tip, cur ? PanelLine::Good : PanelLine::Normal);
        s.panel.lines.back().pick = cur ? PanelLine::Picked : PanelLine::Unpicked;   // (the check marks the current one)
    }
}
}
