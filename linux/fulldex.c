/* GPL-3.0, see ../NOTICE. PLAYER: FULLDEX, see fulldex.h. The tables of FullDex's own games and save names are from
 * FullDex (github.com/mamesj/fulldex, GPL-3.0-or-later: frontend/launcher.h, regional_profiles.h, n3ds.h), as is the
 * dump check (n3ds.h DumpCrypt), rewritten in C here. */
#include "fulldex.h"

#include "pocket_os.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <errno.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

/* DS games FullDex plays, by header code, and the save each keeps (launcher.h KnownGames, regional_profiles.h). */
static const struct {
  char code[5];
  const char *save;
} DS[] = {
    {"IRBO", "black.sav"},         {"IRBS", "black-es.sav"},      {"IRBF", "black-fr.sav"},
    {"IRAO", "white.sav"},         {"IRAS", "white-es.sav"},      {"IRAF", "white-fr.sav"},
    {"IREO", "black2.sav"},        {"IRES", "black2-es.sav"},     {"IREF", "black2-fr.sav"},
    {"IRDO", "white2.sav"},        {"IRDS", "white2-es.sav"},     {"IRDF", "white2-fr.sav"},
    {"IPKE", "heartgold.sav"},     {"IPKF", "heartgold-fr.sav"},  {"IPGE", "soulsilver.sav"},
    {"IPGF", "soulsilver-fr.sav"}, {"CPUE", "platinum.sav"},      {"ADAE", "diamond.sav"},
    {"APAE", "pearl.sav"},         {"CPUS", "platinum-es.sav"},   {"IPGS", "soulsilver-es.sav"},
    {"IPKS", "heartgold-es.sav"},  {"ADAS", "diamond-es.sav"},    {"APAF", "pearl-fr.sav"},
    {"APAS", "pearl-es.sav"},      {"APAD", "pearl-de.sav"},      {"ADAD", "diamond-de.sav"},
    {"ADAI", "diamond-it.sav"},    {"IPKI", "heartgold-it.sav"},  {"CPUF", "platinum-fr.sav"},
    {"IRBJ", "black-jp.sav"},      {"IRBK", "black-ko.sav"},      {"IRBD", "black-de.sav"},
    {"IRBI", "black-it.sav"},      {"IREJ", "black2-jp.sav"},     {"IREK", "black2-ko.sav"},
    {"IRED", "black2-de.sav"},     {"IREI", "black2-it.sav"},     {"IPKJ", "heartgold-jp.sav"},
    {"IPKK", "heartgold-ko.sav"},  {"IPKD", "heartgold-de.sav"},  {"CPUJ", "platinum-jp.sav"},
    {"CPUD", "platinum-de.sav"},   {"CPUI", "platinum-it.sav"},   {"IPGJ", "soulsilver-jp.sav"},
    {"IPGK", "soulsilver-ko.sav"}, {"IPGD", "soulsilver-de.sav"}, {"IPGI", "soulsilver-it.sav"},
    {"IRAJ", "white-jp.sav"},      {"IRAK", "white-ko.sav"},      {"IRAI", "white-it.sav"},
    {"IRAD", "white-de.sav"},      {"IRDJ", "white2-jp.sav"},     {"IRDK", "white2-ko.sav"},
    {"IRDI", "white2-it.sav"},     {"IRDD", "white2-de.sav"},     {"CPUK", "platinum-ko.sav"},
    {"APAK", "pearl-ko.sav"}};
/* The 3DS games (n3ds.h kTitles, SaveName). */
static const struct {
  unsigned long long id;
  const char *save;
} N3DS[] = {{0x0004000000055D00ULL, "pokemonx.sav"},    {0x0004000000055E00ULL, "pokemony.sav"},
            {0x000400000011C400ULL, "omegaruby.sav"},   {0x000400000011C500ULL, "alphasapphire.sav"},
            {0x00040000001B5000ULL, "ultrasun.sav"},    {0x00040000001B5100ULL, "ultramoon.sav"}};

static bool ends(const char *s, const char *e) {
  size_t a = strlen(s), b = strlen(e);
  return a >= b && !strcasecmp(s + a - b, e);
}
static const char *leaf(const char *path) {
  const char *f = path;
  for (const char *s = path; *s; s++)
    if ((*s == '/' || *s == '\\') && s[1])
      f = s + 1;
  return f;
}
static bool read_at(FILE *f, long at, void *out, size_t n) {
  return fseek(f, at, SEEK_SET) == 0 && fread(out, 1, n, f) == n;
}
static uint32_t le32(const unsigned char *p) {
  return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static bool ds_code(const char *rom, char code[5]) {
  FILE *f = fopen(rom, "rb");
  if (!f)
    return false;
  bool ok = read_at(f, 0x0C, code, 4);
  fclose(f);
  code[4] = 0;
  return ok;
}

unsigned long long fulldex_title_id(const char *rom) {
  if (!ends(rom, ".3ds") && !ends(rom, ".cci"))
    return 0;
  FILE *f = fopen(rom, "rb");
  if (!f)
    return 0;
  unsigned char h[0x200];
  unsigned long long id = 0;
  if (read_at(f, 0, h, sizeof h) && !memcmp(h + 0x100, "NCSD", 4))
    for (int i = 7; i >= 0; i--)
      id = id << 8 | h[0x108 + i];
  fclose(f);
  return id;
}

int fulldex_kind(const char *rom) {
  if (ends(rom, ".nds")) {
    char code[5];
    if (ds_code(rom, code))
      for (size_t i = 0; i < sizeof DS / sizeof DS[0]; i++)
        if (!memcmp(code, DS[i].code, 4))
          return FULLDEX_DS;
    return FULLDEX_NONE;
  }
  if (ends(rom, ".gba"))
    return FULLDEX_GBA;
  unsigned long long id = fulldex_title_id(rom);
  for (size_t i = 0; id && i < sizeof N3DS / sizeof N3DS[0]; i++)
    if (id == N3DS[i].id)
      return FULLDEX_3DS;
  return FULLDEX_NONE;
}

bool fulldex_exe(const char *dir, char *out, size_t size) {
  if (!dir || !*dir)
    return false;
#ifdef _WIN32
  snprintf(out, size, "%s\\Pokemon Fulldex.exe", dir);
  return pocket_exists(out);
#else
  snprintf(out, size, "%s/pokemon-ds-wide", dir);
  if (pocket_exists(out) && !pocket_is_dir(out))
    return true;
  snprintf(out, size, "%s/pokemon-ds-wide-pc-linux-x86_64.AppImage", dir);
  return pocket_exists(out);
#endif
}

void fulldex_saves_dir(const char *dir, const char *exe, char *out, size_t size) {
  snprintf(out, size, "%s/saves", dir);
  if (!ends(exe, ".AppImage") || pocket_is_dir(out))
    return;
  const char *xdg = getenv("XDG_DATA_HOME"), *home = getenv("HOME");
  if (xdg && *xdg)
    snprintf(out, size, "%s/pokemon-ds-wide/saves", xdg);
  else
    snprintf(out, size, "%s/.local/share/pokemon-ds-wide/saves", home ? home : ".");
}

bool fulldex_has_3ds(const char *dir) {
  char p[1200];
  snprintf(p, sizeof p, "%s/3ds/program", dir);
  return pocket_is_dir(p);
}

int fulldex_dump_check(const char *rom) {
  FILE *f = fopen(rom, "rb");
  if (!f)
    return FULLDEX_DUMP_BAD;
  unsigned char h[0x200], n[0x200], ex[0x208];
  bool ok = read_at(f, 0, h, sizeof h) && !memcmp(h + 0x100, "NCSD", 4);
  long at = ok ? (long)le32(h + 0x120) * 0x200 : 0;
  ok = ok && at > 0 && read_at(f, at, n, sizeof n) && !memcmp(n + 0x100, "NCCH", 4);
  if (!ok) {
    fclose(f);
    return FULLDEX_DUMP_BAD;
  }
  if (n[0x18F] & 4) {
    fclose(f);
    return FULLDEX_DUMP_OK;
  }
  // Unmarked: plaintext when the exheader's program id (at +0x200 in it) is the NCCH header's (+0x118).
  bool plain = read_at(f, at + 0x200, ex, sizeof ex) && !memcmp(ex + 0x200, n + 0x118, 8);
  fclose(f);
  return plain ? FULLDEX_DUMP_UNMARKED : FULLDEX_DUMP_ENCRYPTED;
}

bool fulldex_save_name(const char *rom, char *out, size_t size) {
  int kind = fulldex_kind(rom);
  if (kind == FULLDEX_DS) {
    char code[5];
    if (!ds_code(rom, code))
      return false;
    for (size_t i = 0; i < sizeof DS / sizeof DS[0]; i++)
      if (!memcmp(code, DS[i].code, 4)) {
        snprintf(out, size, "%s", DS[i].save);
        return true;
      }
  } else if (kind == FULLDEX_GBA) {
    // FullDex names a GBA save after the game: the retail ones by name (Emerald's is emerald.sav), anything else by
    // its file name, lower case, every other character a dash ("Pokemon - Radical Red" is pokemon---radical-red.sav;
    // both seen in FullDex 1.9.1's saves folder). A wrong guess costs nothing: a save FullDex makes under another
    // name never comes back over ours (fulldex_save_out).
    const char *file = leaf(rom);
    char slug[160], bare[160];
    size_t n = 0, b = 0;
    for (const char *c = file; *c && n + 1 < sizeof slug; c++) {
      if (!strcasecmp(c, ".gba"))
        break;
      unsigned char u = (unsigned char)*c;
      slug[n++] = isalnum(u) ? (char)tolower(u) : '-';
      if (isalnum(u) && b + 1 < sizeof bare)
        bare[b++] = (char)tolower(u);
    }
    slug[n] = 0;
    bare[b] = 0;
    static const char *RETAIL[] = {"emerald", "firered", "leafgreen", "ruby", "sapphire"};
    const char *rest = !strncmp(bare, "pokemon", 7) ? bare + 7 : bare;
    static const char *TAIL[] = {"", "version", "usa", "usaeurope", "versionusa", "versionusaeurope"};
    for (size_t i = 0; i < sizeof RETAIL / sizeof RETAIL[0]; i++) {
      size_t k = strlen(RETAIL[i]);
      if (strncmp(rest, RETAIL[i], k))
        continue;
      for (size_t t = 0; t < sizeof TAIL / sizeof TAIL[0]; t++)
        if (!strcmp(rest + k, TAIL[t])) {
          snprintf(out, size, "%s.sav", RETAIL[i]);
          return true;
        }
    }
    if (!*slug)
      return false;
    snprintf(out, size, "%s.sav", slug);
    return true;
  } else if (kind == FULLDEX_3DS) {
    unsigned long long id = fulldex_title_id(rom);
    for (size_t i = 0; i < sizeof N3DS / sizeof N3DS[0]; i++)
      if (id == N3DS[i].id) {
        snprintf(out, size, "%s", N3DS[i].save);
        return true;
      }
  }
  return false;
}

bool fulldex_ends_with(const char *rom, const char *ext) { return ends(rom, ext); }

static bool mkdirs(const char *dir);
#ifdef _WIN32
static wchar_t *wide(const char *s);
#endif

bool fulldex_link_3ds(const char *dump, const char *root, char *out, size_t size) {
  char dir[1200];
  snprintf(dir, sizeof dir, "%s/fulldex/links", root);
  mkdirs(dir);
  char name[200];
  snprintf(name, sizeof name, "%.190s", leaf(dump));
  char *dot = strrchr(name, '.');
  if (dot)
    *dot = 0;
  snprintf(out, size, "%s/%s.3ds", dir, name);
  if (pocket_exists(out)) {
    if (pocket_file_size(out) == pocket_file_size(dump))
      return true;
    pocket_remove(out);
  }
#ifdef _WIN32
  wchar_t *w = wide(out), *t = wide(dump);
  bool ok = w && t && CreateHardLinkW(w, t, NULL);
  free(w);
  free(t);
  return ok;
#else
  return link(dump, out) == 0;
#endif
}

/* ---- DATA/fulldex/saves.ini ---- */
static void map_path(const char *root, char *out, size_t size) { snprintf(out, size, "%s/fulldex/saves.ini", root); }
bool fulldex_map_get(const char *root, const char *rom, char *out, size_t size) {
  char p[1100], line[1400];
  map_path(root, p, sizeof p);
  FILE *f = fopen(p, "rb");
  if (!f)
    return false;
  const char *key = leaf(rom);
  size_t kl = strlen(key);
  bool found = false;
  while (fgets(line, sizeof line, f)) {
    line[strcspn(line, "\r\n")] = 0;
    if (!strncmp(line, key, kl) && line[kl] == '=' && line[kl + 1]) {
      snprintf(out, size, "%s", line + kl + 1);
      found = true;
    }
  }
  fclose(f);
  return found;
}
bool fulldex_map_set(const char *root, const char *rom, const char *save) {
  char p[1100], tmp[1110], dir[1100], line[1400];
  map_path(root, p, sizeof p);
  snprintf(dir, sizeof dir, "%s/fulldex", root);
  if (!pocket_mkdir(dir))
    return false;
  snprintf(tmp, sizeof tmp, "%s.tmp", p);
  FILE *out = fopen(tmp, "wb");
  if (!out)
    return false;
  const char *key = leaf(rom);
  size_t kl = strlen(key);
  FILE *in = fopen(p, "rb");
  if (in) {
    while (fgets(line, sizeof line, in)) {
      line[strcspn(line, "\r\n")] = 0;
      if (*line && !(!strncmp(line, key, kl) && line[kl] == '='))
        fprintf(out, "%s\n", line);
    }
    fclose(in);
  }
  fprintf(out, "%s=%s\n", key, save);
  bool ok = fclose(out) == 0;
  return ok && pocket_replace(tmp, p);
}

/* ---- files ---- */
unsigned long long fulldex_hash(const char *path, bool *ok) {
  FILE *f = fopen(path, "rb");
  if (ok)
    *ok = f != NULL;
  if (!f)
    return 0;
  unsigned long long h = 1469598103934665603ULL;
  unsigned char buf[65536];
  size_t n;
  while ((n = fread(buf, 1, sizeof buf, f)) > 0)
    for (size_t i = 0; i < n; i++)
      h = (h ^ buf[i]) * 1099511628211ULL;
  fclose(f);
  return h;
}

static bool mkdirs(const char *dir) {
  char p[1200];
  snprintf(p, sizeof p, "%s", dir);
  for (char *s = p + 1; *s; s++)
    if ((*s == '/' || *s == '\\') && s[-1] != ':') {
      char c = *s;
      *s = 0;
      if (!pocket_is_dir(p))
        pocket_mkdir(p);
      *s = c;
    }
  return pocket_is_dir(p) || pocket_mkdir(p);
}
static void parent(const char *path, char *out, size_t size) {
  snprintf(out, size, "%s", path);
  char *a = strrchr(out, '/'), *b = strrchr(out, '\\');
  if (b > a)
    a = b;
  if (a)
    *a = 0;
  else
    snprintf(out, size, ".");
}

bool fulldex_copy(const char *from, const char *to) {
  char dir[1200], tmp[1200];
  parent(to, dir, sizeof dir);
  if (!mkdirs(dir))
    return false;
  snprintf(tmp, sizeof tmp, "%s.new", to);
  FILE *in = fopen(from, "rb");
  if (!in)
    return false;
  FILE *out = fopen(tmp, "wb");
  if (!out) {
    fclose(in);
    return false;
  }
  unsigned char buf[65536];
  size_t n;
  bool ok = true;
  while (ok && (n = fread(buf, 1, sizeof buf, in)) > 0)
    ok = fwrite(buf, 1, n, out) == n;
  ok = ok && !ferror(in);
  fclose(in);
  ok = fclose(out) == 0 && ok;
  if (ok && fulldex_hash(tmp, NULL) != fulldex_hash(from, NULL))
    ok = false;
  if (!ok || !pocket_replace(tmp, to)) {
    pocket_remove(tmp);
    return false;
  }
  return true;
}

struct backups {
  const char *prefix;
  size_t pl;
  char names[64][160];
  int n;
};
static void backup_each(const char *name, void *user) {
  struct backups *b = user;
  size_t l = strlen(name);
  if (b->n < 64 && l == b->pl + 19 && !strncmp(name, b->prefix, b->pl) && ends(name, ".sav"))
    snprintf(b->names[b->n++], sizeof b->names[0], "%s", name);
}
static int name_cmp(const void *a, const void *b) { return strcmp(a, b); }
bool fulldex_backup(const char *file, const char *dir, const char *tag) {
  if (!pocket_exists(file))
    return true;
  if (!mkdirs(dir))
    return false;
  char prefix[160];
  snprintf(prefix, sizeof prefix, "%s-", tag);
  struct backups b = {prefix, strlen(prefix), {{0}}, 0};
  pocket_list_dir(dir, backup_each, &b);
  qsort(b.names, (size_t)b.n, sizeof b.names[0], name_cmp);
  char to[1400];
  if (b.n) { // the newest the same: none more
    snprintf(to, sizeof to, "%s/%s", dir, b.names[b.n - 1]);
    if (fulldex_hash(to, NULL) == fulldex_hash(file, NULL) && pocket_file_size(to) == pocket_file_size(file))
      return true;
  }
  time_t now = time(NULL);
  struct tm t;
  pocket_localtime(&now, &t);
  char when[32];
  strftime(when, sizeof when, "%Y%m%d-%H%M%S", &t);
  snprintf(to, sizeof to, "%s/%s%s.sav", dir, prefix, when);
  for (int k = 1; pocket_exists(to) && k < 100; k++) // two in one second: the time stays, a letter tells them apart
    snprintf(to, sizeof to, "%s/%s%.*s%c.sav", dir, prefix, 14, when, 'a' + k % 26);
  if (!fulldex_copy(file, to))
    return false;
  for (int i = 0; i + 9 < b.n; i++) { // with the new one, the newest 10
    char old[1400];
    snprintf(old, sizeof old, "%s/%s", dir, b.names[i]);
    pocket_remove(old);
  }
  return true;
}

/* ---- the saves folder's snapshot ---- */
struct snap_walk {
  const char *dir;
  struct fulldex_snap *s;
};
static void snap_each(const char *name, void *user) {
  struct snap_walk *w = user;
  if (w->s->n >= (int)(sizeof w->s->f / sizeof w->s->f[0]) || !ends(name, ".sav") || strlen(name) >= 128)
    return;
  char p[1400];
  snprintf(p, sizeof p, "%s/%s", w->dir, name);
  if (pocket_is_dir(p))
    return;
  struct fulldex_file *f = &w->s->f[w->s->n++];
  snprintf(f->name, sizeof f->name, "%s", name);
  f->size = pocket_file_size(p);
  f->time = pocket_file_time(p);
  f->hash = fulldex_hash(p, NULL);
}
void fulldex_snap(const char *dir, struct fulldex_snap *s) {
  s->n = 0;
  struct snap_walk w = {dir, s};
  pocket_list_dir(dir, snap_each, &w);
}
static const struct fulldex_file *snap_find(const struct fulldex_snap *s, const char *name) {
  for (int i = 0; i < s->n; i++)
    if (!strcasecmp(s->f[i].name, name))
      return &s->f[i];
  return NULL;
}
static bool snap_differs(const struct fulldex_snap *before, const struct fulldex_file *a) {
  const struct fulldex_file *b = snap_find(before, a->name);
  return !b || b->hash != a->hash || b->size != a->size;
}
int fulldex_snap_changed(const struct fulldex_snap *before, const struct fulldex_snap *after, const char *prefer,
                         char *out, size_t size) {
  if (prefer && *prefer) {
    const struct fulldex_file *a = snap_find(after, prefer);
    if (a && snap_differs(before, a)) {
      snprintf(out, size, "%s", a->name);
      return 1;
    }
  }
  int found = 0;
  for (int i = 0; i < after->n; i++)
    if (snap_differs(before, &after->f[i]) && after->f[i].size > 0) {
      if (found++ == 0)
        snprintf(out, size, "%s", after->f[i].name);
    }
  return found == 0 ? 0 : found == 1 ? 2 : -1;
}

/* ---- the hand-off ---- */
static void note(const char *path, bool *had, unsigned long long *hash) {
  bool ok = false;
  *hash = *path ? fulldex_hash(path, &ok) : 0;
  *had = ok;
}
int fulldex_save_in(struct fulldex_handoff *h) {
  fulldex_snap(h->savesDir, &h->before);
  note(h->ours, &h->oursHad, &h->oursHash);
  note(h->theirs, &h->theirsHad, &h->theirsHash);
  note(h->alt, &h->altHad, &h->altHash);
  if (!h->oursHad || !*h->theirs)
    return FULLDEX_IN_NONE;
  if (h->theirsHad && h->theirsHash == h->oursHash)
    return FULLDEX_IN_SAME;
  char tag[200];
  snprintf(tag, sizeof tag, "%s-ropeaway", h->tag);
  if (!fulldex_backup(h->ours, h->backups, tag))
    return FULLDEX_IN_FAILED;
  if (h->theirsHad) {
    snprintf(tag, sizeof tag, "%s-fulldex", h->tag);
    if (!fulldex_backup(h->theirs, h->backups, tag))
      return FULLDEX_IN_FAILED;
    if (pocket_file_time(h->theirs) > pocket_file_time(h->ours) &&
        !(h->altHad && pocket_file_time(h->alt) <= pocket_file_time(h->ours)))
      return FULLDEX_IN_THEIRS_NEWER;
  }
  if (!fulldex_copy(h->ours, h->theirs))
    return FULLDEX_IN_FAILED;
  note(h->theirs, &h->theirsHad, &h->theirsHash);
  fulldex_snap(h->savesDir, &h->before); // what FullDex starts with
  return FULLDEX_IN_COPIED;
}

/* Every byte the same (all 0xFF or all 0): a save nothing was written to. */
static bool blank(const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return false;
  unsigned char buf[4096];
  int first = -1;
  bool same = true;
  size_t n;
  while (same && (n = fread(buf, 1, sizeof buf, f)) > 0)
    for (size_t i = 0; i < n; i++) {
      if (first < 0)
        first = buf[i];
      if (buf[i] != first) {
        same = false;
        break;
      }
    }
  fclose(f);
  return same && first >= 0;
}
int fulldex_save_out(struct fulldex_handoff *h, char *took, size_t tookSize) {
  struct fulldex_snap after;
  fulldex_snap(h->savesDir, &after);
  char name[160] = "", from[1400] = "";
  const char *prefer = *h->theirs ? leaf(h->theirs) : NULL;
  int c = fulldex_snap_changed(&h->before, &after, prefer, name, sizeof name);
  if (c < 0)
    return FULLDEX_OUT_SEVERAL;
  if (c > 0)
    snprintf(from, sizeof from, "%s/%s", h->savesDir, name);
  if (*h->alt) { // a 3DS game's own main, when it's newer than the saves folder's copy
    bool ok;
    unsigned long long a = fulldex_hash(h->alt, &ok);
    if (ok && (!h->altHad || a != h->altHash) && (!*from || pocket_file_time(h->alt) > pocket_file_time(from)))
      snprintf(from, sizeof from, "%s", h->alt);
  }
  if (!*from)
    return FULLDEX_OUT_NONE;
  if (took)
    snprintf(took, tookSize, "%s", *name ? name : leaf(h->alt));
  if (pocket_file_size(from) < (h->minSize > 0 ? h->minSize : 1) || blank(from))
    return FULLDEX_OUT_TOO_SMALL;
  bool ok;
  unsigned long long now = fulldex_hash(h->ours, &ok);
  char tag[200];
  // A save FullDex made this run under a name we didn't hand ours in as: it started a game of its own, so it never
  // replaces ours (on a GBA game's first play this took a blank save over a 135-hour one). Kept in the backups; its
  // name is learned so next time ours goes in under it.
  if (*name && h->oursHad && !snap_find(&h->before, name) && (!*h->theirs || strcasecmp(name, leaf(h->theirs)))) {
    snprintf(tag, sizeof tag, "%s-fulldex", h->tag);
    fulldex_backup(from, h->backups, tag);
    return FULLDEX_OUT_NEW_SAVE;
  }
  if (ok != h->oursHad || (ok && now != h->oursHash)) { // ours changed while FullDex ran: keep both, write nothing
    snprintf(tag, sizeof tag, "%s-fulldex", h->tag);
    fulldex_backup(from, h->backups, tag);
    return FULLDEX_OUT_BOTH_CHANGED;
  }
  if (ok && fulldex_hash(from, NULL) == now)
    return FULLDEX_OUT_NONE;
  snprintf(tag, sizeof tag, "%s-ropeaway", h->tag);
  if (ok && !fulldex_backup(h->ours, h->backups, tag))
    return FULLDEX_OUT_FAILED;
  return fulldex_copy(from, h->ours) ? FULLDEX_OUT_COPIED : FULLDEX_OUT_FAILED;
}

/* ---- the run ---- */
#ifdef _WIN32
static wchar_t *wide(const char *s) {
  int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
  wchar_t *w = n > 0 ? malloc(sizeof *w * (size_t)n) : NULL;
  if (w)
    MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
  return w;
}
int fulldex_run(const char *exe, const char *rom, void (*pump)(void *), void *user) {
  char dir[1200];
  parent(exe, dir, sizeof dir);
  size_t len = strlen(exe) + strlen(rom) + 32;
  char *cmd = malloc(len);
  if (!cmd)
    return -1;
  snprintf(cmd, len, "\"%s\" --rom \"%s\"", exe, rom);
  wchar_t *wexe = wide(exe), *wcmd = wide(cmd), *wdir = wide(dir);
  free(cmd);
  STARTUPINFOW si = {.cb = sizeof si};
  PROCESS_INFORMATION pi;
  memset(&pi, 0, sizeof pi);
  BOOL ok = wexe && wcmd && wdir && CreateProcessW(wexe, wcmd, NULL, NULL, FALSE, 0, NULL, wdir, &si, &pi);
  free(wexe);
  free(wcmd);
  free(wdir);
  if (!ok)
    return -1;
  AllowSetForegroundWindow(pi.dwProcessId);
  while (WaitForSingleObject(pi.hProcess, 100) == WAIT_TIMEOUT)
    if (pump)
      pump(user);
  DWORD code = 0;
  GetExitCodeProcess(pi.hProcess, &code);
  CloseHandle(pi.hThread);
  CloseHandle(pi.hProcess);
  return (int)code;
}
#else
int fulldex_run(const char *exe, const char *rom, void (*pump)(void *), void *user) {
  char dir[1200];
  parent(exe, dir, sizeof dir);
  pid_t pid = fork();
  if (pid == 0) {
    if (chdir(dir) != 0)
      _exit(127);
    execl(exe, exe, "--rom", rom, (char *)NULL);
    _exit(127);
  }
  if (pid < 0)
    return -1;
  int st = 0;
  for (;;) {
    pid_t r = waitpid(pid, &st, WNOHANG);
    if (r == pid)
      break;
    if (r < 0 && errno != EINTR)
      return -1;
    if (pump)
      pump(user);
    usleep(100000);
  }
  if (WIFEXITED(st))
    return WEXITSTATUS(st) == 127 ? -1 : WEXITSTATUS(st);
  return -1;
}
#endif
