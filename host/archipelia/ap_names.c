/* Archipelia: flag name hashes (see ap_names.h) */
#include "ap_names.h"
#include <stdlib.h>
#include <string.h>

uint32_t ap_hash_named(const char *prefix, const char *suffix) {
    char name[160];
    const size_t a = strlen(prefix), b = strlen(suffix);
    if (a + b >= sizeof name) return 0;
    memcpy(name, prefix, a);
    memcpy(name + a, suffix, b + 1);
    return oot_murmur3(name);
}

uint32_t ap_hash_flag(const char *token) {
    if (token[0] == '0' && (token[1] == 'x' || token[1] == 'X') && token[2]) {
        char *end;
        const unsigned long v = strtoul(token + 2, &end, 16);
        if (!*end) return (uint32_t)v;
    }
    return oot_murmur3(token);
}
