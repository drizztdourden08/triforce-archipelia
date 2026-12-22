// Archipelia: is another client already on our slot? The server takes several and tells the newcomer nothing (its "has
// joined" line reaches only the clients already there), so a client asks: a Bounce to its own slot, which another of ours answers.
#pragma once
#include <string>
#include <nlohmann/json.hpp>

namespace ap {

std::string make_uuid();   // 32 hex digits

class Twin {
public:
    struct Heard {
        nlohmann::json reply;   // to bounce back to our slot; null: nothing to say
        bool taken = false;     // another client answered our question
    };
    nlohmann::json ask() const;                        // the Bounce data sent to our slot once it is accepted
    Heard hear(const nlohmann::json& data) const;      // a Bounced packet's data

private:
    std::string id_ = make_uuid();
};
}
