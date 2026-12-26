/* GPL-3.0, see ../NOTICE. EDIT SAVE's contest stats, the same for every game: their names and limits, and whether a
 * Pokemon that evolves by its BEAUTY is ready to, or what stops it. */
#ifndef POCKET_CONTEST_H
#define POCKET_CONTEST_H
#include "save_edit.h"

#ifdef __cplusplus
extern "C" {
#endif

/* "COOL" to "SHEEN" (SE_COOL ..), "" for no such stat. */
const char *ct_name(int stat);
/* The BEAUTY that makes SPECIES evolve at a level up in this game; 0 when it doesn't evolve that way or can't be told.
 * NATIONAL (NULL = not asked): the game stops the evolution until its National Dex, which this save hasn't got yet. */
int ct_beauty(struct save_edit *e, int species, bool *national);

/* How near M is to evolving by its beauty: it doesn't evolve that way, something stops it whatever its beauty (it's at
 * level 100, it holds an Everstone, there's no National Dex yet), it needs more BEAUTY, or it's ready. */
enum { CT_NONE, CT_LEVEL_100, CT_EVERSTONE, CT_NATIONAL, CT_LOW, CT_READY };
int ct_state(struct save_edit *e, const struct se_mon *m, int *need);
/* What a CT_* state says to the player ("" for CT_NONE). */
void ct_hint(int state, int need, char *out, size_t n);
/* False with why when one of WANT's contest stats isn't 0 to 255. */
bool ct_allowed(const struct se_mon *want, char *err, size_t n);

#ifdef __cplusplus
}
#endif
#endif
