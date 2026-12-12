// Archipelia: the sub-steps a waiting wizard step lists in its main column, each with its state: done (a check), in progress (the
// spinner), waiting (dim), failed (red, with the reason). Every state is derived from what the view already says (no new protocol)
#include <algorithm>
#include "ap_screens.h"

namespace ap {
namespace {
using M = Row::Mark;

/// Where the seed's way is: the sub-step now (Ready 0 ... Connecting 4), -1 outside it
int seed_index(Stage st) {
    switch (st) {
    case Stage::Ready: return 0;
    case Stage::Fetching: return 1;
    case Stage::Building: return 2;
    case Stage::Restart: return 3;
    case Stage::Connecting: return 4;
    default: return -1;
    }
}

/// The mark of sub-step i when the way is at `cur`; a failure is at `cur` too
M mark_at(int i, int cur, bool failed) { return i < cur ? M::Done : i > cur ? M::Waiting : failed ? M::Failed : M::Active; }

M slot_mark(const std::string& state) {
    if (state == "ok") return M::Done;
    if (state == "refused" || state == "failed") return M::Failed;
    if (state == "uploading" || state == "checking") return M::Active;
    return M::Waiting;
}
}

void step_add(State& s, Row::Mark mark, const std::string& label, const std::string& reason) {
    Row r;
    r.kind = Row::Step, r.mark = mark, r.label = label, r.value = reason;
    s.rows.push_back(std::move(r));
}

void lobby_wait_steps(State& s, const ApView& v) {
    const bool joining = v.stage == Stage::Joining;
    s.last_seed_step = 0;   // (a new run: the seed's way starts again)
    step_add(s, joining ? M::Active : M::Done, "Joined the lobby");
    const RoomView& r = v.lobby_room;
    if (r.slots.empty()) step_add(s, joining ? M::Waiting : M::Active, "Your world checked by the host");
    for (const RoomSlot& w : r.slots)
        step_add(s, slot_mark(w.state), "World checked by the host: " + (w.game.empty() ? w.name : w.name + " (" + w.game + ")"),
                 w.state == "refused" || w.state == "failed" ? (w.reason.empty() ? "The host refused it." : w.reason) : "");
    if (v.approval_needed) {
        if (r.admission == "approved") step_add(s, M::Done, "The host approves you");
        else if (r.admission == "refused") step_add(s, M::Failed, "The host approves you", "The host refused you.");
        else step_add(s, joining ? M::Waiting : M::Active, "The host approves you");
    }
    step_add(s, M::Waiting, "Move on to Ready");
}

void seed_steps(State& s, const ApView& v, bool lobby) {
    const bool failed = v.stage == Stage::Failed;
    if (seed_index(v.stage) >= 0) s.last_seed_step = seed_index(v.stage);
    const int cur = std::max(s.last_seed_step, lobby ? 0 : 1);   // (a failure shows at the sub-step last reached; a server run starts at the patch)
    const std::string why = failed ? v.error : std::string();
    if (lobby) step_add(s, mark_at(0, cur, failed), cur > 0 ? "The host started the room" : "Waiting for the host to start", mark_at(0, cur, failed) == M::Failed ? why : "");
    step_add(s, mark_at(1, cur, failed), "Patch file received", mark_at(1, cur, failed) == M::Failed ? why : "");
    step_add(s, mark_at(2, cur, failed), "Seed built into a mod", mark_at(2, cur, failed) == M::Failed ? why : "");
    step_add(s, mark_at(3, cur, failed), "Game restarted with the seed", mark_at(3, cur, failed) == M::Failed ? why : "");
    const bool room = !v.room.empty() && !v.link_lost;   // (Connecting with the room known: the link is made, a save is what is missing)
    const M link = cur == 4 && room && !failed ? M::Done : mark_at(4, cur, failed);
    step_add(s, link, room ? "Connected to the room" : "Connecting to the room", link == M::Failed ? why : "");
    if (cur == 4 && room && !failed) step_add(s, M::Active, "A save loaded in the game");
}

void server_connect_steps(State& s, const ApView&) {
    s.last_seed_step = 0;
    const std::string at = s.st.server.empty() ? std::string("archipelago.gg:38281") : s.st.server;
    step_add(s, M::Active, "Reaching the server " + at);
    step_add(s, M::Waiting, "The room accepts the name " + s.st.slot);
}
}
