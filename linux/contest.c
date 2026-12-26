/* GPL-3.0, see ../NOTICE. EDIT SAVE's contest stats (contest.h). */
#include "contest.h"

#include <stdio.h>

#define EVERSTONE_G3 195
#define EVERSTONE 229 /* Gen 4 on */

const char *ct_name(int stat) {
  static const char *const NAMES[SE_CONTEST] = {"COOL", "BEAUTY", "CUTE", "SMART", "TOUGH", "SHEEN"};
  return stat >= 0 && stat < SE_CONTEST ? NAMES[stat] : "";
}

int ct_beauty(struct save_edit *e, int species, bool *national) {
  bool waits = false;
  int need = e && e->ops->evo_beauty && species > 0 ? e->ops->evo_beauty(e, species, &waits) : 0;
  if (need < 1 || need > 255)
    need = 0;
  if (national)
    *national = need && waits;
  return need;
}

int ct_state(struct save_edit *e, const struct se_mon *m, int *need) {
  bool national;
  *need = m->contest && !m->egg ? ct_beauty(e, m->species, &national) : 0;
  if (!*need)
    return CT_NONE;
  if (m->level >= 100)
    return CT_LEVEL_100;
  if (m->held == (e->ops->gen3 ? EVERSTONE_G3 : EVERSTONE))
    return CT_EVERSTONE;
  if (national)
    return CT_NATIONAL;
  return m->contestStats[SE_BEAUTY] < *need ? CT_LOW : CT_READY;
}

void ct_hint(int state, int need, char *out, size_t n) {
  out[0] = 0;
  switch (state) {
  case CT_LEVEL_100:
    snprintf(out, n, "It can't evolve: it's at level 100, so it won't level up again.");
    break;
  case CT_EVERSTONE:
    snprintf(out, n, "It won't evolve while it holds an Everstone.");
    break;
  case CT_NATIONAL:
    snprintf(out, n, "This game stops its evolution until you have the National Dex.");
    break;
  case CT_LOW:
    snprintf(out, n, "Evolves at a level up once BEAUTY is %d or more.", need);
    break;
  case CT_READY:
    snprintf(out, n, "Evolves at its next level up.");
    break;
  default:
    break;
  }
}

bool ct_allowed(const struct se_mon *want, char *err, size_t n) {
  for (int i = 0; want->contest && i < SE_CONTEST; i++)
    if (want->contestStats[i] < 0 || want->contestStats[i] > 255) {
      if (err && n)
        snprintf(err, n, "A contest stat goes from 0 to 255");
      return false;
    }
  return true;
}
