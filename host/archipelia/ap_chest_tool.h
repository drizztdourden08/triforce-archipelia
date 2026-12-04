/* Archipelia chest tool (docs/archipelia/chest-tool.md): a hidden test names a chest, Link is put in front of it facing it
   and A is pressed, so the game's own chest opening runs and the randomizer's check goes up for real */
#pragma once
#include <stdint.h>
#include "../hos.h"

/* "!chest <location>[ @child| @adult]" or "!chest list", from the HOS_INPUT_LIVE file (host/nn_hid.c): any thread. A new
   ask replaces one under way */
void ap_chest_command(const char *args);

/* Link's update (host/hos_main.c oot_update_player_cheats), the game's thread: the ask carried one step further */
void hos_archipelia_chest_tick(Ctx *c, uint64_t actor, int64_t now_ns);
