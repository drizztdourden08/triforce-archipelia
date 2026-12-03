// Archipelia: the server's Connect step (3, ids 7xx): the address, the name, the password, the patch, building the seed
#include "ap_lobby_panel.h"
#include "ap_option_help.h"
#include "ap_screens.h"

namespace ap {
void server_panel(State& s, const ApView& v) {
    s.panel = Panel();
    s.panel.title = "Archipelago server";
    pan(s, PanelLine::Fact, "Server", s.st.server.empty() ? "archipelago.gg:38281" : s.st.server);
    pan(s, PanelLine::Fact, "Name", s.st.slot);
    if (!v.room.empty()) {   // (the slot accepted: the room and our world, as the lobby's panel shows them)
        pan(s, PanelLine::Fact, "Room", v.room);
        pan(s, PanelLine::Heading, "Your world");
        pan(s, PanelLine::Item, v.slot.empty() ? s.st.slot : v.slot, "ok", PanelLine::Good);
    } else if (!v.patches.empty() && s.patch < (int)v.patches.size()) pan(s, PanelLine::Fact, "Patch", v.patches[s.patch]);
}

void connect_rows(State& s, const ApView& v) {
    if (s.info.in_session) {   // (an attempt in flight: the sentence, Cancel is the action line's; the fields are not editable now)
        add(s, Row::Info, "Connecting to " + (s.st.server.empty() ? std::string("archipelago.gg:38281") : s.st.server) + "...", "", 0);
        add(s, Row::Info, "This screen moves on by itself once the room accepts the name.", "", 0);
        server_panel(s, v);
        return;
    }
    add(s, Row::Field, "Address", s.st.server.empty() ? "archipelago.gg:38281" : s.st.server, CON_SERVER);
    add(s, Row::Field, "Name", s.st.slot, CON_SLOT);
    add(s, Row::Field, "Password", std::string(s.st.password.size(), '*'), CON_PASSWORD);
    if (s.patch >= (int)v.patches.size()) s.patch = 0;
    add(s, Row::Cycle, "Patch", v.patches.empty() ? "None found" : v.patches[s.patch], CON_PATCH);
    add(s, Row::Button, "Build the seed", "", CON_BUILD, false, v.patches.empty());
    OptionHelp h;
    const Row* f = focused_option(s);
    if (f && option_help(s, v, f->id, h)) return help_panel_lines(s, h);   // (the Patch row's help takes the panel while it is under the cursor)
    server_panel(s, v);
    panel_build(s, v);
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
