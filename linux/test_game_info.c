/* Game info (game_info.h): plain names, finding a game by the name the list shows, and the entries' own checks. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "game_info.h"

int main(void) {
  char p[64];
  game_info_plain("Pokémon Radical Red", p, sizeof p);
  assert(!strcmp(p, "radicalred"));
  game_info_plain("POKEMON Emerald Version", p, sizeof p);
  assert(!strcmp(p, "emeraldversion"));
  game_info_plain("Pokemon", p, sizeof p); // only the word: kept
  assert(!strcmp(p, "pokemon"));
  game_info_plain("Ash Gray (v4.5.3)", p, sizeof p);
  assert(!strcmp(p, "ashgrayv453"));
  const struct game_info *g = game_info_find("Pokémon Radical Red");
  assert(g && !strcmp(g->id, "radical_red") && !strcmp(g->difficulty, "Hardcore"));
  assert(game_info_find("Pokémon Unbound") && game_info_find("Pokemon LeafGreen"));
  assert(!game_info_find("Some Game Nobody Wrote Up"));
  assert(!game_info_find(""));
  assert(game_info_count() >= 10);
  for (int i = 0; i < game_info_count(); i++) {
    const struct game_info *e = game_info_at(i);
    assert(e->synopsis[0] && e->names[0] && e->region[0]);
    assert(strlen(e->synopsis) < 420); // Home's card shows its first 4 lines
    assert(game_info_find(e->names[0]) == e);
  }
  puts("game info ok");
  return 0;
}
