/* WORKS on a game's card (game_works.h): the row's words, and a GBA cart no table knows gets only what any GBA game
 * has (DAY AND NIGHT), a Game Boy one nothing. */
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "game_works.h"
#include "pd_game.h"

int main(void) {
  char s[160];
  game_works_text(0, s, sizeof s);
  assert(!strcmp(s, ""));
  game_works_text(1u << WORKS_EXPAND | 1u << WORKS_INSTANT_TEXT | 1u << WORKS_DAY_NIGHT, s, sizeof s);
  assert(!strcmp(s, "EXPAND, INSTANT TEXT, DAY AND NIGHT"));
  game_works_text(1u << WORKS_AUTO_RUN | 1u << WORKS_REUSABLE_TMS, s, 12); // cut at the last whole name
  assert(!strcmp(s, "AUTO-RUN"));
  assert(!strcmp(game_works_name(WORKS_REUSABLE_TMS), "REUSABLE TMS"));

  size_t len = 0x10000;
  uint8_t *rom = calloc(1, len);
  assert(rom);
  struct pd_game g;
  memset(&g, 0, sizeof g);
  rom[0xB2] = 0x96; // a GBA header's fixed byte
  assert(game_works_of(&g, rom, len) == 1u << WORKS_DAY_NIGHT);
  g.guide = PD_GUIDE_UNBOUND; // its own day and night, its own TMs that never run out
  assert(game_works_of(&g, rom, len) == 1u << WORKS_REUSABLE_TMS);
  rom[0xB2] = 0;
  g.guide = 0;
  assert(game_works_of(&g, rom, len) == 0);
  assert(game_works_of(&g, NULL, 0) == 0);
  free(rom);
  return 0;
}
