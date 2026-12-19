/* GPL-3.0, see ../NOTICE. PATCH A ROM's naming, versions and DATA/patched.ini (patch_naming.h). */
#include "patch_naming.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "game_info.h"
#include "game_name.h"
#include "pocket_os.h"

/* The file name of PATH (after its last / or \). */
static const char *leaf(const char *path) {
  const char *b = path;
  for (const char *p = path; *p; p++)
    if (*p == '/' || *p == '\\')
      b = p + 1;
  return b;
}

/* UTF-8 TEXT as plain ASCII: "é" / "É" as "e" / "E", any other non-ASCII character dropped. */
static void ascii(const char *text, char *out, size_t size) {
  size_t n = 0;
  for (const unsigned char *p = (const unsigned char *)text; *p && n + 1 < size; p++) {
    if (p[0] == 0xC3 && (p[1] == 0xA9 || p[1] == 0x89)) {
      out[n++] = p[1] == 0xA9 ? 'e' : 'E';
      p++;
    } else if (*p < 0x80)
      out[n++] = (char)*p;
  }
  out[n] = 0;
}

bool patch_name_clean(const char *name, char *out, size_t size) {
  char a[512];
  ascii(name ? name : "", a, sizeof a);
  size_t n = 0;
  for (const char *p = a; *p && n + 1 < size; p++) {
    char ch = strchr("<>:\"/\\|?*", *p) || (unsigned char)*p < 32 ? ' ' : *p; // "A:B" stays two words
    if (ch == ' ' && (!n || out[n - 1] == ' '))
      continue; // no leading or doubled spaces
    out[n++] = ch;
  }
  while (n && (out[n - 1] == ' ' || out[n - 1] == '.'))
    n--; // Windows won't keep a trailing dot or space
  out[n] = 0;
  return n > 0;
}

/* A BPS metadata string's title: inside <title> or <name>, else the text itself when it is one short line. */
static bool meta_title(const char *meta, size_t len, char *out, size_t size) {
  char m[1024];
  if (!meta || !len || !size)
    return false;
  if (len >= sizeof m)
    len = sizeof m - 1;
  memcpy(m, meta, len);
  m[len] = 0;
  static const char *const TAGS[][2] = {{"<title>", "</title>"}, {"<name>", "</name>"}};
  for (int i = 0; i < 2; i++) {
    char *s = strstr(m, TAGS[i][0]);
    char *e = s ? strstr(s, TAGS[i][1]) : NULL;
    if (s && e) {
      s += strlen(TAGS[i][0]);
      snprintf(out, size, "%.*s", (int)(e - s), s);
      return *out != 0;
    }
  }
  if (strchr(m, '<') || strchr(m, '\n') || strchr(m, '\r') || len > 80)
    return false;
  for (const char *p = m; *p; p++)
    if ((unsigned char)*p < 32)
      return false;
  snprintf(out, size, "%s", m);
  return *out != 0;
}

/* TEXT (a file name, or a title made into one) as the list would call it, and GAME INFO's entry for that. */
static const struct game_info *info_of(const char *text, bool isFile, char *display, size_t size) {
  char file[512];
  if (isFile)
    snprintf(file, sizeof file, "%s", leaf(text));
  else
    snprintf(file, sizeof file, "%.500s.gba", text); // an extension of its own, so a version's dot isn't taken for one
  game_display_name(file, true, display, size);
  return *display ? game_info_find(display) : NULL;
}

void patch_name_suggest(const char *patch, const char *meta, size_t metaLen, const char *makes, char *out,
                        size_t size) {
  char title[300] = "", display[512], mt[300];
  const struct game_info *gi = NULL;
  if (patch && *patch)
    gi = info_of(patch, true, display, sizeof display);
  if (!gi && meta_title(meta, metaLen, mt, sizeof mt))
    gi = info_of(mt, false, display, sizeof display);
  if (!gi && makes && *makes)
    gi = info_of(makes, true, display, sizeof display);
  if (gi)
    snprintf(title, sizeof title, "%s", gi->title);
  else {
    info_of(patch && *patch ? patch : "patched", true, display, sizeof display);
    const char *t = display;
    if (!strncmp(t, "Pok\xC3\xA9mon ", 9))
      t += 9; // "Pokémon Ash Gray" -> "Ash Gray": the prefix is put back below, in ASCII
    else if (!strncasecmp(t, "Pokemon ", 8))
      t += 8;
    snprintf(title, sizeof title, "%s", t);
  }
  char want[400], clean[400];
  snprintf(want, sizeof want, "Pokemon - %s", title);
  if (!patch_name_clean(want, clean, sizeof clean) || !strcmp(clean, "Pokemon -") || !strcmp(clean, "Pokemon"))
    snprintf(clean, sizeof clean, "Pokemon - Patched");
  snprintf(out, size, "%s", clean);
}

/* --- versions --- */

static bool word_is(const char *s, size_t n, const char *w) { return strlen(w) == n && !strncasecmp(s, w, n); }

/* The numbers at S ("1.2.0"): read into V, true when there was at least one. */
static bool numbers(const char *s, struct patch_version *v, const char **end) {
  v->count = 0;
  const char *p = s;
  while (isdigit((unsigned char)*p) && v->count < 4) {
    long x = strtol(p, (char **)&p, 10);
    v->parts[v->count++] = x > 99999 ? 99999 : (int)x;
    if (*p == '.' && isdigit((unsigned char)p[1])) {
      v->dotted = true;
      p++;
    } else
      break;
  }
  *end = p;
  return v->count > 0;
}

bool patch_version_find(const char *s, struct patch_version *v, char *text, size_t textSize) {
  memset(v, 0, sizeof *v);
  v->stage = PATCH_STAGE_RELEASE;
  if (text && textSize)
    *text = 0;
  if (!s)
    return false;
  char buf[512];
  snprintf(buf, sizeof buf, "%s", leaf(s));
  // A file's extension isn't a version ("Hack 1.2.bps").
  char *dot = strrchr(buf, '.');
  if (dot && !isdigit((unsigned char)dot[1]) && strlen(dot) <= 7)
    *dot = 0;
  const char *start = NULL, *stop = NULL;
  bool have = false;
  for (const char *p = buf; *p;) {
    while (*p && !isalnum((unsigned char)*p))
      p++;
    const char *w = p;
    while (isalpha((unsigned char)*p))
      p++;
    size_t wn = (size_t)(p - w);
    int stage = -1;
    if (word_is(w, wn, "alpha"))
      stage = PATCH_STAGE_ALPHA;
    else if (word_is(w, wn, "beta") || word_is(w, wn, "demo"))
      stage = PATCH_STAGE_BETA;
    else if (word_is(w, wn, "rc"))
      stage = PATCH_STAGE_RC;
    if (stage >= 0) { // "Beta 3", "Beta3", "beta": the stage, and its count when no release number came first
      v->stage = stage;
      const char *wend = p;
      while (*p == ' ' || *p == '_')
        p++;
      if (!have && isdigit((unsigned char)*p)) {
        const char *e;
        start = start ? start : w;
        have = numbers(p, v, &e);
        v->dotted = false;
        stop = p = e;
      } else if (have)
        stop = wend;
      else
        start = start ? start : w, stop = wend, have = true; // a bare "Beta": a stage, no number
      continue;
    }
    if (have) { // the first version only (a stage word after it still counts)
      while (isalnum((unsigned char)*p) || *p == '.')
        p++;
      continue;
    }
    bool vee = wn == 1 && (*w == 'v' || *w == 'V');
    bool verWord = word_is(w, wn, "ver") || word_is(w, wn, "version");
    if ((vee || (verWord && (*p == ' ' || *p == '.'))) && (isdigit((unsigned char)*p) || isdigit((unsigned char)p[1]))) {
      const char *q = isdigit((unsigned char)*p) ? p : p + 1;
      const char *e;
      if (numbers(q, v, &e)) {
        v->dotted = true;
        start = w, stop = p = e, have = true;
        continue;
      }
    }
    if (!wn && isdigit((unsigned char)*p)) { // "1.2.0": a number needs a dot to be a version, not a title's "2"
      struct patch_version t = *v;
      const char *e;
      if (numbers(p, &t, &e) && t.dotted) {
        t.stage = v->stage;
        *v = t;
        start = p, stop = p = e, have = true;
        continue;
      }
      p = e;
      continue;
    }
    if (!wn && *p)
      p++;
  }
  if (have && text && textSize)
    snprintf(text, textSize, "%.*s", (int)(stop - start), start);
  return have;
}

int patch_version_compare(const struct patch_version *a, const struct patch_version *b) {
  bool aNum = a->count > 0, bNum = b->count > 0;
  // A beta's count ("Beta 3") against a release number ("1.0"): the release is newer.
  bool aCount = aNum && !a->dotted && a->stage != PATCH_STAGE_RELEASE;
  bool bCount = bNum && !b->dotted && b->stage != PATCH_STAGE_RELEASE;
  if (aCount && b->dotted && b->stage == PATCH_STAGE_RELEASE)
    return -1;
  if (bCount && a->dotted && a->stage == PATCH_STAGE_RELEASE)
    return 1;
  if (!aNum || !bNum) {
    if (aNum || bNum)
      return -2;
    return a->stage == b->stage ? 0 : -2; // two bare stage words: nothing to go by
  }
  if (aCount != bCount)
    return -2;
  int n = a->count > b->count ? a->count : b->count;
  for (int i = 0; i < n; i++) {
    int x = i < a->count ? a->parts[i] : 0, y = i < b->count ? b->parts[i] : 0;
    if (x != y)
      return x > y ? 1 : -1;
  }
  return a->stage == b->stage ? 0 : a->stage > b->stage ? 1 : -1;
}

/* --- DATA/patched.ini --- */

void patched_free(struct patched_list *l) {
  free(l->e);
  l->e = NULL;
  l->count = 0;
}

static void trim(char *s) {
  size_t n = strlen(s);
  while (n && (s[n - 1] == '\n' || s[n - 1] == '\r' || s[n - 1] == ' '))
    s[--n] = 0;
}

void patched_load(struct patched_list *l, const char *path) {
  l->e = calloc(PATCHED_MAX, sizeof *l->e);
  l->count = 0;
  FILE *f = l->e ? fopen(path, "r") : NULL;
  if (!f)
    return;
  char line[1200];
  struct patched_entry *cur = NULL;
  while (fgets(line, sizeof line, f)) {
    trim(line);
    if (line[0] == '[') {
      char *end = strrchr(line, ']');
      cur = NULL;
      if (end && l->count < PATCHED_MAX) {
        *end = 0;
        cur = &l->e[l->count++];
        snprintf(cur->file, sizeof cur->file, "%s", line + 1);
      }
      continue;
    }
    char *eq = strchr(line, '=');
    if (!cur || !eq)
      continue;
    *eq = 0;
    const char *k = line, *v = eq + 1;
    if (!strcmp(k, "patch"))
      snprintf(cur->patch, sizeof cur->patch, "%s", v);
    else if (!strcmp(k, "patch_sha1"))
      snprintf(cur->patchSha1, sizeof cur->patchSha1, "%s", v);
    else if (!strcmp(k, "version"))
      snprintf(cur->version, sizeof cur->version, "%s", v);
    else if (!strcmp(k, "base_sha1"))
      snprintf(cur->baseSha1, sizeof cur->baseSha1, "%s", v);
    else if (!strcmp(k, "date"))
      snprintf(cur->date, sizeof cur->date, "%s", v);
  }
  fclose(f);
}

const struct patched_entry *patched_find(const struct patched_list *l, const char *file) {
  for (int i = 0; file && i < l->count; i++)
    if (!strcmp(l->e[i].file, file))
      return &l->e[i];
  return NULL;
}

static bool line_safe(const char *s) {
  for (; *s; s++)
    if (*s == '\n' || *s == '\r' || *s == ']' || *s == '[')
      return false;
  return true;
}

bool patched_put(const char *path, const struct patched_entry *e) {
  if (!*e->file || !line_safe(e->file) || !line_safe(e->patch) || !line_safe(e->version))
    return false;
  struct patched_list l;
  patched_load(&l, path);
  if (!l.e)
    return false;
  struct patched_entry *slot = (struct patched_entry *)patched_find(&l, e->file);
  if (!slot) {
    if (l.count >= PATCHED_MAX) { // the oldest goes
      memmove(l.e, l.e + 1, (size_t)(PATCHED_MAX - 1) * sizeof *l.e);
      l.count--;
    }
    slot = &l.e[l.count++];
  }
  *slot = *e;
  char tmp[1200];
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  FILE *f = fopen(tmp, "w");
  bool ok = f != NULL;
  if (f)
    fputs("# PATCH A ROM: where each patched game came from (NEW VERSION compares its version with GAME INFO's).\n", f);
  for (int i = 0; ok && i < l.count; i++)
    ok = fprintf(f, "[%s]\npatch=%s\npatch_sha1=%s\nversion=%s\nbase_sha1=%s\ndate=%s\n\n", l.e[i].file, l.e[i].patch,
                 l.e[i].patchSha1, l.e[i].version, l.e[i].baseSha1, l.e[i].date) > 0;
  if (f)
    ok = fclose(f) == 0 && ok;
  patched_free(&l);
  ok = ok && pocket_replace(tmp, path);
  if (!ok)
    pocket_remove(tmp);
  return ok;
}

bool patch_newer_version(const char *name, const char *recorded, char *out, size_t size) {
  return patch_newer_version_of(game_info_find(name), recorded, out, size);
}

bool patch_newer_version_of(const struct game_info *gi, const char *recorded, char *out, size_t size) {
  struct patch_version have, known;
  if (!gi || !gi->version || !*gi->version || !recorded || !*recorded)
    return false;
  if (!patch_version_find(recorded, &have, NULL, 0) || !patch_version_find(gi->version, &known, NULL, 0))
    return false;
  if (patch_version_compare(&known, &have) != 1)
    return false;
  snprintf(out, size, "%s", gi->version);
  return true;
}
