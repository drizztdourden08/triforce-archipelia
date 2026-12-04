/* Archipelia flag tool (docs/archipelia/flag-tool.md): a hidden test sets a game bool by name on the game's own thread */
#pragma once
#include "../hos.h"

/* "!flag <bool name> <0|1>" or "!flag goal", from the HOS_INPUT_LIVE file (host/nn_hid.c): any thread. A new ask replaces
   one not yet taken */
void ap_flag_command(const char *args);

/* the game's thread (ap_link.c hos_archipelia_tick): the ask set, when the game data is loaded */
void ap_flag_tick(Ctx *c);
