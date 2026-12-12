// Archipelia: what the Tracker knows of the room's hint rules, shared between the service thread (writes) and the menu thread
// (reads each frame): the slot's hint points, one hint's cost, whether the slot is connected, and the room's replies to the
// commands we said (a refused hint). One mutex
#pragma once
#include <string>

namespace ap::trk {
struct Wallet { bool online = false; int points = 0, cost = 0; };
Wallet wallet();
void wallet_set(const Wallet& w);
void reply_push(const std::string& line);
bool reply_take(std::string& line);   // the oldest reply not taken yet
}
