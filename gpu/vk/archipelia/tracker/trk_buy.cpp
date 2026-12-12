// Archipelia: the purchase of a hint (see trk_buy.h)
#include "trk_buy.h"

namespace ap::trk {
BuyWhy buy_why(const Buy& b, const BuyFacts& f) {
    if (!f.room) return BuyWhy::NoRoom;
    if (!f.known) return BuyWhy::Unknown;
    if (f.checked) return BuyWhy::Checked;
    if (f.hinted) return BuyWhy::Hinted;
    if (!f.online) return BuyWhy::Offline;
    if (b.phase == BuyPhase::Sent) return BuyWhy::Waiting;
    if (f.cost > 0 && f.points < f.cost) return BuyWhy::NoPoints;
    return BuyWhy::Ok;
}

const char* buy_why_text(BuyWhy w) {
    switch (w) {
    case BuyWhy::NoRoom: return "no room: hints need a multiworld room";
    case BuyWhy::Offline: return "not connected to the room";
    case BuyWhy::Checked: return "already checked";
    case BuyWhy::Hinted: return "already hinted";
    case BuyWhy::NoPoints: return "not enough hint points";
    case BuyWhy::Waiting: return "waiting for the room's answer";
    case BuyWhy::Unknown: return "this check has no name to send";
    case BuyWhy::Ok: break;
    }
    return "";
}

BuyStep buy_press(Buy& b, int64_t id, const BuyFacts& f, int64_t now_ms) {
    b.refusal.clear();
    if (buy_why(b, f) != BuyWhy::Ok) {
        if (b.phase == BuyPhase::Confirm) b.phase = BuyPhase::Idle;
        return BuyStep::None;
    }
    if (b.phase == BuyPhase::Confirm && b.id == id) return b.phase = BuyPhase::Sent, b.sent_ms = now_ms, BuyStep::Send;
    return b.phase = BuyPhase::Confirm, b.id = id, BuyStep::Asked;
}

void buy_cancel(Buy& b) { if (b.phase == BuyPhase::Confirm) b.phase = BuyPhase::Idle; }

void buy_cursor(Buy& b, int64_t id) {
    if (b.phase == BuyPhase::Confirm && b.id != id) b.phase = BuyPhase::Idle;
    if (b.phase != BuyPhase::Sent && b.id != id) b.refusal.clear();
}

void buy_refused(Buy& b, const std::string& reply) {
    if (b.phase != BuyPhase::Sent) return;
    b.phase = BuyPhase::Idle, b.refusal = reply;
}

void buy_settle(Buy& b, bool hinted_now, int64_t now_ms) {
    if (b.phase != BuyPhase::Sent) return;
    if (hinted_now) b.phase = BuyPhase::Idle, b.refusal.clear();
    else if (now_ms - b.sent_ms >= kBuyAnswerMs) b.phase = BuyPhase::Idle, b.refusal = "No answer from the room.";
}
}
