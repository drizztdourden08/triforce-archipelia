// Archipelia: the seed's screens: fetching and building it, the restart, connecting, linking a slot, a failure
#include <sstream>
#include "ap_screens.h"

namespace ap {
void seed_rows(State& s, const ApView& v) {
    s.rows.clear(), s.side.clear(), s.side_title.clear();
    if (!v.status.empty()) add(s, Row::Info, v.status, "", 0);
    switch (v.stage) {
    case Stage::Fetching:
    case Stage::Building:
        add(s, Row::Button, "Cancel", "", SEED_CANCEL);
        break;
    case Stage::Restart:
        add(s, Row::Info, "The seed is built. The game restarts to load it", "", 0);
        add(s, Row::Button, "Restart now", "", SEED_RESTART);
        break;
    case Stage::Connecting:
        add(s, Row::Button, "Disconnect", "", SEED_CANCEL);
        break;
    case Stage::Linking:
        add(s, Row::Info, "This slot has been played before on this seed", "", 0);
        add(s, Row::Button, "Keep the progress", "", SEED_KEEP);
        add(s, Row::Button, "Start fresh", "", SEED_FRESH);
        break;
    default:   // Failed
        add(s, Row::Button, "Back", "", SEED_BACK);
        break;
    }
    if (!v.error.empty()) s.side_title = "Problem", s.side.push_back(v.error);
    if (!v.build_log.empty()) {
        s.side_title = "Build";
        std::istringstream in(v.build_log);
        for (std::string line; std::getline(in, line);) s.side.push_back(line);
    }
}

void seed_act(State&, const ApView& v, int id, int) {
    switch (id) {
    case SEED_RESTART:
        if (const MenuHost* h = host(); h && h->restart) h->restart();
        break;
    case SEED_KEEP: link(true); break;
    case SEED_FRESH: link(false); break;
    case SEED_CANCEL: v.stage == Stage::Connecting ? disconnect() : leave(); break;
    case SEED_BACK: leave(); break;
    default: break;
    }
}
}
