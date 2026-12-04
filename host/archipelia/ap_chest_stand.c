/* Archipelia chest tool: where Link stands at a chest (see ap_chest_stand.h). The first run (e2e20) took the front from
   Rotate's Y alone and logged only Y; the Kokiri Sword chest had Link beside it from both sides, which a chest turned about
   X and Z as well gives (pi, y, pi faces pi - y: both spots 81 and 99 deg off). The whole Rotate is used and logged now,
   and the side the game offers Open at is logged, so a run shows which way the chest faces. */
#include "ap_chest_stand.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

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

void ap_chest_stand(const float centre[3], const float front[2], float reach, int side, float pos[3], float *yaw) {
    float dx = front[0], dz = front[1];
    if (side == AP_CHEST_BACK) dx = -dx, dz = -dz;
    else if (side == AP_CHEST_PLUS_X) dx = front[1], dz = -front[0];   /* (local +X turned as +Z is: (cos y, -sin y)) */
    else if (side == AP_CHEST_MINUS_X) dx = -front[1], dz = front[0];
    dx *= reach, dz *= reach;
    pos[0] = centre[0] + dx, pos[1] = centre[1] + 0.05f, pos[2] = centre[2] + dz;
    *yaw = atan2f(-dx, -dz);
}

const char *ap_chest_side_name(int side) {
    static const char *const names[AP_CHEST_SIDES] = {"front", "back", "+X side", "-X side"};
    return side >= 0 && side < AP_CHEST_SIDES ? names[side] : "?";
}

int ap_chest_link_pos(Ctx *c, uint64_t actor, float pos[3]) {
    if (!actor) return 0;
    for (int i = 0; i < 3; i++) {
        const uint32_t bits = (uint32_t)recomp_load32(c, actor + 0x31c + 4 * (uint64_t)i);
        memcpy(&pos[i], &bits, 4);
        if (!isfinite(pos[i])) return 0;
    }
    return 1;
}

void ap_chest_where(const float centre[3], const float front[2], const float pos[3], char *out, int cap) {
    const float vx = pos[0] - centre[0], vz = pos[2] - centre[2];
    const float dist = sqrtf(vx * vx + vz * vz);
    const float deg = atan2f(front[0] * vz - front[1] * vx, front[0] * vx + front[1] * vz) * 57.29578f;
    snprintf(out, (size_t)cap, "%.2f %.2f %.2f, %.2f m from the chest, %.0f deg from its front", pos[0], pos[1], pos[2], dist,
             dist > 0.01f ? deg : 0.0f);
}
