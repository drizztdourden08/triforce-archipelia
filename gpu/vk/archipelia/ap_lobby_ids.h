// Archipelia: the row ids of the lobby screens (2xx: Join lobby, 5xx: the lobby session, steps 3 to 5)
#pragma once
namespace ap {
enum LobbyId {
    JL_WHERE = 200, JL_DETECT, JL_NAME, JL_REFRESH, JL_HOST, JL_PORT, JL_CODE, JL_SEAT, JL_FORGET,
    JL_PICK = 250,                      // 250..298: one per lobby of the list
    LS_RESTART = 500, LS_KEEP, LS_FRESH, LS_PAUSE, LS_DEATHLINK
};
constexpr int kJoinPicks = 49;          // (the lobbies the list shows: the ids JL_PICK..JL_PICK+48)
}
