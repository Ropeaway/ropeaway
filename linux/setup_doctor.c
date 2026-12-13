/* GPL-3.0, see ../NOTICE. SETUP DOCTOR's model (setup_doctor.h). */
#include "setup_doctor.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "pd_sha1.h"
#include "pocket_os.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/statvfs.h>
#include <unistd.h>
#endif

void doctor_clear(struct doctor *d) { memset(d, 0, sizeof *d); }

struct doctor_check *doctor_add(struct doctor *d, int group, int status, const char *label, const char *fmt, ...) {
  if (d->n >= DOCTOR_MAX)
    return NULL;
  struct doctor_check *c = &d->c[d->n++];
  memset(c, 0, sizeof *c);
  c->group = group;
  c->status = status;
  snprintf(c->label, sizeof c->label, "%s", label);
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(c->value, sizeof c->value, fmt, ap);
  va_end(ap);
  return c;
}

const char *doctor_group_name(int group) {
  static const char *const NAMES[DOCTOR_GROUPS] = {"Games", "Saves and folders", "Controls", "Screen", "Consoles", "App"};
  return group >= 0 && group < DOCTOR_GROUPS ? NAMES[group] : "";
}

void doctor_counts(const struct doctor *d, int *warn, int *bad, int *fixable) {
  int w = 0, b = 0, f = 0;
  for (int i = 0; i < d->n; i++) {
    const struct doctor_check *c = &d->c[i];
    w += c->status == DOCTOR_WARN;
    b += c->status == DOCTOR_BAD;
    f += (c->status == DOCTOR_WARN || c->status == DOCTOR_BAD) && c->fix && c->fixWord[0];
  }
  if (warn)
    *warn = w;
  if (bad)
    *bad = b;
  if (fixable)
    *fixable = f;
}

void doctor_summary(const struct doctor *d, char *out, size_t size) {
  int w, b, f;
  doctor_counts(d, &w, &b, &f);
  if (!w && !b) {
    snprintf(out, size, "All clear: everything Ropeaway needs is in place.");
    return;
  }
  char a[48] = "", c[48] = "";
  if (b)
    snprintf(a, sizeof a, "%d problem%s", b, b == 1 ? "" : "s");
  if (w)
    snprintf(c, sizeof c, "%d thing%s to look at", w, w == 1 ? "" : "s");
  if (f)
    snprintf(out, size, "%s%s%s. %d can be fixed here: pick the row.", a, b && w ? " and " : "", c, f);
  else
    snprintf(out, size, "%s%s%s. Pick a row to see what to do.", a, b && w ? " and " : "", c);
}

static size_t put(char *out, size_t size, size_t at, const char *fmt, ...)
#if defined(__GNUC__)
    __attribute__((format(printf, 4, 5)))
#endif
    ;
static size_t put(char *out, size_t size, size_t at, const char *fmt, ...) {
  if (at >= size)
    return at;
  va_list ap;
  va_start(ap, fmt);
  int n = vsnprintf(out + at, size - at, fmt, ap);
  va_end(ap);
  if (n < 0)
    return at;
  return at + (size_t)n < size ? at + (size_t)n : size - 1;
}

static const char *mark(int status) {
  return status == DOCTOR_OK ? "[ok]" : status == DOCTOR_WARN ? "[!!]" : status == DOCTOR_BAD ? "[XX]" : "[--]";
}

static size_t list_games(char *out, size_t size, size_t at, const char *title, const struct doctor_game *g, int shown,
                         int count) {
  if (!count)
    return at;
  at = put(out, size, at, "\n%s (%d):\n", title, count);
  for (int i = 0; i < shown && i < count; i++)
    at = put(out, size, at, "  %s  %s  %s\n", g[i].file, g[i].sha1[0] ? g[i].sha1 : "-", g[i].folder);
  if (count > shown)
    at = put(out, size, at, "  ... and %d more\n", count - shown);
  return at;
}

size_t doctor_report(const struct doctor *d, const char *head, char *out, size_t size) {
  if (!size)
    return 0;
  out[0] = 0;
  char summary[160];
  doctor_summary(d, summary, sizeof summary);
  size_t at = put(out, size, 0, "```\nRopeaway setup report\n%s%s%s\n", head ? head : "",
                  head && *head && head[strlen(head) - 1] != '\n' ? "\n" : "", summary);
  for (int g = 0; g < DOCTOR_GROUPS; g++) {
    bool any = false;
    for (int i = 0; i < d->n; i++) {
      const struct doctor_check *c = &d->c[i];
      if (c->group != g)
        continue;
      if (!any)
        at = put(out, size, at, "\n%s\n", doctor_group_name(g));
      any = true;
      at = put(out, size, at, "%s %s: %s\n", mark(c->status), c->label, c->value);
    }
  }
  int shown = d->playOnlyCount < DOCTOR_LIST_MAX ? d->playOnlyCount : DOCTOR_LIST_MAX;
  at = list_games(out, size, at, "Games with no companion (file, SHA-1, folder)", d->playOnly, shown, d->playOnlyCount);
  shown = d->encryptedCount < DOCTOR_LIST_MAX ? d->encryptedCount : DOCTOR_LIST_MAX;
  at = list_games(out, size, at, "Encrypted 3DS carts", d->encrypted, shown, d->encryptedCount);
  at = put(out, size, at, "```\n");
  return at;
}

void doctor_tilde(const char *path, const char *home, char *out, size_t size) {
  size_t n = home ? strlen(home) : 0;
  while (n > 1 && (home[n - 1] == '/' || home[n - 1] == '\\'))
    n--;
  bool same = n > 0 && !strncasecmp(path, home, n) && (path[n] == 0 || path[n] == '/' || path[n] == '\\');
  if (same)
    snprintf(out, size, "~%s", path + n);
  else
    snprintf(out, size, "%s", path);
}

int doctor_dir_state(const char *dir) {
  if (!dir || !*dir || !pocket_is_dir(dir))
    return DOCTOR_DIR_MISSING;
  char probe[1200];
#ifdef _WIN32
  unsigned long id = (unsigned long)GetCurrentProcessId();
#else
  unsigned long id = (unsigned long)getpid();
#endif
  snprintf(probe, sizeof probe, "%s/.ropeaway-doctor-%lu.tmp", dir, id);
  FILE *f = fopen(probe, "wb");
  if (!f)
    return DOCTOR_DIR_READ_ONLY;
  bool wrote = fputs("ok", f) >= 0;
  wrote = fclose(f) == 0 && wrote;
  pocket_remove(probe);
  return wrote ? DOCTOR_DIR_OK : DOCTOR_DIR_READ_ONLY;
}

long long doctor_free_mb(const char *dir) {
#ifdef _WIN32
  wchar_t w[1100];
  if (!MultiByteToWideChar(CP_UTF8, 0, dir, -1, w, (int)(sizeof w / sizeof w[0])))
    return -1;
  ULARGE_INTEGER avail;
  if (!GetDiskFreeSpaceExW(w, &avail, NULL, NULL))
    return -1;
  return (long long)(avail.QuadPart / (1024ull * 1024ull));
#else
  struct statvfs s;
  if (statvfs(dir, &s))
    return -1;
  return (long long)((unsigned long long)s.f_bavail * s.f_frsize / (1024ull * 1024ull));
#endif
}

bool doctor_sha1_file(const char *path, char out[41]) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return false;
  struct pd_sha1 s;
  pd_sha1_init(&s);
  static unsigned char buf[1 << 16];
  size_t n;
  while ((n = fread(buf, 1, sizeof buf, f)) > 0)
    pd_sha1_update(&s, buf, n);
  bool ok = !ferror(f);
  fclose(f);
  if (ok)
    pd_sha1_hex(&s, out);
  return ok;
}

void doctor_size_words(long long mb, char *out, size_t size) {
  if (mb < 0)
    snprintf(out, size, "unknown");
  else if (mb < 1024)
    snprintf(out, size, "%lld MB", mb);
  else
    snprintf(out, size, "%.1f GB", (double)mb / 1024.0);
}
