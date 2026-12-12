/* Archipelia: a zstd frame made of raw (stored) blocks. The host has only the zstd decoder, and a map file whose bytes were
   changed in place needs to go back into a frame the game reads. A raw block holds its bytes as they are, so no encoder and
   no dictionary are needed, and the frame is a little larger than the data (9 bytes and 3 per 128 KiB).
   The frame: magic, a header with the single-segment flag and a 4-byte content size (no dictionary id, no checksum), then
   blocks of at most 128 KiB, the last one marked. Any zstd decoder, with or without a dictionary, reads it. */
#pragma once
#include <stddef.h>
#include <stdint.h>

/* the frame's size for n bytes of data (1 to 4 GiB - 1), 0 when n is outside that */
size_t ap_zstd_raw_size(size_t n);
/* the frame into out (cap bytes, at least ap_zstd_raw_size(n)): its size, 0 when it does not fit or n is outside the range */
size_t ap_zstd_raw(const uint8_t *src, size_t n, uint8_t *out, size_t cap);
