// Archipelia: step 2, Options: DeathLink, Connect after the restart (both modes) and the button to the Randomizer page. The panel at the
// right explains the option under the cursor; on the button it lists every randomizer option with its value (ap_options_lines.cpp)
#include "ap_option_help.h"
#include "ap_options_lines.h"
#include "ap_screens.h"

namespace ap {
void options_rows(State& s, const ApView& v) {
    add(s, Row::Toggle, "DeathLink", "", OPT_DEATHLINK, s.st.deathlink);
    add(s, Row::Toggle, "Reconnect when the game starts", "", OPT_AUTO, s.st.auto_connect);
    add(s, Row::Button, "Randomizer options", "", OPT_RANDO);
    add(s, Row::Info, "Randomizer options are set on the Randomizer page, the same way as when you play the randomizer alone.", "", 0);
    if (s.sel != s.scroll_sel) s.scroll_sel = s.sel, s.view_scroll = 0;   // (each row's panel starts at its top)
    OptionHelp h;
    const Row* f = focused_option(s);
    if (f && option_help(s, v, f->id, h)) return help_panel_lines(s, h);
    options_panel(s);
    s.panel.scroll = (int)(s.view_scroll / 110.0f);
}

void options_act(State& s, const ApView&, int id, int) {
    s.failed_note.clear();
    switch (id) {
    case OPT_DEATHLINK: s.st.deathlink = !s.st.deathlink, save_settings(s); break;
    case OPT_AUTO: s.st.auto_connect = !s.st.auto_connect, save_settings(s); break;
    case OPT_RANDO: if (host() && host()->open_randomizer) host()->open_randomizer(); break;
    default: break;
    }
}
}
