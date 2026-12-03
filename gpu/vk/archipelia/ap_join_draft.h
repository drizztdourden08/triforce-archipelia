// Archipelia: the Join lobby step's draft: the lobby picked, the seat, the Manual host and port, and the target built from them
#pragma once
#include <string>
#include "ap_service.h"
namespace ap {
struct State;
struct JoinPick { std::string server, token, name; };   // (the token is the join key: never drawn)
struct JoinDraft {
    JoinPick pick;
    std::string seat;                  // "" = any free seat
    std::string host, port;            // the Manual address's two texts
    std::string last_url;              // the lobby_url they were read from or composed into
    std::string sent_base, sent_key;   // the target last sent to the service
};
JoinDraft& join_draft();
/// Remote is always Manual
bool detect_auto(const ApSettings& st);
/// Reads host and port from st.lobby_url when it changed elsewhere; compose writes them back to it
void draft_sync(JoinDraft& d, const ApSettings& st);
void draft_compose(JoinDraft& d, ApSettings& st);
/// The Manual address to join (Local: an empty host is localhost, an empty port the local lobby server's)
std::string draft_address(const JoinDraft& d, const ApSettings& st);
/// A lobby code as shown: capitals and digits, a hyphen after the fourth; valid when 8 of them
std::string normalise_code(const std::string& typed);
bool code_valid(const std::string& code);
LobbyTarget draft_target(const JoinDraft& d, const ApSettings& st);
void draft_clear_pick(JoinDraft& d);
/// Follows the picked lobby through a token rotation (same server and name), drops it when gone
void draft_follow(JoinDraft& d, const ApView& v);
/// Sends target() when the target changed (an empty one when there is none)
void draft_send(JoinDraft& d, const ApSettings& st);

/// The Auto list (ap_join_list.cpp): s.lobbies and the panel at the right; a click or Confirm on one; Refresh
void join_list_fill(State& s, const ApView& v);
void join_pick(State& s, const ApView& v, int i);
void join_refresh();
/// The Manual fields (their own file)
void join_manual_rows(State& s);
bool join_manual_act(State& s, int id);
/// A typed Manual field finished: true when it was one of them
bool join_manual_done(State& s);
/// The step's panel lines (ap_join_panel.cpp): the lobby picked (Auto) or checked (Manual) as "Lobby details"; why no lobby is
/// listed (the list's own lines); the Manual check (details under a line saying how the lobby is found)
void join_details(State& s, const ApView& v);
void join_empty_panel(State& s, const ApView& v);
void join_check_panel(State& s, const ApView& v);
}
