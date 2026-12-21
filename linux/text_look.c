/* GPL-3.0. TEXT LOOK: the Android app's TextLook.kt in C. See text_look.h. */
#include "text_look.h"

#include "pd_romart.h"
#include "pocket_os.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The app's TextBlob fingerprints (scripts/gen_text_look_sigs.py): raw graphics, found by the scan's rolling window. */
static const struct pd_blob_sig SIGS[TEXT_STYLES][TEXT_PARTS] = {
    {
        {.size = 576, .crc = 0xAEF86859u, .headOff = 44, .head = 0x881a4198d36698dbull, .pre = 0x2105},
        {.size = 32, .crc = 0x7590BCCEu, .headOff = 8, .head = 0x85d8dd21067267afull, .pre = 0xA1BF},
        {.size = 32768, .crc = 0x4EEA4916u, .headOff = 64, .head = 0x519e906ba0aa38e1ull, .pre = 0x8702},
        {.size = 512, .crc = 0xC3CEC263u, .headOff = 38, .head = 0x43738e3bbd6f5147ull, .pre = 0xF4E0},
    },
    {
        {.size = 448, .crc = 0x662DA2DEu, .headOff = 106, .head = 0x48bc9d83f942478eull, .pre = 0xA792},
        {.size = 32, .crc = 0xEF129B4Au, .headOff = 8, .head = 0x8bf1c7c11e471334ull, .pre = 0xA1BF},
        {.size = 32768, .crc = 0xA7757FEEu, .headOff = 314, .head = 0x2fd9ce0079ad4f11ull, .pre = 0xE1B0},
        {.size = 512, .crc = 0x002DEBCBu, .headOff = 38, .head = 0xd417a07c815713a0ull, .pre = 0xDFE0},
    },
};

static const char *const STYLE_NAMES[TEXT_STYLES] = {"FIRERED", "EMERALD"};
static const char *const STYLE_DIRS[TEXT_STYLES] = {"firered", "emerald"};
static const char *const PART_FILES[TEXT_PARTS] = {"box", "box_pal", "font", "font_widths"};

int text_style_of_code(const char *code) {
  if (!code)
    return -1;
  if (!strncmp(code, "BPR", 3) || !strncmp(code, "BPG", 3))
    return TEXT_FIRERED;
  if (!strncmp(code, "BPE", 3))
    return TEXT_EMERALD;
  return -1;
}
const char *text_style_name(int style) { return style >= 0 && style < TEXT_STYLES ? STYLE_NAMES[style] : ""; }
size_t text_part_size(int style, int part) {
  return style >= 0 && style < TEXT_STYLES && part >= 0 && part < TEXT_PARTS ? SIGS[style][part].size : 0;
}

static void on_hit(void *user, int k, size_t off) {
  struct text_scan *s = user;
  int style = k / TEXT_PARTS, part = k % TEXT_PARTS;
  int *n = &s->count[style][part];
  for (int i = 0; i < *n; i++)
    if (s->hits[style][part][i] == off)
      return;
  if (*n < TEXT_LOOK_HITS)
    s->hits[style][part][(*n)++] = (uint32_t)off;
}

void text_look_scan(const uint8_t *rom, size_t size, struct text_scan *out) {
  memset(out, 0, sizeof *out);
  out->rom = rom;
  out->size = size;
  const struct pd_blob_sig *sigs[TEXT_STYLES * TEXT_PARTS];
  for (int i = 0; i < TEXT_STYLES * TEXT_PARTS; i++)
    sigs[i] = &SIGS[i / TEXT_PARTS][i % TEXT_PARTS];
  pd_romart_find_all(rom, size, sigs, TEXT_STYLES * TEXT_PARTS, on_hit, out);
  size_t end = size;
  while (end > 0 && rom[end - 1] == 0xFF)
    end--;
  out->free = end;
}

static void path_of(char *out, size_t n, const char *root, int style, int part) {
  snprintf(out, n, "%s/rom-art/look/text/%s/%s.bin", root, STYLE_DIRS[style], PART_FILES[part]);
}

static bool write_file(const char *path, const uint8_t *data, size_t size) {
  char tmp[1200];
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  FILE *f = fopen(tmp, "wb");
  if (!f)
    return false;
  bool ok = fwrite(data, 1, size, f) == size;
  ok = fclose(f) == 0 && ok;
  if (ok && pocket_replace(tmp, path))
    return true;
  pocket_remove(tmp);
  return false;
}

unsigned text_art_keep(const char *root, const struct text_scan *scan) {
  unsigned kept = 0;
  static const int PAIRS[2][2] = {{TEXT_BOX, TEXT_BOX_PAL}, {TEXT_FONT, TEXT_FONT_WIDTHS}};
  char path[1100], dir[1100];
  for (int style = 0; style < TEXT_STYLES; style++)
    for (int p = 0; p < 2; p++) {
      int a = PAIRS[p][0], b = PAIRS[p][1];
      path_of(path, sizeof path, root, style, a);
      char pathB[1100];
      path_of(pathB, sizeof pathB, root, style, b);
      if ((pocket_exists(path) && pocket_exists(pathB)) || !scan->count[style][a] || !scan->count[style][b])
        continue;
      uint8_t *da = malloc(SIGS[style][a].size), *db = malloc(SIGS[style][b].size);
      if (da && db && pd_romart_decode(scan->rom, scan->size, scan->hits[style][a][0], &SIGS[style][a], da) &&
          pd_romart_decode(scan->rom, scan->size, scan->hits[style][b][0], &SIGS[style][b], db)) {
        static const char *const STEPS[] = {"rom-art", "rom-art/look", "rom-art/look/text"};
        for (int i = 0; i < 3; i++) {
          snprintf(dir, sizeof dir, "%s/%s", root, STEPS[i]);
          pocket_mkdir(dir);
        }
        snprintf(dir, sizeof dir, "%s/rom-art/look/text/%s", root, STYLE_DIRS[style]);
        pocket_mkdir(dir);
        if (write_file(path, da, SIGS[style][a].size) && write_file(pathB, db, SIGS[style][b].size))
          kept |= 1u << style;
      }
      free(da);
      free(db);
    }
  return kept;
}

bool text_art_load(const char *root, int style, struct text_art *out) {
  memset(out, 0, sizeof *out);
  if (style < 0 || style >= TEXT_STYLES)
    return false;
  char path[1100];
  for (int p = 0; p < TEXT_PARTS; p++) {
    path_of(path, sizeof path, root, style, p);
    FILE *f = fopen(path, "rb");
    if (!f)
      continue;
    size_t want = SIGS[style][p].size;
    uint8_t *d = malloc(want + 1);
    size_t got = d ? fread(d, 1, want + 1, f) : 0;
    fclose(f);
    if (got == want)
      out->part[p] = d;
    else
      free(d);
  }
  if (out->part[TEXT_BOX] && out->part[TEXT_BOX_PAL])
    return true;
  text_art_free(out);
  return false;
}

void text_art_free(struct text_art *art) {
  for (int p = 0; p < TEXT_PARTS; p++) {
    free(art->part[p]);
    art->part[p] = NULL;
  }
}

/* --- the writes ------------------------------------------------------------------------------------------------ */

void look_writes_add(struct look_writes *ws, uint32_t at, const uint8_t *data, uint32_t size) {
  if (ws->n == ws->cap) {
    int cap = ws->cap ? ws->cap * 2 : 16;
    void *p = realloc(ws->w, sizeof *ws->w * (size_t)cap);
    if (!p)
      return;
    ws->w = p;
    ws->cap = cap;
  }
  uint8_t *copy = malloc(size);
  if (!copy)
    return;
  memcpy(copy, data, size);
  ws->w[ws->n].at = at;
  ws->w[ws->n].size = size;
  ws->w[ws->n].data = copy;
  ws->n++;
}
void look_writes_free(struct look_writes *ws) {
  for (int i = 0; i < ws->n; i++)
    free(ws->w[i].data);
  free(ws->w);
  memset(ws, 0, sizeof *ws);
}

static int cmp_span(const void *a, const void *b) {
  const uint32_t *x = a, *y = b;
  return x[0] < y[0] ? -1 : x[0] > y[0];
}

/* Writes merged into blocks that don't overlap (a later write wins), each with the CRC32 of the file under it. */
bool look_merge(const uint8_t *rom, size_t size, const struct look_writes *ws, struct look_patch *out) {
  memset(out, 0, sizeof *out);
  if (!ws->n)
    return false;
  uint32_t (*spans)[2] = malloc(sizeof *spans * (size_t)ws->n);
  if (!spans)
    return false;
  for (int i = 0; i < ws->n; i++) {
    spans[i][0] = ws->w[i].at;
    spans[i][1] = ws->w[i].at + ws->w[i].size;
  }
  qsort(spans, (size_t)ws->n, sizeof *spans, cmp_span);
  int m = 0;
  for (int i = 0; i < ws->n; i++) {
    if (m && spans[i][0] <= spans[m - 1][1]) {
      if (spans[i][1] > spans[m - 1][1])
        spans[m - 1][1] = spans[i][1];
    } else {
      spans[m][0] = spans[i][0];
      spans[m][1] = spans[i][1];
      m++;
    }
  }
  out->blocks = calloc((size_t)m, sizeof *out->blocks);
  if (!out->blocks) {
    free(spans);
    return false;
  }
  for (int k = 0; k < m; k++) {
    uint32_t s = spans[k][0], e = spans[k][1];
    if (e > size)
      continue;
    struct look_block *b = &out->blocks[out->count];
    b->data = malloc(e - s);
    if (!b->data)
      continue;
    memcpy(b->data, rom + s, e - s);
    for (int i = 0; i < ws->n; i++)
      if (ws->w[i].at >= s && ws->w[i].at + ws->w[i].size <= e)
        memcpy(b->data + (ws->w[i].at - s), ws->w[i].data, ws->w[i].size);
    b->off = s;
    b->size = e - s;
    b->crc = pd_crc32(rom + s, e - s);
    out->count++;
  }
  free(spans);
  return out->count > 0;
}

void look_patch_free(struct look_patch *p) {
  for (int i = 0; i < p->count; i++)
    free(p->blocks[i].data);
  free(p->blocks);
  memset(p, 0, sizeof *p);
}

/* --- Emerald drawing FireRed's box ----------------------------------------------------------------------------- */

static uint32_t u32(const uint8_t *rom, size_t at) {
  return (uint32_t)rom[at] | (uint32_t)rom[at + 1] << 8 | (uint32_t)rom[at + 2] << 16 | (uint32_t)rom[at + 3] << 24;
}
static unsigned u16(const uint8_t *rom, size_t at) { return rom[at] | (unsigned)rom[at + 1] << 8; }

/* Code found by fingerprint: ANCHOR (8 bytes) at ANCHOR_AT into it, LENGTH bytes, CRC with what a build can change
 * zeroed (TextLookSigsGen.kt's TextLookCode). */
struct code_sig {
  uint32_t anchorAt;
  uint8_t anchor[8];
  uint32_t length, crc;
};
static const struct code_sig DIALOGUE_FRAME = {0, {0xF0, 0xB5, 0x57, 0x46, 0x4E, 0x46, 0x45, 0x46}, 456, 0xF72A9121u};
static const struct code_sig DIALOGUE_FRAME_CUSTOM = {0, {0xF0, 0xB5, 0x57, 0x46, 0x4E, 0x46, 0x45, 0x46}, 580,
                                                      0x8D53D9A3u};

/* Which bytes of the code at AT a build can change: each byte of a BL pair, and every 4-aligned word whose top byte
 * says it's an address (02 / 03 RAM, 08 / 09 ROM). */
static void mask(const uint8_t *code, uint32_t n, bool *keep) {
  for (uint32_t i = 0; i < n; i++)
    keep[i] = true;
  uint32_t i = 0;
  while (i + 4 <= n) {
    unsigned h = u16(code, i), h2 = u16(code, i + 2);
    if ((h & 0xF800) == 0xF000 && (h2 & 0xF800) == 0xF800) {
      for (uint32_t k = i; k < i + 4; k++)
        keep[k] = false;
      i += 4;
    } else
      i += 2;
  }
  for (uint32_t w = 0; w + 3 < n; w += 4) {
    uint8_t top = code[w + 3];
    if (top == 2 || top == 3 || top == 8 || top == 9)
      for (uint32_t k = w; k < w + 4; k++)
        keep[k] = false;
  }
}

/* Where SIG's code sits in ROM, 4-aligned, when exactly once; else -1. */
static long find_code(const uint8_t *rom, size_t size, const struct code_sig *sig) {
  long found = -1;
  int count = 0;
  bool *keep = malloc(sig->length);
  uint8_t *zeroed = malloc(sig->length);
  if (!keep || !zeroed) {
    free(keep);
    free(zeroed);
    return -1;
  }
  for (size_t at = 0; at + 8 <= size; at++) {
    if (rom[at] != sig->anchor[0] || memcmp(rom + at, sig->anchor, 8))
      continue;
    if (at < sig->anchorAt)
      continue;
    size_t start = at - sig->anchorAt;
    if (start % 4 || start + sig->length > size)
      continue;
    mask(rom + start, sig->length, keep);
    for (uint32_t k = 0; k < sig->length; k++)
      zeroed[k] = keep[k] ? rom[start + k] : 0;
    if (pd_crc32(zeroed, sig->length) == sig->crc) {
      found = (long)start;
      count++;
    }
  }
  free(keep);
  free(zeroed);
  return count == 1 ? found : -1;
}

/* The target of the first BL in the code at AT, or -1. */
static long first_bl(const uint8_t *rom, size_t at, size_t len) {
  for (size_t i = at; i + 4 <= at + len; i += 2) {
    unsigned h = u16(rom, i), h2 = u16(rom, i + 2);
    if ((h & 0xF800) == 0xF000 && (h2 & 0xF800) == 0xF800) {
      long off = (long)((h & 0x7FF) << 12 | (h2 & 0x7FF) << 1);
      if (off & 0x400000)
        off -= 0x800000;
      return (long)i + 4 + off;
    }
  }
  return -1;
}

static const uint8_t DIALOGUE_CODE[] = {
    0xF0, 0xB5, 0x44, 0x46, 0x4D, 0x46, 0x56, 0x46, 0x5F, 0x46, 0xF0, 0xB4, 0x86, 0xB0, 0x80, 0x46,
    0x0C, 0x1C, 0x15, 0x1C, 0x5E, 0x1E, 0x0F, 0x98, 0x83, 0x46, 0x93, 0x48, 0x00, 0x88, 0x81, 0x46,
    0x92, 0x48, 0x00, 0x78, 0x02, 0x90, 0x8F, 0x48, 0x82, 0x46, 0x01, 0x20, 0x01, 0x90, 0x00, 0x20,
    0x04, 0x90, 0x6F, 0x1E, 0x01, 0x20, 0x00, 0x90, 0x49, 0x46, 0x00, 0x31, 0x04, 0x98, 0x09, 0x18,
    0xA2, 0x1E, 0x3B, 0x1C, 0x50, 0x46, 0x84, 0x46, 0x40, 0x46, 0x00, 0xF0, 0x0A, 0xF9, 0x01, 0x20,
    0x00, 0x90, 0x49, 0x46, 0x01, 0x31, 0x04, 0x98, 0x09, 0x18, 0x62, 0x1E, 0x3B, 0x1C, 0x50, 0x46,
    0x84, 0x46, 0x40, 0x46, 0x00, 0xF0, 0xFD, 0xF8, 0x00, 0x96, 0x49, 0x46, 0x02, 0x31, 0x04, 0x98,
    0x09, 0x18, 0x22, 0x1C, 0x3B, 0x1C, 0x50, 0x46, 0x84, 0x46, 0x40, 0x46, 0x00, 0xF0, 0xF1, 0xF8,
    0x01, 0x20, 0x00, 0x90, 0x49, 0x46, 0x03, 0x31, 0x04, 0x98, 0x09, 0x18, 0xA2, 0x19, 0x3B, 0x1C,
    0x50, 0x46, 0x84, 0x46, 0x40, 0x46, 0x00, 0xF0, 0xE4, 0xF8, 0x01, 0x20, 0x00, 0x90, 0x49, 0x46,
    0x04, 0x31, 0x04, 0x98, 0x09, 0x18, 0xA2, 0x19, 0x01, 0x32, 0x3B, 0x1C, 0x50, 0x46, 0x84, 0x46,
    0x40, 0x46, 0x00, 0xF0, 0xD6, 0xF8, 0x01, 0x20, 0xC0, 0x02, 0x04, 0x90, 0x2F, 0x1C, 0x5F, 0x44,
    0x01, 0x20, 0x00, 0x90, 0x49, 0x46, 0x00, 0x31, 0x04, 0x98, 0x09, 0x18, 0xA2, 0x1E, 0x3B, 0x1C,
    0x50, 0x46, 0x84, 0x46, 0x40, 0x46, 0x00, 0xF0, 0xC4, 0xF8, 0x01, 0x20, 0x00, 0x90, 0x49, 0x46,
    0x01, 0x31, 0x04, 0x98, 0x09, 0x18, 0x62, 0x1E, 0x3B, 0x1C, 0x50, 0x46, 0x84, 0x46, 0x40, 0x46,
    0x00, 0xF0, 0xB7, 0xF8, 0x00, 0x96, 0x49, 0x46, 0x02, 0x31, 0x04, 0x98, 0x09, 0x18, 0x22, 0x1C,
    0x3B, 0x1C, 0x50, 0x46, 0x84, 0x46, 0x40, 0x46, 0x00, 0xF0, 0xAB, 0xF8, 0x01, 0x20, 0x00, 0x90,
    0x49, 0x46, 0x03, 0x31, 0x04, 0x98, 0x09, 0x18, 0xA2, 0x19, 0x3B, 0x1C, 0x50, 0x46, 0x84, 0x46,
    0x40, 0x46, 0x00, 0xF0, 0x9E, 0xF8, 0x01, 0x20, 0x00, 0x90, 0x49, 0x46, 0x04, 0x31, 0x04, 0x98,
    0x09, 0x18, 0xA2, 0x19, 0x01, 0x32, 0x3B, 0x1C, 0x50, 0x46, 0x84, 0x46, 0x40, 0x46, 0x00, 0xF0,
    0x90, 0xF8, 0x00, 0x20, 0x03, 0x90, 0x03, 0x98, 0x59, 0x46, 0x88, 0x42, 0x00, 0xDB, 0x7F, 0xE0,
    0x2F, 0x18, 0x00, 0x22, 0x00, 0x28, 0x41, 0xD0, 0x01, 0x39, 0x88, 0x42, 0x3C, 0xD0, 0x41, 0x00,
    0x5B, 0x46, 0x99, 0x42, 0x01, 0xDB, 0x01, 0x22, 0xD2, 0x02, 0x04, 0x92, 0x01, 0x20, 0x00, 0x90,
    0x49, 0x46, 0x09, 0x31, 0x04, 0x98, 0x09, 0x18, 0xA2, 0x1E, 0x3B, 0x1C, 0x50, 0x46, 0x84, 0x46,
    0x40, 0x46, 0x00, 0xF0, 0x6E, 0xF8, 0x01, 0x20, 0x00, 0x90, 0x49, 0x46, 0x0A, 0x31, 0x04, 0x98,
    0x09, 0x18, 0x62, 0x1E, 0x3B, 0x1C, 0x50, 0x46, 0x84, 0x46, 0x40, 0x46, 0x00, 0xF0, 0x61, 0xF8,
    0x01, 0x20, 0x00, 0x90, 0x49, 0x46, 0x0B, 0x31, 0x04, 0x98, 0x09, 0x18, 0xA2, 0x19, 0x3B, 0x1C,
    0x50, 0x46, 0x84, 0x46, 0x40, 0x46, 0x00, 0xF0, 0x54, 0xF8, 0x01, 0x20, 0x00, 0x90, 0x49, 0x46,
    0x0C, 0x31, 0x04, 0x98, 0x09, 0x18, 0xA2, 0x19, 0x01, 0x32, 0x3B, 0x1C, 0x50, 0x46, 0x84, 0x46,
    0x40, 0x46, 0x00, 0xF0, 0x46, 0xF8, 0x37, 0xE0, 0x01, 0x22, 0xD2, 0x02, 0x04, 0x92, 0x01, 0x20,
    0x00, 0x90, 0x49, 0x46, 0x05, 0x31, 0x04, 0x98, 0x09, 0x18, 0xA2, 0x1E, 0x3B, 0x1C, 0x50, 0x46,
    0x84, 0x46, 0x40, 0x46, 0x00, 0xF0, 0x35, 0xF8, 0x01, 0x20, 0x00, 0x90, 0x49, 0x46, 0x06, 0x31,
    0x04, 0x98, 0x09, 0x18, 0x62, 0x1E, 0x3B, 0x1C, 0x50, 0x46, 0x84, 0x46, 0x40, 0x46, 0x00, 0xF0,
    0x28, 0xF8, 0x01, 0x20, 0x00, 0x90, 0x49, 0x46, 0x07, 0x31, 0x04, 0x98, 0x09, 0x18, 0xA2, 0x19,
    0x3B, 0x1C, 0x50, 0x46, 0x84, 0x46, 0x40, 0x46, 0x00, 0xF0, 0x1B, 0xF8, 0x01, 0x20, 0x00, 0x90,
    0x49, 0x46, 0x08, 0x31, 0x04, 0x98, 0x09, 0x18, 0xA2, 0x19, 0x01, 0x32, 0x3B, 0x1C, 0x50, 0x46,
    0x84, 0x46, 0x40, 0x46, 0x00, 0xF0, 0x0D, 0xF8, 0x03, 0x98, 0x01, 0x30, 0x03, 0x90, 0x7A, 0xE7,
    0x06, 0xB0, 0xF0, 0xBC, 0xA0, 0x46, 0xA9, 0x46, 0xB2, 0x46, 0xBB, 0x46, 0xF0, 0xBC, 0x01, 0xBC,
    0x00, 0x47, 0x60, 0x47, 0x0D, 0xF0, 0x0D, 0xF0, 0x5E, 0xBA, 0x5E, 0xBA, 0x1E, 0x9A, 0x1E, 0x9A,
};
#define CODE_FN 0x264

static void word(uint8_t *out, uint32_t v) {
  for (int i = 0; i < 4; i++)
    out[i] = (uint8_t)(v >> (8 * i));
}

/* The writes making Emerald's ROM call the dialogue code for both of its frame routines (two copies in the ROM's last
 * 2 KB, every pointer to the game's own moved to them). False where the code isn't Emerald's or the end isn't empty. */
static bool emerald_dialogue(const struct text_scan *scan, struct look_writes *ws) {
  const uint8_t *rom = scan->rom;
  size_t size = scan->size;
  long std = find_code(rom, size, &DIALOGUE_FRAME);
  long custom = std < 0 ? -1 : find_code(rom, size, &DIALOGUE_FRAME_CUSTOM);
  if (std < 0 || custom < 0)
    return false;
  long fill = first_bl(rom, (size_t)std, DIALOGUE_FRAME.length);
  if (fill <= 0)
    return false;
  // The custom routine's pool: &sTileNum (u16) then &sPaletteNum (u8), the only EWRAM words in it.
  uint32_t ewram[2];
  int ne = 0;
  for (size_t o = (size_t)custom; o + 3 < (size_t)custom + DIALOGUE_FRAME_CUSTOM.length && o + 4 <= size; o += 4) {
    uint32_t v = u32(rom, o);
    if (v >> 24 != 2)
      continue;
    bool seen = false;
    for (int k = 0; k < ne; k++)
      seen |= ewram[k] == v;
    if (seen)
      continue;
    if (ne == 2)
      return false;
    ewram[ne++] = v;
  }
  if (ne != 2)
    return false;
  if (ewram[0] > ewram[1]) {
    uint32_t t = ewram[0];
    ewram[0] = ewram[1];
    ewram[1] = t;
  }
  size_t n = sizeof DIALOGUE_CODE;
  size_t at = (size - 0x800) & ~(size_t)3, total = n * 2 + 4;
  if (size < 0x800 || at < scan->free + 0x40000 || at + total > size)
    return false;
  for (size_t i = at; i < at + total; i++)
    if (rom[i] != 0xFF)
      return false;
  size_t consts = at + n * 2;
  uint8_t code[sizeof DIALOGUE_CODE];
  memcpy(code, DIALOGUE_CODE, n);
  word(code + CODE_FN, (uint32_t)(0x08000000 + fill) | 1);
  word(code + CODE_FN + 4, (uint32_t)(0x08000000 + consts));
  word(code + CODE_FN + 8, (uint32_t)(0x08000000 + consts + 2));
  int before = ws->n;
  look_writes_add(ws, (uint32_t)at, code, (uint32_t)n);
  word(code + CODE_FN + 4, ewram[0]);
  word(code + CODE_FN + 8, ewram[1]);
  look_writes_add(ws, (uint32_t)(at + n), code, (uint32_t)n);
  static const uint8_t CONSTS[4] = {0x00, 0x02, 0x0F, 0x00};
  look_writes_add(ws, (uint32_t)consts, CONSTS, 4);
  uint32_t stdPtr = 0x08000000u + (uint32_t)std + 1, customPtr = 0x08000000u + (uint32_t)custom + 1;
  int moved = 0;
  uint8_t w[4];
  for (size_t o = 0; o + 4 <= size; o += 4) {
    uint32_t v = u32(rom, o);
    if (v == stdPtr) {
      word(w, 0x08000000u + (uint32_t)at + 1);
      look_writes_add(ws, (uint32_t)o, w, 4);
      moved++;
    } else if (v == customPtr) {
      word(w, 0x08000000u + (uint32_t)(at + n) + 1);
      look_writes_add(ws, (uint32_t)o, w, 4);
      moved++;
    }
  }
  if (moved)
    return true;
  while (ws->n > before)
    free(ws->w[--ws->n].data);
  return false;
}

/* FireRed's box tiles from Emerald's (-1 keeps FireRed's own), and Emerald's slots taking FireRed's 13 tiles. */
static const int FIRERED_FROM_EMERALD[18] = {1, 3, 4, 5, 6, 7, 9, -1, 9, 10, 7, 9, 9, 10, -1, -1, -1, -1};
static const int FIRERED_IN_EMERALD[14] = {0, 1, 2, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, -1};

/* HOST's box tiles (OWN, SIZE bytes) with the source's (SRC) cut into them, into OUT. */
static void cut(int host, const uint8_t *own, size_t size, const uint8_t *src, uint8_t *out) {
  memcpy(out, own, size);
  const int *map = host == TEXT_EMERALD ? FIRERED_IN_EMERALD : FIRERED_FROM_EMERALD;
  int slots = host == TEXT_EMERALD ? 14 : 18;
  for (int slot = 0; slot < slots; slot++)
    if (map[slot] >= 0 && (size_t)(slot + 1) * 32 <= size)
      memcpy(out + slot * 32, src + map[slot] * 32, 32);
  if (host == TEXT_EMERALD) {
    // Emerald's window covers the right end's inner column: the left end's pale bar (colour 13) goes white too.
    static const int SLOTS[] = {6, 10};
    for (int k = 0; k < 2; k++)
      for (int i = SLOTS[k] * 32; i < SLOTS[k] * 32 + 32; i++) {
        int lo = out[i] & 15, hi = out[i] >> 4;
        if (lo == 13)
          lo = 10;
        if (hi == 13)
          hi = 10;
        out[i] = (uint8_t)(lo | hi << 4);
      }
  }
}

bool text_look_build(const struct text_scan *scan, int host, int style, const struct text_art *art,
                     struct look_patch *out) {
  memset(out, 0, sizeof *out);
  if (host == style || host < 0 || style < 0 || host >= TEXT_STYLES || style >= TEXT_STYLES)
    return false;
  const uint8_t *rom = scan->rom;
  struct look_writes ws = {0};
  int boxes = scan->count[host][TEXT_BOX];
  const uint8_t *srcBox = art->part[TEXT_BOX], *srcPal = art->part[TEXT_BOX_PAL];
  if (boxes && srcBox && srcPal) {
    // Emerald drawing FireRed's box needs its frame code swapped too: without it, no box (the letters still go).
    bool code = host != TEXT_EMERALD || emerald_dialogue(scan, &ws);
    if (code) {
      size_t size = SIGS[host][TEXT_BOX].size;
      uint32_t first = scan->hits[host][TEXT_BOX][0];
      uint8_t *box = malloc(size);
      if (box && first + size <= scan->size) {
        cut(host, rom + first, size, srcBox, box);
        for (int i = 0; i < boxes; i++)
          look_writes_add(&ws, scan->hits[host][TEXT_BOX][i], box, (uint32_t)size);
      }
      free(box);
      // The box's palette: the copy nearest its tiles (Emerald keeps the same 32 bytes again elsewhere).
      int best = -1;
      long bestD = 0;
      for (int i = 0; i < scan->count[host][TEXT_BOX_PAL]; i++) {
        long d = (long)scan->hits[host][TEXT_BOX_PAL][i] - (long)first;
        if (d < 0)
          d = -d;
        if (best < 0 || d < bestD) {
          best = i;
          bestD = d;
        }
      }
      if (best >= 0) {
        uint32_t at = scan->hits[host][TEXT_BOX_PAL][best];
        uint8_t pal[32];
        memcpy(pal, rom + at, 32);
        memcpy(pal + 20, srcPal + 20, 12); // the frame's colours, entries 10-15
        look_writes_add(&ws, at, pal, 32);
      }
    }
  }
  const uint8_t *font = art->part[TEXT_FONT], *widths = art->part[TEXT_FONT_WIDTHS];
  if (font && widths && scan->count[host][TEXT_FONT] && scan->count[host][TEXT_FONT_WIDTHS]) {
    for (int i = 0; i < scan->count[host][TEXT_FONT]; i++)
      look_writes_add(&ws, scan->hits[host][TEXT_FONT][i], font, SIGS[style][TEXT_FONT].size);
    for (int i = 0; i < scan->count[host][TEXT_FONT_WIDTHS]; i++)
      look_writes_add(&ws, scan->hits[host][TEXT_FONT_WIDTHS][i], widths, SIGS[style][TEXT_FONT_WIDTHS].size);
  }
  bool ok = look_merge(rom, scan->size, &ws, out);
  look_writes_free(&ws);
  return ok;
}

/* --- per-game picks -------------------------------------------------------------------------------------------- */

static void picks_path(char *out, size_t n, const char *root) { snprintf(out, n, "%s/rom-art/look/picks.txt", root); }

void look_pick_get(const char *root, uint32_t crc, const char *key, char *value, size_t size) {
  if (size)
    value[0] = 0;
  char path[1100], line[256], want[64];
  picks_path(path, sizeof path, root);
  snprintf(want, sizeof want, "%08X %s ", crc, key);
  FILE *f = fopen(path, "r");
  if (!f)
    return;
  while (fgets(line, sizeof line, f))
    if (!strncmp(line, want, strlen(want))) {
      line[strcspn(line, "\r\n")] = 0;
      snprintf(value, size, "%s", line + strlen(want));
    }
  fclose(f);
}

bool look_pick_set(const char *root, uint32_t crc, const char *key, const char *value) {
  char path[1100], tmp[1110], line[256], want[64], dir[1100];
  picks_path(path, sizeof path, root);
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  snprintf(want, sizeof want, "%08X %s ", crc, key);
  snprintf(dir, sizeof dir, "%s/rom-art", root);
  pocket_mkdir(dir);
  snprintf(dir, sizeof dir, "%s/rom-art/look", root);
  pocket_mkdir(dir);
  FILE *out = fopen(tmp, "w");
  if (!out)
    return false;
  FILE *in = fopen(path, "r");
  if (in) {
    while (fgets(line, sizeof line, in))
      if (strncmp(line, want, strlen(want)))
        fputs(line, out);
    fclose(in);
  }
  if (value && *value)
    fprintf(out, "%s%s\n", want, value);
  bool ok = fclose(out) == 0;
  return ok && pocket_replace(tmp, path);
}
