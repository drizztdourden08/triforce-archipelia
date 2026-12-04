/* Archipelia chest tool: where Link stands at a chest (see ap_chest_stand.h). e2e20 (build 52) put Link 1 m from the
   chest's centre on four sides and the game offered Open at none of them for the Mido Top Right, Top Left and Goron City
   Maze Left chests, even right in front facing them; it offered the Top Right chest's Open 0.83 m from it. So the spots
   are nearer (0.6 to 0.9 m) and go all the way round, and a spot nearer another chest than this one is left out. */
#include "ap_chest_stand.h"
#include <math.h>
#include <stdio.h>

#define MARGIN 0.25f   /* metres: a spot must be this much nearer the chest than any other chest */
#define SAME_FLOOR 1.5f   /* metres: another chest farther above or below is on another floor */

static const int bearings[AP_CHEST_BEARINGS] = {0, 45, -45, 90, -90, 135, -135, 180};
static const float reaches[AP_CHEST_REACHES] = {0.0f, -0.15f, 0.15f};

int ap_chest_front(const float rotate[3], float front[2]) {
    /* R = Rz(c) Ry(b) Rx(a) on (0, 0, 1): Rx gives (0, -sin a, cos a), Ry then (cos a sin b, -sin a, cos a cos b), Rz then
       x = cos a sin b cos c + sin a sin c; z is left as it is */
    const float a = rotate[0], b = rotate[1], c = rotate[2];
    const float x = cosf(a) * sinf(b) * cosf(c) + sinf(a) * sinf(c), z = cosf(a) * cosf(b);
    const float len = sqrtf(x * x + z * z);
    if (len < 0.2f) return 0;
    front[0] = x / len, front[1] = z / len;
    return 1;
}

void ap_chest_spot(const float centre[3], const float front[2], float reach, int i, ApChestSpot *out) {
    if (i < 0) i = 0;
    i %= AP_CHEST_SPOTS;
    out->bearing = bearings[i / AP_CHEST_REACHES];
    out->reach = reach + reaches[i % AP_CHEST_REACHES];
    /* the front turned by the bearing toward the chest's local -X (as ap_chest_where measures): -X is (-front z, front x) */
    const float t = (float)out->bearing * 0.017453293f, ct = cosf(t), st = sinf(t);
    const float dx = (ct * front[0] - st * front[1]) * out->reach, dz = (ct * front[1] + st * front[0]) * out->reach;
    out->pos[0] = centre[0] + dx, out->pos[1] = centre[1] + 0.05f, out->pos[2] = centre[2] + dz;
    out->yaw = atan2f(-dx, -dz);
}

int ap_chest_spot_nearer(const float pos[3], const float centre[3], const float *others, int n) {
    const float tx = pos[0] - centre[0], tz = pos[2] - centre[2], to_chest = sqrtf(tx * tx + tz * tz);
    for (int k = 0; k < n; k++) {
        const float *o = others + 3 * k;
        const float ox = pos[0] - o[0], oz = pos[2] - o[2];
        if (fabsf(o[1] - centre[1]) < SAME_FLOOR && sqrtf(ox * ox + oz * oz) < to_chest + MARGIN) return k + 1;
    }
    return 0;
}

void ap_chest_where(const float centre[3], const float front[2], const float pos[3], char *out, int cap) {
    const float vx = pos[0] - centre[0], vz = pos[2] - centre[2];
    const float dist = sqrtf(vx * vx + vz * vz);
    const float deg = atan2f(front[0] * vz - front[1] * vx, front[0] * vx + front[1] * vz) * 57.29578f;
    snprintf(out, (size_t)cap, "%.2f %.2f %.2f, %.2f m from the chest, %.0f deg from its front, %+.2f m above it", pos[0],
             pos[1], pos[2], dist, dist > 0.01f ? deg : 0.0f, pos[1] - centre[1]);
}
