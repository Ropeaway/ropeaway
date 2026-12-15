/* GPL-3.0, see ../NOTICE. Game info: what Home's card says about a game (synopsis, region, tags), from
 * gamedata/info/games.toml (built in by scripts/gen_game_info.py, so it works offline). */
#ifndef POCKET_GAME_INFO_H
#define POCKET_GAME_INFO_H
#include <stddef.h>

#define GAME_INFO_NAMES 12
#define GAME_INFO_TAGS 6

/* LEVEL (an entry's windows / android: "Full", "Partly", "Beta", "Play only", "Untested", "No") as Home's card says
 * it: "Full companion", "Partial companion", ... ; "" for none. */
const char *game_info_support_text(const char *level);

struct game_info {
  const char *id, *title, *kind, *system, *base, *region, *author, *version, *status, *difficulty, *creatures,
      *starters, *windows, *android, *synopsis, *checked;
  const char *names[GAME_INFO_NAMES]; // plain names that match it (game_info_plain's)
  const char *tags[GAME_INFO_TAGS];
};

/* NAME (as the game list shows it, UTF-8) made plain: lower case letters and digits only, "é" as "e", anything in
 * brackets dropped ("(v1.1.3)", "[0100...]"), a leading "pokemon" dropped ("Pokémon Radical Red" -> "radicalred"). */
void game_info_plain(const char *name, char *out, size_t size);
/* The entry for a game the list calls NAME, or NULL when there's none yet. */
const struct game_info *game_info_find(const char *name);
/* How many entries there are, and entry I. */
int game_info_count(void);
/* GI's place in the play order (gamedata/info/play_order.txt), first 0; -1 when it isn't in it. */
int game_info_play_rank(const struct game_info *gi);
const struct game_info *game_info_at(int i);

#endif
