/* Archipelia: the four Lizalfos' IsIntendedForEventAppear set to false (see ap_lizalfos_patch.h). A BYML bool is a node
   type (0xd0) whose value is in the dictionary entry's own 4-byte word, so the file keeps its size. The entry is in the
   actor's Dynamic dictionary, and a dictionary two actors point at is one set of bytes: that is counted first. */
#include "ap_lizalfos_patch.h"
#include <stdio.h>
#include "ap_byml_refs.h"
#include "ap_chest_byml.h"

/* the four Lizalfos' placement ids: the lower room's pair, then the upper room's */
static const uint64_t ACTORS[AP_LIZALFOS_ACTORS] = {11294355317777031047ull, 142426840690835842ull, 1539353330400110799ull,
                                                    2541558834648863509ull};

/* the bool in the 4-byte word at w: 1, 0, -1 for any other value */
static int bool_at(const uint8_t *d, size_t w, int be) {
    const unsigned any = d[w] | d[w + 1] | d[w + 2] | d[w + 3], low = be ? d[w + 3] : d[w];
    return any == 0 ? 0 : (any == 1 && low == 1) ? 1 : -1;
}

int ap_lizalfos_patch(uint8_t *d, size_t n, char *why, size_t cap) {
    size_t dyn[AP_LIZALFOS_ACTORS], word[AP_LIZALFOS_ACTORS];
    uint32_t offs[AP_LIZALFOS_ACTORS];
    int counts[AP_LIZALFOS_ACTORS], state[AP_LIZALFOS_ACTORS], trues = 0;
    for (int i = 0; i < AP_LIZALFOS_ACTORS; i++) {
        const int type = ap_chest_byml_dynamic(d, n, ACTORS[i], "IsIntendedForEventAppear", &dyn[i], &word[i]);
        if (type != 0xd0 || word[i] + 4 > n || dyn[i] > 0xffffffffu)
            return snprintf(why, cap, "Lizalfos %llu is %s", (unsigned long long)ACTORS[i],
                            type < 0 ? "in a file that is not a map" : type == 0 ? "not there with that value" : "not a bool"), -1;
        state[i] = bool_at(d, word[i], d[0] == 'B');
        if (state[i] < 0) return snprintf(why, cap, "Lizalfos %llu holds a value that is not a bool", (unsigned long long)ACTORS[i]), -1;
        offs[i] = (uint32_t)dyn[i];
        trues += state[i];
    }
    if (trues == 0) return 0;
    if (trues != AP_LIZALFOS_ACTORS) return snprintf(why, cap, "only %d of the four wait for a scene", trues), -1;
    if (!ap_byml_refs(d, n, offs, AP_LIZALFOS_ACTORS, counts)) return snprintf(why, cap, "the map file's nodes could not be walked"), -1;
    for (int i = 0; i < AP_LIZALFOS_ACTORS; i++) {
        int own = 0;
        for (int j = 0; j < AP_LIZALFOS_ACTORS; j++) own += dyn[j] == dyn[i];
        if (counts[i] != own) return snprintf(why, cap, "Lizalfos %llu shares its Dynamic dictionary with another actor", (unsigned long long)ACTORS[i]), -1;
    }
    for (int i = 0; i < AP_LIZALFOS_ACTORS; i++) d[word[i]] = d[word[i] + 1] = d[word[i] + 2] = d[word[i] + 3] = 0;
    return 1;
}
