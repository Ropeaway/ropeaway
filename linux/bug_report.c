/* GPL-3.0, see ../NOTICE. REPORT A BUG's model (bug_report.h). */
#include "bug_report.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "pocket_os.h"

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

/* TEXT with every HOME (a whole folder name: followed by a slash or the end) as ~. */
static void tilde_all(const char *text, const char *home, char *out, size_t size) {
  size_t n = home ? strlen(home) : 0;
  while (n > 1 && (home[n - 1] == '/' || home[n - 1] == '\\'))
    n--;
  size_t o = 0;
  for (const char *p = text; *p && o + 1 < size;) {
    if (n > 1 && !strncasecmp(p, home, n) && (p[n] == 0 || p[n] == '/' || p[n] == '\\')) {
      out[o++] = '~';
      p += n;
      continue;
    }
    out[o++] = *p++;
  }
  out[o] = 0;
}

void bug_steps_clear(struct bug_steps *s, const char *home) {
  memset(s, 0, sizeof *s);
  snprintf(s->home, sizeof s->home, "%s", home ? home : "");
}

void bug_step(struct bug_steps *s, uint32_t ms, const char *fmt, ...) {
  char raw[512], clean[512];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(raw, sizeof raw, fmt, ap);
  va_end(ap);
  size_t o = 0;
  for (const unsigned char *p = (const unsigned char *)raw; *p && o + 4 < sizeof clean; p++) {
    if (*p == '\t') {
      memcpy(clean + o, " - ", 3);
      o += 3;
    } else if (*p >= 0x20)
      clean[o++] = (char)*p;
  }
  while (o && clean[o - 1] == ' ')
    o--;
  clean[o] = 0;
  if (!o)
    return;
  char line[BUG_STEP_LEN];
  tilde_all(clean, s->home, line, sizeof line);
  if (s->count) {
    int last = (s->next + BUG_STEPS - 1) % BUG_STEPS;
    if (!strcmp(s->line[last], line)) {
      if (s->times[last] < 65535)
        s->times[last]++;
      s->at[last] = ms;
      return;
    }
  }
  snprintf(s->line[s->next], sizeof s->line[s->next], "%s", line);
  s->at[s->next] = ms;
  s->times[s->next] = 1;
  s->next = (s->next + 1) % BUG_STEPS;
  if (s->count < BUG_STEPS)
    s->count++;
}

size_t bug_steps_text(const struct bug_steps *s, char *out, size_t size) {
  if (!size)
    return 0;
  out[0] = 0;
  size_t at = 0;
  int first = (s->next + BUG_STEPS - s->count) % BUG_STEPS;
  for (int k = 0; k < s->count; k++) {
    int i = (first + k) % BUG_STEPS;
    unsigned secs = s->at[i] / 1000;
    char when[16];
    if (secs >= 3600)
      snprintf(when, sizeof when, "%u:%02u:%02u", secs / 3600, secs / 60 % 60, secs % 60);
    else
      snprintf(when, sizeof when, "%02u:%02u", secs / 60, secs % 60);
    at = put(out, size, at, "  %s  %s", when, s->line[i]);
    if (s->times[i] > 1)
      at = put(out, size, at, " (x%u)", (unsigned)s->times[i]);
    at = put(out, size, at, "\n");
  }
  return at;
}

/* The value of KEY in a key=value TEXT, into OUT; false when it has no such line. */
static bool value_of(const char *text, const char *key, size_t keyLen, char *out, size_t size) {
  for (const char *p = text; p && *p;) {
    const char *end = strchr(p, '\n');
    size_t len = end ? (size_t)(end - p) : strlen(p);
    if (len > keyLen && !strncmp(p, key, keyLen) && p[keyLen] == '=') {
      size_t v = len - keyLen - 1;
      while (v && (p[keyLen + v] == '\r'))
        v--;
      snprintf(out, size, "%.*s", (int)v, p + keyLen + 1);
      return true;
    }
    p = end ? end + 1 : NULL;
  }
  return false;
}

size_t bug_settings_diff(const char *now, const char *defaults, const char *home, char *out, size_t size, int *count) {
  if (count)
    *count = 0;
  if (!size)
    return 0;
  out[0] = 0;
  size_t at = 0;
  for (const char *p = now; p && *p;) {
    const char *end = strchr(p, '\n');
    size_t len = end ? (size_t)(end - p) : strlen(p);
    const char *eq = memchr(p, '=', len);
    if (eq && eq > p) {
      size_t keyLen = (size_t)(eq - p);
      char key[64], mine[600], theirs[600], shown[600];
      snprintf(key, sizeof key, "%.*s", (int)(keyLen < sizeof key ? keyLen : sizeof key - 1), p);
      value_of(now, key, strlen(key), mine, sizeof mine);
      bool known = defaults && value_of(defaults, key, strlen(key), theirs, sizeof theirs);
      if (!known || strcmp(mine, theirs)) {
        tilde_all(mine, home, shown, sizeof shown);
        at = put(out, size, at, "  %s=%s\n", key, shown);
        if (count)
          (*count)++;
      }
    }
    p = end ? end + 1 : NULL;
  }
  return at;
}

static const char *mark(int status) {
  return status == DOCTOR_OK ? "[ok]" : status == DOCTOR_WARN ? "[!!]" : status == DOCTOR_BAD ? "[XX]" : "[--]";
}

size_t bug_report(const struct bug_info *b, char *out, size_t size) {
  if (!size)
    return 0;
  out[0] = 0;
  size_t at = put(out, size, 0, "What happened:\n\n\nWhat you expected instead:\n\n\n");
  at = put(out, size, at, "```\nRopeaway bug report\n%s\n", b->head ? b->head : "");
  if (b->game && *b->game)
    at = put(out, size, at, "%s %s\n", b->playing ? "Game (playing):" : "Last game:", b->game);
  else
    at = put(out, size, at, "Game: none played since the app started\n");
  if (b->doctor) {
    char summary[160];
    doctor_summary(b->doctor, summary, sizeof summary);
    at = put(out, size, at, "\nSetup: %s\n", summary);
    for (int i = 0; i < b->doctor->n; i++) {
      const struct doctor_check *c = &b->doctor->c[i];
      if (c->status == DOCTOR_WARN || c->status == DOCTOR_BAD)
        at = put(out, size, at, "  %s %s: %s\n", mark(c->status), c->label, c->value);
    }
  }
  if (b->settingsCount > 0)
    at = put(out, size, at, "\nSettings changed from the defaults (%d)\n%s", b->settingsCount,
             b->settings ? b->settings : "");
  else
    at = put(out, size, at, "\nSettings: all at the defaults\n");
  if (b->steps && b->steps->count) {
    at = put(out, size, at, "\nLast steps (oldest first, time since the app started)\n");
    char steps[BUG_STEPS * (BUG_STEP_LEN + 24)];
    bug_steps_text(b->steps, steps, sizeof steps);
    at = put(out, size, at, "%s", steps);
  }
  at = put(out, size, at, "```\n");
  return at;
}

void bug_url_encode(const char *s, char *out, size_t size) {
  static const char HEX[] = "0123456789ABCDEF";
  size_t o = 0;
  for (const unsigned char *p = (const unsigned char *)s; *p && o + 4 < size; p++) {
    unsigned char c = *p;
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' ||
        c == '.' || c == '~')
      out[o++] = (char)c;
    else {
      out[o++] = '%';
      out[o++] = HEX[c >> 4];
      out[o++] = HEX[c & 15];
    }
  }
  if (size)
    out[o < size ? o : size - 1] = 0;
}
