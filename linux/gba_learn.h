/* GPL-3.0, see ../NOTICE. A GBA hack's TM / HM lists (gTMHMMoves and gTMHMLearnsets), found in its ROM by what they
 * hold and by the game's code pointing at them, so a hack that moved, changed or grew them still tells EDIT SAVE what a
 * Pokemon can be taught. */
#ifndef POCKET_GBA_LEARN_H
#define POCKET_GBA_LEARN_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct gba_machines {
  uint32_t moves, learnsets; /* offsets in the ROM; 0 = not found */
  int count, tms;            /* 58 machines (50 TMs, 8 HMs), or a CFRU game's 128 (120 TMs) */
};
/* The tables of ROM, whose moves go up to LASTMOVE; false when either isn't there for sure. */
bool gba_find_machines(const uint8_t *rom, size_t size, int lastMove, struct gba_machines *out);
/* Whether SPECIES can be taught machine I (0-based; TMS and up are HMs), and the move it teaches. */
bool gba_machine_fits(const uint8_t *rom, size_t size, const struct gba_machines *t, int species, int i);
int gba_machine_move(const uint8_t *rom, const struct gba_machines *t, int i);
/* Whether a word of ROM names the address of AT (an offset): a table the game still uses. */
bool gba_pointed_at(const uint8_t *rom, size_t size, uint32_t at);
#endif
