/* ADD TO STEAM: games as non-Steam shortcuts in the player's Steam library. GPL-3.0, see ../NOTICE. */
#include "steam.h"
#include "pocket_os.h"
#include "shortcut.h"
#include "product.h"
#include "zlib.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <limits.h>
#include <signal.h>
#include <sys/types.h>
#include <unistd.h>
#endif

/* ------------------------------------------------------------------ binary KeyValues */

static char *vdup(const char *s) {
  size_t n = strlen(s) + 1;
  char *d = malloc(n);
  if (d)
    memcpy(d, s, n);
  return d;
}

static int num_size(int type) {
  return type == VDF_INT32 || type == VDF_FLOAT32 ? 4 : type == VDF_UINT64 || type == VDF_INT64 ? 8 : 0;
}

struct reader {
  const unsigned char *p, *end;
};
static const char *read_cstr(struct reader *r) {
  const unsigned char *s = r->p;
  while (r->p < r->end && *r->p)
    r->p++;
  if (r->p >= r->end)
    return NULL;
  r->p++;
  return (const char *)s;
}
static bool read_map(struct reader *r, struct vdf_node *map, int depth) {
  if (depth > 32)
    return false;
  while (r->p < r->end) {
    int type = *r->p++;
    if (type == VDF_END)
      return true;
    const char *key = read_cstr(r);
    if (!key)
      return false;
    struct vdf_node *n = vdf_add(map, type, key);
    if (!n)
      return false;
    if (type == VDF_MAP) {
      if (!read_map(r, n, depth + 1))
        return false;
    } else if (type == VDF_STRING) {
      const char *s = read_cstr(r);
      if (!s || !(n->str = vdup(s)))
        return false;
    } else if (num_size(type)) {
      int size = num_size(type);
      if (r->end - r->p < size)
        return false;
      for (int i = 0; i < size; i++)
        n->num |= (uint64_t)r->p[i] << (8 * i);
      r->p += size;
    } else
      return false; // a type it doesn't know: never guess its size
  }
  return false;
}

bool vdf_parse(const unsigned char *data, size_t len, struct vdf_node *out) {
  memset(out, 0, sizeof *out);
  out->type = VDF_MAP;
  struct reader r = {data, data + len};
  // The file is the root's contents and its end mark; some writers leave one more end mark after it.
  if (read_map(&r, out, 0) && (r.p == r.end || (r.end - r.p == 1 && *r.p == VDF_END)))
    return true;
  vdf_free(out);
  memset(out, 0, sizeof *out);
  out->type = VDF_MAP;
  return false;
}

struct buf {
  unsigned char *d;
  size_t n, cap;
  bool bad;
};
static void put(struct buf *b, const void *src, size_t n) {
  if (b->bad)
    return;
  if (b->n + n > b->cap) {
    size_t cap = b->cap ? b->cap * 2 : 4096;
    while (cap < b->n + n)
      cap *= 2;
    unsigned char *d = realloc(b->d, cap);
    if (!d) {
      b->bad = true;
      return;
    }
    b->d = d, b->cap = cap;
  }
  memcpy(b->d + b->n, src, n);
  b->n += n;
}
static void put_byte(struct buf *b, int c) {
  unsigned char u = (unsigned char)c;
  put(b, &u, 1);
}
static void write_map(struct buf *b, const struct vdf_node *map) {
  for (int i = 0; i < map->count; i++) {
    const struct vdf_node *n = &map->kids[i];
    put_byte(b, n->type);
    put(b, n->key, strlen(n->key) + 1);
    if (n->type == VDF_MAP)
      write_map(b, n);
    else if (n->type == VDF_STRING)
      put(b, n->str ? n->str : "", strlen(n->str ? n->str : "") + 1);
    else
      for (int k = 0; k < num_size(n->type); k++)
        put_byte(b, (int)(n->num >> (8 * k) & 0xff));
  }
  put_byte(b, VDF_END);
}
unsigned char *vdf_write(const struct vdf_node *root, size_t *len) {
  struct buf b = {0};
  write_map(&b, root);
  if (b.bad) {
    free(b.d);
    return NULL;
  }
  *len = b.n;
  return b.d;
}

void vdf_free(struct vdf_node *n) {
  for (int i = 0; i < n->count; i++)
    vdf_free(&n->kids[i]);
  free(n->kids);
  free(n->key);
  free(n->str);
  n->kids = NULL, n->key = n->str = NULL, n->count = n->cap = 0;
}

struct vdf_node *vdf_get(const struct vdf_node *map, const char *key) {
  for (int i = 0; map && i < map->count; i++)
    if (!strcasecmp(map->kids[i].key, key))
      return &map->kids[i];
  return NULL;
}
struct vdf_node *vdf_add(struct vdf_node *map, int type, const char *key) {
  if (map->count == map->cap) {
    int cap = map->cap ? map->cap * 2 : 8;
    struct vdf_node *k = realloc(map->kids, (size_t)cap * sizeof *k);
    if (!k)
      return NULL;
    map->kids = k, map->cap = cap;
  }
  struct vdf_node *n = &map->kids[map->count];
  memset(n, 0, sizeof *n);
  n->type = type;
  if (!(n->key = vdup(key)))
    return NULL;
  map->count++;
  return n;
}
void vdf_set_string(struct vdf_node *map, const char *key, const char *value) {
  struct vdf_node *n = vdf_get(map, key);
  if (!n)
    n = vdf_add(map, VDF_STRING, key);
  if (!n)
    return;
  free(n->str);
  n->type = VDF_STRING;
  n->str = vdup(value);
}
void vdf_set_int(struct vdf_node *map, const char *key, int32_t value) {
  struct vdf_node *n = vdf_get(map, key);
  if (!n)
    n = vdf_add(map, VDF_INT32, key);
  if (n) {
    n->type = VDF_INT32;
    n->num = (uint32_t)value;
  }
}

/* ------------------------------------------------------------------ shortcuts */

uint32_t steam_shortcut_id(const char *exe, const char *name) {
  uLong c = crc32(0L, Z_NULL, 0);
  c = crc32(c, (const Bytef *)exe, (uInt)strlen(exe));
  c = crc32(c, (const Bytef *)name, (uInt)strlen(name));
  return (uint32_t)c | 0x80000000u;
}

static unsigned char *read_all(const char *path, size_t *len) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  size_t cap = 65536, n = 0;
  unsigned char *d = malloc(cap);
  while (d) {
    if (n == cap) {
      unsigned char *g = cap < (64u << 20) ? realloc(d, cap * 2) : NULL;
      if (!g) {
        free(d);
        d = NULL;
        break;
      }
      d = g, cap *= 2;
    }
    size_t got = fread(d + n, 1, cap - n, f);
    n += got;
    if (!got)
      break;
  }
  bool err = ferror(f);
  fclose(f);
  if (err) {
    free(d);
    return NULL;
  }
  *len = n;
  return d;
}
static bool write_all(const char *path, const unsigned char *d, size_t len) {
  char tmp[2200];
  snprintf(tmp, sizeof tmp, "%.2100s.pokedaisy-tmp", path);
  FILE *f = fopen(tmp, "wb");
  if (!f)
    return false;
  bool ok = fwrite(d, 1, len, f) == len;
  ok = fclose(f) == 0 && ok;
  if (ok && pocket_replace(tmp, path))
    return true;
  pocket_remove(tmp);
  return false;
}

static const char *ext_of(const char *path) {
  const char *dot = strrchr(path, '.'), *a = strrchr(path, '/'), *b = strrchr(path, '\\');
  return dot && dot > a && dot > b ? dot : "";
}
/* The game has art of this kind in the grid folder already (the player's own, or added before). */
static bool grid_has(const char *grid, uint32_t id, const char *suffix) {
  static const char *const exts[] = {".png", ".jpg", ".jpeg", ".webp"};
  char path[2100];
  for (int i = 0; i < 4; i++) {
    snprintf(path, sizeof path, "%.1800s/%u%s%s", grid, id, suffix, exts[i]);
    if (pocket_exists(path))
      return true;
  }
  return false;
}
static void grid_art(const char *grid, struct steam_game *g, char *iconPath, size_t iconSize) {
  iconPath[0] = 0;
  char path[2100];
  if (g->art && *g->art && !grid_has(grid, g->id, "p")) {
    const char *ext = ext_of(g->art);
    if (!strcasecmp(ext, ".png") || !strcasecmp(ext, ".jpg") || !strcasecmp(ext, ".jpeg")) {
      size_t len = 0;
      unsigned char *d = read_all(g->art, &len);
      snprintf(path, sizeof path, "%.1800s/%up%s", grid, g->id, !strcasecmp(ext, ".png") ? ".png" : ".jpg");
      if (d && len)
        write_all(path, d, len);
      free(d);
    }
  }
  snprintf(path, sizeof path, "%.1800s/%u_icon.png", grid, g->id);
  if (pocket_exists(path))
    snprintf(iconPath, iconSize, "%s", path);
  else if (g->icon) {
    size_t len = 0;
    unsigned char *png = shortcut_png(g->icon, STEAM_ICON_SIZE, &len);
    if (png && write_all(path, png, len))
      snprintf(iconPath, iconSize, "%s", path);
    free(png);
  }
#ifdef _WIN32
  for (char *p = iconPath; *p; p++)
    if (*p == '/')
      *p = '\\';
#endif
}

static void quoted(const char *s, char *out, size_t size) { snprintf(out, size, "\"%.1400s\"", s); }
static void folder_of(const char *path, char *out, size_t size) {
  snprintf(out, size, "%s", path);
  char *a = strrchr(out, '/'), *b = strrchr(out, '\\'), *cut = a > b ? a : b;
  if (cut)
    *cut = 0;
}

int steam_add_games(const char *config, const char *exe, const char *data, struct steam_game *games, int count) {
  char file[1900], backup[1900], grid[1800];
  snprintf(file, sizeof file, "%.1700s/shortcuts.vdf", config);
  snprintf(backup, sizeof backup, "%.1700s/shortcuts.vdf.pokedaisy-backup", config);
  snprintf(grid, sizeof grid, "%.1700s/grid", config);
  struct vdf_node root;
  size_t len = 0;
  unsigned char *old = read_all(file, &len);
  if (old) {
    if (!vdf_parse(old, len, &root)) { // a file it can't read is never replaced
      free(old);
      return -1;
    }
  } else {
    if (pocket_exists(file))
      return -1;
    memset(&root, 0, sizeof root);
    root.type = VDF_MAP;
  }
  struct vdf_node *list = vdf_get(&root, "shortcuts");
  if (!list && !(list = vdf_add(&root, VDF_MAP, "shortcuts"))) {
    vdf_free(&root);
    free(old);
    return -1;
  }
  if (list->type != VDF_MAP) {
    vdf_free(&root);
    free(old);
    return -1;
  }
  int next = 0;
  for (int i = 0; i < list->count; i++) {
    int k = atoi(list->kids[i].key);
    if (k >= next)
      next = k + 1;
  }
  char qexe[1420], qdir[1420], dir[1400], args[3000], icon[2100], index[16];
  quoted(exe, qexe, sizeof qexe);
  folder_of(exe, dir, sizeof dir);
  quoted(dir, qdir, sizeof qdir);
  pocket_mkdir(grid);
  int added = 0;
  for (int i = 0; i < count; i++) {
    struct steam_game *g = &games[i];
    g->id = steam_shortcut_id(qexe, g->name);
    g->result = STEAM_THERE;
    bool there = false;
    for (int k = 0; k < list->count && !there; k++) {
      struct vdf_node *id = vdf_get(&list->kids[k], "appid");
      struct vdf_node *name = vdf_get(&list->kids[k], "AppName");
      struct vdf_node *x = vdf_get(&list->kids[k], "Exe");
      there = (id && (uint32_t)id->num == g->id) ||
              (name && name->str && x && x->str && !strcmp(name->str, g->name) && !strcasecmp(x->str, qexe));
    }
    grid_art(grid, g, icon, sizeof icon);
    if (there)
      continue;
    snprintf(index, sizeof index, "%d", next++);
    struct vdf_node *e = vdf_add(list, VDF_MAP, index);
    if (!e)
      break;
    snprintf(args, sizeof args, "--data \"%s\" \"%s\"", data, g->rom);
    vdf_set_int(e, "appid", (int32_t)g->id);
    vdf_set_string(e, "AppName", g->name);
    vdf_set_string(e, "Exe", qexe);
    vdf_set_string(e, "StartDir", qdir);
    vdf_set_string(e, "icon", icon);
    vdf_set_string(e, "ShortcutPath", "");
    vdf_set_string(e, "LaunchOptions", args);
    vdf_set_int(e, "IsHidden", 0);
    vdf_set_int(e, "AllowDesktopConfig", 1);
    vdf_set_int(e, "AllowOverlay", 1);
    vdf_set_int(e, "OpenVR", 0);
    vdf_set_int(e, "Devkit", 0);
    vdf_set_string(e, "DevkitGameID", "");
    vdf_set_int(e, "DevkitOverrideAppID", 0);
    vdf_set_int(e, "LastPlayTime", 0);
    vdf_set_string(e, "FlatpakAppID", "");
    struct vdf_node *tags = vdf_add(e, VDF_MAP, "tags");
    if (tags)
      vdf_set_string(tags, "0", PRODUCT_NAME);
    g->result = STEAM_ADDED;
    added++;
  }
  int r = added;
  if (added) {
    size_t outLen = 0;
    unsigned char *out = vdf_write(&root, &outLen);
    if (!out || (old && !write_all(backup, old, len)) || !write_all(file, out, outLen))
      r = -1;
    free(out);
  }
  vdf_free(&root);
  free(old);
  return r;
}

/* ------------------------------------------------------------------ where Steam is */

bool steam_recent_account(const char *text, char *out, size_t size) {
  // "users" { "7656...": { ... "MostRecent" "1" ... } ... }: the id whose block says MostRecent 1 (or the only one).
  const char *p = text;
  char first[32] = "";
  int ids = 0;
  while ((p = strstr(p, "\"7656"))) {
    const char *q = p + 1;
    size_t n = strspn(q, "0123456789");
    if (n < 15 || n > 20 || q[n] != '"') {
      p = q;
      continue;
    }
    unsigned long long id = strtoull(q, NULL, 10);
    const char *open = strchr(q + n, '{'), *close = open ? strchr(open, '}') : NULL;
    if (!open || !close)
      break;
    unsigned long long account = id - 76561197960265728ULL;
    char name[32];
    snprintf(name, sizeof name, "%llu", account);
    if (!ids++)
      snprintf(first, sizeof first, "%s", name);
    for (const char *m = open; m && m < close; m++) {
      m = strstr(m, "\"MostRecent\"");
      if (!m || m > close)
        break;
      const char *v = m + strlen("\"MostRecent\"");
      while (*v == ' ' || *v == '\t')
        v++;
      if (!strncmp(v, "\"1\"", 3)) {
        snprintf(out, size, "%s", name);
        return true;
      }
    }
    p = close;
  }
  if (ids == 1) {
    snprintf(out, size, "%s", first);
    return true;
  }
  return false;
}

static bool steam_root(char *out, size_t size) {
#ifdef _WIN32
  wchar_t path[MAX_PATH * 2];
  DWORD bytes = sizeof path;
  if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, NULL, path, &bytes) ==
          ERROR_SUCCESS &&
      WideCharToMultiByte(CP_UTF8, 0, path, -1, out, (int)size, NULL, NULL) && pocket_is_dir(out))
    return true;
  snprintf(out, size, "C:/Program Files (x86)/Steam");
  return pocket_is_dir(out);
#else
  const char *home = getenv("HOME");
  if (!home)
    return false;
  const char *tries[] = {"%s/.local/share/Steam", "%s/.steam/steam", "%s/.var/app/com.valvesoftware.Steam/.local/share/Steam"};
  for (int i = 0; i < 3; i++) {
    char path[1200], real[PATH_MAX];
    snprintf(path, sizeof path, tries[i], home);
    snprintf(out, size, "%.1000s", realpath(path, real) ? real : path);
    char users[1300];
    snprintf(users, sizeof users, "%s/userdata", out);
    if (pocket_is_dir(users))
      return true;
  }
  return false;
#endif
}

struct newest {
  const char *userdata;
  char best[64];
  long long when;
};
static void newest_each(const char *name, void *user) {
  struct newest *n = user;
  if (!*name || strspn(name, "0123456789") != strlen(name) || !strcmp(name, "0"))
    return;
  char path[1500];
  snprintf(path, sizeof path, "%s/%s/config/localconfig.vdf", n->userdata, name);
  long long t = pocket_file_time(path);
  if (pocket_exists(path) && (!n->best[0] || t > n->when)) {
    snprintf(n->best, sizeof n->best, "%s", name);
    n->when = t;
  }
}

bool steam_config_folder(char *out, size_t size) {
  char root[1100], path[1400];
  if (!steam_root(root, sizeof root))
    return false;
  char account[64] = "";
  snprintf(path, sizeof path, "%s/config/loginusers.vdf", root);
  size_t len = 0;
  char *text = (char *)read_all(path, &len);
  if (text) {
    char *t = realloc(text, len + 1);
    if (t) {
      t[len] = 0;
      text = t;
      steam_recent_account(text, account, sizeof account);
    }
    free(text);
  }
  if (*account) {
    snprintf(out, size, "%s/userdata/%s", root, account);
    if (!pocket_is_dir(out))
      account[0] = 0;
  }
  if (!*account) {
    snprintf(path, sizeof path, "%s/userdata", root);
    struct newest n = {.userdata = path};
    pocket_list_dir(path, newest_each, &n);
    if (!n.best[0])
      return false;
    snprintf(account, sizeof account, "%s", n.best);
  }
  snprintf(out, size, "%s/userdata/%s/config", root, account);
  pocket_mkdir(out);
  return pocket_is_dir(out);
}

bool steam_running(void) {
#ifdef _WIN32
  DWORD pid = 0, bytes = sizeof pid;
  if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam\\ActiveProcess", L"pid", RRF_RT_REG_DWORD, NULL, &pid,
                   &bytes) != ERROR_SUCCESS ||
      !pid)
    return false;
  HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
  if (!h)
    return false;
  DWORD code = 0;
  bool alive = GetExitCodeProcess(h, &code) && code == STILL_ACTIVE;
  CloseHandle(h);
  return alive;
#else
  const char *home = getenv("HOME");
  const char *tries[] = {"%s/.steam/steam.pid", "%s/.var/app/com.valvesoftware.Steam/.steam/steam.pid"};
  for (int i = 0; home && i < 2; i++) {
    char path[1200], comm[64] = "";
    snprintf(path, sizeof path, tries[i], home);
    FILE *f = fopen(path, "r");
    long pid = 0;
    if (f) {
      if (fscanf(f, "%ld", &pid) != 1)
        pid = 0;
      fclose(f);
    }
    if (pid <= 0 || kill((pid_t)pid, 0) != 0)
      continue;
    snprintf(path, sizeof path, "/proc/%ld/comm", pid);
    f = fopen(path, "r");
    if (f) {
      if (!fgets(comm, sizeof comm, f))
        comm[0] = 0;
      fclose(f);
    }
    if (strstr(comm, "steam"))
      return true;
  }
  return false;
#endif
}

bool steam_program(char *out, size_t size) {
#ifdef _WIN32
  wchar_t exe[MAX_PATH * 4];
  if (!GetModuleFileNameW(NULL, exe, MAX_PATH * 4))
    return false;
  return WideCharToMultiByte(CP_UTF8, 0, exe, -1, out, (int)size, NULL, NULL) > 0;
#else
  const char *appimage = getenv("APPIMAGE"); // an AppImage runs from a mount that goes away: the image itself
  if (appimage) {
    snprintf(out, size, "%s", appimage);
    return true;
  }
  char exe[PATH_MAX];
  ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
  if (n <= 0)
    return false;
  exe[n] = 0;
  snprintf(out, size, "%s", exe);
  return true;
#endif
}
