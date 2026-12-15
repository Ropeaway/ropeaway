/* SECOND SCREEN's state (second_screen.h): the game's PARTY, BAG, GUIDE facts and battle card as one JSON object, from
 * the same read the wings draw (struct pd_snapshot) and the battle card's own data (battle_cards.h), with the look's
 * colours so the page wears the same theme. Names are the game's own; SPOILERS hide what the wings hide.
 * GPL-3.0, see ../NOTICE. */
#ifndef POCKET_SECOND_SCREEN_JSON_H
#define POCKET_SECOND_SCREEN_JSON_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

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

/* The writer every game's state shares (this one, and the DS companion's: dsperate/second_screen_ds.cpp). Once a write
 * doesn't fit, FULL is set and the rest are dropped. */
struct ss_out {
  char *p;
  size_t size, n;
  bool full;
};
void ss_put(struct ss_out *o, const char *fmt, ...);
/* "key":"text" (escaped), with a comma before it unless FIRST. */
void ss_put_str(struct ss_out *o, const char *key, const char *text, bool first);
void ss_put_color(struct ss_out *o, const char *key, uint32_t rgb, bool first);
/* ,"kinds":[{"n":"NAME","c":"#rrggbb"},...]: T1 and T2 (PD_TYPE_NONE for none; G NULL: a DS game's numbering). */
void ss_put_kinds(struct ss_out *o, const struct pd_game *g, int t1, int t2);
/* The whole object: {"v":1,"seq":SEQ,"game":TITLE,"look":{...},"ok":OK and what BODY adds (each field with a comma
 * before it; BODY may be NULL)}. With too much to fit, the short form with "ok":false. Returns its length (0: SIZE too
 * small). */
size_t second_screen_json_frame(char *out, size_t size, const char *title, int seq, bool ok,
                                void (*body)(struct ss_out *, void *), void *ctx);

#ifdef __cplusplus
}
#endif
#endif
