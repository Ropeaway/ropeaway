/* SAVE SLOTS (save_slots.h). GPL-3.0, see ../NOTICE. */
#include "save_slots.h"
#include "pocket_os.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static void say(char *err, size_t n, const char *text) {
  if (err && n)
    snprintf(err, n, "%s", text);
}

void slots_live_init(struct slot_live *l) { memset(l, 0, sizeof *l); }
void slots_live_file(struct slot_live *l, const char *path) {
  if (l->fileCount >= SLOTS_FILES || !path || !*path)
    return;
  for (int i = 0; i < l->fileCount; i++)
    if (!strcmp(l->files[i], path))
      return; // the same place twice (DATA/saves both ways): once
  snprintf(l->files[l->fileCount++], sizeof l->files[0], "%s", path);
}
void slots_live_group(struct slot_live *l, int kind, const char *dir, const char *prefix) {
  if (l->groupCount >= SLOTS_GROUPS || !dir || !*dir || !prefix || !*prefix)
    return;
  struct slot_group *g = &l->groups[l->groupCount++];
  g->kind = kind;
  snprintf(g->dir, sizeof g->dir, "%s", dir);
  snprintf(g->prefix, sizeof g->prefix, "%s", prefix);
}

static bool ends_with(const char *s, const char *tail) {
  size_t a = strlen(s), b = strlen(tail);
  return a >= b && !strcasecmp(s + a - b, tail);
}
bool slots_group_match(int kind, const char *prefix, const char *name) {
  size_t p = strlen(prefix);
  if (!p || strncmp(name, prefix, p) || strstr(name, ".before-edit-") || ends_with(name, ".tmp"))
    return false;
  if (kind == SLOT_GROUP_STATES)
    return name[p] == '.' || name[p] == '-' || name[p] == '_' || name[p] == ' '; // "<file>.ss", "<file>-tag.ss"...
  // PC: Game.rxdata, Game_2.rxdata, Game_autosave.rxdata, Game 3.rxdata, Game.rxdata.bak; not Game.ini / Game.exe.
  // AUTOSAVE's files go with their save (Game.rxdata.autosave, .autosave.ini, .saved.ini): another slot's would ask.
  const char *rest = name + p;
  if (*rest == '_' || *rest == ' ' || *rest == '-') {
    rest++;
    while (isalnum((unsigned char)*rest))
      rest++;
  }
  static const char *const exts[] = {".rxdata", ".rvdata", ".rvdata2", ".rxdata.bak", ".rvdata.bak", ".rvdata2.bak",
                                     ".rxdata.autosave", ".rxdata.autosave.ini", ".rxdata.saved.ini"};
  for (size_t i = 0; i < sizeof exts / sizeof exts[0]; i++)
    if (!strcasecmp(rest, exts[i]))
      return true;
  return false;
}

/* ---- files and folders ---- */
struct names {
  char (*list)[260];
  int count, cap;
};
static void names_each(const char *name, void *user) {
  struct names *n = user;
  if (n->count >= n->cap) {
    int cap = n->cap ? n->cap * 2 : 32;
    void *grown = realloc(n->list, (size_t)cap * sizeof n->list[0]);
    if (!grown)
      return;
    n->list = grown;
    n->cap = cap;
  }
  snprintf(n->list[n->count++], sizeof n->list[0], "%s", name);
}
static bool list_names(const char *dir, struct names *out) {
  memset(out, 0, sizeof *out);
  return pocket_list_dir(dir, names_each, out);
}

static bool same_bytes(const char *a, const char *b) {
  FILE *x = fopen(a, "rb"), *y = fopen(b, "rb");
  bool same = x && y;
  static unsigned char p[65536], q[65536];
  while (same) {
    size_t m = fread(p, 1, sizeof p, x), k = fread(q, 1, sizeof q, y);
    if (m != k || memcmp(p, q, m))
      same = false;
    if (m < sizeof p)
      break;
  }
  if (x)
    fclose(x);
  if (y)
    fclose(y);
  return same;
}
static bool copy_file(const char *from, const char *to) {
  FILE *in = fopen(from, "rb");
  if (!in)
    return false;
  FILE *out = fopen(to, "wb");
  bool ok = out != NULL;
  static unsigned char buf[65536];
  while (ok) {
    size_t n = fread(buf, 1, sizeof buf, in);
    if (n && fwrite(buf, 1, n, out) != n)
      ok = false;
    if (n < sizeof buf) {
      ok = ok && !ferror(in);
      break;
    }
  }
  fclose(in);
  if (out && fclose(out))
    ok = false;
  return ok && same_bytes(from, to);
}
bool slots_copy_tree(const char *from, const char *to) {
  if (!pocket_is_dir(from))
    return copy_file(from, to);
  if (!pocket_mkdir(to))
    return false;
  struct names n;
  if (!list_names(from, &n))
    return free(n.list), false;
  bool ok = true;
  for (int i = 0; i < n.count && ok; i++) {
    char a[1400], b[1400];
    snprintf(a, sizeof a, "%s/%s", from, n.list[i]);
    snprintf(b, sizeof b, "%s/%s", to, n.list[i]);
    ok = slots_copy_tree(a, b);
  }
  free(n.list);
  return ok;
}
bool slots_remove_tree(const char *path) {
  if (!pocket_exists(path))
    return true;
  if (!pocket_is_dir(path))
    return pocket_remove(path);
  struct names n;
  if (list_names(path, &n))
    for (int i = 0; i < n.count; i++) {
      char a[1400];
      snprintf(a, sizeof a, "%s/%s", path, n.list[i]);
      slots_remove_tree(a);
    }
  free(n.list);
  return pocket_rmdir(path) || !pocket_exists(path);
}
/* PATH has something in it: a file not empty, or a folder with such a file somewhere inside. */
static bool has_any(const char *path) {
  if (!pocket_exists(path))
    return false;
  if (!pocket_is_dir(path))
    return pocket_file_size(path) > 0;
  struct names n;
  bool any = false;
  if (list_names(path, &n))
    for (int i = 0; i < n.count && !any; i++) {
      char a[1400];
      snprintf(a, sizeof a, "%s/%s", path, n.list[i]);
      any = has_any(a);
    }
  free(n.list);
  return any;
}
/* When PATH was last written (a copy's date on Windows would be its creation, so stat's change time). */
static long long changed(const char *path) {
  struct stat st;
  return stat(path, &st) ? 0 : (long long)st.st_mtime;
}
static long long newest(const char *path) {
  if (!pocket_exists(path))
    return 0;
  if (!pocket_is_dir(path))
    return changed(path);
  long long t = 0;
  struct names n;
  if (list_names(path, &n))
    for (int i = 0; i < n.count; i++) {
      char a[1400];
      snprintf(a, sizeof a, "%s/%s", path, n.list[i]);
      long long u = newest(a);
      if (u > t)
        t = u;
    }
  free(n.list);
  return t;
}

/* Calls EACH for every file of group G in its folder; stops at the first false. */
static bool group_each(const struct slot_group *g, bool (*each)(const char *path, const char *name, void *), void *user) {
  struct names n;
  if (!list_names(g->dir, &n))
    return free(n.list), true; // no folder: nothing of it
  bool ok = true;
  for (int i = 0; i < n.count && ok; i++) {
    if (!slots_group_match(g->kind, g->prefix, n.list[i]))
      continue;
    char a[1400];
    snprintf(a, sizeof a, "%s/%s", g->dir, n.list[i]);
    if (pocket_is_dir(a))
      continue;
    ok = each(a, n.list[i], user);
  }
  free(n.list);
  return ok;
}
static bool any_each(const char *path, const char *name, void *user) {
  (void)name;
  if (pocket_file_size(path) > 0)
    *(bool *)user = true;
  return !*(bool *)user;
}
bool slots_live_any(const struct slot_live *l) {
  for (int i = 0; i < l->fileCount; i++)
    if (has_any(l->files[i]))
      return true;
  bool any = false;
  for (int j = 0; j < l->groupCount && !any; j++)
    group_each(&l->groups[j], any_each, &any);
  return any;
}
static bool time_each(const char *path, const char *name, void *user) {
  (void)name;
  long long t = changed(path);
  if (t > *(long long *)user)
    *(long long *)user = t;
  return true;
}
long long slots_live_time(const struct slot_live *l) {
  long long t = 0;
  for (int i = 0; i < l->fileCount; i++) {
    long long u = newest(l->files[i]);
    if (u > t)
      t = u;
  }
  for (int j = 0; j < l->groupCount; j++)
    group_each(&l->groups[j], time_each, &t);
  return t;
}

/* ---- slots.ini ---- */
static void summary_clear(struct slot_summary *m) {
  memset(m, 0, sizeof *m);
  m->hours = m->minutes = m->badges = m->party = m->topLevel = m->dex = m->champion = -1;
}
static void safe_name(const char *game, char *out, size_t n) {
  size_t k = 0;
  for (const char *p = game; *p && k + 1 < n; p++)
    out[k++] = strchr("<>:\"/\\|?*", *p) || (unsigned char)*p < 32 ? '_' : *p;
  out[k] = 0;
  while (k && (out[k - 1] == '.' || out[k - 1] == ' '))
    out[--k] = 0; // Windows drops a folder name's last dots and spaces
}
static void slot_dir(const struct save_slots *s, int slot, const char *tail, char *out, size_t n) {
  snprintf(out, n, "%s/slot%d%s", s->dir, slot + 1, tail ? tail : "");
}
static void text_value(char *out, size_t n, const char *v) {
  size_t k = 0;
  for (; *v && *v != '\r' && *v != '\n' && k + 1 < n; v++)
    out[k++] = *v;
  out[k] = 0;
}
void slots_load(struct save_slots *s, const char *root, const char *game) {
  memset(s, 0, sizeof *s);
  char safe[260];
  safe_name(game, safe, sizeof safe);
  snprintf(s->dir, sizeof s->dir, "%s/save-slots/%s", root, safe);
  for (int i = 0; i < SLOTS_COUNT; i++)
    summary_clear(&s->sum[i]);
  char ini[1200];
  snprintf(ini, sizeof ini, "%s/slots.ini", s->dir);
  FILE *f = fopen(ini, "r");
  if (f) {
    char line[1400];
    while (fgets(line, sizeof line, f)) {
      char *eq = strchr(line, '=');
      if (!eq)
        continue;
      *eq = 0;
      const char *k = line, *v = eq + 1;
      if (!strcmp(k, "active")) {
        int a = atoi(v) - 1;
        s->active = a >= 0 && a < SLOTS_COUNT ? a : 0;
        continue;
      }
      if (!strcmp(k, "pcsave")) {
        text_value(s->pcSave, sizeof s->pcSave, v);
        continue;
      }
      if (k[0] != 's' || k[1] < '1' || k[1] >= '1' + SLOTS_COUNT || k[2] != '.')
        continue;
      int i = k[1] - '1';
      struct slot_summary *m = &s->sum[i];
      k += 3;
      if (!strcmp(k, "name"))
        text_value(s->name[i], sizeof s->name[i], v);
      else if (!strcmp(k, "when"))
        m->when = atoll(v);
      else if (!strcmp(k, "hours"))
        m->hours = atoi(v);
      else if (!strcmp(k, "minutes"))
        m->minutes = atoi(v);
      else if (!strcmp(k, "badges"))
        m->badges = atoi(v);
      else if (!strcmp(k, "party"))
        m->party = atoi(v);
      else if (!strcmp(k, "top"))
        m->topLevel = atoi(v);
      else if (!strcmp(k, "dex"))
        m->dex = atoi(v);
      else if (!strcmp(k, "champion"))
        m->champion = atoi(v);
      else if (!strcmp(k, "trainer"))
        text_value(m->trainer, sizeof m->trainer, v);
      else if (!strcmp(k, "place"))
        text_value(m->place, sizeof m->place, v);
      else if (!strcmp(k, "boss"))
        text_value(m->boss, sizeof m->boss, v);
    }
    fclose(f);
  }
  for (int i = 0; i < SLOTS_COUNT; i++) {
    char d[1200];
    slot_dir(s, i, NULL, d, sizeof d);
    s->stored[i] = i != s->active && has_any(d);
  }
}
bool slots_store(const struct save_slots *s) {
  char parent[1200];
  snprintf(parent, sizeof parent, "%s", s->dir);
  char *cut = strrchr(parent, '/');
  if (cut) {
    *cut = 0;
    pocket_mkdir(parent);
  }
  if (!pocket_mkdir(s->dir))
    return false;
  char ini[1200], tmp[1300];
  snprintf(ini, sizeof ini, "%s/slots.ini", s->dir);
  snprintf(tmp, sizeof tmp, "%s.tmp", ini);
  FILE *f = fopen(tmp, "w");
  if (!f)
    return false;
  fprintf(f, "active=%d\n", s->active + 1);
  if (s->pcSave[0])
    fprintf(f, "pcsave=%s\n", s->pcSave);
  for (int i = 0; i < SLOTS_COUNT; i++) {
    const struct slot_summary *m = &s->sum[i];
    int n = i + 1;
    if (s->name[i][0])
      fprintf(f, "s%d.name=%s\n", n, s->name[i]);
    if (!m->when && m->hours < 0 && m->party < 0)
      continue;
    fprintf(f, "s%d.when=%lld\ns%d.hours=%d\ns%d.minutes=%d\ns%d.badges=%d\ns%d.party=%d\ns%d.top=%d\ns%d.dex=%d\n"
               "s%d.champion=%d\n",
            n, m->when, n, m->hours, n, m->minutes, n, m->badges, n, m->party, n, m->topLevel, n, m->dex, n,
            m->champion);
    if (m->trainer[0])
      fprintf(f, "s%d.trainer=%s\n", n, m->trainer);
    if (m->place[0])
      fprintf(f, "s%d.place=%s\n", n, m->place);
    if (m->boss[0])
      fprintf(f, "s%d.boss=%s\n", n, m->boss);
  }
  bool ok = !ferror(f);
  ok = !fclose(f) && ok;
  return ok && pocket_replace(tmp, ini);
}
int slots_used(const struct save_slots *s, const struct slot_live *live) {
  int n = live && slots_live_any(live) ? 1 : 0;
  for (int i = 0; i < SLOTS_COUNT; i++)
    if (i != s->active && s->stored[i])
      n++;
  return n;
}

/* ---- switching ---- */
struct group_copy {
  char to[1300];
  bool ok;
};
static bool copy_each(const char *path, const char *name, void *user) {
  struct group_copy *c = user;
  char b[1600];
  snprintf(b, sizeof b, "%s/%s", c->to, name);
  c->ok = slots_copy_tree(path, b);
  return c->ok;
}
static bool remove_each(const char *path, const char *name, void *user) {
  (void)name;
  if (!pocket_remove(path))
    *(bool *)user = false;
  return true;
}
/* The save in play, all of it, into folder TO (made new). */
static bool take(const struct slot_live *l, const char *to) {
  slots_remove_tree(to);
  if (!pocket_mkdir(to))
    return false;
  for (int i = 0; i < l->fileCount; i++) {
    if (!pocket_exists(l->files[i]))
      continue;
    char b[1300];
    snprintf(b, sizeof b, "%s/f%d", to, i);
    if (!slots_copy_tree(l->files[i], b))
      return false;
  }
  for (int j = 0; j < l->groupCount; j++) {
    struct group_copy c;
    snprintf(c.to, sizeof c.to, "%s/g%d", to, j);
    c.ok = true;
    if (!pocket_mkdir(c.to))
      return false;
    group_each(&l->groups[j], copy_each, &c);
    if (!c.ok)
      return false;
  }
  return true;
}
/* The usual places cleared: every file of the save in play gone. */
static bool clear(const struct slot_live *l) {
  bool ok = true;
  for (int i = 0; i < l->fileCount; i++)
    if (!slots_remove_tree(l->files[i]))
      ok = false;
  for (int j = 0; j < l->groupCount; j++)
    group_each(&l->groups[j], remove_each, &ok);
  return ok;
}
/* Folder FROM (as take made it) put in play. */
static bool give(const struct slot_live *l, const char *from) {
  if (!pocket_is_dir(from))
    return true; // a slot never used: a new game
  for (int i = 0; i < l->fileCount; i++) {
    char a[1300];
    snprintf(a, sizeof a, "%s/f%d", from, i);
    if (!pocket_exists(a))
      continue;
    // The folder it goes in may not be there yet (a 3DS title's, DATA/saves on a first start).
    char parent[1100];
    snprintf(parent, sizeof parent, "%s", l->files[i]);
    char *cut = strrchr(parent, '/'), *back = strrchr(parent, '\\');
    if (back > cut)
      cut = back;
    if (cut) {
      *cut = 0;
      pocket_mkdir(parent);
    }
    if (!slots_copy_tree(a, l->files[i]))
      return false;
  }
  for (int j = 0; j < l->groupCount; j++) {
    char a[1300];
    snprintf(a, sizeof a, "%s/g%d", from, j);
    struct names n;
    if (!list_names(a, &n)) {
      free(n.list);
      continue;
    }
    pocket_mkdir(l->groups[j].dir);
    bool ok = true;
    for (int k = 0; k < n.count && ok; k++) {
      char x[1600], y[1400];
      snprintf(x, sizeof x, "%s/%s", a, n.list[k]);
      snprintf(y, sizeof y, "%s/%s", l->groups[j].dir, n.list[k]);
      ok = slots_copy_tree(x, y);
    }
    free(n.list);
    if (!ok)
      return false;
  }
  return true;
}
bool slots_switch(struct save_slots *s, const struct slot_live *live, int to, long long now, char *err, size_t n) {
  if (to < 0 || to >= SLOTS_COUNT) {
    say(err, n, "There's no such slot");
    return false;
  }
  if (to == s->active)
    return true;
  char parent[1200];
  snprintf(parent, sizeof parent, "%s", s->dir);
  char *cut = strrchr(parent, '/');
  if (cut) {
    *cut = 0;
    pocket_mkdir(parent);
  }
  if (!pocket_mkdir(s->dir)) {
    say(err, n, "Couldn't make the slots' folder. Nothing changed");
    return false;
  }
  int from = s->active;
  char keep[1200], fresh[1200], old[1200], next[1200];
  slot_dir(s, from, NULL, keep, sizeof keep);
  slot_dir(s, from, ".new", fresh, sizeof fresh);
  slot_dir(s, from, ".old", old, sizeof old);
  slot_dir(s, to, NULL, next, sizeof next);
  // 1. The save in play copied whole and checked, beside the slot's old copy.
  if (!take(live, fresh)) {
    slots_remove_tree(fresh);
    say(err, n, "Couldn't copy the save in play to its slot (is the disk full?). Nothing changed");
    return false;
  }
  // 2. The new copy becomes the slot's; its old copy goes only after.
  slots_remove_tree(old);
  if (pocket_exists(keep) && !pocket_replace(keep, old)) {
    slots_remove_tree(fresh);
    say(err, n, "Couldn't put the slot's copy away. Nothing changed");
    return false;
  }
  if (!pocket_replace(fresh, keep)) {
    if (pocket_exists(old))
      pocket_replace(old, keep);
    slots_remove_tree(fresh);
    say(err, n, "Couldn't put the slot's copy away. Nothing changed");
    return false;
  }
  slots_remove_tree(old);
  // 3. The usual places cleared, and the other slot (if it has a save) put there.
  if (!clear(live) || !give(live, next)) {
    clear(live);
    give(live, keep); // the save that was in play, back from the copy just checked
    say(err, n, "Couldn't put that slot's save in place. The save you had is back as it was");
    return false;
  }
  s->stored[from] = has_any(keep);
  if (s->sum[from].when <= 0)
    s->sum[from].when = now;
  s->stored[to] = false;
  s->active = to;
  if (!slots_store(s)) {
    say(err, n, "Switched, but couldn't write slots.ini");
    return false;
  }
  return true;
}
bool slots_erase(struct save_slots *s, int slot, long long now) {
  if (slot < 0 || slot >= SLOTS_COUNT || slot == s->active)
    return false;
  char d[1200], to[1300];
  slot_dir(s, slot, NULL, d, sizeof d);
  snprintf(to, sizeof to, "%s/erased-%lld-slot%d", s->dir, now, slot + 1);
  if (pocket_exists(d) && !pocket_replace(d, to))
    return false;
  s->stored[slot] = false;
  summary_clear(&s->sum[slot]);
  s->name[slot][0] = 0;
  return slots_store(s);
}
bool slots_swap(struct save_slots *s, int a, int b) {
  if (a < 0 || a >= SLOTS_COUNT || b < 0 || b >= SLOTS_COUNT)
    return false;
  if (a == b)
    return true;
  char da[1200], db[1200], tmp[1200];
  slot_dir(s, a, NULL, da, sizeof da);
  slot_dir(s, b, NULL, db, sizeof db);
  slot_dir(s, a, ".swap", tmp, sizeof tmp);
  bool hasA = pocket_exists(da), hasB = pocket_exists(db);
  slots_remove_tree(tmp);
  if (hasA && !pocket_replace(da, tmp))
    return false;
  if (hasB && !pocket_replace(db, da)) {
    if (hasA)
      pocket_replace(tmp, da);
    return false;
  }
  if (hasA && !pocket_replace(tmp, db)) {
    if (hasB)
      pocket_replace(da, db);
    pocket_replace(tmp, da);
    return false;
  }
  char name[32];
  struct slot_summary sum = s->sum[a];
  memcpy(name, s->name[a], sizeof name);
  memcpy(s->name[a], s->name[b], sizeof name);
  memcpy(s->name[b], name, sizeof name);
  s->sum[a] = s->sum[b];
  s->sum[b] = sum;
  if (s->active == a)
    s->active = b;
  else if (s->active == b)
    s->active = a;
  for (int i = 0; i < SLOTS_COUNT; i++) {
    char d[1200];
    slot_dir(s, i, NULL, d, sizeof d);
    s->stored[i] = i != s->active && has_any(d);
  }
  return slots_store(s);
}
bool slots_kept_file(const struct save_slots *s, const struct slot_live *live, int slot, int i, char *out, size_t n) {
  if (slot < 0 || slot >= SLOTS_COUNT || i < 0 || i >= live->fileCount)
    return false;
  snprintf(out, n, "%s/slot%d/f%d", s->dir, slot + 1, i);
  return pocket_exists(out) && !pocket_is_dir(out);
}

void slots_summary_text(const struct slot_summary *m, const char *ago, char *value, size_t vn, char *line, size_t ln) {
  size_t k = 0;
  value[0] = line[0] = 0;
#define ADD(...)                                                                                                       \
  do {                                                                                                                 \
    if (k < vn)                                                                                                        \
      k += (size_t)snprintf(value + k, vn - k, "%s", k ? ", " : "");                                                   \
    if (k < vn)                                                                                                        \
      k += (size_t)snprintf(value + k, vn - k, __VA_ARGS__);                                                           \
  } while (0)
  if (m->badges >= 0)
    ADD("%d BADGE%s", m->badges, m->badges == 1 ? "" : "S");
  if (m->party >= 0)
    ADD("%d POKEMON", m->party);
  if (m->hours >= 0)
    ADD("%d:%02d", m->hours, m->minutes < 0 ? 0 : m->minutes);
#undef ADD
  k = 0;
#define LINE(...)                                                                                                      \
  do {                                                                                                                 \
    if (k < ln)                                                                                                        \
      k += (size_t)snprintf(line + k, ln - k, "%s", k ? ". " : "");                                                    \
    if (k < ln)                                                                                                        \
      k += (size_t)snprintf(line + k, ln - k, __VA_ARGS__);                                                            \
  } while (0)
  if (m->trainer[0])
    LINE("%s", m->trainer);
  if (m->champion == 1)
    LINE("HALL OF FAME");
  if (m->place[0])
    LINE("%s", m->place);
  if (m->boss[0])
    LINE("NEXT: %s", m->boss);
  if (m->dex >= 0)
    LINE("%d CAUGHT", m->dex);
  if (m->topLevel > 0)
    LINE("TOP LV %d", m->topLevel);
  if (ago && *ago)
    LINE("%s", ago);
#undef LINE
}
