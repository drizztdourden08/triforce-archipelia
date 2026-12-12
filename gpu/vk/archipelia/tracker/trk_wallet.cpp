// Archipelia: the Tracker's hint points and the room's replies (see trk_wallet.h)
#include "trk_wallet.h"
#include <deque>
#include <mutex>

namespace ap::trk {
namespace {
std::mutex g_mu;
Wallet g_wallet;
std::deque<std::string> g_replies;
}

Wallet wallet() {
    std::lock_guard<std::mutex> lk(g_mu);
    return g_wallet;
}

void wallet_set(const Wallet& w) {
    std::lock_guard<std::mutex> lk(g_mu);
    g_wallet = w;
}

void reply_push(const std::string& line) {
    std::lock_guard<std::mutex> lk(g_mu);
    g_replies.push_back(line);
    if (g_replies.size() > 8) g_replies.pop_front();
}

bool reply_take(std::string& line) {
    std::lock_guard<std::mutex> lk(g_mu);
    if (g_replies.empty()) return false;
    line = g_replies.front(), g_replies.pop_front();
    return true;
}
}
