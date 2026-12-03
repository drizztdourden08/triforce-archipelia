// Archipelia: an option's help laid out: as the right panel's lines, or as the left column's rows (the Join step)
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
        pan(s, PanelLine::Item, (cur ? "> " : "") + h.values[(size_t)i].label, tip.empty() && cur ? "Selected" : tip,
            cur ? PanelLine::Good : PanelLine::Normal);
    }
    if (!h.how.empty()) pan(s, PanelLine::Text, h.how);
}

void help_rows(State& s, const OptionHelp& h) {
    add(s, Row::Heading, h.title, "", 0);
    if (!h.tip.empty()) add(s, Row::Info, h.tip, "", 0);
    for (int i = 0; i < (int)h.values.size(); i++) {
        const bool cur = i == h.current;
        const HelpValue& v = h.values[(size_t)i];
        add(s, Row::Info, (cur ? "> " : "") + v.label + (v.tip.empty() ? "" : ": " + v.tip), "", 0, cur);   // (on: the current one, drawn green)
    }
    if (!h.how.empty()) add(s, Row::Info, h.how, "", 0);
}
}
