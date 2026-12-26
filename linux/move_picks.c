/* GPL-3.0, see ../NOTICE. EDIT SAVE's moves (move_picks.h). */
#include "move_picks.h"

#include "egg_moves_gen.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

int mp_list(struct save_edit *e, int species, int level, struct se_learn *out, int cap, unsigned *missing) {
  *missing = 0;
  return e->ops->learn_list ? e->ops->learn_list(e, species, level, out, cap, missing) : -1;
}

int mp_learnable(struct save_edit *e, int species, int level, uint16_t *out, int cap, bool *complete) {
  struct se_learn all[MP_CAP];
  unsigned missing = 0;
  int count = mp_list(e, species, level, all, MP_CAP, &missing), n = 0;
  *complete = count >= 0 && !missing;
  if (count < 0)
    return -1;
  for (int i = 0; i < count && n < cap; i++)
    if (all[i].level <= level)
      out[n++] = all[i].move;
  return n;
}

int mp_add(struct se_learn *out, int count, int cap, struct se_learn l) {
  if (!l.move || count >= cap)
    return count;
  for (int i = 0; i < count; i++)
    if (out[i].move == l.move)
      return count;
  out[count] = l;
  return count + 1;
}

const char *mp_how(const struct se_learn *l, char *buf, size_t n) {
  switch (l->how) {
  case SE_HOW_LEVEL:
    if (!l->level)
      return "EVOLVING";
    snprintf(buf, n, "LV %d", l->level);
    return buf;
  case SE_HOW_TM:
  case SE_HOW_HM:
    if (!l->number) /* a game that keeps TMs and tutors in one list */
      return "TM / TUTOR";
    snprintf(buf, n, "%s%02d", l->how == SE_HOW_TM ? "TM" : "HM", l->number);
    return buf;
  case SE_HOW_TUTOR:
    return "TUTOR";
  case SE_HOW_EGG:
    return "EGG";
  default:
    return "SKETCH";
  }
}

static bool here(struct save_edit *e, int move) {
  return move > 0 && move <= e->ops->move_max(e) && e->ops->move_name(e, move);
}

int mp_check(struct save_edit *e, int species, int level, int move, int *at) {
  *at = 0;
  if (!here(e, move))
    return MP_NOT_HERE;
  const char *type;
  int power, pp;
  if (e->ops->move_info && e->ops->move_info(e, move, &type, &power, &pp) && pp < 0)
    return MP_NO_PP;
  struct se_learn all[MP_CAP];
  unsigned missing = 0;
  int count = mp_list(e, species, level, all, MP_CAP, &missing);
  if (count < 0 || missing)
    return MP_OK; /* nothing to hold it to */
  for (int i = 0; i < count; i++)
    if (all[i].move == move) {
      if (all[i].level <= level)
        return MP_OK;
      *at = all[i].level;
      return MP_LATER;
    }
  return MP_NEVER;
}

int mp_problems(struct save_edit *e, const struct se_mon *now, const struct se_mon *want, struct mp_problem out[4]) {
  int n = 0;
  for (int i = 0; i < 4; i++) {
    int mv = want->moves[i], at;
    bool known = !mv;
    for (int k = 0; k < 4; k++)
      known |= now->moves[k] == mv;
    int why = known ? MP_OK : mp_check(e, want->species, want->level, mv, &at);
    if (why == MP_OK)
      continue;
    struct mp_problem *p = &out[n++];
    *p = (struct mp_problem){.slot = i, .move = mv, .why = why, .level = at};
    if (why == MP_NOT_HERE)
      snprintf(p->name, sizeof p->name, "Move %d", mv);
    else
      snprintf(p->name, sizeof p->name, "%s", e->ops->move_name(e, mv));
  }
  return n;
}

bool mp_refused(struct save_edit *e, const struct se_mon *now, const struct se_mon *want, char *err, size_t n) {
  static const struct {
    int why;
    const char *head;
  } GROUP[] = {{MP_NOT_HERE, "Not in this game"},
               {MP_LATER, "Can't learn yet"},
               {MP_NEVER, "Can't learn in this game"},
               {MP_NO_PP, "PP not known here"}};
  struct mp_problem p[4];
  int count = mp_problems(e, now, want, p);
  if (!count)
    return false;
  size_t at = 0;
  if (n)
    err[0] = 0;
  for (size_t g = 0; g < sizeof GROUP / sizeof *GROUP; g++) {
    bool first = true;
    for (int i = 0; i < count && at < n; i++) {
      if (p[i].why != GROUP[g].why)
        continue;
      char level[24] = "";
      if (p[i].why == MP_LATER)
        snprintf(level, sizeof level, " (level %d)", p[i].level);
      at += (size_t)snprintf(err + at, n - at, "%s%s%s%s%s", first && at ? ". " : "", first ? GROUP[g].head : "",
                             first ? ": " : ", ", p[i].name, level);
      first = false;
    }
  }
  return true;
}

void mp_keep_rest(const struct se_mon *now, struct se_mon *want, const struct mp_problem *p, int count) {
  for (int i = 0; i < count; i++)
    want->moves[p[i].slot] = want->ppUps[p[i].slot] = 0;
  for (int i = 0; i < count; i++)
    for (int k = 0; k < 4 && !want->moves[p[i].slot]; k++) {
      int from = (p[i].slot + k) % 4, mv = now->moves[from];
      bool there = !mv;
      for (int j = 0; j < 4; j++)
        there |= want->moves[j] == mv;
      if (!there)
        want->moves[p[i].slot] = mv, want->ppUps[p[i].slot] = now->ppUps[from];
    }
  /* The moves close up, as the game keeps them. */
  int n = 0;
  for (int i = 0; i < 4; i++)
    if (want->moves[i]) {
      int mv = want->moves[i], ups = want->ppUps[i];
      want->moves[i] = want->ppUps[i] = 0;
      want->moves[n] = mv, want->ppUps[n++] = ups;
    }
}

static unsigned le16(const uint8_t *p) { return p[0] | (unsigned)p[1] << 8; }

/* A table starts with Bulbasaur's run, then Charmander's. */
static bool egg_table_at(const uint8_t *rom, size_t size, size_t at, int lastMove) {
  if (le16(rom + at) != 20001)
    return false;
  size_t p = at + 2;
  int k = 0;
  while (p + 2 < size && k < 12 && le16(rom + p) && (int)le16(rom + p) <= lastMove)
    p += 2, k++;
  return k >= 2 && le16(rom + p) == 20004;
}

uint32_t mp_egg_table(const uint8_t *rom, size_t size, int lastMove, bool first) {
  uint32_t found[8];
  int count = 0, best = -1;
  for (size_t at = 2; at + 64 < size && count < 8; at += 2)
    if (egg_table_at(rom, size, at, lastMove))
      found[count++] = (uint32_t)at;
  /* Pointed at from the code: a word holding its address. The last one, should the old table still be named too. */
  for (size_t at = 0; count && at + 4 <= size; at += 4) {
    if (rom[at + 3] != 8 && rom[at + 3] != 9)
      continue;
    uint32_t to = (le16(rom + at) | (uint32_t)le16(rom + at + 2) << 16) - 0x08000000u;
    for (int i = best + 1; i < count; i++)
      if (found[i] == to)
        best = i;
  }
  return best >= 0 ? found[best] : first && count ? found[0] : 0;
}

int mp_egg_run(const uint8_t *rom, size_t size, uint32_t table, int species, uint16_t *out, int cap, bool *retail) {
  *retail = false;
  if (!table)
    return 0;
  size_t p = table;
  for (; p + 2 <= size && p < table + 16000u && le16(rom + p) != 0xFFFF; p += 2)
    if (le16(rom + p) == 20000u + (unsigned)species)
      break;
  if (p + 2 > size || p >= table + 16000u || le16(rom + p) == 0xFFFF)
    return 0;
  const size_t last = sizeof RETAIL_EGG_MOVES / sizeof *RETAIL_EGG_MOVES - 1;
  size_t r = 0;
  while (r < last && RETAIL_EGG_MOVES[r] != 20000 + species)
    r++;
  bool same = r < last;
  int n = 0;
  for (p += 2, r++; p + 2 <= size && le16(rom + p) <= 20000; p += 2, r++) {
    same = same && r < last && RETAIL_EGG_MOVES[r] == le16(rom + p);
    if (n < cap)
      out[n++] = (uint16_t)le16(rom + p);
  }
  *retail = same && RETAIL_EGG_MOVES[r] > 20000;
  return n;
}

bool mp_replaced(const char *name, const char *retailName, const uint16_t *own, int count, const uint16_t *retail,
                 int retailCount) {
  size_t i = 0;
  while (name[i] && tolower((unsigned char)name[i]) == tolower((unsigned char)retailName[i]))
    i++;
  if (!name[i] && !retailName[i])
    return false;
  int same = 0;
  for (int k = 0; k < count; k++) {
    bool there = false;
    for (int r = 0; r < retailCount; r++)
      there |= (retail[r] & 0x1FF) == own[k];
    same += there;
  }
  return same * 2 < count || !count;
}
