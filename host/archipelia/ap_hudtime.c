/* Archipelia: reads Hyrule's time of day (see ap_hudtime.h). Nothing is written.
   The world manager is the pointer at 0x84c9e898's target, the time object the pointer at world + 0x510 (as host/hos_main.c
   oot_set_time reaches it). The object's +0x28 holds the seconds since midnight and +0x2c the day count:
   - the update (f_803edf70) adds the frame's step to +0x28, divides by 86400 (mul by 0xc22e4507, the 0x15180 it keeps in w10), adds
     the quotient to the day count at +0x2c and stores the remainder back to +0x28 (msub at 803ee30c), so 0 <= +0x28 < 86400;
   - the setter (f_834722d0, seconds in w1) hands the object, w1 and -1 to 80f0e640, which stores them at +0x48 and +0x4c; the update
     copies +0x48 to +0x28 (803ee27c .. 803ee284, or 803ee3ac when +0x4c is negative). */
#include "ap_hudtime.h"
#include <stdint.h>
#include "ap_guest.h"

#define AP_WORLD_SINGLETON 0x84c9e898ULL
#define AP_WORLD_TIME_OBJECT 0x510
#define AP_TIME_SECONDS 0x28
#define AP_DAY_SECONDS 86400u

int ap_hudtime_minutes(void) {
    const uint64_t singleton = ap_peek64(AP_WORLD_SINGLETON);
    const uint64_t world = singleton ? ap_peek64(singleton) : 0;
    const uint64_t object = world ? ap_peek64(world + AP_WORLD_TIME_OBJECT) : 0;
    uint32_t seconds = 0;
    if (!object || !ap_peek(object + AP_TIME_SECONDS, &seconds, sizeof seconds) || seconds >= AP_DAY_SECONDS) return -1;
    return (int)(seconds / 60);
}
