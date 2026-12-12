// Archipelia: buying a hint from the Tracker (docs/archipelia/tracker.md, Hints). Pure: the state machine of one purchase, no
// client, no page. Offer -> a first press asks (Confirm) -> a second press sends (Sent) -> the room answers: the check is hinted
// (done) or a reply refuses it. Moving the cursor, or B, cancels a question: one stray press never spends points
#pragma once
#include <cstdint>
#include <string>

namespace ap::trk {
/// what the page knows when it decides whether a check can be bought
struct BuyFacts {
    bool room = false;       // the list is a room's (Archipelago), not a solo seed's
    bool online = false;     // the slot is connected now
    int points = 0, cost = 0;
    bool known = false;      // the check has an id and a name to send
    bool checked = false, hinted = false;
};
enum class BuyWhy { Ok, NoRoom, Offline, Checked, Hinted, NoPoints, Waiting, Unknown };
enum class BuyPhase { Idle, Confirm, Sent };
enum class BuyStep { None, Asked, Send };   // what a press did: nothing, asked for the confirmation, or the command is to be sent

struct Buy {
    BuyPhase phase = BuyPhase::Idle;
    int64_t id = 0;            // the check asked about or sent
    int64_t sent_ms = 0;       // when the command was sent
    std::string refusal;       // the room's refusal (or "no answer"), shown until the next press or move
};
constexpr int64_t kBuyAnswerMs = 15000;   // no answer by then: the wait ends, the player may try again

BuyWhy buy_why(const Buy& b, const BuyFacts& f);          // Ok: the prompt is offered
const char* buy_why_text(BuyWhy w);                        // the reason a greyed prompt shows
BuyStep buy_press(Buy& b, int64_t id, const BuyFacts& f, int64_t now_ms);
void buy_cancel(Buy& b);                                   // B: a question is dropped (a sent command stays waited for)
void buy_cursor(Buy& b, int64_t id);                       // the cursor is on `id` now: a question about another check is dropped
void buy_refused(Buy& b, const std::string& reply);   // the room's reply to our command: ends the wait, shows it
void buy_settle(Buy& b, bool hinted_now, int64_t now_ms);  // the check is hinted now (done), or no answer came in time
}
