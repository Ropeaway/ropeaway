/* GPL-3.0, see ../NOTICE. MY LOOK's own themes (my_themes.h). */
#include "my_themes.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pocket_os.h"

static struct {
  char root[1024];
  int count;
  struct my_theme themes[PD_MY_THEMES];
} store;

static void reason(char *err, size_t n, const char *text) {
  if (err && n)
    snprintf(err, n, "%s", text);
}

/* ---- A small JSON reader: one object of strings, numbers, booleans, null and arrays of strings. ---- */

struct reader {
  const char *p;
  bool bad;
};

static void ws(struct reader *r) {
  while (*r->p == ' ' || *r->p == '\t' || *r->p == '\n' || *r->p == '\r')
    r->p++;
}

/* A string into OUT (cut at SIZE), \u escapes as UTF-8. */
static bool string(struct reader *r, char *out, size_t size) {
  ws(r);
  if (*r->p != '"')
    return false;
  r->p++;
  size_t n = 0;
  while (*r->p && *r->p != '"') {
    unsigned cp = (unsigned char)*r->p++;
    if (cp < 0x20)
      return false;
    if (cp == '\\') {
      char e = *r->p++;
      switch (e) {
      case '"': cp = '"'; break;
      case '\\': cp = '\\'; break;
      case '/': cp = '/'; break;
      case 'b': cp = '\b'; break;
      case 'f': cp = '\f'; break;
      case 'n': cp = '\n'; break;
      case 'r': cp = '\r'; break;
      case 't': cp = '\t'; break;
      case 'u': {
        cp = 0;
        for (int i = 0; i < 4; i++) {
          char h = *r->p++;
          if (!isxdigit((unsigned char)h))
            return false;
          cp = cp * 16 + (unsigned)(isdigit((unsigned char)h) ? h - '0' : (tolower((unsigned char)h) - 'a' + 10));
        }
        break;
      }
      default:
        return false;
      }
      // UTF-8 for what the escape named (a lone surrogate as it stands).
      char u[4];
      int k = 0;
      if (cp < 0x80)
        u[k++] = (char)cp;
      else if (cp < 0x800)
        u[k++] = (char)(0xC0 | cp >> 6), u[k++] = (char)(0x80 | (cp & 0x3F));
      else
        u[k++] = (char)(0xE0 | cp >> 12), u[k++] = (char)(0x80 | (cp >> 6 & 0x3F)), u[k++] = (char)(0x80 | (cp & 0x3F));
      for (int i = 0; i < k; i++)
        if (n + 1 < size)
          out[n++] = u[i];
      continue;
    }
    if (n + 1 < size)
      out[n++] = (char)cp;
  }
  if (*r->p != '"')
    return false;
  r->p++;
  if (size)
    out[n < size ? n : size - 1] = 0;
  return true;
}

enum kind { J_NONE, J_STRING, J_NUMBER, J_TRUE, J_FALSE, J_NULL, J_ARRAY };
struct value {
  enum kind kind;
  char text[64];
  double number;
  int items;
  char item[5][16];
};

static bool skip_value(struct reader *r, int depth);

static bool value(struct reader *r, struct value *v) {
  ws(r);
  memset(v, 0, sizeof *v);
  if (*r->p == '"') {
    v->kind = J_STRING;
    return string(r, v->text, sizeof v->text);
  }
  if (!strncmp(r->p, "true", 4))
    return r->p += 4, v->kind = J_TRUE, true;
  if (!strncmp(r->p, "false", 5))
    return r->p += 5, v->kind = J_FALSE, true;
  if (!strncmp(r->p, "null", 4))
    return r->p += 4, v->kind = J_NULL, true;
  if (*r->p == '[') {
    v->kind = J_ARRAY;
    r->p++;
    ws(r);
    if (*r->p == ']')
      return r->p++, true;
    for (;;) {
      ws(r);
      if (*r->p == '"' && v->items < 5) {
        if (!string(r, v->item[v->items], sizeof v->item[0]))
          return false;
        v->items++;
      } else if (!skip_value(r, 1))
        return false;
      ws(r);
      if (*r->p == ',') {
        r->p++;
        continue;
      }
      if (*r->p == ']')
        return r->p++, true;
      return false;
    }
  }
  if (*r->p == '{')
    return skip_value(r, 1);
  char *end;
  v->number = strtod(r->p, &end);
  if (end == r->p)
    return false;
  r->p = end;
  v->kind = J_NUMBER;
  return true;
}

/* Anything (an object or array a theme doesn't use), checked as JSON and passed over. */
static bool skip_value(struct reader *r, int depth) {
  if (depth > 32)
    return false;
  ws(r);
  if (*r->p == '{' || *r->p == '[') {
    char close = *r->p == '{' ? '}' : ']';
    bool object = close == '}';
    r->p++;
    ws(r);
    if (*r->p == close)
      return r->p++, true;
    for (;;) {
      if (object) {
        char key[2];
        if (!string(r, key, sizeof key))
          return false;
        ws(r);
        if (*r->p++ != ':')
          return false;
      }
      if (!skip_value(r, depth + 1))
        return false;
      ws(r);
      if (*r->p == ',') {
        r->p++;
        ws(r);
        continue;
      }
      if (*r->p == close)
        return r->p++, true;
      return false;
    }
  }
  struct value v;
  return value(r, &v);
}

bool my_theme_color(const char *s, uint32_t *rgb) {
  while (*s == ' ')
    s++;
  if (*s == '#')
    s++;
  size_t n = strlen(s);
  while (n && s[n - 1] == ' ')
    n--;
  if (n != 6 && n != 8)
    return false;
  uint32_t v = 0;
  for (size_t i = 0; i < n; i++) {
    if (!isxdigit((unsigned char)s[i]))
      return false;
    v = v * 16 + (uint32_t)(isdigit((unsigned char)s[i]) ? s[i] - '0' : tolower((unsigned char)s[i]) - 'a' + 10);
  }
  *rgb = v & 0xFFFFFF;
  return true;
}

bool my_theme_clean_name(const char *raw, char *out, size_t size) {
  char buf[256];
  size_t n = 0;
  int letters = 0;
  for (const unsigned char *p = (const unsigned char *)raw; *p && n + 4 < sizeof buf;) {
    // A whole UTF-8 letter at a time, so the cut never splits one.
    int len = *p < 0x80 ? 1 : (*p & 0xE0) == 0xC0 ? 2 : (*p & 0xF0) == 0xE0 ? 3 : (*p & 0xF8) == 0xF0 ? 4 : 1;
    if (*p == '|' || *p < 0x20 || *p == 0x7F) {
      p++;
      continue;
    }
    bool whole = true;
    for (int i = 1; i < len; i++)
      if ((p[i] & 0xC0) != 0x80)
        whole = false;
    if (!whole) {
      p++;
      continue;
    }
    if (n == 0 && *p == ' ') {
      p++;
      continue;
    }
    if (letters == PD_MY_THEME_NAME || n + (size_t)len >= size)
      break;
    for (int i = 0; i < len; i++)
      buf[n++] = (char)(len == 1 ? toupper(p[i]) : p[i]);
    letters++;
    p += len;
  }
  while (n && buf[n - 1] == ' ')
    n--;
  buf[n] = 0;
  if (!n)
    return false;
  snprintf(out, size, "%s", buf);
  return true;
}

static bool color_field(const struct value *v, const char *key, uint32_t *rgb, char *err, size_t errSize) {
  if (v->kind != J_STRING)
    return false;
  if (my_theme_color(v->text, rgb))
    return true;
  if (err && errSize)
    snprintf(err, errSize, "\"%s\" isn't a color like #3D6FE0", key);
  return false;
}

bool my_theme_parse(const char *text, struct my_theme *t, char *err, size_t errSize) {
  if (strlen(text) > MY_THEME_FILE_BYTES) {
    reason(err, errSize, "That file is too big for a theme");
    return false;
  }
  int id = t->spec.id;
  struct my_theme out;
  memset(&out, 0, sizeof out);
  out.spec.id = id;
  out.spec.tint = 50;
  struct reader r = {text, false};
  // A UTF-8 byte order mark, as a text editor may write.
  if (!strncmp(r.p, "\xEF\xBB\xBF", 3))
    r.p += 3;
  ws(&r);
  bool named = false, colored = false;
  if (*r.p != '{')
    goto notJson;
  r.p++;
  ws(&r);
  if (*r.p == '}')
    r.p++;
  else
    for (;;) {
      char key[32];
      if (!string(&r, key, sizeof key))
        goto notJson;
      ws(&r);
      if (*r.p++ != ':')
        goto notJson;
      struct value v;
      if (!value(&r, &v))
        goto notJson;
      char bad[96] = "";
      uint32_t c;
      if (!strcmp(key, "name") && v.kind == J_STRING)
        named = my_theme_clean_name(v.text, out.spec.name, sizeof out.spec.name);
      else if (!strcmp(key, "color")) {
        if (color_field(&v, key, &c, bad, sizeof bad))
          out.spec.color = c, colored = true;
      } else if (!strcmp(key, "tint") && v.kind == J_NUMBER) {
        double k = v.number < 0 ? 0 : v.number > 1 ? 1 : v.number;
        out.spec.tint = (int)(k * 100 + 0.5);
      } else if (!strcmp(key, "darkPage"))
        out.darkPage = v.kind == J_TRUE;
      else if (!strcmp(key, "darkColor")) {
        if (color_field(&v, key, &c, bad, sizeof bad))
          out.spec.darkColor = c, out.spec.hasDarkColor = true;
      } else if (!strcmp(key, "page")) {
        if (color_field(&v, key, &c, bad, sizeof bad))
          out.page = c, out.hasPage = true;
      } else if (!strcmp(key, "glows") && v.kind == J_ARRAY) {
        for (int i = 0; i < v.items; i++)
          if (my_theme_color(v.item[i], &c))
            out.glows[out.glowCount++] = c;
        if (out.glowCount < 2)
          out.glowCount = 0;
      } else if (!strcmp(key, "gameTint")) {
        if (v.kind == J_NULL)
          out.spec.noGameTint = true;
        else if (color_field(&v, key, &c, bad, sizeof bad))
          out.spec.gameTint = c, out.spec.hasGameTint = true;
      } else if (!strcmp(key, "textColor")) {
        if (color_field(&v, key, &c, bad, sizeof bad))
          out.spec.text = c, out.spec.hasText = true;
      } else if (!strcmp(key, "darkTextColor")) {
        if (color_field(&v, key, &c, bad, sizeof bad))
          out.spec.darkText = c, out.spec.hasDarkText = true;
      } else if (!strcmp(key, "secondColor")) {
        if (color_field(&v, key, &c, bad, sizeof bad))
          out.spec.second = c, out.spec.hasSecond = true;
      } else if ((!strcmp(key, "fontFile") || !strcmp(key, "font")) && v.kind == J_STRING) {
        if (!strchr(v.text, '/') && !strchr(v.text, '\\'))
          snprintf(out.fontFile, sizeof out.fontFile, "%s", v.text);
      }
      if (*bad) {
        reason(err, errSize, bad);
        return false;
      }
      ws(&r);
      if (*r.p == ',') {
        r.p++;
        ws(&r);
        continue;
      }
      if (*r.p == '}') {
        r.p++;
        break;
      }
      goto notJson;
    }
  ws(&r);
  if (*r.p)
    goto notJson;
  if (!named) {
    reason(err, errSize, "The theme has no name");
    return false;
  }
  if (!colored) {
    reason(err, errSize, "The theme has no color");
    return false;
  }
  *t = out;
  return true;
notJson:
  reason(err, errSize, "Not a theme file: it isn't JSON");
  return false;
}

static void put(char *out, size_t size, size_t *n, const char *fmt, ...) __attribute__((format(printf, 4, 5)));
static void put(char *out, size_t size, size_t *n, const char *fmt, ...) {
  if (*n >= size)
    return;
  va_list ap;
  va_start(ap, fmt);
  int k = vsnprintf(out + *n, size - *n, fmt, ap);
  va_end(ap);
  if (k > 0)
    *n += (size_t)k < size - *n ? (size_t)k : size - *n - 1;
}

void my_theme_json(const struct my_theme *t, char *out, size_t size) {
  size_t n = 0;
  if (!size)
    return;
  out[0] = 0;
  put(out, size, &n, "{\"name\":\"");
  for (const char *p = t->spec.name; *p; p++)
    put(out, size, &n, *p == '"' || *p == '\\' ? "\\%c" : "%c", *p);
  put(out, size, &n, "\",\"color\":\"#%06X\"", t->spec.color & 0xFFFFFF);
  if (t->spec.tint != 50)
    put(out, size, &n, ",\"tint\":%d.%02d", t->spec.tint / 100, t->spec.tint % 100);
  if (t->darkPage)
    put(out, size, &n, ",\"darkPage\":true");
  if (t->spec.hasDarkColor)
    put(out, size, &n, ",\"darkColor\":\"#%06X\"", t->spec.darkColor);
  if (t->hasPage)
    put(out, size, &n, ",\"page\":\"#%06X\"", t->page);
  if (t->glowCount >= 2) {
    put(out, size, &n, ",\"glows\":[");
    for (int i = 0; i < t->glowCount; i++)
      put(out, size, &n, "%s\"#%06X\"", i ? "," : "", t->glows[i]);
    put(out, size, &n, "]");
  }
  if (t->spec.noGameTint)
    put(out, size, &n, ",\"gameTint\":null");
  else if (t->spec.hasGameTint)
    put(out, size, &n, ",\"gameTint\":\"#%06X\"", t->spec.gameTint);
  if (t->spec.hasText)
    put(out, size, &n, ",\"textColor\":\"#%06X\"", t->spec.text);
  if (t->spec.hasDarkText)
    put(out, size, &n, ",\"darkTextColor\":\"#%06X\"", t->spec.darkText);
  if (t->spec.hasSecond)
    put(out, size, &n, ",\"secondColor\":\"#%06X\"", t->spec.second);
  if (*t->fontFile)
    put(out, size, &n, ",\"fontFile\":\"%s\"", t->fontFile);
  put(out, size, &n, "}\n");
}

/* ---- The folder ---- */

static void themes_dir(const char *root, char *out, size_t size) { snprintf(out, size, "%s/look/themes", root); }
static void theme_file(const char *root, int id, char *out, size_t size) {
  snprintf(out, size, "%s/look/themes/theme-%d.json", root, id);
}

static char *read_text(const char *path, long long max) {
  long long size = pocket_file_size(path);
  if (size < 0 || size > max)
    return NULL;
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  char *text = malloc((size_t)size + 1);
  size_t got = text ? fread(text, 1, (size_t)size, f) : 0;
  fclose(f);
  if (!text || got != (size_t)size) {
    free(text);
    return NULL;
  }
  text[got] = 0;
  if (strlen(text) != got) { // a NUL inside: not text
    free(text);
    return NULL;
  }
  return text;
}

struct found {
  int ids[256], n;
};
static void each_file(const char *name, void *user) {
  struct found *f = user;
  int id;
  char tail[8];
  if (f->n < 256 && sscanf(name, "theme-%d.%7s", &id, tail) == 2 && !strcmp(tail, "json") && id >= PD_FIRST_MY_THEME)
    f->ids[f->n++] = id;
}
static int by_id(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

static void hand_over(void) {
  struct pd_theme_spec specs[PD_MY_THEMES];
  for (int i = 0; i < store.count; i++)
    specs[i] = store.themes[i].spec;
  pd_my_themes_set(specs, store.count);
}

int my_themes_load(const char *root) {
  snprintf(store.root, sizeof store.root, "%s", root);
  store.count = 0;
  char dir[1100];
  themes_dir(root, dir, sizeof dir);
  struct found f = {.n = 0};
  if (pocket_is_dir(dir))
    pocket_list_dir(dir, each_file, &f);
  qsort(f.ids, (size_t)f.n, sizeof f.ids[0], by_id);
  for (int i = 0; i < f.n && store.count < PD_MY_THEMES; i++) {
    char path[1200];
    theme_file(root, f.ids[i], path, sizeof path);
    char *text = read_text(path, MY_THEME_FILE_BYTES);
    if (!text)
      continue;
    struct my_theme t;
    t.spec.id = f.ids[i];
    if (my_theme_parse(text, &t, NULL, 0))
      store.themes[store.count++] = t;
    free(text);
  }
  hand_over();
  return store.count;
}

int my_themes_count(void) { return store.count; }
const struct my_theme *my_themes_at(int i) { return i >= 0 && i < store.count ? &store.themes[i] : NULL; }
const struct my_theme *my_themes_find(int id) {
  for (int i = 0; i < store.count; i++)
    if (store.themes[i].spec.id == id)
      return &store.themes[i];
  return NULL;
}

static bool name_taken(const char *name, int except) {
  for (int i = 0; i < pd_theme_count; i++)
    if (!strcmp(pd_themes[i].label, name))
      return true;
  for (int i = 0; i < store.count; i++)
    if (store.themes[i].spec.id != except && !strcmp(store.themes[i].spec.name, name))
      return true;
  return false;
}

/* NAME, else "NAME 2", "NAME 3"... (ThemeFiles.freeName). */
static void free_name(char *name, size_t size, int except) {
  if (!name_taken(name, except))
    return;
  char base[PD_MY_THEME_NAME + 1];
  snprintf(base, sizeof base, "%s", name);
  // A number it has goes first, so "MY THEME 2" taken becomes "MY THEME 3", not "MY THEME 2 2".
  size_t end = strlen(base);
  while (end && base[end - 1] >= '0' && base[end - 1] <= '9')
    end--;
  if (end > 1 && end < strlen(base) && base[end - 1] == ' ')
    base[end - 1] = 0;
  for (int k = 2; k < 1000; k++) {
    char num[8], tryName[PD_MY_THEME_NAME + 1];
    snprintf(num, sizeof num, " %d", k);
    int keep = PD_MY_THEME_NAME - (int)strlen(num);
    // Cut on a letter's start, never inside one.
    int cut = (int)strlen(base) < keep ? (int)strlen(base) : keep;
    while (cut > 0 && ((unsigned char)base[cut] & 0xC0) == 0x80)
      cut--;
    snprintf(tryName, sizeof tryName, "%.*s%s", cut, base, num);
    if (!name_taken(tryName, except)) {
      snprintf(name, size, "%s", tryName);
      return;
    }
  }
}

static bool write_theme(const char *root, const struct my_theme *t) {
  char dir[1100], path[1200], tmp[1210], text[2048];
  snprintf(dir, sizeof dir, "%s/look", root);
  if (!pocket_mkdir(root) || !pocket_mkdir(dir))
    return false;
  themes_dir(root, dir, sizeof dir);
  if (!pocket_mkdir(dir))
    return false;
  theme_file(root, t->spec.id, path, sizeof path);
  snprintf(tmp, sizeof tmp, "%s.part", path);
  my_theme_json(t, text, sizeof text);
  FILE *o = fopen(tmp, "wb");
  bool ok = o && fputs(text, o) >= 0;
  if (o && fclose(o) != 0)
    ok = false;
  if (!ok || !pocket_replace(tmp, path)) {
    pocket_remove(tmp);
    return false;
  }
  return true;
}

static int next_id(void) {
  int id = PD_FIRST_MY_THEME;
  for (int i = 0; i < store.count; i++)
    if (store.themes[i].spec.id >= id)
      id = store.themes[i].spec.id + 1;
  return id;
}

static bool room(const char *root, char *err, size_t errSize) {
  if (strcmp(store.root, root))
    my_themes_load(root);
  if (store.count >= PD_MY_THEMES) {
    char line[96];
    snprintf(line, sizeof line, "You have %d themes already: remove one first", PD_MY_THEMES);
    reason(err, errSize, line);
    return false;
  }
  return true;
}

static int keep_new(const char *root, struct my_theme *t, char *err, size_t errSize) {
  t->spec.id = next_id();
  free_name(t->spec.name, sizeof t->spec.name, -1);
  if (!write_theme(root, t)) {
    reason(err, errSize, "Couldn't keep the theme");
    return -1;
  }
  my_themes_load(root);
  return t->spec.id;
}

int my_themes_create(const char *root, uint32_t color, char *err, size_t errSize) {
  if (!room(root, err, errSize))
    return -1;
  struct my_theme t;
  memset(&t, 0, sizeof t);
  snprintf(t.spec.name, sizeof t.spec.name, "MY THEME");
  t.spec.color = color & 0xFFFFFF;
  t.spec.tint = 50;
  return keep_new(root, &t, err, errSize);
}

int my_themes_add_file(const char *root, const char *path, char *err, size_t errSize) {
  if (!room(root, err, errSize))
    return -1;
  long long size = pocket_file_size(path);
  if (size < 0) {
    reason(err, errSize, "Couldn't read that file");
    return -1;
  }
  if (size > MY_THEME_FILE_BYTES) {
    reason(err, errSize, "That file is too big for a theme");
    return -1;
  }
  char *text = read_text(path, MY_THEME_FILE_BYTES);
  if (!text) {
    reason(err, errSize, "Not a theme file: it isn't JSON");
    return -1;
  }
  struct my_theme t;
  t.spec.id = 0;
  bool ok = my_theme_parse(text, &t, err, errSize);
  free(text);
  if (!ok)
    return -1;
  return keep_new(root, &t, err, errSize);
}

bool my_themes_save(const char *root, const struct my_theme *t) {
  if (t->spec.id < PD_FIRST_MY_THEME)
    return false;
  struct my_theme copy = *t;
  free_name(copy.spec.name, sizeof copy.spec.name, copy.spec.id);
  bool ok = write_theme(root, &copy);
  my_themes_load(root);
  return ok;
}

bool my_themes_delete(const char *root, int id) {
  char path[1200];
  theme_file(root, id, path, sizeof path);
  bool ok = pocket_exists(path) && pocket_remove(path);
  my_themes_load(root);
  return ok;
}

bool my_themes_export(const struct my_theme *t, const char *dir, char *out, size_t size) {
  // The file named after the theme, letters and numbers only ("MY THEME 2" -> MY_THEME_2.json).
  char name[PD_MY_THEME_NAME + 1];
  size_t n = 0;
  for (const char *p = t->spec.name; *p && n < sizeof name - 1; p++)
    name[n++] = isalnum((unsigned char)*p) ? *p : '_';
  name[n] = 0;
  if (!n)
    snprintf(name, sizeof name, "THEME");
  char text[2048];
  my_theme_json(t, text, sizeof text);
  for (int k = 1; k < 100; k++) {
    if (k == 1)
      snprintf(out, size, "%s/%s.json", dir, name);
    else
      snprintf(out, size, "%s/%s_%d.json", dir, name, k);
    if (pocket_exists(out))
      continue; // never over a file that's there
    FILE *o = fopen(out, "wb");
    if (!o)
      return false;
    bool ok = fputs(text, o) >= 0;
    if (fclose(o) != 0)
      ok = false;
    if (!ok)
      pocket_remove(out);
    return ok;
  }
  return false;
}
