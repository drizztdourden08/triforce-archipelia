/* Archipelia: the up queue (see ap_out.h) */
#include "ap_out.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#define OUT_MAX (1u << 20)   /* a renderer that never reads must not grow this without end */

void ap_out_init(ApOut *o) { memset(o, 0, sizeof *o); }
void ap_out_free(ApOut *o) { free(o->buf); memset(o, 0, sizeof *o); }
void ap_out_clear(ApOut *o) { o->len = o->pos = 0; }

static int append(ApOut *o, const char *bytes, size_t n) {
    if (o->pos == o->len) o->pos = o->len = 0;
    if (o->len + n > OUT_MAX) return o->dropped++, 0;
    if (o->len + n > o->cap) {
        size_t cap = o->cap ? o->cap : 1024;
        while (cap < o->len + n) cap *= 2;
        char *grown = (char *)realloc(o->buf, cap);
        if (!grown) return o->dropped++, 0;
        o->buf = grown;
        o->cap = cap;
    }
    memcpy(o->buf + o->len, bytes, n);
    o->len += n;
    return 1;
}

int ap_out_line(ApOut *o, char kind, int n, const char *const *field) {
    char line[AP_WIRE_LINE_MAX];
    const size_t size = ap_wire_format(line, sizeof line, kind, n, field);
    return size ? append(o, line, size) : 0;
}

int ap_out_one(ApOut *o, char kind, const char *field) {
    return ap_out_line(o, kind, 1, &field);
}

int ap_out_info(ApOut *o, const char *fmt, ...) {
    char text[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof text, fmt, args);
    va_end(args);
    for (char *p = text; *p; p++)
        if (*p == '\t' || *p == '\n' || *p == '\r') *p = ' ';
    return ap_out_one(o, 'I', text);
}

int ap_out_pop(ApOut *o) {
    if (o->pos >= o->len) return -1;
    return (unsigned char)o->buf[o->pos++];
}
