/* GPL-3.0, see ../NOTICE. EDIT SAVE's moves, the same for every game: what a Pokemon can learn now and later
 * (se_ops.learn_list), and which of the moves wanted for it can't be used, every one of them and why. */
#ifndef POCKET_MOVE_PICKS_H
#define POCKET_MOVE_PICKS_H
#include "save_edit.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MP_CAP 1024 /* room for any learn_list (Sketch's: every move) */

/* E's learn_list, -1 when it has none. */
int mp_list(struct save_edit *e, int species, int level, struct se_learn *out, int cap, unsigned *missing);
/* se_ops.learnable made from learn_list: the moves it can have by LEVEL; COMPLETE when nothing is missing. */
int mp_learnable(struct save_edit *e, int species, int level, uint16_t *out, int cap, bool *complete);
/* L added to OUT unless its move is there already or OUT is full; the new count. */
int mp_add(struct se_learn *out, int count, int cap, struct se_learn l);
/* How a move is learnt, short: "LV 13", "EVOLVING", "TM24", "HM03", "TUTOR", "EGG" or "SKETCH". */
const char *mp_how(const struct se_learn *l, char *buf, size_t n);

/* Why a move can't be used: it isn't one the game has, it's learnt at a later level, it's never learnt, or the game's
 * move table can't be read for its PP. */
enum { MP_OK, MP_NOT_HERE, MP_LATER, MP_NEVER, MP_NO_PP };
struct mp_problem {
  int slot, move, why;
  int level;     /* MP_LATER: when it learns it */
  char name[32]; /* as the game writes it, or "Move 900" */
};
/* MOVE for a SPECIES at LEVEL: MP_*, *AT the level for MP_LATER. A list that's missing some moves never says MP_LATER
 * or MP_NEVER. */
int mp_check(struct save_edit *e, int species, int level, int move, int *at);
/* The moves of WANT that can't be used, every one: the ones NOW knows already are never among them. How many. */
int mp_problems(struct save_edit *e, const struct se_mon *now, const struct se_mon *want, struct mp_problem out[4]);
/* The problems of WANT as one text for a refusal, all by name ("Not in this game: A, B. Can't learn yet: C (level
 * 33)."); false when there are none. */
bool mp_refused(struct save_edit *e, const struct se_mon *now, const struct se_mon *want, char *err, size_t n);
/* KEEP THE REST: each of WANT's moves in P goes back to one NOW knows (its own slot's first), or its slot empties. */
void mp_keep_rest(const struct se_mon *now, struct se_mon *want, const struct mp_problem *p, int count);

#ifdef __cplusplus
}
#endif
#endif
