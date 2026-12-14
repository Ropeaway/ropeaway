/* VCDIFF decoding (vcdiff.h), RFC 3284 with xdelta3's extensions. GPL-3.0, see ../NOTICE. */
#include "vcdiff.h"
#include <stdlib.h>
#include <string.h>

enum { VCD_DECOMPRESS = 1, VCD_CODETABLE = 2, VCD_APPHEADER = 4 };
enum { VCD_SOURCE = 1, VCD_TARGET = 2, VCD_ADLER32 = 4 };
enum { NOOP, ADD, RUN, COPY };
enum { NEAR = 4, SAME = 3 };

bool vcdiff_looks_like(const uint8_t *head, size_t len) {
  return len >= 4 && head[0] == 0xD6 && head[1] == 0xC3 && head[2] == 0xC4;
}

uint32_t vcdiff_adler32(uint32_t a, const uint8_t *data, size_t len) {
  uint32_t s1 = a & 0xFFFF, s2 = a >> 16;
  while (len) {
    size_t n = len < 5552 ? len : 5552; // the most bytes before the sums can overflow
    len -= n;
    while (n--) {
      s1 += *data++;
      s2 += s1;
    }
    s1 %= 65521;
    s2 %= 65521;
  }
  return s2 << 16 | s1;
}

/* RFC 3284's integers: 7 bits a byte, most significant first, the top bit set on all but the last. */
static bool read_int(const uint8_t *b, size_t end, size_t *at, uint64_t *v) {
  uint64_t x = 0;
  for (int i = 0; i < 10; i++) {
    if (*at >= end)
      return false;
    uint8_t c = b[(*at)++];
    if (x >> 57)
      return false;
    x = x << 7 | (c & 0x7F);
    if (!(c & 0x80)) {
      *v = x;
      return true;
    }
  }
  return false;
}

/* The default code table (RFC 3284 section 5.6): each code is one or two instructions (type, size, mode). */
struct code {
  uint8_t type[2], size[2], mode[2];
};
static struct code table[256];
static void build_table(void) {
  if (table[1].type[0])
    return;
  int i = 0;
  table[i++] = (struct code){{RUN, NOOP}, {0, 0}, {0, 0}};
  for (int s = 0; s <= 17; s++)
    table[i++] = (struct code){{ADD, NOOP}, {(uint8_t)s, 0}, {0, 0}};
  for (int m = 0; m < 9; m++) {
    table[i++] = (struct code){{COPY, NOOP}, {0, 0}, {(uint8_t)m, 0}};
    for (int s = 4; s <= 18; s++)
      table[i++] = (struct code){{COPY, NOOP}, {(uint8_t)s, 0}, {(uint8_t)m, 0}};
  }
  for (int m = 0; m < 6; m++)
    for (int a = 1; a <= 4; a++)
      for (int s = 4; s <= 6; s++)
        table[i++] = (struct code){{ADD, COPY}, {(uint8_t)a, (uint8_t)s}, {0, (uint8_t)m}};
  for (int m = 6; m < 9; m++)
    for (int a = 1; a <= 4; a++)
      table[i++] = (struct code){{ADD, COPY}, {(uint8_t)a, 4}, {0, (uint8_t)m}};
  for (int m = 0; m < 9; m++)
    table[i++] = (struct code){{COPY, ADD}, {4, 1}, {(uint8_t)m, 0}};
}

/* A window's data, instructions or addresses. */
struct section {
  const uint8_t *p;
  size_t len;
};
enum { DATA, INST, ADDR };

/* One window's header, read from AT (left after it). */
struct window {
  uint8_t indicator;
  uint8_t packed; // the sections a secondary compressor packed (bit 0 data, 1 instructions, 2 addresses)
  uint64_t segLen, segPos, targetLen;
  uint32_t adler;
  struct section sec[3]; // as the patch has them: a packed one starts with its unpacked size
};
static enum bps_result read_window(const uint8_t *b, size_t size, size_t *at, uint8_t secondary, struct window *w) {
  memset(w, 0, sizeof *w);
  if (*at >= size)
    return BPS_DAMAGED;
  w->indicator = b[(*at)++];
  if (w->indicator & ~(VCD_SOURCE | VCD_TARGET | VCD_ADLER32) ||
      (w->indicator & (VCD_SOURCE | VCD_TARGET)) == (VCD_SOURCE | VCD_TARGET))
    return BPS_DAMAGED;
  if (w->indicator & (VCD_SOURCE | VCD_TARGET)) {
    if (!read_int(b, size, at, &w->segLen) || !read_int(b, size, at, &w->segPos))
      return BPS_DAMAGED;
    if (w->segLen > VCDIFF_MAX_TARGET || w->segPos > VCDIFF_MAX_TARGET)
      return BPS_TOO_BIG;
  }
  uint64_t deltaLen, dataLen, instLen, addrLen;
  if (!read_int(b, size, at, &deltaLen) || deltaLen > size - *at)
    return BPS_DAMAGED;
  size_t deltaEnd = *at + (size_t)deltaLen;
  if (!read_int(b, deltaEnd, at, &w->targetLen) || *at >= deltaEnd)
    return BPS_DAMAGED;
  if (w->targetLen > VCDIFF_MAX_TARGET)
    return BPS_TOO_BIG;
  w->packed = b[(*at)++]; // the delta indicator
  if (w->packed & ~7 || (w->packed && !secondary))
    return BPS_DAMAGED;
  if (!read_int(b, deltaEnd, at, &dataLen) || !read_int(b, deltaEnd, at, &instLen) ||
      !read_int(b, deltaEnd, at, &addrLen))
    return BPS_DAMAGED;
  if (w->indicator & VCD_ADLER32) {
    if (deltaEnd - *at < 4)
      return BPS_DAMAGED;
    w->adler = (uint32_t)b[*at] << 24 | (uint32_t)b[*at + 1] << 16 | (uint32_t)b[*at + 2] << 8 | b[*at + 3];
    *at += 4;
  }
  if (dataLen > deltaEnd - *at || instLen > deltaEnd - *at - dataLen ||
      addrLen != deltaEnd - *at - dataLen - instLen)
    return BPS_DAMAGED;
  w->sec[DATA] = (struct section){b + *at, (size_t)dataLen};
  w->sec[INST] = (struct section){b + *at + dataLen, (size_t)instLen};
  w->sec[ADDR] = (struct section){b + *at + dataLen + instLen, (size_t)addrLen};
  *at = deltaEnd;
  return BPS_OK;
}

/* A packed section's unpacked size, and where its packed bytes start. In a sound patch each instruction makes at least
 * one byte and takes at most a code, a size and an address (10 bytes each at most), so no section unpacks to more
 * than 16 times its window. */
static bool unpacked_size(const struct window *w, int k, size_t *from, uint64_t *n) {
  *from = 0;
  return read_int(w->sec[k].p, w->sec[k].len, from, n) && *n && *n <= 16 * w->targetLen + 64 && *n <= VCDIFF_MAX_TARGET;
}

/* xdelta3's application header: "target/target compression/source/source compression". */
static void app_names(struct vcdiff *v, const uint8_t *h, size_t len) {
  char *fields[4] = {v->targetName, NULL, v->sourceName, NULL};
  int f = 0;
  size_t n = 0;
  for (size_t i = 0; i < len && f < 4; i++) {
    if (h[i] == '/') {
      f++, n = 0;
      continue;
    }
    if (fields[f] && n + 1 < sizeof v->targetName && h[i] >= 0x20) {
      fields[f][n++] = (char)h[i];
      fields[f][n] = 0;
    }
  }
}

enum bps_result vcdiff_parse(struct vcdiff *v, const uint8_t *bytes, size_t size) {
  memset(v, 0, sizeof *v);
  if (!vcdiff_looks_like(bytes, size))
    return BPS_NOT_BPS;
  if (bytes[3] != 0 && bytes[3] != 'S') // 'S' is open-vcdiff's SDCH flavour, the same format here
    return BPS_DAMAGED;
  if (size < 5)
    return BPS_DAMAGED;
  uint8_t hdr = bytes[4];
  size_t at = 5;
  if (hdr & ~(VCD_DECOMPRESS | VCD_CODETABLE | VCD_APPHEADER))
    return BPS_DAMAGED;
  if (hdr & VCD_CODETABLE)
    return BPS_COMPRESSED;
  if (hdr & VCD_DECOMPRESS) {
    if (at >= size)
      return BPS_DAMAGED;
    v->secondary = bytes[at++];
    if (v->secondary != VCDIFF_LZMA && v->secondary != VCDIFF_DJW)
      return BPS_COMPRESSED; // FGK (16), or one xdelta3 doesn't have
  }
  if (hdr & VCD_APPHEADER) {
    uint64_t len;
    if (!read_int(bytes, size, &at, &len) || len > size - at)
      return BPS_DAMAGED;
    app_names(v, bytes + at, (size_t)len);
    at += (size_t)len;
  }
  v->bytes = bytes;
  v->size = size;
  v->firstWindow = at;
  v->checksums = true;
  while (at < size) {
    struct window w;
    enum bps_result r = read_window(bytes, size, &at, v->secondary, &w);
    if (r != BPS_OK)
      return r;
    for (int k = 0; k < 3; k++) {
      size_t from;
      uint64_t n;
      if (!(w.packed & 1 << k))
        continue;
      if (!unpacked_size(&w, k, &from, &n))
        return BPS_DAMAGED;
      v->unpacked[k] += n;
    }
    if (w.indicator & VCD_SOURCE && w.segPos + w.segLen > v->sourceReach)
      v->sourceReach = w.segPos + w.segLen;
    if (w.indicator & VCD_TARGET && w.segPos + w.segLen > v->targetSize)
      return BPS_DAMAGED; // a segment of the result that isn't written yet
    if (!(w.indicator & VCD_ADLER32))
      v->checksums = false;
    v->targetSize += w.targetLen;
    v->windows++;
    if (v->targetSize > VCDIFF_MAX_TARGET)
      return BPS_TOO_BIG;
  }
  if (!v->windows)
    return BPS_DAMAGED;
  return BPS_OK;
}

/* RFC 3284 section 5.3's address caches. */
struct cache {
  uint64_t near[NEAR], same[SAME * 256];
  int next;
};
static bool read_addr(struct cache *c, const uint8_t *b, size_t end, size_t *at, uint64_t here, int mode,
                      uint64_t *addr) {
  uint64_t a, x;
  if (mode == 0) {
    if (!read_int(b, end, at, &a))
      return false;
  } else if (mode == 1) {
    if (!read_int(b, end, at, &x) || x > here)
      return false;
    a = here - x;
  } else if (mode < 2 + NEAR) {
    if (!read_int(b, end, at, &x))
      return false;
    a = c->near[mode - 2] + x;
  } else {
    if (*at >= end)
      return false;
    a = c->same[(mode - 2 - NEAR) * 256 + b[(*at)++]];
  }
  c->near[c->next] = a;
  c->next = (c->next + 1) % NEAR;
  c->same[a % (SAME * 256)] = a;
  *addr = a;
  return true;
}

/* One window's instructions (its sections unpacked) run into TARGET (W's target length), copying from SEG (its source
 * segment). */
static enum bps_result run_window(const struct window *w, const uint8_t *seg, uint8_t *target) {
  struct cache c;
  memset(&c, 0, sizeof c);
  const struct section *d = &w->sec[DATA], *in = &w->sec[INST], *a = &w->sec[ADDR];
  size_t data = 0, inst = 0, addr = 0;
  uint64_t t = 0, segLen = w->segLen, len = w->targetLen;
  while (inst < in->len) {
    const struct code *k = &table[in->p[inst++]];
    for (int h = 0; h < 2; h++) {
      int type = k->type[h];
      if (type == NOOP)
        continue;
      uint64_t size = k->size[h];
      if (!size && !read_int(in->p, in->len, &inst, &size))
        return BPS_DAMAGED;
      if (size > len - t)
        return BPS_DAMAGED;
      if (type == ADD) {
        if (size > d->len - data)
          return BPS_DAMAGED;
        memcpy(target + t, d->p + data, (size_t)size);
        data += (size_t)size;
      } else if (type == RUN) {
        if (data >= d->len)
          return BPS_DAMAGED;
        memset(target + t, d->p[data++], (size_t)size);
      } else {
        uint64_t from;
        if (!read_addr(&c, a->p, a->len, &addr, segLen + t, k->mode[h], &from) || from >= segLen + t)
          return BPS_DAMAGED;
        // Byte by byte: a copy from the result may overlap what it writes (a repeating run).
        for (uint64_t i = 0; i < size; i++, from++)
          target[t + i] = from < segLen ? seg[from] : target[from - segLen];
      }
      t += size;
    }
  }
  return t == len ? BPS_OK : BPS_DAMAGED;
}

enum bps_result vcdiff_apply(const struct vcdiff *v, const struct vcdiff_io *io) {
  build_table();
  size_t at = v->firstWindow;
  uint64_t done = 0;
  uint8_t *seg = NULL, *target = NULL, *unpacked[3] = {NULL, NULL, NULL};
  size_t segCap = 0, targetCap = 0, unpackedCap[3] = {0, 0, 0};
  struct vcdiff_unpacker *unpacker[3] = {NULL, NULL, NULL};
  enum bps_result r = BPS_OK;
  for (int k = 0; k < 3; k++)
    if (v->unpacked[k] && !(unpacker[k] = vcdiff_unpacker_new(v->secondary, v->unpacked[k])))
      r = BPS_NO_MEMORY;
  while (r == BPS_OK && at < v->size) {
    struct window w;
    if ((r = read_window(v->bytes, v->size, &at, v->secondary, &w)) != BPS_OK)
      break;
    // Packed sections unpacked, in order: an LZMA stream runs on from the window before.
    for (int k = 0; k < 3; k++) {
      size_t from;
      uint64_t n;
      if (!(w.packed & 1 << k))
        continue;
      if (!unpacked_size(&w, k, &from, &n) || !unpacker[k]) {
        r = BPS_DAMAGED;
        break;
      }
      if (n > unpackedCap[k]) {
        free(unpacked[k]);
        unpackedCap[k] = (size_t)n;
        if (!(unpacked[k] = malloc(unpackedCap[k]))) {
          unpackedCap[k] = 0;
          r = BPS_NO_MEMORY;
          break;
        }
      }
      if ((r = vcdiff_unpack(unpacker[k], w.sec[k].p + from, w.sec[k].len - from, unpacked[k], (size_t)n)) != BPS_OK)
        break;
      w.sec[k] = (struct section){unpacked[k], (size_t)n};
    }
    if (r != BPS_OK)
      break;
    if (w.segLen > segCap) {
      free(seg);
      segCap = (size_t)w.segLen;
      if (!(seg = malloc(segCap))) {
        r = BPS_NO_MEMORY;
        break;
      }
    }
    if (w.targetLen > targetCap || !target) {
      free(target);
      targetCap = w.targetLen ? (size_t)w.targetLen : 1;
      if (!(target = malloc(targetCap))) {
        r = BPS_NO_MEMORY;
        break;
      }
    }
    if (w.indicator & VCD_SOURCE && !io->read_source(io->ctx, w.segPos, seg, (size_t)w.segLen)) {
      r = BPS_WRONG_SOURCE;
      break;
    }
    if (w.indicator & VCD_TARGET && !io->read_target(io->ctx, w.segPos, seg, (size_t)w.segLen)) {
      r = BPS_DAMAGED;
      break;
    }
    if ((r = run_window(&w, seg, target)) != BPS_OK)
      break;
    if (w.indicator & VCD_ADLER32 && vcdiff_adler32(1, target, (size_t)w.targetLen) != w.adler) {
      r = BPS_CHECK_FAILED;
      break;
    }
    if (w.targetLen && !io->write(io->ctx, target, (size_t)w.targetLen)) {
      r = BPS_BAD_RESULT;
      break;
    }
    done += w.targetLen;
    if (io->progress && !io->progress(io->ctx, done, v->targetSize))
      r = BPS_CANCELLED;
  }
  free(seg);
  free(target);
  for (int k = 0; k < 3; k++) {
    free(unpacked[k]);
    vcdiff_unpacker_free(unpacker[k]);
  }
  return r;
}

struct mem_io {
  const uint8_t *source;
  size_t sourceLen;
  uint8_t *out;
  size_t outLen;
};
static bool mem_source(void *ctx, uint64_t at, uint8_t *buf, size_t len) {
  struct mem_io *m = ctx;
  if (at > m->sourceLen || len > m->sourceLen - at)
    return false;
  memcpy(buf, m->source + at, len);
  return true;
}
static bool mem_target(void *ctx, uint64_t at, uint8_t *buf, size_t len) {
  struct mem_io *m = ctx;
  if (at > m->outLen || len > m->outLen - at)
    return false;
  memcpy(buf, m->out + at, len);
  return true;
}
static bool mem_write(void *ctx, const uint8_t *buf, size_t len) {
  struct mem_io *m = ctx;
  memcpy(m->out + m->outLen, buf, len);
  m->outLen += len;
  return true;
}

enum bps_result vcdiff_apply_mem(const struct vcdiff *v, const uint8_t *source, size_t sourceLen, uint8_t **out,
                                 size_t *outLen) {
  *out = NULL, *outLen = 0;
  struct mem_io m = {source, sourceLen, malloc(v->targetSize ? (size_t)v->targetSize : 1), 0};
  if (!m.out)
    return BPS_NO_MEMORY;
  struct vcdiff_io io = {&m, mem_source, mem_target, mem_write, NULL};
  enum bps_result r = vcdiff_apply(v, &io);
  if (r != BPS_OK) {
    free(m.out);
    return r;
  }
  *out = m.out, *outLen = m.outLen;
  return BPS_OK;
}
