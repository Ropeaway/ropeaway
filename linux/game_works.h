/* GPL-3.0, see ../NOTICE. WORKS on a game's card: the game features that work in it, read from the ROM the way the
 * game finds them when it starts (EXPAND's and the field read's tables, the text and TM code, its own day and night).
 * The companion's tabs are the COMPANION row's (game_support.h); this is the rest. The Android app's INFO shows the
 * same list (GameWorks.kt), so keep the two in step. */
#ifndef POCKET_GAME_WORKS_H
#define POCKET_GAME_WORKS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct pd_game;

enum { WORKS_EXPAND, WORKS_AUTO_RUN, WORKS_INSTANT_TEXT, WORKS_REUSABLE_TMS, WORKS_DAY_NIGHT, WORKS_COUNT };

/* The bits (1 << WORKS_*) for ROM (LEN bytes), G as pd_game_detect / identify left it (its cfg may be NULL). Pure. */
unsigned game_works_of(const struct pd_game *g, const uint8_t *rom, size_t len);
/* "EXPAND, AUTO-RUN, INSTANT TEXT" (the row's words, in WORKS_* order); "" when none. */
void game_works_text(unsigned works, char *out, size_t size);
/* One feature's name ("EXPAND"). */
const char *game_works_name(int i);
#endif
