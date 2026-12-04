/* Archipelia flag tool: the "!flag" arguments read (ap_flag_parse.h) */
#include "ap_flag_parse.h"
#include <stdio.h>
#include <string.h>

static size_t token(const char **p, char *out, size_t cap) {
    while (**p == ' ') (*p)++;
    size_t n = 0;
    while ((*p)[n] && (*p)[n] != ' ' && (*p)[n] != '\r' && (*p)[n] != '\n') n++;
    if (n >= cap) return (size_t)-1;
    memcpy(out, *p, n);
    out[n] = 0;
    *p += n;
    return n;
}

const char *ap_flag_parse(const char *args, const char *seed_key, char *name, size_t cap, int *v) {
    char first[160], value[8];
    const size_t n = token(&args, first, sizeof first);
    if (n == (size_t)-1) return "the name is too long";
    if (!n) return "no name (\"!flag <bool name> <0|1>\" or \"!flag goal\")";
    const size_t m = token(&args, value, sizeof value);
    const int goal = !strcmp(first, "goal");
    if (m == (size_t)-1 || (m && strcmp(value, "0") && strcmp(value, "1"))) return "the value is not 0 or 1";
    if (!m && !goal) return "no value (0 or 1)";
    *v = m ? value[0] - '0' : 1;
    if (goal) {
        if (!seed_key || !seed_key[0]) return "no seed key yet (no joined room or seed mod)";
        if (snprintf(name, cap, "OOTRR.Goal.%s", seed_key) >= (int)cap) return "the goal name is too long";
    } else if (snprintf(name, cap, "%s", first) >= (int)cap) {
        return "the name is too long";
    }
    return NULL;
}
