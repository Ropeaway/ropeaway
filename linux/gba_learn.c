/* GPL-3.0, see ../NOTICE. A GBA hack's TM / HM lists (gba_learn.h). */
#include "gba_learn.h"

#include <string.h>

static unsigned le16(const uint8_t *p) { return p[0] | (unsigned)p[1] << 8; }

/* The ROM offset the word at AT points to, 0 when it's no pointer into the ROM. */
static uint32_t target(const uint8_t *rom, size_t size, size_t at) {
  if (rom[at + 3] != 8 && rom[at + 3] != 9)
    return 0;
  uint32_t to = (le16(rom + at) | (uint32_t)le16(rom + at + 2) << 16) - 0x08000000u;
  return to < size ? to : 0;
}

static int bits(const uint8_t *p, int bytes) {
  int n = 0;
  for (int i = 0; i < bytes; i++)
    for (unsigned v = p[i]; v; v &= v - 1)
      n++;
  return n;
}

/* COUNT moves the game has, few of them twice, the last eight HMs: Cut and Fly, then mostly retail's in any order (CFRU
 * games trade Flash or Dive for another). */
static bool moves_at(const uint8_t *rom, size_t size, uint32_t at, int count, int lastMove) {
  if (at & 1 || at + 2u * (unsigned)count > size)
    return false;
  const uint8_t *p = rom + at, *hm = p + 2 * (count - 8);
  if (le16(hm) != 15 || le16(hm + 2) != 19)
    return false;
  static const unsigned HM[] = {57, 70, 148, 249, 127, 291};
  int known = 0, twice = 0;
  for (int i = 2; i < 8; i++)
    for (int k = 0; k < 6; k++)
      known += le16(hm + 2 * i) == HM[k];
  for (int i = 0; i < count; i++) {
    if (!le16(p + 2 * i) || (int)le16(p + 2 * i) > lastMove)
      return false;
    for (int k = 0; k < i; k++)
      twice += le16(p + 2 * k) == le16(p + 2 * i);
  }
  return known >= 4 && twice <= count / 10;
}

/* A row of COUNT bits for each of retail's 251 first species at least: nothing before the first, no bits past the last
 * machine, most species taught something, no two alike in the main, and next to nothing for those that learn no TMs
 * (Caterpie to Kakuna, Magikarp, Ditto, Wobbuffet, Smeargle: a hack may have put another in some of their slots). */
static bool learnsets_at(const uint8_t *rom, size_t size, uint32_t at, int count) {
  static const uint8_t ZERO[16] = {0};
  static const int FEW[] = {10, 11, 13, 14, 129, 132, 202, 235};
  const int row = (count + 63) / 64 * 8;
  if (at & 3 || at + 412u * (unsigned)row > size || memcmp(rom + at, ZERO, (size_t)row))
    return false;
  /* Most pointers lead to something else: the first three and Mew always learn some, which tells it at once. */
  static const int SOME[] = {1, 2, 3, 151};
  for (size_t i = 0; i < sizeof SOME / sizeof *SOME; i++)
    if (bits(rom + at + SOME[i] * row, row) < 5)
      return false;
  int taught = 0, few = 0, changes = 0;
  long total = 0;
  for (int s = 1; s <= 251; s++) {
    const uint8_t *p = rom + at + s * row;
    if (count == 58 && p[7] & 0xFC)
      return false;
    int n = bits(p, row);
    taught += n > 0;
    total += n;
    changes += memcmp(p, p - row, (size_t)row) != 0;
  }
  for (size_t i = 0; i < sizeof FEW / sizeof *FEW; i++)
    few += bits(rom + at + FEW[i] * row, row) <= 3;
  const int mew = bits(rom + at + 151 * row, row);
  return taught >= 180 && changes >= 150 && total >= 251 * 5 && total <= 251L * count * 7 / 10 &&
         few + (mew * 10 >= count * 9 ? 2 : 0) >= 4;
}

bool gba_find_machines(const uint8_t *rom, size_t size, int lastMove, struct gba_machines *out) {
  static const int COUNTS[] = {58, 128};
  uint32_t moves[2] = {0, 0}, sets[2] = {0, 0};
  memset(out, 0, sizeof *out);
  /* The last found of each: a hack that moved a table put it past the old one, should both still be named. */
  for (size_t at = 0; at + 4 <= size; at += 4) {
    uint32_t to = target(rom, size, at);
    if (!to)
      continue;
    for (int k = 0; k < 2; k++) {
      if (to > moves[k] && moves_at(rom, size, to, COUNTS[k], lastMove))
        moves[k] = to;
      if (to > sets[k] && learnsets_at(rom, size, to, COUNTS[k]))
        sets[k] = to;
    }
  }
  const int k = moves[1] && sets[1] ? 1 : 0;
  if (!moves[k] || !sets[k])
    return false;
  *out = (struct gba_machines){.moves = moves[k], .learnsets = sets[k], .count = COUNTS[k], .tms = COUNTS[k] - 8};
  return true;
}

bool gba_machine_fits(const uint8_t *rom, size_t size, const struct gba_machines *t, int species, int i) {
  const uint32_t at = t->learnsets + (uint32_t)species * (t->count == 58 ? 8u : 16u) + (uint32_t)i / 8;
  return species > 0 && i >= 0 && i < t->count && at < size && rom[at] >> (i % 8) & 1;
}

int gba_machine_move(const uint8_t *rom, const struct gba_machines *t, int i) {
  return (int)le16(rom + t->moves + 2 * i);
}

bool gba_pointed_at(const uint8_t *rom, size_t size, uint32_t at) {
  for (size_t w = 0; at && w + 4 <= size; w += 4)
    if (target(rom, size, w) == at)
      return true;
  return false;
}
