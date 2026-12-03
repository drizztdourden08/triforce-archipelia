// Archipelia: the help text of each option row of the tab (the tab's own options have no apworld schema: their words live here)
#include "ap_join_draft.h"
#include "ap_lobby_ids.h"
#include "ap_option_help.h"

namespace ap {
namespace {
void on_off(OptionHelp& h, bool on, const char* tip, const char* on_tip, const char* off_tip) {
    h.tip = tip, h.current = on ? 0 : 1;
    h.values = {{"On", on_tip}, {"Off", off_tip}};
    h.how = "Confirm, Left or Right switches it.";
}

void join_where(OptionHelp& h, const State& s) {
    h.title = "Lobby on", h.current = (int)s.st.lobby_where;
    h.tip = "Where the Archipelia lobby you join is hosted.";
    h.values = {{"Local", "On this computer: Archipelia's lobby server, running here."},
                {"LAN", "On your network: the Archipelia servers heard on it are listed."},
                {"Remote", "On the internet: you give the server's address and the lobby code (Detection is Manual)."}};
}

void join_detect(OptionHelp& h, const State& s) {
    h.title = "Detection", h.current = detect_auto(s.st) ? 0 : 1, h.held = s.st.lobby_where == LobbyWhere::Remote;
    h.tip = "How the lobby is found.";
    h.values = {{"Auto", "The lobbies found are listed; you pick one."}, {"Manual", "You type the lobby code (and the host and port)."}};
}

void join_seat(OptionHelp& h, const ApView& v) {
    h.title = "Seat", h.current = 0;
    h.tip = "Which of the lobby's seats you take.";
    h.values = {{"Any free seat", "The lobby gives you one that is free."}};
    for (const std::string& f : v.check.free_seats) {
        if (f == join_draft().seat) h.current = (int)h.values.size();
        h.values.push_back({f, ""});
    }
}

void patch_help(OptionHelp& h, const State& s, const ApView& v) {
    h.title = "Patch", h.current = s.patch;
    h.tip = "The .apootrr file the seed is built from: it comes with the room you were given.";
    for (const std::string& p : v.patches) h.values.push_back({p, ""});
    h.how = "Confirm, Left or Right steps through the files.";
}
}

const Row* focused_option(const State& s) {
    if (s.list_focus || s.sel < 0 || s.sel >= (int)s.rows.size()) return nullptr;
    const Row& r = s.rows[(size_t)s.sel];
    return r.place == Row::List && (r.kind == Row::Toggle || r.kind == Row::Cycle) ? &r : nullptr;
}

bool option_help(const State& s, const ApView& v, int id, OptionHelp& h) {
    switch (id) {
    case OPT_DEATHLINK:
        h.title = "DeathLink";
        on_off(h, s.st.deathlink, "When a player dies, every player who has DeathLink on dies too, in every game of the multiworld.",
               "You die when another player with DeathLink dies, and they die when you do.", "Deaths are not shared with you or sent from you.");
        return true;
    case OPT_AUTO:
        h.title = "Reconnect when the game starts";
        on_off(h, s.st.auto_connect, "Whether the game joins the room again by itself each time it starts. On is the default.",
               "The game rejoins with the saved seat or server as soon as it starts.", "You connect from this tab each time.");
        return true;
    case JL_WHERE: join_where(h, s); break;
    case JL_DETECT: join_detect(h, s); break;
    case JL_SEAT: join_seat(h, v); break;
    case CON_PATCH:
        if (v.patches.empty()) return false;
        patch_help(h, s, v);
        return true;
    default: return false;
    }
    h.how = std::string("Confirm steps it forward, Left back") + (detect_auto(s.st) ? ", Right opens the lobby list." : ".");
    return true;
}
}
