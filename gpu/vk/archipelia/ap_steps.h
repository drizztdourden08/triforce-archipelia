// Archipelia: the page's steps (docs/archipelia/tab-design.md 4.1): which step the view is on, and the steps' names
#pragma once
#include "ap_service.h"
namespace ap {
/// The step the page rests on while no session runs: Options, or Join (the lobby's Join step, the server's Connect step)
enum class Pre { Options = 1, Join = 2 };
struct StepInfo {
    int step = 1;            // 1-based: Lobby 1 Options, 2 Join lobby, 3 Host approval, 4 Ready, 5 Playing; Server 1 Options, 2 Connect, 3 Playing
    bool in_session = false; // a lobby or server session runs: the steps do not follow the buttons then
    int failed = 0;          // the step marked red (0: none)
};
StepInfo step_of(Mode mode, const ApView& v, Pre pre_join);
int step_count(Mode mode);
const char* step_label(Mode mode, int step);   // the stepper's line
const char* step_title(Mode mode, int step);   // the title over the content
}
