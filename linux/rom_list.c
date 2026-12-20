/* GPL-3.0, see ../NOTICE. */
#include "rom_list.h"
#include "product.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_name.h"
#include "pc_game.h"
#include "pocket_os.h"
#include "rom_archive.h"

bool rom_list_playable(const char *name, bool nds) {
  const char *ext = strrchr(name, '.');
  return ext && (!strcasecmp(ext, ".gba") || !strcasecmp(ext, ".gbc") || !strcasecmp(ext, ".gb") ||
                 (nds && !strcasecmp(ext, ".nds")));
}

bool rom_list_n3ds = false;
bool rom_list_n3ds_file(const char *name) {
  const char *ext = strrchr(name, '.');
  return ext && (!strcasecmp(ext, ".3ds") || !strcasecmp(ext, ".cci"));
}

static bool same_path(const char *a, const char *b) {
#ifdef _WIN32
  // Either separator, any case: Windows' own rules.
  for (; *a && *b; a++, b++) {
    char x = *a == '\\' ? '/' : (char)tolower((unsigned char)*a), y = *b == '\\' ? '/' : (char)tolower((unsigned char)*b);
    if (x != y)
      return false;
  }
  return *a == *b;
#else
  return !strcmp(a, b);
#endif
}


/* LIBRARY CACHE (DATA/library-cache.txt): what a load works out about a file the slow way (opening a ROM for its
 * header, opening a .zip, reading a PC game's Game.ini and folder) kept with the file's size and date, so the next
 * load only looks at the file's entry. Only these facts are kept, never the list: a game added, renamed or removed
 * shows at once, and a changed file is worked out again. Deleting the file is always safe. */
#define CACHE_VERSION "1"
struct cache_entry {
  char *path, *val; // val: kind R "0"/"1" (Pokemon header), A the unpacked ROM's name, P the game's title
  long long size, time;
  char kind;
  bool seen;
};
static struct {
  struct cache_entry *e;
  int count, cap;
  int *hash; // open addressing into e, -1 empty
  int hashCap;
  bool dirty, loaded;
  char file[1100];
} cache;

static unsigned cache_hash(const char *s) {
  unsigned h = 2166136261u;
  for (; *s; s++)
    h = (h ^ (unsigned char)*s) * 16777619u;
  return h;
}
static void cache_index(int i) {
  for (unsigned h = cache_hash(cache.e[i].path) & (cache.hashCap - 1);; h = (h + 1) & (cache.hashCap - 1))
    if (cache.hash[h] < 0) {
      cache.hash[h] = i;
      return;
    }
}
static void cache_reset(void) {
  for (int i = 0; i < cache.count; i++) {
    free(cache.e[i].path);
    free(cache.e[i].val);
  }
  free(cache.e);
  free(cache.hash);
  memset(&cache, 0, sizeof cache);
}
static struct cache_entry *cache_find(const char *path, char kind) {
  if (!cache.hash)
    return NULL;
  for (unsigned h = cache_hash(path) & (cache.hashCap - 1); cache.hash[h] >= 0; h = (h + 1) & (cache.hashCap - 1)) {
    struct cache_entry *e = &cache.e[cache.hash[h]];
    if (e->kind == kind && !strcmp(e->path, path))
      return e;
  }
  return NULL;
}
static void cache_rehash(int want) {
  int cap = 256;
  while (cap < want * 2)
    cap *= 2;
  free(cache.hash);
  cache.hash = malloc((size_t)cap * sizeof *cache.hash);
  cache.hashCap = cap;
  if (!cache.hash) {
    cache.hashCap = 0;
    return;
  }
  for (int i = 0; i < cap; i++)
    cache.hash[i] = -1;
  for (int i = 0; i < cache.count; i++)
    cache_index(i);
}
/* Adds or replaces PATH's KIND entry. */
static void cache_put(const char *path, char kind, long long size, long long time, const char *val) {
  struct cache_entry *old = cache_find(path, kind);
  char *v = strdup(val);
  if (!v)
    return;
  if (old) {
    free(old->val);
    old->val = v;
    old->size = size;
    old->time = time;
    old->seen = true;
    cache.dirty = true;
    return;
  }
  if (cache.count == cache.cap) {
    int cap = cache.cap ? cache.cap * 2 : 256;
    struct cache_entry *e = realloc(cache.e, (size_t)cap * sizeof *e);
    if (!e) {
      free(v);
      return;
    }
    cache.e = e;
    cache.cap = cap;
  }
  char *p = strdup(path);
  if (!p) {
    free(v);
    return;
  }
  cache.e[cache.count] = (struct cache_entry){p, v, size, time, kind, true};
  cache.count++;
  if (!cache.hashCap || cache.count * 2 > cache.hashCap)
    cache_rehash(cache.count);
  else
    cache_index(cache.count - 1);
  cache.dirty = true;
}
/* PATH's KIND entry when its size and date still match. */
static const char *cache_get(const char *path, char kind, long long size, long long time) {
  struct cache_entry *e = cache_find(path, kind);
  if (!e || e->size != size || e->time != time)
    return NULL;
  e->seen = true;
  return e->val;
}
/* One line a file: kind, size, date, path, value, tab separated (a path never holds a tab or a newline). */
static void cache_load(const char *root) {
  cache_reset();
  cache.loaded = true;
  snprintf(cache.file, sizeof cache.file, "%s/library-cache.txt", root);
  cache_rehash(256);
  FILE *f = fopen(cache.file, "rb");
  if (!f)
    return;
  static char line[3300];
  bool good = fgets(line, sizeof line, f) && line[0] == '#' && !strncmp(line + 1, CACHE_VERSION "\n", 2);
  while (good && fgets(line, sizeof line, f)) {
    line[strcspn(line, "\r\n")] = 0;
    char kind = line[0];
    char *a = line + 1, *b, *c, *d;
    if (!strchr("RAP", kind) || *a != '\t' || !(b = strchr(a + 1, '\t')) || !(c = strchr(b + 1, '\t')) ||
        !(d = strchr(c + 1, '\t')))
      continue;
    *b = *c = *d = 0;
    cache_put(c + 1, kind, atoll(a + 1), atoll(b + 1), d + 1);
    cache.e[cache.count - 1].seen = false;
  }
  fclose(f);
  cache.dirty = false;
}
/* Writes the cache back when something changed; entries nobody asked about this load (files gone) are dropped. */
static void cache_save(void) {
  if (!cache.loaded)
    return;
  int gone = 0;
  for (int i = 0; i < cache.count; i++)
    gone += !cache.e[i].seen;
  if (!cache.dirty && !gone)
    return;
  char tmp[1200];
  snprintf(tmp, sizeof tmp, "%s.tmp", cache.file);
  FILE *f = fopen(tmp, "wb");
  if (!f)
    return;
  fprintf(f, "#" CACHE_VERSION "\n");
  for (int i = 0; i < cache.count; i++) {
    const struct cache_entry *e = &cache.e[i];
    if (e->seen && !strpbrk(e->path, "\t\r\n") && !strpbrk(e->val, "\t\r\n"))
      fprintf(f, "%c\t%lld\t%lld\t%s\t%s\n", e->kind, e->size, e->time, e->path, e->val);
  }
  bool ok = fclose(f) == 0;
  if (ok)
    ok = pocket_replace(tmp, cache.file);
  if (!ok)
    pocket_remove(tmp);
  cache.dirty = false;
}
/* game_header_is_pokemon, without opening the file when the cache knows it. */
static bool header_is_pokemon(const char *path) {
  if (!cache.loaded)
    return game_header_is_pokemon(path);
  long long size = pocket_file_size(path), time = pocket_file_time(path);
  const char *v = cache_get(path, 'R', size, time);
  if (v)
    return v[0] == '1';
  bool yes = game_header_is_pokemon(path);
  cache_put(path, 'R', size, time, yes ? "1" : "0");
  return yes;
}
/* A PC game's folder is told by Game.ini's size and date (the folder's own when there is none). */
static bool pc_signature(const char *dir, long long *size, long long *time) {
  char ini[1400];
  snprintf(ini, sizeof ini, "%s/Game.ini", dir);
  *size = pocket_file_size(ini);
  *time = *size >= 0 ? pocket_file_time(ini) : pocket_file_time(dir);
  return true;
}

static void add(struct rom_list *l, const char *folder, const char *name) {
  if (l->count >= POCKET_ROM_LIST_MAX)
    return;
  size_t n = strlen(folder) + strlen(name) + 2;
  char *path = malloc(n);
  if (!path)
    return;
  snprintf(path, n, "%s/%s", folder, name);
  for (int i = 0; i < l->count; i++)
    if (same_path(l->paths[i], path)) {
      free(path);
      return;
    }
  if (l->count == l->cap) {
    int cap = l->cap ? l->cap * 2 : 64;
    char **p = realloc(l->paths, cap * sizeof *p);
    if (!p) {
      free(path);
      return;
    }
    l->paths = p;
    char **q = realloc(l->labels, cap * sizeof *q);
    if (!q) {
      free(path);
      return;
    }
    l->labels = q;
    char **r = realloc(l->names, cap * sizeof *r);
    if (!r) {
      free(path);
      return;
    }
    l->names = r;
    l->cap = cap;
  }
  l->paths[l->count] = path;
  l->labels[l->count] = path + strlen(folder) + 1;
  char shown[256];
  struct pc_game_info pc;
  bool isDir = pocket_is_dir(path);
  const char *title = NULL;
  long long psize = 0, ptime = 0;
  if (isDir && cache.loaded) {
    pc_signature(path, &psize, &ptime);
    title = cache_get(path, 'P', psize, ptime);
  }
  if (title) // a PC game: the name it gives itself, written as a ROM's is
    game_pc_display_name(title, shown, sizeof shown);
  else if (isDir && pc_game_info(path, &pc)) {
    game_pc_display_name(pc.title, shown, sizeof shown);
    if (cache.loaded)
      cache_put(path, 'P', psize, ptime, pc.title);
  } else
    game_display_name(l->labels[l->count], isDir ? false : header_is_pokemon(path), shown, sizeof shown);
  size_t len = strlen(shown) + 1;
  l->names[l->count] = malloc(len);
  if (!l->names[l->count]) {
    free(path);
    return;
  }
  memcpy(l->names[l->count], shown, len);
  l->count++;
}

/* .zip / .7z: where their games are unpacked (DATA/unpacked/<archive's name>/), set by rom_list_load. */
static char unpackRoot[1100];

struct scan {
  struct rom_list *list;
  const char *folder;
  bool nds;
  int romDepth; // how many more folders down ROM files are listed (3 from the added folder; below 0: none here)
  int pcDepth; // PC FAN GAMES: how many more folders down a game's folder is looked for
};
static void each(const char *name, void *user) {
  struct scan *s = user;
  if (rom_list_playable(name, s->nds) || (rom_list_n3ds && rom_list_n3ds_file(name) && name[0] != '.')) {
    if (s->romDepth >= 0)
      add(s->list, s->folder, name);
    return;
  }
  // A game in a .zip or .7z: its unpacked copy is the one listed (and played; its save is the copy's).
  if (rom_archive_is(name) && name[0] != '.') {
    if (s->romDepth >= 0 && *unpackRoot) {
      char archive[1400], dir[1400], rom[1600];
      snprintf(archive, sizeof archive, "%s/%s", s->folder, name);
      snprintf(dir, sizeof dir, "%s/%s", unpackRoot, name);
      // Known from an earlier load: the archive hasn't changed and its game is still unpacked, so it isn't opened.
      long long size = cache.loaded ? pocket_file_size(archive) : -1, time = cache.loaded ? pocket_file_time(archive) : 0;
      const char *known = cache.loaded ? cache_get(archive, 'A', size, time) : NULL;
      if (known) {
        snprintf(rom, sizeof rom, "%s/%s", dir, known);
        if (pocket_exists(rom)) {
          add(s->list, dir, known);
          return;
        }
      }
      if (pocket_mkdir(unpackRoot) && rom_archive_unpack(archive, dir, s->nds, rom, sizeof rom)) {
        add(s->list, dir, rom + strlen(dir) + 1);
        if (cache.loaded)
          cache_put(archive, 'A', size, time, rom + strlen(dir) + 1);
      }
    }
    return;
  }
  // Not a game: a folder up to three levels down (players keep gba / nds / hacks folders, and folders in those, as
  // upstream's 1.7.1 lists them), or nothing (a file can't be listed). Hidden ones (.stfolder, .stversions: a synced
  // folder's) are skipped.
  if ((s->romDepth <= 0 && s->pcDepth <= 0) || name[0] == '.')
    return;
  size_t n = strlen(s->folder) + strlen(name) + 2;
  char *sub = malloc(n);
  if (!sub)
    return;
  snprintf(sub, n, "%s/%s", s->folder, name);
  if (pocket_is_dir(sub)) {
    // PC FAN GAMES: a game's folder (Game.ini and its scripts) is a game in the list, looked for up to three folders
    // down (roms/rpg/<game>, or a game in a folder of its own inside its download's).
    if (s->pcDepth > 0 && pc_game_dir(sub))
      add(s->list, s->folder, name);
    else {
      struct scan inner = {s->list, sub, s->nds, s->romDepth - 1, s->pcDepth - 1};
      if (inner.romDepth >= 0 || inner.pcDepth > 0)
        pocket_list_dir(sub, each, &inner);
    }
  }
  free(sub);
}

void rom_list_scan(struct rom_list *l, const char *folder, bool nds) {
  struct scan s = {l, folder, nds, 3, 3};
  pocket_list_dir(folder, each, &s);
}

static int by_label(const void *a, const void *b) {
  const char *const *x = a, *const *y = b;
  int c = strcasecmp(x[0], y[0]);
  if (!c)
    c = strcasecmp(x[1], y[1]);
  return c ? c : strcmp(x[2], y[2]);
}

int rom_folders_read(const char *root, char folders[][POCKET_FOLDER_MAX], int max) {
  char path[1100];
  snprintf(path, sizeof path, "%s/%s", root, POCKET_ROM_FOLDERS_FILE);
  FILE *f = fopen(path, "r");
  int n = 0;
  if (f) {
    char line[POCKET_FOLDER_MAX + 8];
    while (n < max && fgets(line, sizeof line, f)) {
      char *s = line, *e;
      if ((unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF)
        s += 3; // Notepad's UTF-8 mark
      while (isspace((unsigned char)*s))
        s++;
      e = s + strlen(s);
      while (e > s && isspace((unsigned char)e[-1]))
        *--e = 0;
      if (*s == '"' && e > s + 1 && e[-1] == '"') {
        *--e = 0;
        s++;
      }
      while (e > s + 1 && (e[-1] == '/' || e[-1] == '\\') && e[-2] != ':')
        *--e = 0;
      if (*s && *s != '#' && strlen(s) < POCKET_FOLDER_MAX)
        snprintf(folders[n++], POCKET_FOLDER_MAX, "%s", s);
    }
    fclose(f);
  }
  return n;
}

bool rom_folders_write(const char *root, char folders[][POCKET_FOLDER_MAX], int count) {
  char path[1100], tmp[1200];
  snprintf(path, sizeof path, "%s/%s", root, POCKET_ROM_FOLDERS_FILE);
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  FILE *f = fopen(tmp, "w");
  if (!f)
    return false;
  fputs("# Game folders " PRODUCT_NAME " lists, one a line (each searched three levels deep).\n", f);
  for (int i = 0; i < count; i++)
    fprintf(f, "%s\n", folders[i]);
  bool ok = fclose(f) == 0 && pocket_replace(tmp, path);
  if (!ok)
    pocket_remove(tmp);
  return ok;
}

// PATH inside FOLDER: FOLDER, a separator, more.
static bool inside(const char *path, const char *folder) {
  size_t n = strlen(folder);
  if (!n || strlen(path) <= n + 1)
    return false;
  char *head = malloc(n + 1);
  if (!head)
    return false;
  memcpy(head, path, n);
  head[n] = 0;
  bool same = same_path(head, folder);
  free(head);
  char last = folder[n - 1], next = path[n];
  return same && (last == '/' || last == '\\' || next == '/' || next == '\\');
}

bool rom_in_added_folder(const char *root, const char *rom) {
  static char folders[POCKET_FOLDERS_MAX][POCKET_FOLDER_MAX];
  int n = rom_folders_read(root, folders, POCKET_FOLDERS_MAX);
  for (int i = 0; i < n; i++)
    if (inside(rom, folders[i]))
      return true;
  return false;
}

void rom_list_load(struct rom_list *l, const char *root, bool nds) {
  snprintf(unpackRoot, sizeof unpackRoot, "%s/unpacked", root);
  char path[1100];
  snprintf(path, sizeof path, "%s/roms", root);
  cache_load(root);
  rom_list_scan(l, path, nds);
  static char folders[POCKET_FOLDERS_MAX][POCKET_FOLDER_MAX];
  int n = rom_folders_read(root, folders, POCKET_FOLDERS_MAX);
  for (int i = 0; i < n; i++)
    rom_list_scan(l, folders[i], nds);
  cache_save();
  cache.loaded = false; // a scan on its own (rom_list_scan) works as it always did
  // RENAME: the player's own names (DATA/names.txt) over the made-up ones, which are kept: the art is filed by them.
  l->autoNames = l->count ? calloc((size_t)l->count, sizeof *l->autoNames) : NULL;
  for (int i = 0; i < l->count; i++) {
    char own[256];
    if (game_custom_name(root, l->labels[i], own, sizeof own)) {
      char *copy = strdup(own);
      if (copy) {
        if (l->autoNames)
          l->autoNames[i] = l->names[i];
        else
          free(l->names[i]);
        l->names[i] = copy;
      }
    }
  }
  // Sorted as quads (name, label, path, made-up name), so the arrays keep in step.
  char **pairs = malloc(4 * (size_t)l->count * sizeof *pairs);
  if (!pairs)
    return;
  for (int i = 0; i < l->count; i++) {
    pairs[4 * i] = l->names[i];
    pairs[4 * i + 1] = l->labels[i];
    pairs[4 * i + 2] = l->paths[i];
    pairs[4 * i + 3] = l->autoNames ? l->autoNames[i] : NULL;
  }
  qsort(pairs, l->count, 4 * sizeof *pairs, by_label);
  for (int i = 0; i < l->count; i++) {
    l->names[i] = pairs[4 * i];
    l->labels[i] = pairs[4 * i + 1];
    l->paths[i] = pairs[4 * i + 2];
    if (l->autoNames)
      l->autoNames[i] = pairs[4 * i + 3];
  }
  free(pairs);
}

void rom_list_free(struct rom_list *l) {
  for (int i = 0; i < l->count; i++) {
    free(l->paths[i]);
    free(l->names[i]);
    if (l->autoNames)
      free(l->autoNames[i]);
  }
  free(l->autoNames);
  free(l->paths);
  free(l->labels);
  free(l->names);
  *l = (struct rom_list){0};
}

void rom_save_beside(char *out, size_t size, const char *rom) {
  const char *file = strrchr(rom, '/');
#ifdef _WIN32
  const char *back = strrchr(rom, '\\');
  if (back && (!file || back > file))
    file = back;
#endif
  file = file ? file + 1 : rom;
  const char *dot = strrchr(file, '.');
  int keep = dot && dot != file ? (int)(dot - rom) : (int)strlen(rom);
  snprintf(out, size, "%.*s.sav", keep, rom);
}

bool rom_copy_file(const char *from, const char *to) {
  FILE *in = fopen(from, "rb");
  if (!in)
    return false;
  char tmp[1200];
  snprintf(tmp, sizeof tmp, "%s.tmp", to);
  FILE *out = fopen(tmp, "wb");
  bool ok = out != NULL;
  char buf[65536];
  size_t n;
  while (ok && (n = fread(buf, 1, sizeof buf, in)) > 0)
    ok = fwrite(buf, 1, n, out) == n;
  ok = ok && !ferror(in);
  fclose(in);
  if (out && fclose(out) != 0)
    ok = false;
  if (ok)
    ok = pocket_replace(tmp, to);
  if (!ok)
    pocket_remove(tmp);
  return ok;
}

static char folderList[POCKET_FOLDERS_MAX][POCKET_FOLDER_MAX];

bool rom_folders_add(const char *root, const char *folder) {
  int n = rom_folders_read(root, folderList, POCKET_FOLDERS_MAX);
  if (n >= POCKET_FOLDERS_MAX || !*folder || strlen(folder) >= POCKET_FOLDER_MAX)
    return false;
  for (int i = 0; i < n; i++)
    if (same_path(folderList[i], folder))
      return false;
  snprintf(folderList[n++], POCKET_FOLDER_MAX, "%s", folder);
  return rom_folders_write(root, folderList, n);
}

bool rom_folders_remove(const char *root, int index) {
  int n = rom_folders_read(root, folderList, POCKET_FOLDERS_MAX);
  if (index < 0 || index >= n)
    return false;
  memmove(folderList[index], folderList[index + 1], (size_t)(n - index - 1) * POCKET_FOLDER_MAX);
  return rom_folders_write(root, folderList, n - 1);
}

struct names {
  char **names;
  int count, cap;
  const char *dir;
  const char *ext; // files ending in it are listed too (NULL = folders only)
};
static void push(struct names *n, const char *s) {
  if (n->count == n->cap) {
    int cap = n->cap ? n->cap * 2 : 32;
    char **p = realloc(n->names, (size_t)cap * sizeof *p);
    if (!p)
      return;
    n->names = p;
    n->cap = cap;
  }
  char *copy = strdup(s);
  if (copy)
    n->names[n->count++] = copy;
}
static void root_each(const char *path, void *user) { push(user, path); }
static void dir_each(const char *name, void *user) {
  struct names *n = user;
  if (name[0] == '.')
    return;
  char path[POCKET_FOLDER_MAX + 300];
  rom_dir_join(path, sizeof path, n->dir, name);
  // EXT may list several, split by '|' (".png|.jpg").
  bool match = false;
  size_t len = strlen(name);
  for (const char *e = n->ext; e && *e && !match;) {
    size_t el = strcspn(e, "|");
    match = el && len > el && !strncasecmp(name + len - el, e, el);
    e += el + (e[el] == '|');
  }
  if (match || pocket_is_dir(path))
    push(n, name);
}
static int by_name(const void *a, const void *b) {
  return strcasecmp(*(char *const *)a, *(char *const *)b);
}

int rom_dir_entries(const char *dir, char ***out) { return rom_dir_entries_with(dir, NULL, out); }

int rom_dir_entries_with(const char *dir, const char *ext, char ***out) {
  struct names n = {.dir = dir, .ext = ext};
  if (!*dir)
    pocket_roots(root_each, &n);
  else {
    pocket_list_dir(dir, dir_each, &n);
    qsort(n.names, (size_t)n.count, sizeof *n.names, by_name);
  }
  *out = n.names;
  return n.count;
}

void rom_dir_entries_free(char **names, int count) {
  for (int i = 0; i < count; i++)
    free(names[i]);
  free(names);
}

static bool separator(char c) {
#ifdef _WIN32
  return c == '/' || c == '\\';
#else
  return c == '/';
#endif
}

void rom_dir_join(char *out, size_t size, const char *dir, const char *name) {
  size_t n = strlen(dir);
#ifdef _WIN32
  const char *sep = "\\";
#else
  const char *sep = "/";
#endif
  snprintf(out, size, "%s%s%s", dir, n && separator(dir[n - 1]) ? "" : sep, name);
}

void rom_dir_up(char *dir) {
  size_t n = strlen(dir);
  while (n > 1 && separator(dir[n - 1]) && dir[n - 2] != ':')
    dir[--n] = 0;
  // A root ("C:\", "/") goes back to the top.
  if ((n == 1 && separator(dir[0])) || (n == 3 && dir[1] == ':' && separator(dir[2])) || (n == 2 && dir[1] == ':')) {
    dir[0] = 0;
    return;
  }
  char *cut = NULL;
  for (char *p = dir; *p; p++)
    if (separator(*p))
      cut = p;
  if (!cut) {
    dir[0] = 0;
    return;
  }
  // Keep a root's separator: "C:\Games" -> "C:\", "/home" -> "/".
  if (cut == dir || (cut == dir + 2 && dir[1] == ':'))
    cut[1] = 0;
  else
    *cut = 0;
}
