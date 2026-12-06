/* GPL-3.0, see ../NOTICE. GENERATED COVERS (cover_gen.c): the parts' finders on made-up ROM bytes, and the cover's
 * layout. PD_COVER_ROMS="a.gba|b.gba" with PD_COVER_SHOTS=<dir> also makes each ROM's whole cover there (the artwork
 * from the web, cached in <dir>/art). */
#include "cover_gen.h"
#include "../3ds/desktop/pd_png.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void put32(uint8_t *p, uint32_t v) { p[0] = v, p[1] = v >> 8, p[2] = v >> 16, p[3] = v >> 24; }
static void put16(uint8_t *p, unsigned v) { p[0] = v, p[1] = v >> 8; }

/* LZ77 with no back-references: all literals. */
static size_t lz_plain(uint8_t *out, const uint8_t *in, size_t n) {
  size_t o = 0;
  out[o++] = 0x10, out[o++] = n & 0xFF, out[o++] = n >> 8 & 0xFF, out[o++] = n >> 16 & 0xFF;
  for (size_t i = 0; i < n; i += 8) {
    out[o++] = 0;
    for (size_t k = i; k < i + 8 && k < n; k++)
      out[o++] = in[k];
  }
  return o;
}

static void test_player(void) {
  // An Emerald-shaped ROM: a 93-long picture table, its palette table after it, the player's picture at 71.
  size_t len = 1 << 20;
  uint8_t *rom = calloc(1, len);
  size_t pics = 0x1000, pals = pics + 93 * 8 + 64, data = 0x10000;
  uint8_t tiles[0x800], colours[32];
  for (int i = 0; i < 0x800; i++)
    tiles[i] = 0x11; // colour 1 everywhere
  memset(colours, 0, sizeof colours);
  put16(colours + 2, 0x001F); // colour 1: red
  size_t tilesAt = data, coloursAt = data + lz_plain(rom + data, tiles, sizeof tiles);
  lz_plain(rom + coloursAt, colours, sizeof colours);
  for (int i = 0; i < 93; i++) {
    put32(rom + pics + 8 * i, 0x08000000u + (uint32_t)tilesAt);
    put16(rom + pics + 8 * i + 4, 0x800), put16(rom + pics + 8 * i + 6, (unsigned)i);
    put32(rom + pals + 8 * i, 0x08000000u + (uint32_t)coloursAt);
    put16(rom + pals + 8 * i + 4, (unsigned)i), put16(rom + pals + 8 * i + 6, 0);
  }
  static uint32_t pic[64 * 64];
  assert(cover_gen_player(rom, len, pic));
  assert(pic[0] == 0xFFFF0000u && pic[64 * 64 - 1] == 0xFFFF0000u);
  // Not a picture table of a length it knows: none.
  put16(rom + pics + 8 * 80 + 6, 7);
  assert(!cover_gen_player(rom, len, pic));
  free(rom);
}

static void test_mascot(void) {
  uint8_t rom[0x200] = {0};
  memcpy(rom + 0xAC, "BPEE", 4);
  assert(cover_gen_mascot(rom, sizeof rom) == 384);
  memcpy(rom + 0xAC, "BPRS", 4); // FireRed, another language
  assert(cover_gen_mascot(rom, sizeof rom) == 6);
  memcpy(rom + 0xAC, "ZZZZ", 4);
  assert(cover_gen_mascot(rom, sizeof rom) == 25);
}

static void test_logo_and_compose(void) {
  struct cover_parts *p = calloc(1, sizeof *p);
  for (int i = 0; i < COVER_SCREEN_W * COVER_SCREEN_H; i++)
    p->title[i] = 0xFF2040A0u;
  for (int y = 20; y < 50; y++) // a word in logo yellow: letters with gaps
    for (int x = 60; x < 180; x++)
      if (x % 3 != 2 || x == 179)
        p->title[y * COVER_SCREEN_W + x] = 0xFFFFDE00u;
  p->title[120 * COVER_SCREEN_W + 10] = 0xFFFFDE00u; // a lone star: not the logo
  p->hasTitle = true;
  int x, y, w, h;
  assert(cover_gen_logo_box(p->title, &x, &y, &w, &h));
  assert(x == 54 && y == 14 && w == 120 + 12 && h > 36 && y + h <= COVER_SCREEN_H);
  uint32_t *out = malloc(COVER_W * COVER_H * sizeof *out);
  cover_gen_compose(p, out);
  for (int i = 0; i < COVER_W * COVER_H; i++)
    assert((out[i] >> 24) == 0xFF); // opaque everywhere
  size_t len = 0;
  unsigned char *png = cover_gen_png(out, COVER_W, COVER_H, &len);
  assert(png && len > 100 && !memcmp(png, "\x89PNG", 4));
  free(png);
  // A solid bar in the same yellow (a hack's notice) is not a logo.
  for (int i = 0; i < COVER_SCREEN_W * COVER_SCREEN_H; i++)
    p->title[i] = i < COVER_SCREEN_W * 20 && i % 4 ? 0xFFFFC040u : 0xFF2040A0u; // gaps, edge to edge
  assert(!cover_gen_logo_box(p->title, &x, &y, &w, &h));
  // No logo yellow: no box.
  for (int i = 0; i < COVER_SCREEN_W * COVER_SCREEN_H; i++)
    p->title[i] = 0xFF2040A0u;
  assert(!cover_gen_logo_box(p->title, &x, &y, &w, &h));
  free(out);
  free(p);
}

static void shots(void) {
  const char *roms = getenv("PD_COVER_ROMS"), *dir = getenv("PD_COVER_SHOTS");
  if (!roms || !dir)
    return;
  char art[1100];
  snprintf(art, sizeof art, "%s/art", dir);
  char list[8192];
  snprintf(list, sizeof list, "%s", roms);
  int n = 0;
  for (char *r = strtok(list, "|"); r; r = strtok(NULL, "|"), n++) {
    size_t len = 0;
    unsigned char *png = cover_gen_make(r, art, &len);
    char path[1200];
    snprintf(path, sizeof path, "%s/cover-%d.png", dir, n);
    FILE *f = png ? fopen(path, "wb") : NULL;
    if (f) {
      fwrite(png, 1, len, f);
      fclose(f);
    }
    printf("%s -> %s (%zu bytes)\n", r, png ? path : "none", len);
    free(png);
    if (getenv("PD_COVER_PARTS")) { // each part on its own, to see where a cover goes wrong
      static uint32_t t[COVER_SCREEN_W * COVER_SCREEN_H], pl[COVER_PIC * COVER_PIC];
      bool ht = cover_gen_title(r, t);
      FILE *rf = fopen(r, "rb");
      static uint8_t rom[32 << 20];
      size_t rl = rf ? fread(rom, 1, sizeof rom, rf) : 0;
      if (rf)
        fclose(rf);
      bool hp = cover_gen_player(rom, rl, pl);
      printf("  title %d player %d mascot %d\n", ht, hp, cover_gen_mascot(rom, rl));
      for (int i = 0; i < COVER_PIC * COVER_PIC; i++)
        pl[i] |= 0xFF000000u;
      unsigned char *a = cover_gen_png(t, COVER_SCREEN_W, COVER_SCREEN_H, &len);
      snprintf(path, sizeof path, "%s/title-%d.png", dir, n);
      if (a && (f = fopen(path, "wb"))) fwrite(a, 1, len, f), fclose(f);
      free(a);
      a = cover_gen_png(pl, COVER_PIC, COVER_PIC, &len);
      snprintf(path, sizeof path, "%s/player-%d.png", dir, n);
      if (a && (f = fopen(path, "wb"))) fwrite(a, 1, len, f), fclose(f);
      free(a);
    }
  }
}

int main(void) {
  test_player();
  test_mascot();
  test_logo_and_compose();
  shots();
  puts("cover gen ok");
  return 0;
}
