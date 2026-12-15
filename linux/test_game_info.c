/* Game info (game_info.h): plain names, finding a game by the name the list shows, and the entries' own checks. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "game_info.h"
#include "pd_pack.h"

int main(void) {
  char p[64];
  game_info_plain("Pokémon Radical Red", p, sizeof p);
  assert(!strcmp(p, "radicalred"));
  game_info_plain("POKEMON Emerald Version", p, sizeof p);
  assert(!strcmp(p, "emeraldversion"));
  game_info_plain("Pokemon", p, sizeof p); // only the word: kept
  assert(!strcmp(p, "pokemon"));
  game_info_plain("Ash Gray (v4.5.3)", p, sizeof p);
  assert(!strcmp(p, "ashgray"));
  game_info_plain("Pokkén Tournament DX [0100B3F000BE2000][v0]", p, sizeof p);
  assert(!strcmp(p, "pokkentournamentdx"));
  // A game the list names by its file, with the version in brackets.
  assert(game_info_find("Generation 3 Evolved (v1.1.3)") && game_info_find("Pokemon - Investigations - Turnabout At Sea"));
  assert(game_info_find("Pokémon Floral Tempus") && game_info_find("Pokemon - Let’s Go Pikachu Eevee"));
  const struct game_info *g = game_info_find("Pokémon Radical Red");
  assert(g && !strcmp(g->id, "radical_red") && !strcmp(g->difficulty, "Hardcore"));
  assert(game_info_find("Pokémon Unbound") && game_info_find("Pokemon LeafGreen"));
  assert(!game_info_find("Some Game Nobody Wrote Up"));
  assert(!game_info_find(""));
  // The app's own titles carry the build's version: still the game's entry.
  assert(game_info_find("Pokémon Rhythm 1.7.0") == game_info_find("Pokemon Rhythm"));
  assert(game_info_find("Pokémon Crestfall 2.1.0") && game_info_find("Pokémon Epsilon Emerald 1.0.6"));
  assert(strcmp(game_info_find("Pokémon Heart and Soul Legends")->id, game_info_find("Pokémon Heart & Soul")->id));
  // PC fan games by their Game.ini titles, as both apps show them.
  assert(game_info_find("Pokémon Realidea System") && game_info_find("Pokémon Floral Tempus EX"));
  assert(game_info_find("Pokémon Rejuvenation 14.0") && game_info_find("Pokémon Giovanni Origins"));
  assert(game_info_find("Pokémon Keishou") && game_info_find("Fire Ash") && game_info_find("Pokemon Anil"));
  assert(game_info_count() >= 100);
  for (int i = 0; i < game_info_count(); i++) {
    const struct game_info *e = game_info_at(i);
    assert(e->synopsis[0] && e->names[0]); // region may be "": arena games and unconfirmed settings
    assert(strlen(e->synopsis) < 420); // Home's card shows its first 4 lines
    assert(game_info_find(e->names[0]) == e);
    assert(e->starters); // may be empty: not known yet
    assert(game_info_support_text(e->windows)[0] && game_info_support_text(e->android)[0]); // every game says it
  }
  // A DATA PACK's info entry: a new game, and a fix to a built-in one, both asked before the built-in list.
  const char *pack = "ropeaway-datapack 1\nserial 5\n"
                     "info brand_new\ntitle Brand New\nnames brandnew bn\nregion Somewhere\nauthor Someone\n"
                     "tags New region, QoL\nsynopsis A game the app has no entry for yet.\n"
                     "info radical_red\ntitle Radical Red\nnames radicalred\nregion Kanto\ndifficulty Hardcore\n"
                     "synopsis Fixed words.\n"
                     "info broken\ntitle Broken\nnames Not-Plain\nregion X\nsynopsis Y\n"
                     "rom b1d5feccdf9f1b2b025c5ff6062ce97134b1d0e7\ntitle T\nengine emerald\nconfig emerald_retail\n";
  struct pd_pack pk;
  assert(pd_pack_parse(pack, strlen(pack), &pk));
  assert(pk.infoCount == 2 && pk.romCount == 1 && pk.skipped == 1);
  assert(!game_info_find("Pokemon - Brand New"));
  pd_pack_active = &pk;
  const struct game_info *bn = game_info_find("Pokemon - Brand New (v1.0)");
  assert(bn && !strcmp(bn->author, "Someone") && !strcmp(bn->tags[1], "QoL") && !bn->tags[2]);
  assert(!strcmp(game_info_find("Radical Red")->synopsis, "Fixed words."));
  assert(!strcmp(game_info_find("Unbound")->id, "unbound")); // the rest stay built in
  pd_pack_active = NULL;
  assert(strcmp(game_info_find("Radical Red")->synopsis, "Fixed words."));
  pd_pack_free(&pk);
  puts("game info ok");
  return 0;
}
