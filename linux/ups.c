/* PATCH A ROM's UPS reader (ups.h). GPL-3.0, see ../NOTICE. */
#include "ups.h"
#include <stdlib.h>
#include <string.h>

#define FOOTER 12

bool ups_looks_like(const uint8_t *head, size_t len) { return len >= 4 && !memcmp(head, "UPS1", 4); }

static uint32_t u32(const uint8_t *b) { return (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24; }

/* The same numbers as BPS's: 7 bits a byte, the last one's top bit set, each byte past the first adding one more step. */
static bool number(const uint8_t *b, size_t *at, size_t end, uint64_t *v) {
  uint64_t data = 0, shift = 1;
  while (*at < end) {
    uint8_t x = b[(*at)++];
    data += (uint64_t)(x & 0x7F) * shift;
    if (x & 0x80) {
      *v = data;
      return true;
    }
    shift <<= 7;
    data += shift;
    if (shift > (1ull << 56))
      return false;
  }
  return false;
}

enum bps_result ups_parse(struct ups *p, const uint8_t *bytes, size_t size) {
  memset(p, 0, sizeof *p);
  if (!ups_looks_like(bytes, size))
    return BPS_NOT_BPS;
  if (size < 4 + 2 + FOOTER)
    return BPS_DAMAGED;
  if (bps_crc32(0, bytes, size - 4) != u32(bytes + size - 4))
    return BPS_DAMAGED;
  size_t at = 4, end = size - FOOTER;
  if (!number(bytes, &at, end, &p->sourceSize) || !number(bytes, &at, end, &p->targetSize))
    return BPS_DAMAGED;
  p->bytes = bytes;
  p->size = size;
  p->runs = at;
  p->sourceCrc = u32(bytes + end);
  p->targetCrc = u32(bytes + end + 4);
  return BPS_OK;
}

enum bps_result ups_apply(const struct ups *p, const uint8_t *source, size_t sourceLen, uint8_t **out, size_t *outLen) {
  *out = NULL;
  *outLen = 0;
  if (sourceLen != p->sourceSize || bps_crc32(0, source, sourceLen) != p->sourceCrc)
    return BPS_WRONG_SOURCE;
  if (p->targetSize > BPS_MAX_BYTES)
    return BPS_TOO_BIG;
  size_t tlen = (size_t)p->targetSize;
  uint8_t *t = calloc(tlen ? tlen : 1, 1);
  if (!t)
    return BPS_NO_MEMORY;
  memcpy(t, source, sourceLen < tlen ? sourceLen : tlen);
  const uint8_t *b = p->bytes;
  size_t at = p->runs, end = p->size - FOOTER;
  uint64_t pos = 0;
  while (at < end) {
    uint64_t skip;
    if (!number(b, &at, end, &skip))
      goto damaged;
    pos += skip;
    for (;;) {
      if (at >= end)
        goto damaged;
      uint8_t x = b[at++];
      if (pos < tlen)
        t[pos] = (uint8_t)((pos < sourceLen ? source[pos] : 0) ^ x);
      pos++;
      if (!x)
        break;
    }
  }
  if (bps_crc32(0, t, tlen) != p->targetCrc) {
    free(t);
    return BPS_BAD_RESULT;
  }
  *out = t;
  *outLen = tlen;
  return BPS_OK;
damaged:
  free(t);
  return BPS_DAMAGED;
}
