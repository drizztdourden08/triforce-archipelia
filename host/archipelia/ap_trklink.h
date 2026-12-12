/* Archipelia: the Tracker's local watch on the game thread (ap_trkwatch.h): moves its bytes between the renderer's channel
   (option ids 609 to 611) and the watch, and reads the save in play when a read is due. ap_link.c's tick calls it */
#pragma once
#include <stdint.h>
#include "../hos.h"
void ap_trklink_tick(Ctx *c, int64_t now_ns);
