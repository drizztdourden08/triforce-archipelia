// Archipelia: the Manual fields of the Join lobby step: Host, Port, Lobby code
#include <cctype>
#include "ap_join_draft.h"
#include "ap_lobby_ids.h"
#include "ap_screens.h"

namespace ap {
void join_manual_rows(State& s) {
    const JoinDraft& d = join_draft();
    const bool local = s.st.lobby_where == LobbyWhere::Local;
    add(s, Row::Field, "Host", d.host.empty() && local ? "localhost" : d.host, JL_HOST);
    add(s, Row::Field, "Port", d.port.empty() ? std::to_string(local ? s.st.local_port : 38290) : d.port, JL_PORT);
    add(s, Row::Field, "Lobby code", normalise_code(s.st.lobby_code), JL_CODE);
}

bool join_manual_act(State& s, int id) {
    const JoinDraft& d = join_draft();
    switch (id) {
    case JL_HOST: begin_edit(s, id, d.host, false); return true;
    case JL_PORT: begin_edit(s, id, d.port, false); return true;
    case JL_CODE: begin_edit(s, id, normalise_code(s.st.lobby_code), false); return true;
    default: return false;
    }
}

bool join_manual_done(State& s) {
    JoinDraft& d = join_draft();
    const std::string& t = s.edit.text;
    switch (s.edit.id) {
    case JL_HOST: d.host = t, draft_compose(d, s.st); break;
    case JL_PORT: {
        d.port.clear();
        for (char ch : t)
            if (std::isdigit((unsigned char)ch) && d.port.size() < 5) d.port += ch;
        draft_compose(d, s.st);
        break;
    }
    case JL_CODE: s.st.lobby_code = normalise_code(t); break;
    default: return false;
    }
    save_settings(s);
    return true;
}
}
