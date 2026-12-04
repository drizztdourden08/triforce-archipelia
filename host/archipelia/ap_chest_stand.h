/* Archipelia chest tool: where Link stands at a chest, and where he is against it (for the log lines). Plain geometry on
   the ground (x, z): no game memory, so tests/archipelia/chest_stand_test.c runs it alone */
#pragma once

#define AP_CHEST_BEARINGS 8   /* around the chest: its front, then 45 deg either way, 90, 135, then its back */
#define AP_CHEST_REACHES 3    /* at each: the reach, 0.15 m nearer, 0.15 m farther */
#define AP_CHEST_SPOTS (AP_CHEST_BEARINGS * AP_CHEST_REACHES)
#define AP_CHEST_REACH 0.75f  /* metres from the chest's centre, when its row has none (e2e20: 1 m gave no Open) */

typedef struct ApChestSpot {
    float pos[3], yaw;   /* where Link is put, facing the chest (the flight's yaw: his front is sin, 0, cos) */
    float reach;         /* metres from the chest's centre */
    int bearing;         /* degrees from the chest's front, as ap_chest_where gives them (its local +X is -90) */
} ApChestSpot;

/* The chest's front on the ground (x, z; unit length) from its whole Rotate (radians about X, Y and Z, applied X, then Y,
   then Z): its local +Z turned. A Rotate of (pi, y, pi) faces pi - y, not y (in either order, as is a turn about Y
   alone). 0 when the front points up or down */
int ap_chest_front(const float rotate[3], float front[2]);

/* Stand point i (0 to AP_CHEST_SPOTS - 1): every reach at a bearing before the next bearing, the front first */
void ap_chest_spot(const float centre[3], const float front[2], float reach, int i, ApChestSpot *out);

/* 0 when the spot is nearer the chest than any of the n other chests (others: x, y, z each) by a margin; else the other
   chest's index + 1, whose A prompt the game could offer there instead (e2e20: a spot of the Mido Top Left chest 0.81 m
   from the Top Right one opened the Top Right one) */
int ap_chest_spot_nearer(const float pos[3], const float centre[3], const float *others, int n);

/* "x y z, d m from the chest, a deg from its front, dy m above it" into out */
void ap_chest_where(const float centre[3], const float front[2], const float pos[3], char *out, int cap);
