// Archipelia: the server's Connect step (7xx): the address, the name, the password, the patch, building the seed
#include "ap_screens.h"

namespace ap {
void connect_rows(State& s, const ApView& v) {
    add(s, Row::Field, "Address", s.st.server.empty() ? "archipelago.gg:38281" : s.st.server, CON_SERVER);
    add(s, Row::Field, "Name", s.st.slot, CON_SLOT);
    add(s, Row::Field, "Password", std::string(s.st.password.size(), '*'), CON_PASSWORD);
    if (s.patch >= (int)v.patches.size()) s.patch = 0;
    add(s, Row::Cycle, "Patch", v.patches.empty() ? "None found" : v.patches[s.patch], CON_PATCH);
    add(s, Row::Button, "Build the seed", "", CON_BUILD, false, v.patches.empty());
    if (!v.build_log.empty()) side_build(s, v);
}

void connect_act(State& s, const ApView& v, int id, int dir) {
    s.failed_note.clear();
    switch (id) {
    case CON_SERVER: begin_edit(s, id, s.st.server, false); break;
    case CON_SLOT: begin_edit(s, id, s.st.slot, false); break;
    case CON_PASSWORD: begin_edit(s, id, s.st.password, true); break;
    case CON_PATCH:
        if (!v.patches.empty()) s.patch = (s.patch + (dir ? dir : 1) + (int)v.patches.size()) % (int)v.patches.size();
        break;
    case CON_BUILD:
        if (v.patches.empty()) s.failed_note = "Copy an .apootrr file into the game's archipelia/patches folder first.";
        else pick_patch(v.patches[s.patch]), build();
        break;
    default: break;
    }
}

void connect_done(State& s, const ApView&) {
    const std::string& t = s.edit.text;
    switch (s.edit.id) {
    case CON_SERVER: s.st.server = t; break;
    case CON_SLOT: if (t.empty()) { s.failed_note = "The name cannot be empty."; return; } s.st.slot = t; break;
    case CON_PASSWORD: s.st.password = t; break;
    default: return;
    }
    save_settings(s);
}
}
