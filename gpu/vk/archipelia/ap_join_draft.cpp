// Archipelia: the Join lobby step's draft (see ap_join_draft.h)
#include "ap_join_draft.h"
#include <algorithm>
#include <cctype>

namespace ap {
namespace {
std::string trim(const std::string& t) {
    size_t a = 0, b = t.size();
    while (a < b && std::isspace((unsigned char)t[a])) a++;
    while (b > a && std::isspace((unsigned char)t[b - 1])) b--;
    return t.substr(a, b - a);
}
}

JoinDraft& join_draft() { static JoinDraft d; return d; }

bool detect_auto(const ApSettings& st) { return st.lobby_where != LobbyWhere::Remote && st.lobby_detect == LobbyDetect::Auto; }

void draft_sync(JoinDraft& d, const ApSettings& st) {
    if (st.lobby_url == d.last_url) return;
    d.last_url = st.lobby_url, d.host = st.lobby_url, d.port.clear();
    const size_t c = d.host.rfind(':');
    if (c == std::string::npos || c + 1 >= d.host.size()) return;
    const std::string rest = d.host.substr(c + 1);
    if (!std::all_of(rest.begin(), rest.end(), [](char ch) { return std::isdigit((unsigned char)ch) != 0; })) return;
    d.port = rest, d.host.resize(c);
}

void draft_compose(JoinDraft& d, ApSettings& st) { st.lobby_url = d.last_url = d.host + (d.port.empty() ? "" : ":" + d.port); }

std::string draft_address(const JoinDraft& d, const ApSettings& st) {
    const std::string host = trim(d.host), port = trim(d.port);
    if (st.lobby_where == LobbyWhere::Local)   // (an empty port is the local lobby server's, as the Port field shows it)
        return (host.empty() ? "localhost" : host) + ":" + (port.empty() ? std::to_string(st.local_port) : port);
    return host + (port.empty() || host.empty() ? "" : ":" + port);
}

std::string normalise_code(const std::string& typed) {
    std::string t;
    for (char ch : typed)
        if (std::isalnum((unsigned char)ch) && t.size() < 8) t += (char)std::toupper((unsigned char)ch);
    return t.size() > 4 ? t.substr(0, 4) + "-" + t.substr(4) : t;
}

bool code_valid(const std::string& code) { return normalise_code(code).size() == 9; }

LobbyTarget draft_target(const JoinDraft& d, const ApSettings& st) {
    LobbyTarget t;
    if (detect_auto(st)) {
        if (d.pick.token.empty()) return t;
        t.address = d.pick.server, t.token = d.pick.token, t.label = d.pick.name, t.seat = d.seat;
        return t;
    }
    if (!code_valid(st.lobby_code)) return t;
    t.address = draft_address(d, st), t.code = normalise_code(st.lobby_code), t.label = t.code, t.seat = d.seat;
    return t;
}

void draft_clear_pick(JoinDraft& d) { d.pick = JoinPick(), d.seat.clear(); }

void draft_follow(JoinDraft& d, const ApView& v) {
    if (d.pick.token.empty()) return;
    for (const LobbyRow& l : v.lobbies)
        if (l.token == d.pick.token) return;
    for (const LobbyRow& l : v.lobbies)
        if (l.server == d.pick.server && l.name == d.pick.name) { d.pick.token = l.token; return; }
    const bool waiting = std::any_of(v.servers.begin(), v.servers.end(),
                                     [](const ServerLine& l) { return l.state == ServerLine::State::Waiting; });
    if (!waiting) draft_clear_pick(d);   // (while a server still answers, the pick is only not listed yet)
}

void draft_send(JoinDraft& d, const ApSettings& st) {
    const LobbyTarget t = draft_target(d, st);
    const std::string base = t.address + "|" + t.code + "|" + t.token;
    if (base != d.sent_base) d.seat.clear();
    d.sent_base = base;
    LobbyTarget send = t;
    send.seat = d.seat;
    const std::string key = base + "|" + d.seat;
    if (key == d.sent_key) return;
    d.sent_key = key;
    target(send);
}
}
