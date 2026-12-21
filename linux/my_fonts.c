// MY LOOK's own fonts: see my_fonts.h.
#include "my_fonts.h"

#include "pocket_os.h"
#include "clean_font.h"

#include <ctype.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#define STBTT_STATIC
// A malformed CFF font is read as empty rather than stopping the app (its buffers are bounds-checked either way).
#define STBTT_assert(x) ((void)0)
#define STB_TRUETYPE_IMPLEMENTATION
#include "../third_party/stb/stb_truetype.h"
#pragma GCC diagnostic pop

#define FONT_TABLES_MAX 64 // FontFileInfo.MAX_TABLES
#define COMPOSITE_DEPTH 8  // a composite glyph's parts, at most this deep

static unsigned u16(const unsigned char *b, size_t at) { return (unsigned)b[at] << 8 | b[at + 1]; }
static uint32_t u32(const unsigned char *b, size_t at) {
  return (uint32_t)b[at] << 24 | (uint32_t)b[at + 1] << 16 | (uint32_t)b[at + 2] << 8 | b[at + 3];
}

const char *my_font_kind(const unsigned char *b, size_t n) {
  if (n < 12)
    return NULL;
  uint32_t tag = u32(b, 0);
  return tag == 0x00010000u || tag == 0x74727565u ? ".ttf" : tag == 0x4F54544Fu ? ".otf" : NULL;
}

struct table {
  size_t at, len;
  bool has;
};
struct tables {
  struct table head, cmap, hhea, hmtx, maxp, glyf, loca, cff, cff2, os2;
};

static const char *read_tables(const unsigned char *b, size_t n, struct tables *t) {
  memset(t, 0, sizeof *t);
  unsigned count = u16(b, 4);
  if (count < 4 || count > FONT_TABLES_MAX || 12 + (size_t)count * 16 > n)
    return "That font file is damaged";
  for (unsigned i = 0; i < count; i++) {
    size_t at = 12 + (size_t)i * 16;
    uint32_t off = u32(b, at + 8), len = u32(b, at + 12);
    if ((uint64_t)off + len > n)
      return "That font file is damaged";
    struct table *slot = !memcmp(b + at, "head", 4)   ? &t->head
                         : !memcmp(b + at, "cmap", 4) ? &t->cmap
                         : !memcmp(b + at, "hhea", 4) ? &t->hhea
                         : !memcmp(b + at, "hmtx", 4) ? &t->hmtx
                         : !memcmp(b + at, "maxp", 4) ? &t->maxp
                         : !memcmp(b + at, "glyf", 4) ? &t->glyf
                         : !memcmp(b + at, "loca", 4) ? &t->loca
                         : !memcmp(b + at, "CFF ", 4) ? &t->cff
                         : !memcmp(b + at, "CFF2", 4) ? &t->cff2
                         : !memcmp(b + at, "OS/2", 4) ? &t->os2
                                                      : NULL;
    if (slot)
      *slot = (struct table){off, len, true};
  }
  return NULL;
}

// A glyph's bytes in glyf (loca checked first): false when it has none.
static bool glyph_span(const unsigned char *b, const struct tables *t, bool longLoca, unsigned g, size_t *at,
                       size_t *len) {
  size_t a = longLoca ? u32(b, t->loca.at + g * 4) : (size_t)u16(b, t->loca.at + g * 2) * 2;
  size_t z = longLoca ? u32(b, t->loca.at + g * 4 + 4) : (size_t)u16(b, t->loca.at + g * 2 + 2) * 2;
  *at = t->glyf.at + a;
  *len = z - a;
  return z > a;
}

// A simple glyph's points fit its bytes: its contours' ends, instructions, flags (with their repeats) and the x and
// y coordinates they call for.
static bool simple_fits(const unsigned char *b, size_t at, size_t len, unsigned contours) {
  size_t p = 10 + (size_t)contours * 2;
  if (p + 2 > len)
    return false;
  unsigned points = contours ? u16(b, at + p - 2) + 1u : 0;
  p += 2 + u16(b, at + p);
  size_t xs = 0, ys = 0;
  for (unsigned i = 0; i < points;) {
    if (p >= len)
      return false;
    unsigned flag = b[at + p++], times = 1;
    if (flag & 8) { // REPEAT
      if (p >= len)
        return false;
      times += b[at + p++];
    }
    unsigned dx = flag & 2 ? 1 : flag & 16 ? 0 : 2, dy = flag & 4 ? 1 : flag & 32 ? 0 : 2;
    xs += (size_t)dx * times, ys += (size_t)dy * times;
    i += times;
  }
  return p + xs + ys <= len;
}

// How deep glyph G's composite parts go (1 for a simple glyph); -1 for a part out of range or a loop.
static int composite_depth(const unsigned char *b, const struct tables *t, bool longLoca, unsigned glyphs, unsigned g,
                           signed char *memo, int depth) {
  if (memo[g] == -2)
    return -1; // being walked: a loop
  if (memo[g] != 0)
    return memo[g];
  if (depth > COMPOSITE_DEPTH)
    return -1;
  size_t at, len;
  if (!glyph_span(b, t, longLoca, g, &at, &len))
    return memo[g] = 1; // no outline (a space)
  if (len < 10)
    return memo[g] = -1;
  int contours = (int16_t)u16(b, at);
  if (contours >= 0)
    return memo[g] = simple_fits(b, at, len, (unsigned)contours) ? 1 : -1;
  memo[g] = -2;
  int deepest = 0;
  size_t p = at + 10, end = at + len;
  for (;;) {
    if (p + 4 > end)
      return memo[g] = -1;
    unsigned flags = u16(b, p), part = u16(b, p + 2);
    p += 4 + (flags & 1 ? 4 : 2);                                    // ARG_1_AND_2_ARE_WORDS
    p += flags & 8 ? 2 : flags & 0x40 ? 4 : flags & 0x80 ? 8 : 0; // a scale, an x and y scale, or a 2 by 2
    if (part >= glyphs || p > end)
      return memo[g] = -1;
    int d = composite_depth(b, t, longLoca, glyphs, part, memo, depth + 1);
    if (d < 0)
      return memo[g] = -1;
    if (d > deepest)
      deepest = d;
    if (!(flags & 0x20)) // MORE_COMPONENTS
      break;
  }
  return memo[g] = (signed char)(deepest + 1);
}

// The outlines' offsets inside their table, the cmap's subtables inside it, the metrics' counts inside hmtx, and
// composite glyphs that end: what stb_truetype takes on trust.
static const char *check_outlines(const unsigned char *b, const struct tables *t) {
  unsigned glyphs = u16(b, t->maxp.at + 4);
  if (t->hhea.len < 36 || t->maxp.len < 6)
    return "That font file is damaged";
  unsigned metrics = u16(b, t->hhea.at + 34);
  if (metrics == 0 || metrics > glyphs || t->hmtx.len < (size_t)metrics * 4 + (size_t)(glyphs - metrics) * 2)
    return "That font file is damaged";
  if (t->cmap.len < 4)
    return "That font file is damaged";
  unsigned subtables = u16(b, t->cmap.at + 2);
  if (t->cmap.len < 4 + (size_t)subtables * 8)
    return "That font file is damaged";
  for (unsigned i = 0; i < subtables; i++) {
    uint32_t off = u32(b, t->cmap.at + 4 + i * 8 + 4);
    if ((uint64_t)off + 4 > t->cmap.len)
      return "That font file is damaged";
    unsigned format = u16(b, t->cmap.at + off);
    uint64_t len = format == 12 || format == 13 ? (off + 8 <= t->cmap.len ? u32(b, t->cmap.at + off + 4) : ~0u)
                                                : u16(b, t->cmap.at + off + 2);
    if (off + len > t->cmap.len)
      return "That font file is damaged";
  }
  if (!t->glyf.has)
    return NULL; // CFF: stb_truetype reads it through bounds-checked buffers
  bool longLoca = u16(b, t->head.at + 50) != 0;
  if (t->loca.len < (size_t)(glyphs + 1) * (longLoca ? 4 : 2))
    return "That font file is damaged";
  size_t last = 0;
  for (unsigned g = 0; g <= glyphs; g++) {
    size_t a = longLoca ? u32(b, t->loca.at + g * 4) : (size_t)u16(b, t->loca.at + g * 2) * 2;
    if (a < last || a > t->glyf.len)
      return "That font file is damaged";
    last = a;
  }
  signed char *memo = calloc(glyphs, 1);
  if (!memo)
    return "That font file is damaged";
  const char *why = NULL;
  for (unsigned g = 0; g < glyphs && !why; g++)
    if (composite_depth(b, t, longLoca, glyphs, g, memo, 0) < 0)
      why = "That font file is damaged";
  free(memo);
  return why;
}

const char *my_font_problem(const unsigned char *b, size_t n) {
  if (!my_font_kind(b, n))
    return "Not a font file: TTF or OTF only";
  struct tables t;
  const char *why = read_tables(b, n, &t);
  if (why)
    return why;
  if (!t.head.has || !t.cmap.has || !t.hhea.has || !t.hmtx.has || !t.maxp.has)
    return "That font file is damaged";
  if (!((t.glyf.has && t.loca.has) || t.cff.has || t.cff2.has))
    return "That font has no letters in it";
  if (t.head.len < 54 || u32(b, t.head.at + 12) != 0x5F0F3CF5u)
    return "That font file is damaged";
  unsigned em = u16(b, t.head.at + 18);
  if (em < 16 || em > 16384)
    return "That font file is damaged";
  if (t.maxp.len < 6 || u16(b, t.maxp.at + 4) == 0)
    return "That font has no letters in it";
  if (t.cff2.has && !t.cff.has && !t.glyf.has)
    return "That font's letters can't be read: try its TTF"; // CFF2 (variable OpenType): stb_truetype reads CFF only
  return check_outlines(b, &t);
}

// The glyph for CP from the cmap, read here with every offset checked (stb_truetype's own lookup trusts them):
// formats 0, 4 and 12, from a Unicode subtable. 0: none.
static unsigned cmap_glyph(const unsigned char *b, const struct tables *t, uint32_t cp) {
  size_t base = t->cmap.at, end = t->cmap.at + t->cmap.len;
  unsigned glyphs = u16(b, t->maxp.at + 4), subtables = u16(b, base + 2);
  size_t best = 0;
  int bestRank = 0;
  for (unsigned i = 0; i < subtables; i++) {
    unsigned platform = u16(b, base + 4 + i * 8), encoding = u16(b, base + 4 + i * 8 + 2);
    size_t at = base + u32(b, base + 4 + i * 8 + 4);
    unsigned format = u16(b, at);
    bool unicode = platform == 0 || (platform == 3 && (encoding == 1 || encoding == 10));
    int rank = !unicode ? (format == 0 ? 1 : 0) : format == 12 ? 4 : format == 4 ? 3 : format == 0 ? 2 : 0;
    if (rank > bestRank)
      best = at, bestRank = rank;
  }
  if (!bestRank)
    return 0;
  unsigned format = u16(b, best), g = 0;
  if (format == 0) {
    if (best + 6 + 256 <= end && cp < 256)
      g = b[best + 6 + cp];
  } else if (format == 4) {
    size_t len = u16(b, best + 2);
    unsigned seg2 = best + 8 <= end ? u16(b, best + 6) : 0, segs = seg2 / 2;
    if (!segs || best + len > end || 16 + (size_t)seg2 * 4 > len)
      return 0;
    for (unsigned i = 0; i < segs; i++) {
      unsigned last = u16(b, best + 14 + i * 2), first = u16(b, best + 16 + seg2 + i * 2);
      if (cp < first || cp > last)
        continue;
      unsigned delta = u16(b, best + 16 + seg2 * 2 + i * 2);
      size_t rangeAt = best + 16 + seg2 * 3 + i * 2;
      unsigned range = u16(b, rangeAt);
      if (!range)
        g = (cp + delta) & 0xFFFF;
      else {
        size_t at = rangeAt + range + 2 * (cp - first);
        if (at + 2 <= best + len && (g = u16(b, at)) != 0)
          g = (g + delta) & 0xFFFF;
      }
      break;
    }
  } else if (format == 12) {
    if (best + 16 > end)
      return 0;
    uint32_t len = u32(b, best + 4), groups = u32(b, best + 12);
    if (best + len > end || len < 16 || (uint64_t)groups * 12 > len - 16)
      return 0;
    for (uint32_t i = 0; i < groups; i++) {
      uint32_t first = u32(b, best + 16 + i * 12), last = u32(b, best + 20 + i * 12);
      if (cp >= first && cp <= last) {
        uint64_t v = (uint64_t)u32(b, best + 24 + i * 12) + (cp - first);
        g = v < glyphs ? (unsigned)v : 0;
        break;
      }
    }
  }
  return g < glyphs ? g : 0;
}

// The capitals' height in font units: OS/2's, else H's top, else 0.7 of the em (FontFileInfo.capHeight).
static float cap_units(const unsigned char *b, size_t n, const stbtt_fontinfo *f) {
  struct tables t;
  if (!read_tables(b, n, &t)) {
    unsigned em = u16(b, t.head.at + 18);
    if (t.os2.has && t.os2.len >= 90 && u16(b, t.os2.at) >= 2) {
      unsigned cap = u16(b, t.os2.at + 88);
      if (cap > 0 && cap <= em && cap * 10 >= em * 3)
        return (float)cap;
    }
    int x0, y0, x1, y1;
    unsigned h = cmap_glyph(b, &t, 'H');
    if (h && stbtt_GetGlyphBox(f, (int)h, &x0, &y0, &x1, &y1) && y1 > 0 && (unsigned)y1 <= em)
      return (float)y1;
    return 0.7f * (float)em;
  }
  return 0;
}

int my_font_glyphs(const unsigned char *b, size_t n, struct pd_glyph *out) {
  if (my_font_problem(b, n))
    return 0;
  stbtt_fontinfo f;
  int offset = stbtt_GetFontOffsetForIndex(b, 0);
  if (offset < 0 || !stbtt_InitFont(&f, b, offset))
    return 0;
  struct tables t;
  read_tables(b, n, &t);
  float cap = cap_units(b, n, &f);
  if (cap <= 0)
    return 0;
  float scale = MY_FONT_CAP / cap;
  int count = 0;
  unsigned char *px = malloc(64 * 64);
  if (!px)
    return 0;
  for (int i = 0; i < pd_font_glyph_count; i++) {
    uint32_t cp = pd_font_glyphs[i].codepoint;
    int g = (int)cmap_glyph(b, &t, cp);
    if (!g)
      continue; // Pixel Operator's
    int adv, lsb, x0, y0, x1, y1;
    stbtt_GetGlyphHMetrics(&f, g, &adv, &lsb);
    struct pd_glyph *o = &out[count];
    memset(o, 0, sizeof *o);
    o->codepoint = (uint16_t)cp;
    int a = (int)lroundf(adv * scale);
    o->advance = (uint8_t)(a < 1 ? 1 : a > 16 ? 16 : a);
    stbtt_GetGlyphBitmapBox(&f, g, scale, scale, &x0, &y0, &x1, &y1);
    int w = x1 - x0, h = y1 - y0;
    if (w > 0 && h > 0 && w <= 64 && h <= 64) {
      stbtt_MakeGlyphBitmap(&f, px, w, h, w, scale, scale, g);
      // Half the darkest pixel's ink (at most half ink): a thin font's strokes, grey all through, still show.
      int most = 0;
      for (int k = 0; k < w * h; k++)
        if (px[k] > most)
          most = px[k];
      int ink = most / 2 + 1 < 0x80 ? most / 2 + 1 : 0x80;
      if (ink < 0x20)
        ink = 0x20;
      for (int y = 0; y < h; y++) {
        int row = MY_FONT_BASELINE + y0 + y;
        if (row < 0 || row >= PD_FONT_HEIGHT)
          continue;
        for (int x = 0; x < w; x++) {
          int col = x0 + x;
          if (col >= 0 && col < 16 && px[y * w + x] >= ink)
            o->rows[row] |= (uint16_t)(1u << col);
        }
      }
    }
    count++;
  }
  free(px);
  return count;
}

void my_font_name(const char *file, char *out, size_t size) {
  const char *dot = strrchr(file, '.');
  size_t len = dot ? (size_t)(dot - file) : strlen(file), n = 0, letters = 0;
  while (len && (file[0] == ' ' || file[0] == '_' || file[0] == '-'))
    file++, len--;
  while (len && (file[len - 1] == ' ' || file[len - 1] == '_' || file[len - 1] == '-'))
    len--;
  for (size_t i = 0; i < len && letters < MY_FONT_NAME && n + 1 < size; i++) {
    unsigned char c = (unsigned char)file[i];
    out[n++] = c == '_' || c == '-' ? ' ' : (char)toupper(c);
    if ((c & 0xC0) != 0x80)
      letters++;
  }
  while (n && ((unsigned char)out[n - 1] & 0xC0) == 0xC0) // never a letter cut in two
    n--;
  if (size)
    out[n < size ? n : size - 1] = 0;
}

// ---- the folder ---------------------------------------------------------------------------------------------------

static struct {
  char root[1024];
  struct my_font fonts[MY_FONTS_MAX];
  int count;
  char worn[64];
  char builtin[24]; // my_fonts_wear_bytes's key while one of the program's own fonts is worn
  struct pd_glyph *glyphs;
} store;

static void fonts_dir(const char *root, char *out, size_t size) { snprintf(out, size, "%s/look/fonts", root); }

static unsigned char *read_bytes(const char *path, size_t *size) {
  long long n = pocket_file_size(path);
  if (n <= 0 || n > MY_FONT_BYTES)
    return NULL;
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  unsigned char *b = malloc((size_t)n);
  size_t got = b ? fread(b, 1, (size_t)n, f) : 0;
  fclose(f);
  if (!b || got != (size_t)n) {
    free(b);
    return NULL;
  }
  *size = got;
  return b;
}

static bool font_file(const char *name) {
  size_t n = strlen(name);
  return n > 4 && n < sizeof store.fonts[0].file && name[0] != '.' &&
         (!strcasecmp(name + n - 4, ".ttf") || !strcasecmp(name + n - 4, ".otf"));
}
static void each_font(const char *name, void *user) {
  (void)user;
  if (store.count < MY_FONTS_MAX && font_file(name)) {
    struct my_font *f = &store.fonts[store.count++];
    snprintf(f->file, sizeof f->file, "%s", name);
    my_font_name(name, f->name, sizeof f->name);
  }
}
static int by_name(const void *a, const void *b) {
  const struct my_font *x = a, *y = b;
  int c = strcmp(x->name, y->name);
  return c ? c : strcmp(x->file, y->file);
}

int my_fonts_load(const char *root) {
  snprintf(store.root, sizeof store.root, "%s", root);
  store.count = 0;
  char dir[1100];
  fonts_dir(root, dir, sizeof dir);
  if (pocket_is_dir(dir))
    pocket_list_dir(dir, each_font, NULL);
  qsort(store.fonts, (size_t)store.count, sizeof store.fonts[0], by_name);
  return store.count;
}
int my_fonts_count(void) { return store.count; }
const struct my_font *my_fonts_at(int i) { return i >= 0 && i < store.count ? &store.fonts[i] : NULL; }
const struct my_font *my_fonts_find(const char *file) {
  static const struct my_font clean = {MY_FONT_CLEAN, "CLEAN"};
  if (file && !strcmp(file, MY_FONT_CLEAN))
    return &clean;
  for (int i = 0; file && i < store.count; i++)
    if (!strcmp(store.fonts[i].file, file))
      return &store.fonts[i];
  return NULL;
}

static void reason(char *err, size_t n, const char *text) {
  if (err && n)
    snprintf(err, n, "%s", text);
}

bool my_fonts_add(const char *root, const char *path, char *file, size_t fileSize, char *err, size_t errSize) {
  if (strcmp(store.root, root))
    my_fonts_load(root);
  long long size = pocket_file_size(path);
  if (size < 0) {
    reason(err, errSize, "Couldn't read that file");
    return false;
  }
  if (size > MY_FONT_BYTES) {
    reason(err, errSize, "That font is too big (10 MB at most)");
    return false;
  }
  if (size == 0) {
    reason(err, errSize, "That file is empty");
    return false;
  }
  size_t n;
  unsigned char *b = read_bytes(path, &n);
  if (!b) {
    reason(err, errSize, "Couldn't read that file");
    return false;
  }
  const char *why = my_font_problem(b, n);
  if (why) {
    free(b);
    reason(err, errSize, why);
    return false;
  }
  // The name from the file's (letters, numbers, spaces, '-' and '_'), the kind from its bytes (CustomLook.safeBase).
  const char *slash = strrchr(path, '/'), *back = strrchr(path, '\\');
  const char *name = back && (!slash || back > slash) ? back + 1 : slash ? slash + 1 : path;
  const char *dot = strrchr(name, '.');
  size_t len = dot && dot > name ? (size_t)(dot - name) : strlen(name);
  char base[49];
  size_t k = 0;
  for (size_t i = 0; i < len && k < sizeof base - 1; i++)
    if (isalnum((unsigned char)name[i]) || name[i] == ' ' || name[i] == '-' || name[i] == '_')
      base[k++] = name[i];
  while (k && base[k - 1] == ' ')
    k--;
  base[k] = 0;
  char *start = base;
  while (*start == ' ')
    start++;
  if (!*start)
    snprintf(base, sizeof base, "font"), start = base;
  const char *kind = my_font_kind(b, n);
  bool again = false;
  for (int i = 0; i < store.count; i++) {
    const char *d = strrchr(store.fonts[i].file, '.');
    if (d && (size_t)(d - store.fonts[i].file) == strlen(start) && !strncmp(store.fonts[i].file, start, strlen(start)))
      again = true;
  }
  if (store.count >= MY_FONTS_MAX && !again) {
    free(b);
    char line[96];
    snprintf(line, sizeof line, "You have %d fonts already: remove one first", MY_FONTS_MAX);
    reason(err, errSize, line);
    return false;
  }
  char dir[1100], dest[1200], tmp[1210];
  snprintf(dir, sizeof dir, "%s/look", root);
  pocket_mkdir(root);
  pocket_mkdir(dir);
  fonts_dir(root, dir, sizeof dir);
  if (!pocket_mkdir(dir)) {
    free(b);
    reason(err, errSize, "Couldn't keep the font");
    return false;
  }
  snprintf(dest, sizeof dest, "%s/%s%s", dir, start, kind);
  snprintf(tmp, sizeof tmp, "%s.part", dest);
  FILE *o = fopen(tmp, "wb");
  bool ok = o && fwrite(b, 1, n, o) == n;
  if (o && fclose(o) != 0)
    ok = false;
  free(b);
  if (!ok || !pocket_replace(tmp, dest)) {
    pocket_remove(tmp);
    reason(err, errSize, "Couldn't keep the font");
    return false;
  }
  // The other kind kept under the same name goes: one file a name.
  char other[1200];
  snprintf(other, sizeof other, "%s/%s%s", dir, start, !strcmp(kind, ".ttf") ? ".otf" : ".ttf");
  if (pocket_exists(other))
    pocket_remove(other);
  if (file && fileSize)
    snprintf(file, fileSize, "%s%s", start, kind);
  my_fonts_load(root);
  // The font worn replaced (under either kind): read again when it's next worn.
  char now[64];
  snprintf(now, sizeof now, "%s%s", start, kind);
  if (*store.worn && (!strcmp(store.worn, now) || !strcmp(store.worn, strrchr(other, '/') + 1)))
    my_fonts_wear(root, ""), my_fonts_wear(root, now);
  return true;
}

bool my_fonts_remove(const char *root, const char *file) {
  if (!file || !font_file(file) || strchr(file, '/') || strchr(file, '\\'))
    return false;
  char path[1200];
  snprintf(path, sizeof path, "%s/look/fonts/%s", root, file);
  bool ok = pocket_exists(path) && pocket_remove(path);
  if (ok && !strcmp(store.worn, file))
    my_fonts_wear(root, "");
  my_fonts_load(root);
  return ok;
}

bool my_fonts_wear(const char *root, const char *file) {
  if (!file)
    file = "";
  if (!strcmp(file, MY_FONT_CLEAN)) {
    if (!my_fonts_wear_bytes("clean", CLEAN_FONT_TTF, sizeof CLEAN_FONT_TTF))
      return false;
    snprintf(store.worn, sizeof store.worn, "%s", file);
    return true;
  }
  if (!strcmp(store.worn, file) && !*store.builtin && (!*file || store.glyphs))
    return true;
  pd_font_app(NULL, 0);
  free(store.glyphs);
  store.glyphs = NULL;
  store.worn[0] = store.builtin[0] = 0;
  if (!*file)
    return true;
  if (!font_file(file) || strchr(file, '/') || strchr(file, '\\'))
    return false;
  char path[1200];
  snprintf(path, sizeof path, "%s/look/fonts/%s", root, file);
  size_t n;
  unsigned char *b = read_bytes(path, &n);
  if (!b)
    return false;
  struct pd_glyph *g = malloc(sizeof *g * (size_t)pd_font_glyph_count);
  int count = g ? my_font_glyphs(b, n, g) : 0;
  free(b);
  if (count <= 0) {
    free(g);
    return false;
  }
  store.glyphs = g;
  snprintf(store.worn, sizeof store.worn, "%s", file);
  pd_font_app(g, count);
  return true;
}

bool my_fonts_wear_bytes(const char *key, const unsigned char *b, size_t n) {
  if (*store.builtin && !strcmp(store.builtin, key) && store.glyphs)
    return true;
  struct pd_glyph *g = malloc(sizeof *g * (size_t)pd_font_glyph_count);
  int count = g ? my_font_glyphs(b, n, g) : 0;
  if (count <= 0) {
    free(g);
    return false;
  }
  pd_font_app(NULL, 0);
  free(store.glyphs);
  store.glyphs = g;
  store.worn[0] = 0;
  snprintf(store.builtin, sizeof store.builtin, "%s", key);
  pd_font_app(g, count);
  return true;
}

const char *my_fonts_worn(void) { return store.worn; }
