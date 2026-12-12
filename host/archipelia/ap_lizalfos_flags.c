/* Archipelia: the Lizalfos rooms' saved values (see ap_lizalfos_flags.h) */
#include "ap_lizalfos_flags.h"

int ap_lizalfos_flags_tick(ApLizalfosFlags *f, const ApGameData *gd, int armed, int64_t now_ns) {
    if (!armed || now_ns < f->next_ns) return 0;
    f->next_ns = now_ns + AP_LIZALFOS_EVERY_NS;
    if (!gd->ready(gd->self)) return 0;
    static const uint32_t FLAGS[2] = {AP_LIZALFOS_FLAG_1F, AP_LIZALFOS_FLAG_2F};
    int set = 0;
    for (int i = 0; i < 2; i++)
        if (gd->get_bool(gd->self, FLAGS[i]) == 0 && gd->set_bool(gd->self, FLAGS[i], 1)) set++;
    return set;
}
