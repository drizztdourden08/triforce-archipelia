// Archipelia: the seed's sub-stage rows: the restart, linking a slot, and the build's log (Cancel and Leave are the action line's)
#include <sstream>
#include "ap_screens.h"

namespace ap {
void side_build(State& s, const ApView& v) {
    s.side_title = "Build", s.side.clear();
    std::istringstream in(v.build_log);
    for (std::string line; std::getline(in, line);) s.side.push_back(line);
}

void seed_rows(State& s, const ApView& v) {
    switch (v.stage) {
    case Stage::Restart:
        add(s, Row::Info, "The seed is built. The game restarts to load it", "", 0);
        add(s, Row::Button, "Restart now", "", SEED_RESTART);
        break;
    case Stage::Linking:
        add(s, Row::Info, "This slot has been played before on this seed", "", 0);
        add(s, Row::Button, "Keep the progress", "", SEED_KEEP);
        add(s, Row::Button, "Start fresh", "", SEED_FRESH);
        break;
    default: break;   // (fetching, building, connecting, failed: the action line says it)
    }
    if (!v.build_log.empty() && s.side.empty()) side_build(s, v);
}

void seed_act(State&, const ApView&, int id, int) {
    switch (id) {
    case SEED_RESTART:
        if (const MenuHost* h = host(); h && h->restart) h->restart();
        break;
    case SEED_KEEP: link(true); break;
    case SEED_FRESH: link(false); break;
    default: break;
    }
}
}
