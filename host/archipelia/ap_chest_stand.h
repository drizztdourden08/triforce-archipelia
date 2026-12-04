/* Archipelia chest tool: where Link stands at a chest, and where he is against it (for the log lines) */
#pragma once
#include <stdint.h>
#include "../hos.h"

enum { AP_CHEST_FRONT, AP_CHEST_BACK, AP_CHEST_PLUS_X, AP_CHEST_MINUS_X, AP_CHEST_SIDES };

/* The chest's front on the ground (x, z; unit length) from its whole Rotate (radians about X, Y and Z, applied X, then Y,
   then Z): its local +Z turned. A Rotate of (pi, y, pi) faces pi - y, not y (in either order, as is a turn about Y
   alone). 0 when the front points up or down */
int ap_chest_front(const float rotate[3], float front[2]);

/* The spot reach metres from the chest's centre on side (AP_CHEST_*: its front, back, local +X or -X) and the yaw facing
   the chest (the flight's: Link's front is sin, 0, cos) */
void ap_chest_stand(const float centre[3], const float front[2], float reach, int side, float pos[3], float *yaw);
const char *ap_chest_side_name(int side);

/* Link's position (his actor +0x31c, as host/oot_state_tap.c reads it); 0 when it cannot be read */
int ap_chest_link_pos(Ctx *c, uint64_t actor, float pos[3]);
/* "x y z, d m from the chest, a deg from its front" into out */
void ap_chest_where(const float centre[3], const float front[2], const float pos[3], char *out, int cap);
