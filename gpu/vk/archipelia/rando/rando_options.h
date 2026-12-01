// Archipelia: what the Randomizer page gives the lobby join (no JSON here: menu code includes it through rando_global.h)
#pragma once
#include <string>

namespace ap::rando {
/// What the lobby join (or any caller that sends the player's options) takes
struct PlayerOptions {
    std::string preset_id;         // the apworld's preset the values equal: send this alone ("" none)
    std::string settings_string;   // else this (ready)
    bool ready = false;            // preset_id or settings_string is there to send
    bool making = false;           // the string is not made yet (or the settings are not loaded): wait
    std::string error;             // OOTRR's refusal, or why the settings are not available: do not send
};
}
