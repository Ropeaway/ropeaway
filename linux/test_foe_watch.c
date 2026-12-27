/* The foe's tag follows the foe (foe_watch.c): real battles' sprite lists and tile maps (the app's fixtures: a GBA game
 * keeps a copy of its sprite list in gMain) all read as "on screen", other screens as not; then a made-up battle from
 * its first frame to its last: the box sliding in, a hit's blink, the bag, a faint, a catch, the fade out, a game that
 * draws its battle another way. GPL-3.0, see ../NOTICE. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "foe_watch.h"

static uint8_t oam[1024], pal[512], wram[8192];
static bool rd(void *ctx, uint32_t a, void *out, size_t n) {
  (void)ctx;
  if (a >= 0x07000000 && a + n <= 0x07000000 + sizeof oam)
    memcpy(out, oam + (a - 0x07000000), n);
  else if (a >= 0x05000200 && a + n <= 0x05000200 + sizeof pal)
    memcpy(out, pal + (a - 0x05000200), n);
  else if (a >= 0xC000 && a + n <= 0xC000 + sizeof wram)
    memcpy(out, wram + (a - 0xC000), n);
  else
    return false;
  return true;
}

static bool load(const char *name, const char *file, long at, void *out, size_t n) {
  char path[600];
  snprintf(path, sizeof path, "%s/%s/%s", FIXTURES_DIR, name, file);
  FILE *f = fopen(path, "rb");
  if (!f)
    return false;
  bool ok = !fseek(f, at, SEEK_SET) && fread(out, 1, n, f) == n;
  fclose(f);
  return ok;
}

static bool after(struct foe_watch *w, uint32_t map, bool menu, int reads) {
  bool on = false;
  for (int i = 0; i < reads; i++)
    on = foe_watch_step(w, rd, NULL, map, menu);
  return on;
}
static bool settled(uint32_t map) {
  struct foe_watch w = {0};
  return after(&w, map, false, 17) ? false : after(&w, map, false, 1);
}

static void sprite(int k, int shape, int x, int y, int bank) {
  uint8_t *o = oam + k * 8;
  unsigned a0 = (unsigned)(y & 255) | (unsigned)shape << 14, a1 = (unsigned)(x & 511) | 3u << 14;
  o[0] = (uint8_t)a0, o[1] = (uint8_t)(a0 >> 8), o[2] = (uint8_t)a1, o[3] = (uint8_t)(a1 >> 8), o[5] = (uint8_t)(bank << 4);
}
static void off(int k) { oam[k * 8] = 160, oam[k * 8 + 1] = 0, oam[k * 8 + 2] = 48, oam[k * 8 + 3] = 1; }
static void box(int x) { sprite(7, 1, x, 14, 3), sprite(8, 1, x + 64, 14, 3); }
static void foe(void) { sprite(10, 0, 144, 17, 1); }
static void light(int level) { // the box's palette, its brightest colour LEVEL of 31
  unsigned c = (unsigned)(level | level << 5 | level << 10);
  pal[3 * 32 + 4] = (uint8_t)c, pal[3 * 32 + 5] = (uint8_t)(c >> 8);
}
static void clear(void) {
  for (int k = 0; k < 128; k++)
    off(k);
  sprite(5, 0, 126, 72, 3), sprite(6, 0, 190, 72, 3), sprite(9, 0, 40, 56, 2); // your box and yours
  light(31);
}

int main(void) {
  static const struct { const char *name; long gmain; } GBA[] = {
      {"emerald_shiny_battle", 0x22c0}, {"emerald_de_battle", 0x22c0}, {"emerald_kaizo_battle", 0x22c0},
      {"glazed_battle", 0x22c0},        {"emerald_randomized_trainer", 0x22c0},
      {"firered_shiny_battle", 0x30f0}, {"gaia_battle", 0x30f0},       {"ghost_grey_battle", 0x30f0},
      {"radical_red_battle", 0x30f0},   {"odyssey_battle", 0x30f0},    {"lets_go_pikachu_battle", 0x30f0},
      {"orange_islands_battle", 0x30f0}};
  light(31);
  for (int k = 0; k < 8; k++)
    memcpy(pal + k * 32 + 4, pal + 3 * 32 + 4, 2);
  for (size_t i = 0; i < sizeof GBA / sizeof *GBA; i++) {
    assert(load(GBA[i].name, "iwram.bin", GBA[i].gmain + 0x38, oam, sizeof oam));
    if (!settled(FOE_WATCH_GBA))
      return fprintf(stderr, "%s: no foe\n", GBA[i].name), 1;
  }
  assert(load("emerald_vanilla", "iwram.bin", 0x22c0 + 0x38, oam, sizeof oam) && !settled(FOE_WATCH_GBA)); // walking

  static const struct { const char *name; uint32_t map; bool on; } GB[] = {
      {"red_battle", 0xC3A0, true},           {"yellow_battle_menu", 0xC3A0, true}, {"purered_battle", 0xC3A0, true},
      {"gold_battle", 0xC3A0, true},          {"crystal_battle", 0xC4A0, true},     {"prism_battle", 0xC4A0, true},
      {"polished_crystal_battle", 0xC1A0, true}, {"crystal_battle_party", 0xC4A0, false},
      {"red_battle_party", 0xC3A0, false},    {"gold_battle_faint", 0xC3A0, false}};
  for (size_t i = 0; i < sizeof GB / sizeof *GB; i++) {
    assert(load(GB[i].name, "wram.bin", 0, wram, sizeof wram));
    if (settled(GB[i].map) != GB[i].on)
      return fprintf(stderr, "%s: wrong\n", GB[i].name), 1;
  }

  // A battle from its first frame: the foe alone, its box sliding in, then in place a moment before the tag comes.
  struct foe_watch w = {0};
  uint32_t G = FOE_WATCH_GBA;
  clear();
  foe();
  assert(!after(&w, G, false, 60));
  for (int x = -103; x < 12; x += 5) {
    box(x);
    assert(!after(&w, G, false, 1));
  }
  box(12);
  assert(!after(&w, G, false, 10) && after(&w, G, false, 10));
  // A hit's blink and a move that redraws the foe keep it.
  off(10);
  assert(after(&w, G, false, 40));
  foe();
  assert(after(&w, G, false, 1));
  // The bag: other sprites, gone at once, and never "a game that draws it another way" now; back after it.
  clear();
  assert(!after(&w, G, false, 1) && !after(&w, G, true, 100));
  foe(), box(12);
  assert(after(&w, G, true, 20));
  // The fade out of the battle, foe and box still there.
  light(18);
  assert(!after(&w, G, false, 1));
  light(31);
  assert(after(&w, G, false, 1));
  // A catch: the foe is in the ball, its box stays up.
  off(10);
  assert(!after(&w, G, false, 60));
  // A faint: the box goes; the next foe's tag waits for its own box.
  foe();
  assert(after(&w, G, false, 1));
  off(7), off(8);
  assert(!after(&w, G, false, 1));
  box(-60);
  assert(!after(&w, G, false, 1));
  box(12);
  assert(!after(&w, G, false, 2) && after(&w, G, false, 18));
  // A game that draws its battle another way: only while its menu is open.
  w = (struct foe_watch){0};
  clear();
  assert(!after(&w, G, false, 300) && after(&w, G, true, 30) && !after(&w, G, false, 1));
  puts("foe watch ok");
  return 0;
}
