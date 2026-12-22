// Archipelia: the question and the answer of ap_twin.h
#include <random>
#include "ap_twin.h"

namespace ap {
namespace {
const char* const kAsk = "archipelia_slot_ask";         // the asker's id
const char* const kAnswer = "archipelia_slot_answer";   // the id of the asker it answers

std::string text_of(const nlohmann::json& data, const char* key) {
    const auto it = data.find(key);
    return it != data.end() && it->is_string() ? it->get<std::string>() : std::string();
}
}

std::string make_uuid() {
    std::random_device rd;
    static const char* hex = "0123456789abcdef";
    std::string s;
    for (int i = 0; i < 32; i++) s += hex[rd() & 15];
    return s;
}

nlohmann::json Twin::ask() const { return {{kAsk, id_}}; }

Twin::Heard Twin::hear(const nlohmann::json& data) const {
    Heard h;
    if (!data.is_object()) return h;
    const std::string asker = text_of(data, kAsk);
    if (!asker.empty() && asker != id_) h.reply = {{kAnswer, asker}};   // (our own question comes back to us too)
    h.taken = text_of(data, kAnswer) == id_;
    return h;
}
}  // namespace ap
