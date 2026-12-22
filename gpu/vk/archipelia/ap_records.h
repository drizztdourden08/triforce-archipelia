// Archipelia: delivery record keys and the record of each received item. Ported from OOTRR's Python client
// (archipelago/ootrr/client.py: record_key, received_entries; MIT/GPL-compatible, credit OOTRR).
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace ap {
constexpr int64_t kLocationCheat = -1;   // item sent by the server itself (/send, !getitem)
constexpr int64_t kLocationStart = -2;   // starting item

struct ReceivedItem { int64_t item = 0, location = 0; int player = 0; };
struct Entry { std::string key; int64_t item = 0; std::string what; int nth = -1; };   // nth >= 0: the nth server item of its id, no key
struct LostItem { int64_t item = 0; int before = 0; };   // a server item with no spare record; `before` of it came earlier

// first 12 hex characters of sha256 of the parts joined by "\0" (decimal text for numbers)
std::string record_key(const std::vector<std::string>& parts);
std::string record_key_item(int player, int64_t location);       // record_key(player, location)
std::string record_key_start(int n);                              // record_key("start", n)

// The record of each received item in order, and the server items this slot has no record for. A server item gets no
// key here: the host allots the spares (ap_owed.h). spare: item id -> the spare record keys of that item.
std::vector<Entry> received_entries(const std::vector<ReceivedItem>& items,
                                    const std::map<int64_t, std::vector<std::string>>& spare,
                                    std::vector<LostItem>* lost = nullptr);
}
