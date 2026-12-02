// Archipelia: the page's steps (docs/archipelia/tab-design.md 4.1): which step the view is on, and the steps' names
#pragma once
#include "ap_service.h"
namespace ap {
/// The step the page rests on while no session runs: Connection (lobby or server, step 1), Options, or Join (the lobby's Join
/// step, the server's Connect step). Connection can be changed only here, never once a session runs (tab-design.md 5)
enum class Pre { Connection = 1, Options = 2, Join = 3 };
struct StepInfo {
    int step = 1;            // 1-based: Lobby 1 Connection, 2 Options, 3 Join lobby, 4 Host approval, 5 Ready, 6 Playing;
                             // Server 1 Connection, 2 Options, 3 Connect, 4 Ready, 5 Playing
    bool in_session = false; // a lobby or server session runs: the steps do not follow the buttons then
    int failed = 0;          // the step marked red (0: none)
};
StepInfo step_of(Mode mode, const ApView& v, Pre pre_join);
int step_count(Mode mode);
const char* step_label(Mode mode, int step);   // the stepper's line
const char* step_title(Mode mode, int step);   // the title over the content
}
