// Archipelia: records. Ported from OOTRR archipelago/ootrr/client.py (record_key, received_entries).
#include "ap_records.h"
#include "net/sha256.h"

namespace ap {

std::string record_key(const std::vector<std::string>& parts) {
    std::string joined;
    for (size_t i = 0; i < parts.size(); i++) {
        if (i) joined += '\0';
        joined += parts[i];
    }
    return sha256_hex(joined).substr(0, 12);
}

std::string record_key_item(int player, int64_t location) {
    return record_key({std::to_string(player), std::to_string(location)});
}

std::string record_key_start(int n) { return record_key({"start", std::to_string(n)}); }

std::vector<Entry> received_entries(const std::vector<ReceivedItem>& items,
                                    const std::map<int64_t, std::vector<std::string>>& spare,
                                    std::vector<LostItem>* lost) {
    std::vector<Entry> out;
    int start = 0;
    std::map<int64_t, int> sent;
    for (const ReceivedItem& n : items) {
        if (n.location >= 0) {
            out.push_back({record_key_item(n.player, n.location), n.item, "from player " + std::to_string(n.player)});
        } else if (n.location == kLocationStart) {
            out.push_back({record_key_start(start), n.item, "starting item"});
            start++;
        } else if (n.location == kLocationCheat) {
            int k = sent[n.item]++;
            auto it = spare.find(n.item);
            if (it != spare.end() && k < (int)it->second.size()) out.push_back({it->second[k], n.item, "from the server"});
            else if (lost) lost->push_back({n.item, k});
        }
    }
    return out;
}
}  // namespace ap
