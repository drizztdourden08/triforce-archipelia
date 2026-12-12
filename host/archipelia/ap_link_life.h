/* Archipelia: Link's live life (ap_link_life.c). Game thread only. */
#pragma once
#include <stdint.h>
#include "../hos.h"
void ap_link_note(uint64_t actor, int64_t now_ns);   /* host/hos_main.c, on Link's update: the player actor of this frame */
int ap_link_kill(Ctx *c);                            /* life set to 0 in the actor's life record: 1 done, 0 no Link now */
