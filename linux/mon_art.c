/* GPL-3.0. FOLLOWER's Pokémon art: the Android app's MonArt.kt readers in C. See mon_art.h. */
#include "mon_art.h"

#include "pd_romart.h"
#include "pd_smol.h"
#include "pocket_os.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const TAGS[MON_ART_SOURCES] = {"HNS", "ROWE", "RY", "SGL"};

const char *mon_art_tag(enum mon_art_source s) { return s < MON_ART_SOURCES ? TAGS[s] : ""; }

struct rom {
  const uint8_t *b;
  size_t n;
};

static bool ok(const struct rom *r, long o, long len) { return o >= 0 && (size_t)(o + len) <= r->n; }
static int u16(const struct rom *r, long o) { return ok(r, o, 2) ? r->b[o] | r->b[o + 1] << 8 : -1; }
static uint32_t u32(const struct rom *r, long o) {
  return ok(r, o, 4) ? (uint32_t)r->b[o] | (uint32_t)r->b[o + 1] << 8 | (uint32_t)r->b[o + 2] << 16 |
                           (uint32_t)r->b[o + 3] << 24
                     : 0;
}
/* A ROM pointer as an offset, or -1. */
static long ptr(const struct rom *r, long o) {
  if (o < 0)
    return -1;
  uint32_t v = u32(r, o);
  long off = (long)v - 0x08000000L;
  return off >= 0 && (size_t)off < r->n ? off : -1;
}
/* LZ77 of exactly SIZE bytes into OUT (SIZE < 0: whatever its header says, up to CAP). The decoded size, or 0. */
static size_t lz(const struct rom *r, long at, long size, uint8_t *out, size_t cap) {
  if (at < 0 || !ok(r, at, 4) || r->b[at] != 0x10)
    return 0;
  size_t n = r->b[at + 1] | (size_t)r->b[at + 2] << 8 | (size_t)r->b[at + 3] << 16;
  if (size >= 0 ? n != (size_t)size : (n == 0 || n > 0x10000))
    return 0;
  if (n > cap)
    return 0;
  return pd_lz77(r->b + at, r->n - (size_t)at, out, n);
}
/* Smol (or LZ77 in a smol slot) of at least SIZE bytes, the first SIZE kept. */
static bool smol(const struct rom *r, long at, size_t size, uint8_t *out) {
  if (at < 0)
    return false;
  size_t avail = r->n - (size_t)at;
  if (avail > 0x10000)
    avail = 0x10000;
  static uint8_t buf[0x10000];
  size_t got = r->b[at] == 0x10 ? lz(r, at, -1, buf, sizeof buf) : pd_smol(r->b + at, avail, buf, sizeof buf);
  if (got < size)
    return false;
  memcpy(out, buf, size);
  return true;
}
/* A 32-byte palette: LZ77 when its header says 32 bytes (a raw one can start with 0x10 too), else raw. */
static bool pal(const struct rom *r, long at, uint8_t *out) {
  if (at < 0 || !ok(r, at, 32))
    return false;
  const uint8_t *p = r->b + at;
  if (p[0] == 0x10 && p[1] == 0x20 && p[2] == 0 && p[3] == 0)
    return lz(r, at, 32, out, 32) == 32;
  memcpy(out, p, 32);
  return true;
}
/* A front / back picture: its first 64x64 frame. */
static bool pic(const struct rom *r, long at, uint8_t *out) {
  static uint8_t buf[0x10000];
  size_t got = lz(r, at, -1, buf, sizeof buf);
  if (got < MON_ART_PIC)
    return false;
  memcpy(out, buf, MON_ART_PIC);
  return true;
}

/* One species' pieces: frames (six of 32x32 or 64x64), the overworld palette. Pictures are read only to check the
 * record is whole, as the app does; the FOLLOWER needs the frames and palette. */
struct raw {
  uint8_t frames[6 * 2048];
  int width;
  uint8_t owPal[32], front[MON_ART_PIC], back[MON_ART_PIC], pal[32];
};

static bool sized(int w, int h) { return w == h && (w == 32 || w == 64); }

/* Heart and Soul v2.0.6: gSpeciesInfo at 0x7E6544 (stride 0x10C, national ids); overworldData at +0xB0 (images +0x1C:
 * one smol entry of every frame), overworldPalette +0xF8 (raw), frontPic / backPic +0x58 / +0x5C (smol), palette
 * +0x60. Found by PIKACHU's overworld record checking out. */
static bool hns_ok(const struct rom *r) {
  long pika = 0x7E6544 + 25 * 0x10C + 0xB0;
  return u16(r, pika) == 0xFFFF && u16(r, pika + 6) == 512 && u16(r, pika + 8) == 32 && u16(r, pika + 10) == 32;
}
static bool hns_mon(const struct rom *r, int n, struct raw *out) {
  long rec = 0x7E6544 + (long)n * 0x10C, ow = 0xB0;
  int w = u16(r, rec + ow + 8);
  if (!sized(w, u16(r, rec + ow + 10)))
    return false;
  out->width = w;
  long img = ptr(r, rec + ow + 0x1C);
  if (img < 0 || !smol(r, ptr(r, img), (size_t)(6 * w * w / 2), out->frames))
    return false;
  long op = ptr(r, rec + 0xF8);
  if (op < 0 || !ok(r, op, 32))
    return false;
  memcpy(out->owPal, r->b + op, 32);
  return smol(r, ptr(r, rec + 0x58), MON_ART_PIC, out->front) && smol(r, ptr(r, rec + 0x5C), MON_ART_PIC, out->back) &&
         pal(r, ptr(r, rec + 0x60), out->pal);
}

/* Emerald Seaglass v3.0: gSpeciesInfo at 0x8F0780 (stride 0xD0), overworldData inline at +0xA4 whose one image is an
 * LZ77 stream of all six frames, overworld palette +0xC8 (LZ77), frontPic +0x58 / backPic +0x60 / palette +0x68. */
static bool sgl_ok(const struct rom *r) {
  long pika = 0x8F0780 + 25 * 0xD0 + 0xA4;
  if (!(u16(r, pika) == 0xFFFF && u16(r, pika + 6) == 512 && u16(r, pika + 8) == 32 && u16(r, pika + 10) == 32))
    return false;
  long img = ptr(r, pika + 0x1C);
  long sheet = img < 0 ? -1 : ptr(r, img);
  return sheet >= 0 && r->b[sheet] == 0x10 && (u32(r, sheet) >> 8) == MON_ART_FRAMES;
}
static bool sgl_mon(const struct rom *r, int n, struct raw *out) {
  long rec = 0x8F0780 + (long)n * 0xD0, ow = 0xA4;
  int w = u16(r, rec + ow + 8);
  if (u16(r, rec + ow) != 0xFFFF || !sized(w, u16(r, rec + ow + 10)))
    return false;
  out->width = w;
  long img = ptr(r, rec + ow + 0x1C);
  size_t want = (size_t)(6 * w * w / 2);
  if (img < 0 || lz(r, ptr(r, img), (long)want, out->frames, sizeof out->frames) != want)
    return false;
  return pal(r, ptr(r, rec + 0xC8), out->owPal) && pic(r, ptr(r, rec + 0x58), out->front) &&
         pic(r, ptr(r, rec + 0x60), out->back) && pal(r, ptr(r, rec + 0x68), out->pal);
}

/* R.O.W.E. v2.x: followers are records whose paletteTag is 0x1800 + species in a pointer table (found by those), each
 * with nine raw frame images (3..8 = S, S', N, N', W, W'), its palette by tag in sObjectEventSpritePalettes; battle
 * pictures from its symbol table's gMonFrontPicTable & co. */
struct rowe {
  long table, fronts, backs, pals;
  long list; // sObjectEventSpritePalettes: {data, tag} pairs from NPCs' 0x1103 to 0x11FF
};
static bool rowe_rec_ok(const struct rom *r, long t, int s) {
  long p = ptr(r, t + 4L * s);
  return p >= 0 && ok(r, p, 0x24) && u16(r, p) == 0xFFFF && u16(r, p + 2) == 0x1800 + s;
}
static bool rowe_find(const struct rom *r, struct rowe *x) {
  memset(x, 0, sizeof *x);
  x->fronts = x->backs = x->pals = -1;
  long symAt = 0xFB0670;
  for (int i = 0; i < 600; i++) {
    long name = ptr(r, symAt + i * 8L);
    if (name < 0)
      break;
    long end = name;
    while ((size_t)end < r->n && end < name + 64 && r->b[end])
      end++;
    if ((size_t)end >= r->n || r->b[end])
      break;
    long addr = (long)u32(r, symAt + i * 8L + 4) - 0x08000000L;
    const char *s = (const char *)r->b + name;
    size_t len = (size_t)(end - name);
    if (len == 17 && !memcmp(s, "gMonFrontPicTable", 17))
      x->fronts = addr;
    else if (len == 16 && !memcmp(s, "gMonBackPicTable", 16))
      x->backs = addr;
    else if (len == 16 && !memcmp(s, "gMonPaletteTable", 16))
      x->pals = addr;
  }
  if (x->fronts < 0 || x->backs < 0 || x->pals < 0)
    return false;
  static const int CHECK[] = {1, 2, 25, 151, 252, 386};
  x->table = -1;
  for (long t = 0; (size_t)(t + 4 * 1026) <= r->n; t += 4) {
    if ((u32(r, t + 4) >> 25) != 4)
      continue;
    bool all = true;
    for (int k = 0; k < 6 && all; k++)
      all = rowe_rec_ok(r, t, CHECK[k]);
    if (all) {
      x->table = t;
      break;
    }
  }
  if (x->table < 0)
    return false;
  x->list = -1;
  for (long t = 0; (size_t)(t + 16) <= r->n; t += 4)
    if (u16(r, t + 4) == 0x1103 && u16(r, t + 12) == 0x1104 && ptr(r, t) >= 0 && ptr(r, t + 8) >= 0) {
      x->list = t;
      break;
    }
  return x->list >= 0;
}
static long rowe_pal(const struct rom *r, const struct rowe *x, int tag) {
  for (long o = x->list; ok(r, o, 8) && u16(r, o + 4) != 0x11FF; o += 8) {
    long p = ptr(r, o);
    if (p < 0)
      break;
    if (u16(r, o + 4) == tag)
      return p;
  }
  return -1;
}
static bool rowe_mon(const struct rom *r, const struct rowe *x, int n, struct raw *out) {
  if (!rowe_rec_ok(r, x->table, n))
    return false;
  long rec = ptr(r, x->table + 4L * n);
  int w = u16(r, rec + 8);
  if (!sized(w, u16(r, rec + 10)))
    return false;
  out->width = w;
  int size = w * w / 2;
  long images = ptr(r, rec + 0x1C);
  if (images < 0)
    return false;
  for (int i = 0; i < 6; i++) {
    long e = images + 8L * (3 + i);
    long at = ptr(r, e);
    if (at < 0 || u16(r, e + 4) != size || !ok(r, at, size))
      return false;
    memcpy(out->frames + i * size, r->b + at, (size_t)size);
  }
  long op = rowe_pal(r, x, u16(r, rec + 2));
  if (op < 0 || !ok(r, op, 32))
    return false;
  memcpy(out->owPal, r->b + op, 32);
  return pic(r, ptr(r, x->fronts + 8L * n), out->front) && pic(r, ptr(r, x->backs + 8L * n), out->back) &&
         pal(r, ptr(r, x->pals + 8L * n), out->pal);
}

static long find_bytes(const struct rom *r, const uint8_t *needle, size_t len, long from) {
  for (long i = from; (size_t)i + len <= r->n; i++)
    if (r->b[i] == needle[0] && !memcmp(r->b + i, needle, len))
      return i;
  return -1;
}

/* Recharged Yellow (pokefirered with gcc): a flat array of 0x24-byte ObjectEventGraphicsInfo records by FireRed's
 * species ids, its base loaded by the function that picks a follower's record; six frames as one LZ77 stream, the
 * overworld palette is the battle one. FireRed's ids go to national numbers through sSpeciesToNationalPokedexNum. */
struct ry {
  long base, fronts, backs, pals;
  int speciesOf[MON_ART_LAST + 1];
};
static bool ry_rec_ok(const struct rom *r, long base, int s) {
  long o = base + (long)s * 0x24;
  return (size_t)(base + (long)(s + 1) * 0x24) <= r->n && u16(r, o) == 0xFFFF && u16(r, o + 6) == 512 &&
         u16(r, o + 8) == 32 && u16(r, o + 10) == 32;
}
static bool ry_find(const struct rom *r, struct ry *x) {
  static const uint8_t SIG[] = {0x03, 0x04, 0x09, 0x06, 0x30, 0xB5, 0x1B, 0x0C, 0x08, 0x0E, 0xC9, 0x2B};
  long at = find_bytes(r, SIG, sizeof SIG, 0);
  if (at < 0 || find_bytes(r, SIG, sizeof SIG, at + 2) >= 0)
    return false;
  long ldr = -1;
  for (long i = at; i < at + 0x30; i += 2)
    if ((u16(r, i) >> 11) == 0x9) {
      ldr = i;
      break;
    }
  if (ldr < 0)
    return false;
  x->base = ptr(r, ((ldr + 4) & ~3L) + (u16(r, ldr) & 0xFF) * 4L);
  if (x->base < 0)
    return false;
  static const int CHECK[] = {0, 1, 25, 151, 251, 277, 411};
  for (int k = 0; k < 7; k++)
    if (!ry_rec_ok(r, x->base, CHECK[k]))
      return false;
  for (long i = 252 * 0x24; i < 277 * 0x24; i++)
    if (r->b[x->base + i])
      return false;
  uint8_t firsts[251 * 2];
  for (int i = 0; i < 251; i++) {
    firsts[i * 2] = (uint8_t)(i + 1);
    firsts[i * 2 + 1] = (uint8_t)((i + 1) >> 8);
  }
  long s2n = -1;
  for (long o = find_bytes(r, firsts, sizeof firsts, 0); o >= 0; o = find_bytes(r, firsts, sizeof firsts, o + 2)) {
    bool good = true;
    for (int i = 251; i < 276 && good; i++)
      good = u16(r, o + i * 2L) == 387 + i - 251;
    // The rest (276..410) are 252..386 in some order: each once.
    bool seen[387] = {false};
    for (int i = 276; i < 411 && good; i++) {
      int v = u16(r, o + i * 2L);
      good = v >= 252 && v <= 386 && !seen[v];
      if (good)
        seen[v] = true;
    }
    if (good) {
      s2n = o;
      break;
    }
  }
  if (s2n < 0)
    return false;
  memset(x->speciesOf, 0, sizeof x->speciesOf);
  for (int sp = 1; sp <= 411; sp++) {
    int nat = u16(r, s2n + (sp - 1) * 2L);
    if (nat >= 1 && nat <= MON_ART_LAST && !x->speciesOf[nat])
      x->speciesOf[nat] = sp;
  }
  x->fronts = ptr(r, 0x128);
  x->backs = ptr(r, 0x12C);
  x->pals = ptr(r, 0x130);
  return x->fronts >= 0 && x->backs >= 0 && x->pals >= 0;
}
static bool ry_mon(const struct rom *r, const struct ry *x, int n, struct raw *out) {
  int sp = x->speciesOf[n];
  if (!sp || !ry_rec_ok(r, x->base, sp))
    return false;
  long images = ptr(r, x->base + (long)sp * 0x24 + 0x1C);
  if (images < 0 || lz(r, ptr(r, images), MON_ART_FRAMES, out->frames, sizeof out->frames) != MON_ART_FRAMES)
    return false;
  out->width = 32;
  if (!pal(r, ptr(r, x->pals + 8L * sp), out->pal))
    return false;
  memcpy(out->owPal, out->pal, 32);
  return pic(r, ptr(r, x->fronts + 8L * sp), out->front) && pic(r, ptr(r, x->backs + 8L * sp), out->back);
}

struct reader {
  int source;
  struct rowe rowe;
  struct ry ry;
};

static int reader_of(const struct rom *r, struct reader *x) {
  if (hns_ok(r))
    return x->source = MON_ART_HEART_AND_SOUL;
  if (sgl_ok(r))
    return x->source = MON_ART_SEAGLASS;
  if (ry_find(r, &x->ry))
    return x->source = MON_ART_RECHARGED_YELLOW;
  if (rowe_find(r, &x->rowe))
    return x->source = MON_ART_ROWE;
  return x->source = -1;
}

static bool read_mon(const struct rom *r, const struct reader *x, int n, struct raw *out) {
  switch (x->source) {
  case MON_ART_HEART_AND_SOUL: return hns_mon(r, n, out);
  case MON_ART_SEAGLASS: return sgl_mon(r, n, out);
  case MON_ART_RECHARGED_YELLOW: return ry_mon(r, &x->ry, n, out);
  case MON_ART_ROWE: return rowe_mon(r, &x->rowe, n, out);
  default: return false;
  }
}

/* Six 64x64 frames as 32x32 ones: tile columns 2-5 and rows 4-7, only when every other tile is empty. */
static bool crop64(const uint8_t *frames, uint8_t *out) {
  for (int f = 0; f < 6; f++)
    for (int ty = 0; ty < 8; ty++)
      for (int tx = 0; tx < 8; tx++) {
        const uint8_t *src = frames + f * 2048 + (ty * 8 + tx) * 32;
        if (tx >= 2 && tx <= 5 && ty >= 4 && ty <= 7)
          memcpy(out + f * 512 + ((ty - 4) * 4 + tx - 2) * 32, src, 32);
        else
          for (int k = 0; k < 32; k++)
            if (src[k])
              return false;
      }
  return true;
}

int mon_art_source_of(const uint8_t *rom, size_t size) {
  struct rom r = {rom, size};
  static struct reader x;
  return reader_of(&r, &x);
}

static void dir_of(char *out, size_t n, const char *root, int source) {
  snprintf(out, n, "%s/rom-art/look/mon/%s", root, TAGS[source]);
}

int mon_art_keep(const char *root, const uint8_t *rom, size_t size) {
  struct rom r = {rom, size};
  static struct reader x;
  if (reader_of(&r, &x) < 0)
    return 0;
  char dir[1024], path[1100], tmp[1110];
  snprintf(dir, sizeof dir, "%s/rom-art", root);
  pocket_mkdir(dir);
  snprintf(dir, sizeof dir, "%s/rom-art/look", root);
  pocket_mkdir(dir);
  snprintf(dir, sizeof dir, "%s/rom-art/look/mon", root);
  pocket_mkdir(dir);
  dir_of(dir, sizeof dir, root, x.source);
  if (!pocket_mkdir(dir))
    return 0;
  struct raw *raw = malloc(sizeof *raw);
  uint8_t *out = malloc(MON_ART_SIZE);
  int kept = 0;
  for (int n = 1; raw && out && n <= MON_ART_LAST; n++) {
    snprintf(path, sizeof path, "%s/%d.bin", dir, n);
    if (pocket_exists(path))
      continue;
    memset(raw, 0, sizeof *raw);
    if (!read_mon(&r, &x, n, raw))
      continue;
    if (raw->width == 32)
      memcpy(out, raw->frames, MON_ART_FRAMES);
    else if (!crop64(raw->frames, out))
      continue;
    memcpy(out + MON_ART_FRAMES, raw->owPal, 32);
    memcpy(out + MON_ART_FRAMES + 32, raw->front, MON_ART_PIC);
    memcpy(out + MON_ART_FRAMES + 32 + MON_ART_PIC, raw->back, MON_ART_PIC);
    memcpy(out + MON_ART_FRAMES + 32 + MON_ART_PIC * 2, raw->pal, 32);
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = fopen(tmp, "wb");
    if (!f)
      continue;
    bool good = fwrite(out, 1, MON_ART_SIZE, f) == MON_ART_SIZE;
    good = fclose(f) == 0 && good;
    if (good && pocket_replace(tmp, path))
      kept++;
    else
      pocket_remove(tmp);
  }
  free(raw);
  free(out);
  return kept;
}

bool mon_art_load(const char *root, int national, uint8_t *frames, uint8_t *pal) {
  if (national < 1 || national > MON_ART_LAST)
    return false;
  char dir[1024], path[1100];
  for (int s = 0; s < MON_ART_SOURCES; s++) {
    dir_of(dir, sizeof dir, root, s);
    snprintf(path, sizeof path, "%s/%d.bin", dir, national);
    FILE *f = fopen(path, "rb");
    if (!f)
      continue;
    uint8_t *d = malloc(MON_ART_SIZE + 1);
    size_t got = d ? fread(d, 1, MON_ART_SIZE + 1, f) : 0;
    fclose(f);
    if (got == MON_ART_SIZE) {
      memcpy(frames, d, MON_ART_FRAMES);
      memcpy(pal, d + MON_ART_FRAMES, 32);
      free(d);
      return true;
    }
    free(d);
  }
  return false;
}

struct avail {
  bool *have;
  int count;
};
static void avail_each(const char *name, void *user) {
  struct avail *a = user;
  char *end = NULL;
  long n = strtol(name, &end, 10);
  if (end && !strcmp(end, ".bin") && n >= 1 && n <= MON_ART_LAST && !a->have[n]) {
    a->have[n] = true;
    a->count++;
  }
}

int mon_art_available(const char *root, bool have[MON_ART_LAST + 1]) {
  memset(have, 0, sizeof(bool) * (MON_ART_LAST + 1));
  struct avail a = {have, 0};
  char dir[1024];
  for (int s = 0; s < MON_ART_SOURCES; s++) {
    dir_of(dir, sizeof dir, root, s);
    pocket_list_dir(dir, avail_each, &a);
  }
  return a.count;
}

unsigned mon_art_sources(const char *root) {
  unsigned bits = 0;
  char dir[1024];
  bool have[MON_ART_LAST + 1];
  for (int s = 0; s < MON_ART_SOURCES; s++) {
    memset(have, 0, sizeof have);
    struct avail a = {have, 0};
    dir_of(dir, sizeof dir, root, s);
    pocket_list_dir(dir, avail_each, &a);
    if (a.count)
      bits |= 1u << s;
  }
  return bits;
}
