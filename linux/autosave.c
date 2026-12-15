/* AUTOSAVE: when to keep one, its summary file and when to ask at the start (autosave.h). GPL-3.0, see ../NOTICE. */
#include "autosave.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pocket_os.h"

bool autosave_on(bool setting, bool hardcore, bool linked) { return setting && !hardcore && !linked; }

static void note(struct autosave_watch *w, enum autosave_kind k, const char *arg) {
  if (k <= w->pending)
    return; // the bigger moment names the autosave (a badge over the area it was won in)
  w->pending = k;
  snprintf(w->pendingArg, sizeof w->pendingArg, "%s", arg ? arg : "");
}

enum autosave_kind autosave_check(struct autosave_watch *w, const struct autosave_seen *in, char *arg, size_t n) {
  if (arg && n)
    arg[0] = 0;
  if (!w->primed) {
    if (!in->valid)
      return AUTOSAVE_NONE;
    memset(w, 0, sizeof *w);
    w->primed = true;
    w->badges = in->badges;
    w->caught = in->caught;
    w->mapsec = in->mapsec;
    w->champion = in->champion;
    w->battle = in->battle;
    w->trainer = in->battle && in->trainer;
    w->saves = in->saves;
    w->lastAt = in->now ? in->now : 1; // a new area just after the start waits its gap like any other
    w->tickAt = in->now;
    return AUTOSAVE_NONE;
  }
  if (in->saves != w->saves) { // the game saved: what waited is in the save now
    w->saves = in->saves;
    w->pending = AUTOSAVE_NONE;
    w->pendingArg[0] = 0;
    w->playMs = 0;
    w->lastAt = in->now ? in->now : 1;
  }
  if (in->valid) {
    if (in->battle) {
      w->battle = true;
      w->trainer = w->trainer || in->trainer;
    } else if (w->battle) {
      if (w->trainer && in->partyAlive)
        note(w, AUTOSAVE_TRAINER, NULL);
      w->battle = w->trainer = false;
    }
    if (in->badges >= 0) {
      if (w->badges >= 0 && in->badges > w->badges)
        note(w, AUTOSAVE_BADGE, NULL);
      w->badges = in->badges;
    }
    if (in->caught >= 0) {
      if (w->caught >= 0 && in->caught > w->caught)
        note(w, AUTOSAVE_CAUGHT, in->newest);
      w->caught = in->caught;
    }
    if (in->champion && !w->champion)
      note(w, AUTOSAVE_CHAMPION, NULL);
    w->champion = in->champion;
    if (!in->battle && in->mapsec >= 0) {
      if (w->mapsec >= 0 && in->mapsec != w->mapsec && in->place && *in->place)
        note(w, AUTOSAVE_AREA, in->place);
      w->mapsec = in->mapsec;
    }
    if (!in->battle) { // play time counts on the field and in its menus (a pause, a long frame counts a second at most)
      uint32_t d = in->now - w->tickAt;
      w->playMs += d > 1000u ? 1000u : d;
    }
  }
  w->tickAt = in->now;
  if (w->playMs >= AUTOSAVE_PLAY_MS)
    note(w, AUTOSAVE_PLAYED, NULL);
  w->fieldSince = in->field && in->valid ? (w->fieldSince ? w->fieldSince : (in->now ? in->now : 1)) : 0;
  if (w->pending == AUTOSAVE_NONE || !w->fieldSince || in->now - w->fieldSince < AUTOSAVE_SETTLE_MS)
    return AUTOSAVE_NONE;
  uint32_t gap = w->pending == AUTOSAVE_AREA ? AUTOSAVE_AREA_GAP_MS : AUTOSAVE_GAP_MS;
  if (w->lastAt && in->now - w->lastAt < gap)
    return AUTOSAVE_NONE;
  w->lastAt = in->now ? in->now : 1; // tried now: a write that fails is tried again a gap later
  if (arg && n)
    snprintf(arg, n, "%s", w->pendingArg);
  return w->pending;
}

void autosave_kept(struct autosave_watch *w, uint32_t now) {
  w->pending = AUTOSAVE_NONE;
  w->pendingArg[0] = 0;
  w->playMs = 0;
  w->lastAt = now ? now : 1;
}

static const char *const KEYS[AUTOSAVE_KINDS] = {"", "PLAYED", "AREA", "CAUGHT", "TRAINER", "BADGE", "CHAMPION"};
const char *autosave_kind_key(enum autosave_kind k) { return k > 0 && k < AUTOSAVE_KINDS ? KEYS[k] : ""; }
enum autosave_kind autosave_kind_of(const char *key) {
  for (int k = 1; key && k < AUTOSAVE_KINDS; k++)
    if (!strcmp(key, KEYS[k]))
      return (enum autosave_kind)k;
  return AUTOSAVE_NONE;
}

void autosave_info_init(struct autosave_info *a) {
  memset(a, 0, sizeof *a);
  a->sum.hours = a->sum.minutes = a->sum.badges = a->sum.party = a->sum.topLevel = a->sum.dex = -1;
  a->sum.champion = -1;
}

void autosave_paths(const char *root, const char *rom, char *state, size_t sn, char *info, size_t in, char *saved,
                    size_t svn) {
  if (state && sn)
    snprintf(state, sn, "%s/states/%s.autosave.ss", root, rom);
  if (info && in)
    snprintf(info, in, "%s/states/%s.autosave.ini", root, rom);
  if (saved && svn)
    snprintf(saved, svn, "%s/states/%s.saved.ini", root, rom);
}

// Values keep to one line: a line break would start a key of its own.
static void put(FILE *f, const char *key, const char *value) {
  fprintf(f, "%s=", key);
  for (const char *p = value; p && *p; p++)
    fputc(*p == '\n' || *p == '\r' ? ' ' : *p, f);
  fputc('\n', f);
}

bool autosave_info_write(const char *path, const struct autosave_info *a) {
  char tmp[1200];
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  FILE *f = fopen(tmp, "wb");
  if (!f)
    return false;
  const struct slot_summary *m = &a->sum;
  fprintf(f, "when=%lld\nsavetime=%lld\nhours=%d\nminutes=%d\nbadges=%d\nparty=%d\ntoplevel=%d\ndex=%d\nchampion=%d\n",
          m->when, a->saveTime, m->hours, m->minutes, m->badges, m->party, m->topLevel, m->dex, m->champion);
  put(f, "kind", autosave_kind_key((enum autosave_kind)a->kind));
  put(f, "arg", a->arg);
  put(f, "trainer", m->trainer);
  put(f, "place", m->place);
  put(f, "boss", m->boss);
  for (int i = 0; i < a->partyCount && i < AUTOSAVE_PARTY; i++) {
    char key[16];
    snprintf(key, sizeof key, "mon%d", i);
    put(f, key, a->party[i]);
  }
  if (a->declined)
    fputs("declined=1\n", f);
  bool ok = !ferror(f);
  ok = fclose(f) == 0 && ok;
  if (ok)
    ok = pocket_replace(tmp, path);
  else
    pocket_remove(tmp);
  return ok;
}

static void copy(char *out, size_t n, const char *s) { snprintf(out, n, "%s", s); }

bool autosave_info_read(const char *path, struct autosave_info *a) {
  autosave_info_init(a);
  FILE *f = fopen(path, "rb");
  if (!f)
    return false;
  char line[256];
  while (fgets(line, sizeof line, f)) {
    line[strcspn(line, "\r\n")] = 0;
    char *eq = strchr(line, '=');
    if (!eq)
      continue;
    *eq = 0;
    const char *k = line, *v = eq + 1;
    struct slot_summary *m = &a->sum;
    if (!strcmp(k, "when")) m->when = strtoll(v, NULL, 10);
    else if (!strcmp(k, "savetime")) a->saveTime = strtoll(v, NULL, 10);
    else if (!strcmp(k, "hours")) m->hours = atoi(v);
    else if (!strcmp(k, "minutes")) m->minutes = atoi(v);
    else if (!strcmp(k, "badges")) m->badges = atoi(v);
    else if (!strcmp(k, "party")) m->party = atoi(v);
    else if (!strcmp(k, "toplevel")) m->topLevel = atoi(v);
    else if (!strcmp(k, "dex")) m->dex = atoi(v);
    else if (!strcmp(k, "champion")) m->champion = atoi(v);
    else if (!strcmp(k, "kind")) a->kind = autosave_kind_of(v);
    else if (!strcmp(k, "arg")) copy(a->arg, sizeof a->arg, v);
    else if (!strcmp(k, "trainer")) copy(m->trainer, sizeof m->trainer, v);
    else if (!strcmp(k, "place")) copy(m->place, sizeof m->place, v);
    else if (!strcmp(k, "boss")) copy(m->boss, sizeof m->boss, v);
    else if (!strcmp(k, "declined")) a->declined = atoi(v) != 0;
    else if (!strncmp(k, "mon", 3) && k[3] >= '0' && k[3] < '0' + AUTOSAVE_PARTY && !k[4]) {
      int i = k[3] - '0';
      copy(a->party[i], sizeof a->party[i], v);
      if (i + 1 > a->partyCount)
        a->partyCount = i + 1;
    }
  }
  fclose(f);
  return a->sum.when > 0;
}

static int minutes_of(const struct slot_summary *m) { return m->hours >= 0 && m->minutes >= 0 ? m->hours * 60 + m->minutes : -1; }

bool autosave_ask(const struct autosave_info *a, bool haveState, long long saveTime, long long resumeTime,
                  const struct autosave_info *save) {
  if (!a || !haveState || a->declined || a->sum.when <= 0)
    return false;
  if (saveTime && a->sum.when <= saveTime + AUTOSAVE_NEWER_S)
    return false; // saved in the game since: the save has it all
  if (resumeTime && resumeTime + AUTOSAVE_NEWER_S >= a->sum.when)
    return false; // closed properly since: CONTINUE's question has the newer place
  int am = minutes_of(&a->sum), sm = save ? minutes_of(&save->sum) : -1;
  return am < 0 || sm < 0 || am >= sm;
}

void autosave_side_text(const struct autosave_info *a, char *badges, size_t bn, char *time, size_t tn, char *party,
                        size_t pn, char *place, size_t pln) {
  const struct slot_summary *m = &a->sum;
  if (m->badges >= 0)
    snprintf(badges, bn, "%d", m->badges);
  else
    copy(badges, bn, "?");
  if (m->hours >= 0)
    snprintf(time, tn, "%d H %02d M", m->hours, m->minutes < 0 ? 0 : m->minutes);
  else
    copy(time, tn, "?");
  int count = a->partyCount ? a->partyCount : m->party;
  if (count > 0 && m->topLevel > 0)
    snprintf(party, pn, "%d, TOP LV %d", count, m->topLevel);
  else if (count > 0)
    snprintf(party, pn, "%d", count);
  else
    copy(party, pn, "?");
  copy(place, pln, m->place[0] ? m->place : "?");
}

int autosave_further(const struct autosave_info *autosave, const struct autosave_info *save) {
  const struct slot_summary *a = &autosave->sum, *s = &save->sum;
  if (a->badges >= 0 && s->badges >= 0 && a->badges != s->badges)
    return a->badges > s->badges ? 1 : -1;
  int am = minutes_of(a), sm = minutes_of(s);
  if (am >= 0 && sm >= 0 && am != sm)
    return am > sm ? 1 : -1;
  if (a->dex >= 0 && s->dex >= 0 && a->dex != s->dex)
    return a->dex > s->dex ? 1 : -1;
  if (a->when && s->when && a->when != s->when)
    return a->when > s->when ? 1 : -1;
  return 0;
}
