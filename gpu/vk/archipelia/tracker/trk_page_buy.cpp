// Archipelia: buying a hint on the Tracker page (docs/archipelia/tracker.md, Hints). The pure purchase is trk_buy.h; this is the
// page's side: the cursor's check, the room's points, the press and B, the command through the client's Say, the room's replies
#include "../ap_service.h"
#include "trk_page_state.h"

namespace ap {
void sound(int which);   // (ap_screens.h: the host's; 0 move, 1 accept, 2 back)
}

namespace ap::trk {
namespace {
const Loc* cursor_loc(const PState& s) { return row_line(s, s.sel) ? &s.snap.locs[s.lines[s.sel].loc] : nullptr; }

BuyFacts facts_of(const PState& s, const Loc& l) {
    BuyFacts f;
    f.room = s.snap.source == Source::Archipelago, f.online = s.wallet.online;
    f.points = s.wallet.points, f.cost = s.wallet.cost;
    f.known = l.ap_id > 0 && !l.name.empty();
    f.checked = l.checked || l.access == Access::Checked, f.hinted = l.hinted;
    return f;
}

bool hinted_now(const PState& s, int64_t id) {
    for (const Loc& l : s.snap.locs)
        if (l.ap_id == id) return l.hinted;
    return false;
}
}

bool buy_tick(PState& s, const PageInput& p) {
    const Wallet w = wallet();
    bool changed = w.online != s.wallet.online || w.points != s.wallet.points || w.cost != s.wallet.cost;
    s.wallet = w;
    const Loc* l = cursor_loc(s);
    const Buy before = s.buy;
    buy_cursor(s.buy, l ? l->ap_id : 0);
    for (std::string reply; reply_take(reply);) buy_refused(s.buy, reply);
    buy_settle(s.buy, s.buy.phase == BuyPhase::Sent && hinted_now(s, s.buy.id), now_ms());
    if (p.in.press[5] && s.buy.phase == BuyPhase::Confirm) buy_cancel(s.buy), s.back_taken = true, sound(2);   // (B drops the question, it does not leave the page)
    if (p.buy && l) {   // (the first press asks; the second, on the same check, sends the room's own command)
        if (const BuyStep step = buy_press(s.buy, l->ap_id, facts_of(s, *l), now_ms()); step == BuyStep::Send) say("!hint_location " + l->name), sound(1);
        else if (step == BuyStep::Asked) sound(1);
    }
    s.buy_why = l ? buy_why(s.buy, facts_of(s, *l)) : BuyWhy::Unknown;
    return changed || before.phase != s.buy.phase || before.refusal != s.buy.refusal || before.id != s.buy.id;
}

std::string buy_line(const PState& s) {
    const Buy& b = s.buy;
    if (b.phase == BuyPhase::Confirm)
        return "Buy this hint for " + std::to_string(s.wallet.cost) + " of your " + std::to_string(s.wallet.points) + " points?  Press again to buy, B to cancel";
    if (b.phase == BuyPhase::Sent) return "Asking the room for the hint...";
    if (!b.refusal.empty()) return b.refusal;
    if (s.snap.source == Source::Archipelago && (s.buy_why == BuyWhy::Offline || s.buy_why == BuyWhy::NoPoints))
        return std::string("No hint to buy here: ") + buy_why_text(s.buy_why) +
               (s.buy_why == BuyWhy::NoPoints ? " (" + std::to_string(s.wallet.points) + " of " + std::to_string(s.wallet.cost) + ")" : "");
    return "";
}
}
