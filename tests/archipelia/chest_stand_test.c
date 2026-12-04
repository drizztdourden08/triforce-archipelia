/* Archipelia chest tool: where Link stands at a chest (host/archipelia/ap_chest_stand.h), plain geometry. No game, no
   windows.h. Prints "chest stand ok" when every check held. */
#include <math.h>
#include <stdio.h>
#include "ap_chest_stand.h"

static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)
#define NEAR(a, b) (fabsf((a) - (b)) < 0.01f)

/* the stand points go every reach at a bearing, then the next bearing; the front first and the back last */
static void order(void) {
    static const int bearings[8] = {0, 45, -45, 90, -90, 135, -135, 180};
    const float centre[3] = {0, 0, 0}, front[2] = {0, 1};
    static const float reaches[3] = {0.0f, -0.15f, 0.15f};
    ApChestSpot s;
    for (int i = 0; i < AP_CHEST_SPOTS; i++) {
        ap_chest_spot(centre, front, AP_CHEST_REACH, i, &s);
        CHECK(s.bearing == bearings[i / AP_CHEST_REACHES]);
        CHECK(NEAR(s.reach, AP_CHEST_REACH + reaches[i % AP_CHEST_REACHES]));
    }
    ap_chest_spot(centre, front, AP_CHEST_REACH, 0, &s);
    CHECK(NEAR(s.pos[0], 0) && NEAR(s.pos[2], AP_CHEST_REACH));   /* (right in front: along the chest's front) */
}

/* each stand point is its reach from the centre, a little above it, Link facing the chest, and ap_chest_where gives the
   same bearing back (its local -X is +90) */
static void geometry(void) {
    const float centre[3] = {-53.199f, 112.264f, -42.099f};
    const float front[2] = {0.6f, -0.8f};
    for (int i = 0; i < AP_CHEST_SPOTS; i++) {
        ApChestSpot s;
        char where[160];
        float x, y, z, dist, deg;
        ap_chest_spot(centre, front, 0.8f, i, &s);
        const float dx = s.pos[0] - centre[0], dz = s.pos[2] - centre[2];
        CHECK(NEAR(sqrtf(dx * dx + dz * dz), s.reach));
        CHECK(NEAR(s.pos[1], centre[1] + 0.05f));
        CHECK(NEAR(sinf(s.yaw) * -dx + cosf(s.yaw) * -dz, s.reach));   /* (his front, sin and cos of the yaw, at the chest) */
        ap_chest_where(centre, front, s.pos, where, sizeof where);
        CHECK(sscanf(where, "%f %f %f, %f m from the chest, %f deg", &x, &y, &z, &dist, &deg) == 5);
        CHECK(NEAR(dist, s.reach));
        CHECK(s.bearing == 180 ? NEAR(fabsf(deg), 180.0f) : NEAR(deg, (float)s.bearing));
    }
}

/* the Mido chests (e2e20): Top Left's stand point toward Top Right is nearer Top Right, so it is left out; the one away
   from it is kept, and a chest on another floor does not count */
static void nearer(void) {
    const float tl[3] = {-53.199f, 112.264f, -42.099f}, tr[3] = {-54.211f, 112.264f, -40.879f};
    const float ux = tr[0] - tl[0], uz = tr[2] - tl[2], len = sqrtf(ux * ux + uz * uz);
    const float toward[3] = {tl[0] + 0.75f * ux / len, tl[1], tl[2] + 0.75f * uz / len};
    const float away[3] = {tl[0] - 0.75f * ux / len, tl[1], tl[2] - 0.75f * uz / len};
    const float others[6] = {10, 112.264f, 10, tr[0], tr[1], tr[2]};
    const float upstairs[3] = {tr[0], tr[1] + 4.0f, tr[2]};
    CHECK(ap_chest_spot_nearer(toward, tl, others, 2) == 2);
    CHECK(ap_chest_spot_nearer(away, tl, others, 2) == 0);
    CHECK(ap_chest_spot_nearer(toward, tl, upstairs, 1) == 0);
    CHECK(ap_chest_spot_nearer(toward, tl, others, 0) == 0);
}

/* the front from the whole Rotate: a turn about Y alone faces y; (pi, y, pi) faces pi - y; pointing up has none */
static void front(void) {
    float f[2];
    CHECK(ap_chest_front((float[]){0, 0.5f, 0}, f) && NEAR(f[0], sinf(0.5f)) && NEAR(f[1], cosf(0.5f)));
    CHECK(ap_chest_front((float[]){3.14159265f, 0.5f, 3.14159265f}, f) && NEAR(f[0], sinf(3.14159265f - 0.5f)) &&
          NEAR(f[1], cosf(3.14159265f - 0.5f)));
    CHECK(!ap_chest_front((float[]){1.5707963f, 0, 0}, f));
}

int main(void) {
    order();
    geometry();
    nearer();
    front();
    if (failed) return 1;
    printf("chest stand ok\n");
    return 0;
}
