/* SECOND SCREEN's state (second_screen.h): the game's PARTY, BAG, GUIDE facts and battle card as one JSON object, from
 * the same read the wings draw (struct pd_snapshot) and the battle card's own data (battle_cards.h), with the look's
 * colours so the page wears the same theme. Names are the game's own; SPOILERS hide what the wings hide.
 * GPL-3.0, see ../NOTICE. */
#ifndef POCKET_SECOND_SCREEN_JSON_H
#define POCKET_SECOND_SCREEN_JSON_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

struct pd_game;
struct pd_snapshot;
struct battle_card_info;

/* Writes the JSON into OUT (NUL-ended) and returns its length; 0 when SIZE is too small for even the short form.
 * CARD may be NULL (no battle card); SEQ counts the reads so the page can tell a fresh one. With too much to fit,
 * the short form: the game, the look and "ok":false. */
size_t second_screen_json(char *out, size_t size, const struct pd_game *g, const struct pd_snapshot *s,
                          const struct battle_card_info *card, int seq);

#ifdef __cplusplus
}
#endif
#endif
