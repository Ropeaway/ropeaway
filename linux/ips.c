/* PATCH A ROM's IPS reader (ips.h). GPL-3.0, see ../NOTICE. */
#include "ips.h"
#include <stdlib.h>
#include <string.h>

bool ips_looks_like(const uint8_t *head, size_t len) {
  return (len >= 5 && !memcmp(head, "PATCH", 5)) || (len >= 5 && !memcmp(head, "IPS32", 5));
}

static uint64_t be(const uint8_t *b, int n) {
  uint64_t v = 0;
  for (int i = 0; i < n; i++)
    v = v << 8 | b[i];
  return v;
}

/* Walks the records: CB (when set) gets each one; false when the patch is cut off or has no end marker. */
static bool walk(struct ips *p, uint8_t *out, uint64_t outLen) {
  const uint8_t *b = p->bytes;
  size_t at = 5, n = p->size;
  int width = p->ips32 ? 4 : 3;
  const char *marker = p->ips32 ? "EEOF" : "EOF";
  size_t ml = strlen(marker);
  for (;;) {
    if (at + ml <= n && !memcmp(b + at, marker, ml) && (at + ml == n || at + ml + (size_t)width == n)) {
      if (out)
        return true;
      p->truncates = at + ml + (size_t)width == n;
      p->truncateTo = p->truncates ? be(b + at + ml, width) : 0;
      return true;
    }
    if (at + (size_t)width + 2 > n)
      return false;
    uint64_t off = be(b + at, width);
    size_t len = (size_t)be(b + at + width, 2);
    at += (size_t)width + 2;
    if (len) {
      if (at + len > n)
        return false;
      if (out && off + len <= outLen)
        memcpy(out + off, b + at, len);
      at += len;
    } else {
      if (at + 3 > n)
        return false;
      len = (size_t)be(b + at, 2);
      uint8_t v = b[at + 2];
      at += 3;
      if (out && off + len <= outLen)
        memset(out + off, v, len);
    }
    if (!out) {
      p->records++;
      if (p->records == 1 || off < p->lowest)
        p->lowest = off;
      if (off + len > p->end)
        p->end = off + len;
    }
  }
}

enum bps_result ips_parse(struct ips *p, const uint8_t *bytes, size_t size) {
  memset(p, 0, sizeof *p);
  if (!ips_looks_like(bytes, size))
    return BPS_NOT_BPS;
  p->bytes = bytes;
  p->size = size;
  p->ips32 = bytes[0] == 'I';
  if (!walk(p, NULL, 0) || !p->records)
    return BPS_DAMAGED;
  return BPS_OK;
}

uint64_t ips_result_size(const struct ips *p, uint64_t sourceLen) {
  uint64_t n = sourceLen > p->end ? sourceLen : p->end;
  return p->truncates ? p->truncateTo : n;
}

enum bps_result ips_apply(const struct ips *p, const uint8_t *source, size_t sourceLen, uint8_t **out, size_t *outLen) {
  *out = NULL;
  *outLen = 0;
  uint64_t grown = sourceLen > p->end ? sourceLen : p->end, size = ips_result_size(p, sourceLen);
  if (grown > BPS_MAX_BYTES || size > BPS_MAX_BYTES)
    return BPS_TOO_BIG;
  uint8_t *buf = calloc((size_t)grown ? (size_t)grown : 1, 1);
  if (!buf)
    return BPS_NO_MEMORY;
  memcpy(buf, source, sourceLen);
  struct ips q = *p;
  if (!walk(&q, buf, grown)) {
    free(buf);
    return BPS_DAMAGED;
  }
  *out = buf;
  *outLen = (size_t)size; // a cut keeps the front; a size past the records grows with zeroes below
  if (size > grown) {
    uint8_t *more = realloc(buf, (size_t)size);
    if (!more) {
      free(buf);
      *out = NULL;
      *outLen = 0;
      return BPS_NO_MEMORY;
    }
    memset(more + grown, 0, (size_t)(size - grown));
    *out = more;
  }
  return BPS_OK;
}

bool ips_fits(const struct ips *p, uint64_t romSize) {
  if (!romSize || p->lowest >= romSize)
    return false;
  uint64_t pow = 1;
  while (pow < romSize)
    pow <<= 1;
  uint64_t cap = pow * 2, end = p->truncates && p->truncateTo > p->end ? p->truncateTo : p->end;
  return end <= cap;
}
