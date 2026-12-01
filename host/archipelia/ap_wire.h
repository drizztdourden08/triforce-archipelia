/* Archipelia: the line grammar of the host<->renderer channel (header only, C99 and C++) */
#pragma once
#include <stddef.h>
#include <string.h>
#define AP_WIRE_VERSION 1
#define AP_WIRE_LINE_MAX 4096   /* bytes including '\n' */
#define AP_WIRE_FIELDS_MAX 8
#define AP_WIRE_SEP '\t'
typedef struct ApWireLine { char kind; int n; const char *field[AP_WIRE_FIELDS_MAX]; } ApWireLine;
/* split in place: line without its '\n'; kind is line[0]; fields follow, each after one '\t'. 0 malformed */
static inline int ap_wire_split(char *line, ApWireLine *out);
/* write kind, fields and '\n' into out; returns bytes written, 0 when too long or a field holds '\t', '\n' or '\0' */
static inline size_t ap_wire_format(char *out, size_t cap, char kind, int n, const char *const *field);

static inline int ap_wire_split(char *line, ApWireLine *out) {
    out->kind = 0;
    out->n = 0;
    if (!line || !line[0] || line[0] == AP_WIRE_SEP || line[0] == '\n') return 0;
    out->kind = line[0];
    char *start = line + 1;
    if (!*start) return 1;
    if (*start != AP_WIRE_SEP) return 0;
    start++;
    for (;;) {
        if (out->n >= AP_WIRE_FIELDS_MAX) return 0;
        char *q = start;
        while (*q && *q != AP_WIRE_SEP) {
            if (*q == '\n') return 0;
            q++;
        }
        out->field[out->n++] = start;
        if (!*q) break;
        *q = 0;
        start = q + 1;
    }
    return 1;
}

static inline size_t ap_wire_format(char *out, size_t cap, char kind, int n, const char *const *field) {
    if (kind == 0 || kind == AP_WIRE_SEP || kind == '\n' || n < 0 || n > AP_WIRE_FIELDS_MAX || (n > 0 && !field)) return 0;
    size_t total = 2;   /* kind and '\n' */
    for (int i = 0; i < n; i++) {
        if (!field[i] || strchr(field[i], AP_WIRE_SEP) || strchr(field[i], '\n')) return 0;
        total += 1 + strlen(field[i]);
    }
    if (total > AP_WIRE_LINE_MAX || total > cap) return 0;
    size_t at = 0;
    out[at++] = kind;
    for (int i = 0; i < n; i++) {
        out[at++] = AP_WIRE_SEP;
        const size_t len = strlen(field[i]);
        memcpy(out + at, field[i], len);
        at += len;
    }
    out[at++] = '\n';
    if (at < cap) out[at] = 0;
    return at;
}
