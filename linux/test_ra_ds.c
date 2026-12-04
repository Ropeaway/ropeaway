/* GPL-3.0, see ../NOTICE. RetroAchievements on DS games (ra.c): the cart hash rcheevos' rc_hash_nintendo_ds makes, and
 * RA's DS memory map over the console's main RAM and data TCM. */
#include "ra.h"
#include "pd_menu.h"
#include "pd_new.h"
#include "../3ds/desktop/pd_png.h"
#include "pd_style.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void put32(uint8_t *p, uint32_t v) {
  p[0] = (uint8_t)v;
  p[1] = (uint8_t)(v >> 8);
  p[2] = (uint8_t)(v >> 16);
  p[3] = (uint8_t)(v >> 24);
}

/* A stand-in cart: every byte (i * 7 + i / 251) & 255, with a header naming ARM9 at 0x4000 (0x1234 bytes), ARM7 at
 * 0x8000 (0x800 bytes) and the icon block at [icon]. */
static uint8_t *cart(size_t size, uint32_t icon) {
  uint8_t *rom = malloc(size);
  assert(rom);
  for (size_t i = 0; i < size; i++)
    rom[i] = (uint8_t)((i * 7 + i / 251) & 255);
  memcpy(rom, "TESTCART", 8);
  put32(rom + 0x20, 0x4000);
  put32(rom + 0x2C, 0x1234);
  put32(rom + 0x30, 0x8000);
  put32(rom + 0x3C, 0x800);
  put32(rom + 0x68, icon);
  return rom;
}

static void test_hash(void) {
  char h[33];
  // Expected values from Python's hashlib over the same bytes, read as rcheevos reads them (rcheevos' order: 0x160 header bytes,
  // ARM9, ARM7, 0xA00 icon bytes zero-padded past the file's end).
  uint8_t *rom = cart(0x10000, 0xA000);
  assert(ra_ds_hash(rom, 0x10000, h));
  assert(!strcmp(h, "45672159c23888ac7176e76fb0a6a55c"));
  // The icon block running past the end: zeros.
  put32(rom + 0x68, 0xF800);
  assert(ra_ds_hash(rom, 0x10000, h));
  assert(!strcmp(h, "5258af04f50f352dad2c1e6c421e9296"));
  // Too much code: not a DS cart.
  put32(rom + 0x2C, 15u << 20);
  put32(rom + 0x3C, 2u << 20);
  assert(!ra_ds_hash(rom, 0x10000, h) && !h[0]);
  free(rom);
  // A SuperCard header in front: the cart after it hashes as the cart alone.
  uint8_t *plain = cart(0x10000, 0xA000), *sc = calloc(1, 0x10200);
  assert(sc);
  memcpy(sc + 512, plain, 0x10000);
  sc[0] = 0x2E, sc[3] = 0xEA, sc[0xB0] = 0x44, sc[0xB1] = 0x46, sc[0xB2] = 0x96;
  char a[33];
  assert(ra_ds_hash(plain, 0x10000, a) && ra_ds_hash(sc, 0x10200, h) && !strcmp(a, h));
  assert(!ra_ds_hash(plain, 100, h) && !ra_ds_hash(NULL, 0, h));
  free(plain);
  free(sc);
}

static void test_map(void) {
  static uint8_t ram[0x400000], dtcm[0x4000];
  for (size_t i = 0; i < sizeof ram; i++)
    ram[i] = (uint8_t)(i * 3);
  for (size_t i = 0; i < sizeof dtcm; i++)
    dtcm[i] = (uint8_t)(0xA0 + i);
  uint8_t b[16];
  // Main RAM at 0.
  assert(ra_ds_read(ram, sizeof ram, dtcm, 0x123456, b, 4) == 4 && b[0] == ram[0x123456] && b[3] == ram[0x123459]);
  // Across main RAM's end into the DSi's RAM: zeros.
  memset(b, 0xFF, sizeof b);
  assert(ra_ds_read(ram, sizeof ram, dtcm, 0x3FFFFE, b, 4) == 4);
  assert(b[0] == ram[0x3FFFFE] && b[1] == ram[0x3FFFFF] && !b[2] && !b[3]);
  // The data TCM at 0x1000000, and nothing after it.
  assert(ra_ds_read(ram, sizeof ram, dtcm, 0x1000010, b, 2) == 2 && b[0] == dtcm[0x10] && b[1] == dtcm[0x11]);
  assert(ra_ds_read(ram, sizeof ram, dtcm, 0x1003FFE, b, 4) == 2);
  assert(ra_ds_read(ram, sizeof ram, dtcm, 0x1004000, b, 1) == 0);
  // A core without its TCM shown: the read stops there.
  assert(ra_ds_read(ram, sizeof ram, NULL, 0xFFFFFE, b, 4) == 2);
  // A DSi-sized RAM still shows only the DS's 4 MiB at 0.
  assert(ra_ds_read(ram, 0x1000000, dtcm, 0x3FFFFF, b, 2) == 2 && b[0] == ram[0x3FFFFF] && !b[1]);
  // A smaller RAM stops where it ends.
  assert(ra_ds_read(ram, 0x1000, dtcm, 0xFFE, b, 4) == 2);
  assert(ra_ds_read(NULL, 0, dtcm, 0, b, 4) == 0);
}

/* The NEW tag the game list's ACCOUNT row wears (PD_MENU_NEW): the badge's green, the label still drawn, the value
 * moved past the tag; none without the marker. */
static int badge_pixels(const char *row, const char *shot) {
  static uint32_t px[480 * 270];
  struct pd_canvas c;
  pd_canvas_init(&c, 480, 270, px);
  pd_fill(&c, 0, 0, 480, 270, 0);
  const char *items[] = {PD_MENU_GROUP "RETROACHIEVEMENTS", row};
  struct pd_menu m;
  pd_menu_init(&m, "SETTINGS", items, 2);
  m.selected = 1;
  pd_menu_draw(&m, &c);
  if (shot)
    pd_png_write(shot, 480, 270, px);
  int n = 0;
  for (int i = 0; i < 480 * 270; i++)
    n += px[i] == PD_NEW_BADGE;
  return n;
}

static void test_new_row(void) {
  const char *dir = getenv("PD_RA_SHOTS");
  char a[1100], b[1100];
  snprintf(a, sizeof a, "%s/ra-account-new.png", dir ? dir : "");
  snprintf(b, sizeof b, "%s/ra-account.png", dir ? dir : "");
  int with = badge_pixels(PD_MENU_NEW "ACCOUNT\tSIGN IN", dir ? a : NULL);
  int without = badge_pixels("ACCOUNT\tSIGN IN", dir ? b : NULL);
  assert(with > 100 && without == 0);
  assert(!strcmp(pd_new_key(PD_NEW_DS_ACHIEVEMENTS), "dsachievements"));
}

int main(void) {
  test_hash();
  test_map();
  test_new_row();
  puts("ra ds ok");
  return 0;
}
