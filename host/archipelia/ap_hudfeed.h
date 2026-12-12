/* Archipelia: the on-screen tracker's feed on the game thread (docs/archipelia/tracker.md, On-screen overlay): what the
   renderer cannot read for itself, sent through option ids 612 to 616. ap_link.c's tick calls it */
#pragma once
#include <stdint.h>
#include "../hos.h"
void ap_hudfeed_tick(Ctx *c, int64_t now_ns);
