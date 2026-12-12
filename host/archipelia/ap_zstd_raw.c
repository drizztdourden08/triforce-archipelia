/* Archipelia: a zstd frame of raw blocks (see ap_zstd_raw.h) */
#include "ap_zstd_raw.h"
#include <string.h>

#define BLOCK_MAX 0x20000u   /* (zstd's block limit: 128 KiB) */
#define HEADER 9u            /* magic 4, descriptor 1, content size 4 */

size_t ap_zstd_raw_size(size_t n) {
    if (n == 0 || (uint64_t)n > 0xffffffffull) return 0;
    return HEADER + n + 3 * ((n + BLOCK_MAX - 1) / BLOCK_MAX);
}

size_t ap_zstd_raw(const uint8_t *src, size_t n, uint8_t *out, size_t cap) {
    const size_t total = ap_zstd_raw_size(n);
    if (!total || cap < total) return 0;
    static const uint8_t head[5] = {0x28, 0xb5, 0x2f, 0xfd, 0xa0};   /* descriptor 0xa0: single segment, 4-byte content size */
    memcpy(out, head, 5);
    for (int i = 0; i < 4; i++) out[5 + i] = (uint8_t)((uint64_t)n >> (8 * i));
    size_t at = HEADER;
    for (size_t done = 0; done < n;) {
        const size_t len = n - done < BLOCK_MAX ? n - done : BLOCK_MAX;
        const uint32_t block = (uint32_t)len << 3 | (done + len == n);   /* last flag bit 0, type 0 (raw) in bits 1-2 */
        for (int i = 0; i < 3; i++) out[at++] = (uint8_t)(block >> (8 * i));
        memcpy(out + at, src + done, len);
        at += len, done += len;
    }
    return at;
}
