// Archipelia: the two ways the player's side ends a session on purpose. Detach drops it and keeps the seat (Back, Cancel,
// a failed join); Leave is the player's own leave, the only step that sends `leave` and clears the token.
#include "lobby_session.h"

#include "lobby_session_internal.h"

namespace Archipelia::Lobby {

using namespace Detail;

namespace {

// The session is over and idle: nothing in flight, no room, the socket closes.
void Finish(Step& s) {
    LobbyState& st = s.state;
    st.phase = LobbyPhase::Idle;
    st.active = false;
    st.welcomed = false;
    st.reconnecting = false;
    st.current.reset();
    st.queue.clear();
    st.room.reset();
    Order(s, Effect::Kind::Close);
}

} // namespace

Step Detach(const LobbyState& in) {
    Step s{ in, {} };
    Finish(s);
    return s;
}

Step Leave(const LobbyState& in) {
    Step s{ in, {} };
    LobbyState& st = s.state;
    if (st.welcomed || !st.token.empty()) {
        Emit(s, EncodeLeave());
    }
    st.token.clear();
    st.forgetToken = true;
    Finish(s);
    return s;
}

} // namespace Archipelia::Lobby
