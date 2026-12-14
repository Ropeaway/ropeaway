/* xdelta3's secondary compression (vcdiff_secondary.h): LZMA through the LZMA SDK, DJW after xdelta3-djw.h.
 * The Android app's VcdiffSecondary.kt is the same. GPL-3.0, see ../NOTICE. */
#include "vcdiff_secondary.h"
#include "Lzma2Dec.h"
#include <stdlib.h>
#include <string.h>

struct vcdiff_unpacker {
  int id;
  uint64_t total;
  bool started; // LZMA: the .xz stream's header and block header read (they open the first section)
  CLzma2Dec lzma;
};

static void *sz_alloc(ISzAllocPtr p, size_t size) {
  (void)p;
  return malloc(size);
}
static void sz_free(ISzAllocPtr p, void *address) {
  (void)p;
  free(address);
}
static const ISzAlloc alloc = {sz_alloc, sz_free};

struct vcdiff_unpacker *vcdiff_unpacker_new(int id, uint64_t total) {
  struct vcdiff_unpacker *u = calloc(1, sizeof *u);
  if (!u)
    return NULL;
  u->id = id;
  u->total = total;
  Lzma2Dec_Construct(&u->lzma);
  return u;
}

void vcdiff_unpacker_free(struct vcdiff_unpacker *u) {
  if (!u)
    return;
  Lzma2Dec_Free(&u->lzma, &alloc);
  free(u);
}

/* ---- LZMA: an .xz stream (the xz file format 1.0.4) holding one block of LZMA2. ---- */

static uint32_t le32(const uint8_t *b) {
  return (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24;
}

/* xz's integers: 7 bits a byte, least significant first, the top bit set on all but the last. */
static bool xz_int(const uint8_t *b, size_t end, size_t *at, uint64_t *v) {
  uint64_t x = 0;
  for (int i = 0; i < 9; i++) {
    if (*at >= end)
      return false;
    uint8_t c = b[(*at)++];
    x |= (uint64_t)(c & 0x7F) << (7 * i);
    if (!(c & 0x80)) {
      *v = x;
      return i == 0 || c; // no padding zero bytes
    }
  }
  return false;
}

/* LZMA2's dictionary size for a property byte below 40. */
static uint64_t dict_size(int prop) {
  return (uint64_t)(2 | (prop & 1)) << (prop / 2 + 11);
}

/* The stream header and the block header at IN (AT left after them), and the decoder made ready. */
static enum bps_result xz_start(struct vcdiff_unpacker *u, const uint8_t *in, size_t len, size_t *at) {
  static const uint8_t magic[6] = {0xFD, '7', 'z', 'X', 'Z', 0};
  // Stream header: the magic, two flag bytes (the check's type, never reached here: the block never ends), a CRC32.
  if (len < 13 || memcmp(in, magic, sizeof magic) || in[6] || in[7] > 0x0F || bps_crc32(0, in + 6, 2) != le32(in + 8))
    return BPS_DAMAGED;
  const uint8_t *h = in + 12;
  size_t hlen = ((size_t)h[0] + 1) * 4;
  if (!h[0] || hlen > len - 12 || bps_crc32(0, h, hlen - 4) != le32(h + hlen - 4)) // 0 would be the index: no block
    return BPS_DAMAGED;
  size_t end = hlen - 4, p = 2;
  uint8_t flags = h[1];
  uint64_t x, id, propLen;
  if (flags & 0x3C)
    return BPS_DAMAGED;
  if (flags & 3)
    return BPS_COMPRESSED; // more than one filter
  if ((flags & 0x40 && !xz_int(h, end, &p, &x)) || (flags & 0x80 && !xz_int(h, end, &p, &x)) ||
      !xz_int(h, end, &p, &id) || !xz_int(h, end, &p, &propLen))
    return BPS_DAMAGED;
  if (id != 0x21 || propLen != 1)
    return BPS_COMPRESSED; // not LZMA2
  if (p >= end || h[p] > 40)
    return BPS_DAMAGED;
  int prop = h[p++];
  for (; p < end; p++)
    if (h[p])
      return BPS_DAMAGED;
  // The dictionary never needs more room than all the stream unpacks (xdelta3 -9 asks for 64 MB, three times over).
  int need = 0;
  while (need < 40 && dict_size(need) < u->total)
    need++;
  if (need < prop)
    prop = need;
  if (Lzma2Dec_Allocate(&u->lzma, (Byte)prop, &alloc) != SZ_OK)
    return BPS_NO_MEMORY;
  Lzma2Dec_Init(&u->lzma);
  *at = 12 + hlen;
  return BPS_OK;
}

static enum bps_result lzma_unpack(struct vcdiff_unpacker *u, const uint8_t *in, size_t inLen, uint8_t *out,
                                   size_t outLen) {
  size_t at = 0;
  if (!u->started) {
    enum bps_result r = xz_start(u, in, inLen, &at);
    if (r != BPS_OK)
      return r;
    u->started = true;
  }
  SizeT o = outLen, i = inLen - at;
  ELzmaStatus status;
  if (Lzma2Dec_DecodeToBuf(&u->lzma, out, &o, in + at, &i, LZMA_FINISH_ANY, &status) != SZ_OK || o != outLen ||
      i != inLen - at)
    return BPS_DAMAGED;
  return BPS_OK;
}

/* ---- DJW: Huffman codes over byte values, one table for each group of sectors, the code lengths themselves
 * move-to-front and run-length (1/2) coded. ---- */

enum { DJW_MAX_CODELEN = 20, DJW_TOTAL_CODES = DJW_MAX_CODELEN + 2, DJW_MAX_GROUPS = 8, DJW_MAX_CLCLEN = 15,
       DJW_MAX_GBCLEN = 7, RUN_1 = 1 };

/* Bits, least significant first in each byte; a value's bits most significant first. */
struct bits {
  const uint8_t *in, *end;
  unsigned cur, mask;
};
static bool next_bit(struct bits *b, unsigned *bit) {
  if (b->mask == 0x100) {
    if (b->in == b->end)
      return false;
    b->cur = *b->in++;
    b->mask = 1;
  }
  *bit = (b->cur & b->mask) != 0;
  b->mask <<= 1;
  return true;
}
static bool get_bits(struct bits *b, int n, unsigned *v) {
  unsigned x = 0, bit;
  for (int i = 0; i < n; i++) {
    if (!next_bit(b, &bit))
      return false;
    x = x << 1 | bit;
  }
  *v = x;
  return true;
}

/* A canonical prefix code's decoder (zlib's inftrees, after Hirschberg and LeLewer). */
struct huff {
  uint8_t inorder[256]; // the symbols, by code
  int64_t base[DJW_TOTAL_CODES], limit[DJW_TOTAL_CODES];
  int min, max, count;
};
static void build(struct huff *h, const uint8_t *clen, int asize, int absMax) {
  int nr[DJW_TOTAL_CODES] = {0};
  int64_t next[DJW_TOTAL_CODES];
  for (int i = 0; i < asize; i++)
    nr[clen[i]]++;
  h->count = asize - nr[0];
  h->min = absMax + 1, h->max = 0;
  if (!h->count)
    return; // nothing decodes
  for (h->min = 1; !nr[h->min]; h->min++)
    ;
  for (h->max = absMax; !nr[h->max]; h->max--)
    ;
  next[h->min] = 0;
  h->base[h->min] = 0;
  h->limit[h->min] = nr[h->min] - 1;
  for (int i = h->min + 1; i <= h->max; i++) {
    int64_t last = (h->limit[i - 1] + 1) << 1;
    next[i] = next[i - 1] + nr[i - 1];
    h->limit[i] = last + nr[i] - 1;
    h->base[i] = last - next[i];
  }
  for (int i = 0; i < asize; i++)
    if (clen[i])
      h->inorder[next[clen[i]]++] = (uint8_t)i;
}
static bool symbol(struct bits *b, const struct huff *h, unsigned *sym) {
  int64_t code = 0;
  unsigned bit;
  for (int n = 1; n <= h->max; n++) {
    if (!next_bit(b, &bit))
      return false;
    code = code << 1 | bit;
    if (n >= h->min && code <= h->limit[n]) {
      if (code < h->base[n] || code - h->base[n] >= h->count)
        return false;
      *sym = h->inorder[code - h->base[n]];
      return true;
    }
  }
  return false;
}

/* ELTS values through the move-to-front list MTF, runs of its first as RUN_0 / RUN_1 digits. With SKIP, a value
 * whose one SKIP before is 0 is 0 and takes no code (a later group's code lengths: the same symbols are unused). */
static bool decode_1_2(struct bits *b, const struct huff *h, uint8_t *mtf, size_t elts, size_t skip, uint8_t *values) {
  size_t n = 0;
  uint64_t rep = 0;
  unsigned next = 0, s = 0, sym;
  while (n < elts) {
    if (skip && n >= skip && !values[n - skip]) {
      values[n++] = 0;
    } else if (rep) {
      values[n++] = mtf[0];
      rep--;
    } else if (next) {
      uint8_t v = mtf[next];
      memmove(mtf + 1, mtf, next);
      mtf[0] = v;
      values[n++] = v;
      next = 0;
    } else {
      if (!symbol(b, h, &sym))
        return false;
      if (sym <= RUN_1) {
        rep = (uint64_t)(sym + 1) << s++;
        if (rep > elts - n)
          return false;
      } else {
        next = sym - 1;
        s = 0;
      }
    }
  }
  return !rep;
}

static enum bps_result djw_unpack(const uint8_t *in, size_t inLen, uint8_t *out, size_t outLen) {
  struct bits b = {in, in + inLen, 0, 0x100};
  unsigned groups, v;
  if (!outLen || !get_bits(&b, 3, &groups))
    return BPS_DAMAGED;
  groups++;
  size_t sectorSize = outLen;
  if (groups > 1) {
    if (!get_bits(&b, 5, &v))
      return BPS_DAMAGED;
    sectorSize = (v + 1) * 5;
  }
  size_t sectors = 1 + (outLen - 1) / sectorSize;

  // The code lengths' own code: how many past the first 7, then 4 bits each.
  uint8_t clclen[DJW_TOTAL_CODES] = {0};
  unsigned count;
  if (!get_bits(&b, 4, &count))
    return BPS_DAMAGED;
  count += 7;
  for (unsigned i = 0; i < count; i++) {
    if (!get_bits(&b, 4, &v))
      return BPS_DAMAGED;
    clclen[i] = (uint8_t)v;
  }
  struct huff *h = malloc(sizeof(struct huff) * (DJW_MAX_GROUPS + 2));
  uint8_t *clen = malloc(DJW_MAX_GROUPS * 256), *selected = malloc(sectors);
  enum bps_result r = BPS_DAMAGED;
  if (!h || !clen || !selected) {
    r = BPS_NO_MEMORY;
    goto done;
  }
  struct huff *cl = &h[DJW_MAX_GROUPS], *sel = &h[DJW_MAX_GROUPS + 1];
  build(cl, clclen, DJW_TOTAL_CODES, DJW_MAX_CLCLEN);
  // Each group's code lengths, in xdelta3's move-to-front order (the commonest lengths first).
  uint8_t clmtf[DJW_TOTAL_CODES] = {0, 4, 5, 6, 7, 8, 9, 10, 3, 11, 2, 12, 13, 1, 14, 15, 16, 17, 18, 19, 20, 0};
  if (!decode_1_2(&b, cl, clmtf, 256 * groups, 256, clen))
    goto done;
  for (unsigned g = 0; g < groups; g++)
    build(&h[g], clen + 256 * g, 256, DJW_MAX_CODELEN);
  // Which group codes each sector.
  memset(selected, 0, sectors);
  if (groups > 1) {
    uint8_t selclen[DJW_MAX_GROUPS + 1], selmtf[DJW_MAX_GROUPS + 2] = {0};
    for (unsigned g = 0; g <= groups; g++) {
      if (!get_bits(&b, 3, &v))
        goto done;
      selclen[g] = (uint8_t)v;
      selmtf[g] = (uint8_t)g;
    }
    build(sel, selclen, (int)groups + 1, DJW_MAX_GBCLEN);
    if (!decode_1_2(&b, sel, selmtf, sectors, 0, selected))
      goto done;
  }
  size_t o = 0;
  for (size_t c = 0; c < sectors; c++) {
    if (selected[c] >= groups)
      goto done;
    for (size_t n = outLen - o < sectorSize ? outLen - o : sectorSize; n; n--) {
      unsigned sym;
      if (!symbol(&b, &h[selected[c]], &sym))
        goto done;
      out[o++] = (uint8_t)sym;
    }
  }
  r = b.in == b.end ? BPS_OK : BPS_DAMAGED; // every byte used, as xdelta3 checks
done:
  free(h);
  free(clen);
  free(selected);
  return r;
}

enum bps_result vcdiff_unpack(struct vcdiff_unpacker *u, const uint8_t *in, size_t inLen, uint8_t *out,
                              size_t outLen) {
  return u->id == VCDIFF_LZMA ? lzma_unpack(u, in, inLen, out, outLen) : djw_unpack(in, inLen, out, outLen);
}
