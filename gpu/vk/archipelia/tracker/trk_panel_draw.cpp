// Archipelia: the Tracker's name in the game's pause panel header while the Tracker is shut (see trk_panel.h)
#include <cstdlib>
#include "trk_page_state.h"
#include "trk_panel.h"

namespace ap::trk {
void panel_header_draw(mkwvk::ui::Ctx& k) {
    const int page = panel_page();
    if (page == kPanelNone) return;
    static const bool still = std::getenv("RX_VK_UI_STILL") != nullptr;
    const PanelFade f = still ? PanelFade{1, 1} : panel_fade();
    PState& s = pstate();
    s.hover_tab = -1;   // (the page's own pointer is not running: no tab lit)
    draw_tabs(k, s, page, f.band, f.names);
}
}
