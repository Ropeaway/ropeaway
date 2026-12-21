/* GPL-3.0, see ../NOTICE. Names read from the cart (pd_rom_text.c): a made-up ROM with Crestfall's expansion tables and
 * Mercury's CFRU tables where their descriptors say, read back as species, types, gender ratios, moves, items and map
 * sections, and the European letters of the Gen 3 charset. */
#include "pd_game.h"
#include "pd_rom_text.h"
#include "pd_tables.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROM_SIZE (32u << 20)
static uint8_t *rom;

static uint8_t *at(uint32_t a) { return rom + (a - 0x08000000u); }
static void put32(uint32_t a, uint32_t v) {
  for (int i = 0; i < 4; i++)
    at(a)[i] = (uint8_t)(v >> (8 * i));
}
static void put16(uint32_t a, unsigned v) { at(a)[0] = (uint8_t)v, at(a)[1] = (uint8_t)(v >> 8); }

// ASCII letters and spaces in the Gen 3 charset, ended with 0xFF.
static void text(uint32_t a, const char *s) {
  uint8_t *p = at(a);
  for (; *s; s++)
    *p++ = *s == ' ' ? 0x00 : *s >= 'a' ? (uint8_t)(0xD5 + *s - 'a') : (uint8_t)(0xBB + *s - 'A');
  *p = 0xFF;
}

static struct pd_game game(const char *sha1) {
  struct pd_game g;
  memset(&g, 0, sizeof g);
  g.rom = rom;
  g.romSize = ROM_SIZE;
  snprintf(g.sha1, sizeof g.sha1, "%s", sha1);
  return g;
}

static void expansion(void) {
  const struct pd_rom_text_desc *d = &pd_rom_text_crestfall;
  memset(rom, 0, ROM_SIZE);
  uint32_t strings = 0x09F00000u;
  // Species 3: its name in gSpeciesInfo, types 12 / 3, gender ratio 31.
  uint32_t sp = d->speciesBase + 3 * 0x108;
  text(sp + 0x2C, "Fernkit");
  at(sp)[6] = 12, at(sp)[7] = 3, at(sp)[0x12] = 31;
  // Move 7: its name behind a pointer, type 10 and power 40 packed in the u16 at +0x0A.
  text(strings, "Ember Hop");
  put32(d->movesBase + 7 * (uint32_t)d->moveStride, strings);
  put16(d->movesBase + 7 * (uint32_t)d->moveStride + 0x0A, 10 | 40 << 7);
  // Item 5 and map section 2, each behind a pointer.
  text(strings + 0x40, "Shiny Pebble");
  put32(d->itemsBase + 5 * 0x30 + 0x14, strings + 0x40);
  text(strings + 0x80, "Allenwood");
  put32(d->sectionsBase + 2 * 8 + 4, strings + 0x80);
  // A pointer past the ROM's end and one at a string with no end are skipped.
  put32(d->itemsBase + 6 * 0x30 + 0x14, 0x0A000000u);
  memset(at(strings + 0xC0), 0xBB, 64);
  put32(d->itemsBase + 7 * 0x30 + 0x14, strings + 0xC0);

  struct pd_config base;
  memset(&base, 0, sizeof base);
  base.speciesMask = 0x7FF;
  struct pd_game g = game("42ea70a45ab67dd4c4ed5629eff7f13404b7650d");
  const struct pd_config *cfg = pd_rom_text_config(&g, &base, d);
  assert(cfg != &base && cfg->text && cfg->speciesMask == 0x7FF);
  g.cfg = cfg;
  char buf[64];
  assert(!strcmp(pd_species_name(&g, 3, buf, sizeof buf), "Fernkit"));
  assert(!strcmp(pd_species_name(&g, 4, buf, sizeof buf), "#4"));
  int t1, t2;
  pd_species_type_pair(&g, 3, &t1, &t2);
  assert(t1 == 12 && t2 == 3);
  assert(pd_gender_ratio(&g, 3) == 31);
  assert(!strcmp(pd_move_name(&g, 7, buf, sizeof buf), "Ember Hop"));
  assert(pd_move_type(&g, 7) == 10 && pd_move_power(&g, 7) == 40);
  assert(cfg->text->items[5] && !strcmp(cfg->text->items[5], "Shiny Pebble"));
  assert(!cfg->text->items[6] && !cfg->text->items[7]);
  assert(cfg->text->mapsecs[2] && !strcmp(cfg->text->mapsecs[2], "Allenwood"));
  // Expansion's type names (FAIRY is one of them).
  assert(cfg->text->typeNames && cfg->text->typeNamesCount >= 19);
  // The same ROM asked again (the grid's scan, then the game): the same tables.
  assert(pd_rom_text_config(&g, &base, d) == cfg);
}

static void mercury(void) {
  const struct pd_rom_text_desc *d = &pd_rom_text_mercury;
  memset(rom, 0, ROM_SIZE);
  // Species 2: an 11-byte name, 28-byte base stats (types +6 / +7, gender +0x10).
  text(d->speciesBase + 2 * 11, "GLIMMOTH");
  uint32_t st = 0x0976DFBCu + 2 * 28;
  at(st)[0] = 45, at(st)[6] = 23, at(st)[7] = 2, at(st)[0x10] = 127;
  // Move 9: a 13-byte name, its battle data (power +1, type +2).
  text(d->movesBase + 9 * 13, "MOON FLASH");
  at(0x09E0326Fu + 9 * 12)[1] = 80, at(0x09E0326Fu + 9 * 12)[2] = 23;
  // Item 4: its name first, its own id at +0x0E; item 8's id doesn't match, so it's skipped.
  text(d->itemsBase + 4 * 44, "LUCKY SEED");
  put16(d->itemsBase + 4 * 44 + 0x0E, 4);
  text(d->itemsBase + 8 * 44, "NOT AN ITEM");
  put16(d->itemsBase + 8 * 44 + 0x0E, 9);
  // Map section 0x60: the ninth pointer from 0x58.
  text(0x09F00000u, "SILBERSTADT");
  put32(d->sectionsBase + (0x60 - 0x58) * 4, 0x09F00000u);

  struct pd_config base;
  memset(&base, 0, sizeof base);
  struct pd_game g = game("f86c0228dd40a8408b5fb98f14dbd8db1cbc4007");
  const struct pd_config *cfg = pd_rom_text_config(&g, &base, d);
  assert(cfg != &base && cfg->text);
  g.cfg = cfg;
  char buf[64];
  assert(!strcmp(pd_species_name(&g, 2, buf, sizeof buf), "GLIMMOTH"));
  int t1, t2;
  pd_species_type_pair(&g, 2, &t1, &t2);
  assert(t1 == 23 && t2 == 2);
  assert(pd_gender_ratio(&g, 2) == 127);
  assert(!strcmp(pd_move_name(&g, 9, buf, sizeof buf), "MOON FLASH"));
  assert(pd_move_power(&g, 9) == 80 && pd_move_type(&g, 9) == 23);
  assert(!strcmp(cfg->text->items[4], "LUCKY SEED") && !cfg->text->items[8]);
  assert(!strcmp(cfg->text->mapsecs[0x60], "SILBERSTADT"));
  // CFRU's FAIRY at 23, retail's names below it.
  assert(!strcmp(pd_type_name(&g, 23), "FAIRY"));
  assert(cfg->text->typeNames[0] && cfg->text->typeNames[0] == pd_type_names[0]);
}

// Mu Magma (expansion 1.9.1): gSpeciesInfo 0xD4 apart, the item's name inside its 0x50-byte entry.
static void mu_magma(void) {
  const struct pd_rom_text_desc *d = &pd_rom_text_mu_magma;
  memset(rom, 0, ROM_SIZE);
  uint32_t sp = d->speciesBase + 255 * 0xD4;
  text(sp + 0x2C, "Cinderchick");
  at(sp)[6] = 11, at(sp)[7] = 11, at(sp)[0x12] = 31;
  text(0x09F00000u, "Peck");
  put32(d->movesBase + 64 * 0x34, 0x09F00000u);
  put16(d->movesBase + 64 * 0x34 + 0x0A, 3 | 35 << 7);
  text(d->itemsBase + 28 * 0x50 + 0x14, "Fizz Tonic");

  struct pd_config base;
  memset(&base, 0, sizeof base);
  struct pd_game g = game("8d864746d3769b1f16308ada6294903184841de5");
  const struct pd_config *cfg = pd_rom_text_config(&g, &base, d);
  assert(cfg != &base && cfg->text);
  g.cfg = cfg;
  char buf[64];
  assert(!strcmp(pd_species_name(&g, 255, buf, sizeof buf), "Cinderchick"));
  int t1, t2;
  pd_species_type_pair(&g, 255, &t1, &t2);
  assert(t1 == 11 && t2 == 11);
  assert(!strcmp(pd_move_name(&g, 64, buf, sizeof buf), "Peck"));
  assert(pd_move_power(&g, 64) == 35 && pd_move_type(&g, 64) == 3);
  assert(!strcmp(cfg->text->items[28], "Fizz Tonic") && !cfg->text->items[29]);
}

// Generation 3 Evolved v1.1.3 (expansion 1.16.3): gMovesInfo 0x48 apart, items behind pointers.
static void gen3_evolved_v1_1_3(void) {
  const struct pd_rom_text_desc *d = &pd_rom_text_gen3_evolved_v1_1_3;
  memset(rom, 0, ROM_SIZE);
  text(d->speciesBase + 252 * 0x108 + 0x2C, "Leafling");
  text(0x09F00000u, "Peck");
  put32(d->movesBase + 64 * 0x48, 0x09F00000u);
  put16(d->movesBase + 64 * 0x48 + 0x0A, 3 | 35 << 7);
  text(0x09F00040u, "Fizz Tonic");
  put32(d->itemsBase + 28 * 0x30 + 0x14, 0x09F00040u);
  struct pd_config base;
  memset(&base, 0, sizeof base);
  struct pd_game g = game("a023a48a52035131064aa0d60b61970976b9dada");
  const struct pd_config *cfg = pd_rom_text_config(&g, &base, d);
  assert(cfg != &base && cfg->text);
  g.cfg = cfg;
  char buf[64];
  assert(!strcmp(pd_species_name(&g, 252, buf, sizeof buf), "Leafling"));
  assert(!strcmp(pd_move_name(&g, 64, buf, sizeof buf), "Peck") && pd_move_power(&g, 64) == 35);
  assert(!strcmp(cfg->text->items[28], "Fizz Tonic"));
}

// Generation 3 Evolved v1.1.7: v1.1.3's layout at its own addresses.
static void gen3_evolved_v1_1_7(void) {
  const struct pd_rom_text_desc *d = &pd_rom_text_gen3_evolved_v1_1_7;
  memset(rom, 0, ROM_SIZE);
  text(d->speciesBase + 4 * 0x108 + 0x2C, "Emberkit");
  text(0x09F00000u, "Peck");
  put32(d->movesBase + 64 * 0x48, 0x09F00000u);
  put16(d->movesBase + 64 * 0x48 + 0x0A, 3 | 35 << 7);
  text(0x09F00040u, "Fizz Tonic");
  put32(d->itemsBase + 28 * 0x30 + 0x14, 0x09F00040u);
  struct pd_config base;
  memset(&base, 0, sizeof base);
  struct pd_game g = game("3ea196b323a062dc61d9ae6880110299b20596c0");
  const struct pd_config *cfg = pd_rom_text_config(&g, &base, d);
  assert(cfg != &base && cfg->text);
  g.cfg = cfg;
  char buf[64];
  assert(!strcmp(pd_species_name(&g, 4, buf, sizeof buf), "Emberkit"));
  assert(!strcmp(pd_move_name(&g, 64, buf, sizeof buf), "Peck") && pd_move_power(&g, 64) == 35);
  assert(!strcmp(cfg->text->items[28], "Fizz Tonic"));
}

// Tourmaline: Mercury's fixed-width names with its own strides, Emerald's gRegionMapEntries and the cart's type names.
static void tourmaline(void) {
  const struct pd_rom_text_desc *d = &pd_rom_text_tourmaline;
  memset(rom, 0, ROM_SIZE);
  text(d->speciesBase + 498 * 11, "Emberhog");
  uint32_t st = d->statsBase + 498 * 36;
  at(st)[0] = 65, at(st)[6] = 10, at(st)[7] = 18, at(st)[0x10] = 31;
  text(d->movesBase + 33 * 13, "Bump");
  at(d->battleBase + 33 * 24)[2] = 40, at(d->battleBase + 33 * 24)[4] = 18;
  text(d->itemsBase + 28 * 52, "Fizz Tonic");
  put16(d->itemsBase + 28 * 52 + 0x0E, 28);
  text(0x09F00000u, "Seaside Town");
  put32(d->sectionsBase + 3 * 8 + 4, 0x09F00000u);
  text(d->typeNamesBase + 18 * 7, "FAIRY");
  text(d->typeNamesBase + 10 * 7, "FIRE");

  struct pd_config base;
  memset(&base, 0, sizeof base);
  struct pd_game g = game("8879916a227b4ddc5bdc415ef3217cbf67d9e055");
  const struct pd_config *cfg = pd_rom_text_config(&g, &base, d);
  assert(cfg != &base && cfg->text);
  g.cfg = cfg;
  char buf[64];
  assert(!strcmp(pd_species_name(&g, 498, buf, sizeof buf), "Emberhog"));
  int t1, t2;
  pd_species_type_pair(&g, 498, &t1, &t2);
  assert(t1 == 10 && t2 == 18);
  assert(pd_gender_ratio(&g, 498) == 31);
  assert(!strcmp(pd_move_name(&g, 33, buf, sizeof buf), "Bump"));
  assert(pd_move_power(&g, 33) == 40 && pd_move_type(&g, 33) == 18);
  assert(!strcmp(cfg->text->items[28], "Fizz Tonic"));
  assert(!strcmp(cfg->text->mapsecs[3], "Seaside Town"));
  assert(!strcmp(pd_type_name(&g, 18), "FAIRY") && !strcmp(pd_type_name(&g, 10), "FIRE"));
}

static void charset(void) {
  char out[64];
  // "Bär", "Æ"-free European letters: B ä r, then É c o l e.
  const uint8_t baer[] = {0xBC, 0xF4, 0xE6, 0xFF};
  assert(pd_rom_text_decode(baer, sizeof baer, out, sizeof out) && !strcmp(out, "Bär"));
  const uint8_t ecole[] = {0x06, 0xD7, 0xE3, 0xE0, 0xD9, 0xFF};
  assert(pd_rom_text_decode(ecole, sizeof ecole, out, sizeof out) && !strcmp(out, "École"));
  // No end, a byte the charset doesn't hold, no letter: not a name.
  const uint8_t open[] = {0xBB, 0xBC};
  assert(!pd_rom_text_decode(open, sizeof open, out, sizeof out));
  const uint8_t odd[] = {0xBB, 0x40, 0xFF};
  assert(!pd_rom_text_decode(odd, sizeof odd, out, sizeof out));
  const uint8_t digits[] = {0xA2, 0xA3, 0xFF};
  assert(!pd_rom_text_decode(digits, sizeof digits, out, sizeof out));
}

int main(void) {
  rom = calloc(1, ROM_SIZE);
  assert(rom);
  charset();
  expansion();
  mercury();
  tourmaline();
  mu_magma();
  gen3_evolved_v1_1_3();
  gen3_evolved_v1_1_7();
  free(rom);
  puts("rom-text: ok");
  return 0;
}
