// Archipelia: player-facing error texts. Ported from soh/soh/Network/Archipelia/Gui/ErrorTexts.{h,cpp} of
// X:/archipelia-soh (our code; `git log --follow --format=%an` shows our commits alone). Changes: the lobby
// problem arrives as a plain struct (no dependency on the lobby module), texts say Triforce.
#pragma once
#include <string>
#include <vector>

namespace ap {

struct ErrorInfo {                  // what the lobby gave: a lobby-protocol code or one of this client's own
    std::string code, message, field, slot, lobby_ap;
    int retry_after = 0;
};

std::string lobby_error_text(const ErrorInfo& e);                   // a sentence, then what to do
std::string refusal_text(const std::string& code);                  // one Archipelago ConnectionRefused reason
std::string refusals_text(const std::vector<std::string>& codes);   // "The server refused the slot. ..."

}
