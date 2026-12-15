/* SYNC FOLDER: see save_sync.h. GPL-3.0, see ../NOTICE. */
#include "save_sync.h"
#include "host_io.h"
#include "pd_sha1.h"
#include "pocket_os.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define SS_MAX_SAVE (64 * 1024 * 1024)

int ss_decide(const char *localSha, long long localTime, const struct ss_meta *remote, bool remoteOk, const char *last) {
  if (!remote)
    return SS_NO_COPY;
  if (!remoteOk)
    return SS_UNREADABLE;
  if (!localSha || !*localSha)
    return SS_THEIRS_NEWER; // nothing here to lose: still asked, the player may want a new game
  if (!strcmp(localSha, remote->sha1))
    return SS_SAME;
  if (last && *last) {
    bool mine = strcmp(localSha, last) != 0, theirs = strcmp(remote->sha1, last) != 0;
    if (mine && theirs)
      return SS_CONFLICT;
    return theirs ? SS_THEIRS_NEWER : SS_MINE_NEWER;
  }
  // No sync on this device yet: the newer one wins the question, and the save here keeps a tie.
  return remote->time > localTime ? SS_THEIRS_NEWER : SS_MINE_NEWER;
}

/* A JSON string's characters a device name may hold, kept to what reads back: no quotes, backslashes or controls. */
static void plain(const char *in, char *out, size_t size) {
  size_t n = 0;
  for (; in && *in && n + 1 < size; in++)
    if ((unsigned char)*in >= 0x20 && *in != '"' && *in != '\\')
      out[n++] = *in;
  if (size)
    out[n] = 0;
}

void ss_meta_format(const struct ss_meta *m, char *out, size_t size) {
  char device[64], app[32];
  plain(m->device, device, sizeof device);
  plain(m->app, app, sizeof app);
  snprintf(out, size,
           "{\n  \"sha1\": \"%s\",\n  \"time\": %lld,\n  \"device\": \"%s\",\n  \"app\": \"%s\",\n  \"size\": %lld\n}\n",
           m->sha1, m->time, device, app, m->size);
}

/* KEY's value in TEXT: a string's characters (up to its closing quote) or a number's; NULL when it's not there. */
static const char *value_of(const char *text, const char *key, bool *quoted) {
  char want[40];
  snprintf(want, sizeof want, "\"%s\"", key);
  const char *at = strstr(text, want);
  if (!at)
    return NULL;
  at += strlen(want);
  while (*at == ' ' || *at == '\t' || *at == '\r' || *at == '\n')
    at++;
  if (*at++ != ':')
    return NULL;
  while (*at == ' ' || *at == '\t' || *at == '\r' || *at == '\n')
    at++;
  *quoted = *at == '"';
  return *quoted ? at + 1 : at;
}
static void string_of(const char *text, const char *key, char *out, size_t size) {
  bool quoted;
  const char *v = value_of(text, key, &quoted);
  size_t n = 0;
  if (v && quoted)
    for (; *v && *v != '"' && n + 1 < size; v++)
      out[n++] = *v;
  out[n] = 0;
}
static long long number_of(const char *text, const char *key) {
  bool quoted;
  const char *v = value_of(text, key, &quoted);
  return v && !quoted ? strtoll(v, NULL, 10) : 0;
}

bool ss_meta_parse(const char *text, struct ss_meta *m) {
  memset(m, 0, sizeof *m);
  string_of(text, "sha1", m->sha1, sizeof m->sha1);
  if (strlen(m->sha1) != 40)
    return false;
  for (int i = 0; i < 40; i++) {
    char c = m->sha1[i];
    if (c >= 'A' && c <= 'F')
      m->sha1[i] = (char)(c - 'A' + 'a');
    else if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
      return false;
  }
  m->time = number_of(text, "time");
  m->size = number_of(text, "size");
  string_of(text, "device", m->device, sizeof m->device);
  string_of(text, "app", m->app, sizeof m->app);
  return true;
}

void ss_paths(const char *folder, const char *game, char *sav, char *json, size_t size) {
  if (sav)
    snprintf(sav, size, "%s/%s.sav", folder, game);
  if (json)
    snprintf(json, size, "%s/%s.json", folder, game);
}
void ss_record_path(const char *records, const char *game, char *out, size_t size) {
  snprintf(out, size, "%s/%s.json", records, game);
}

/* PATH's bytes (at most SS_MAX_SAVE), malloc'd; NULL when it can't be read (ENOENT in errno when it isn't there). */
static unsigned char *read_all(const char *path, size_t *size) {
  *size = 0;
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  unsigned char *data = NULL;
  long n = fseek(f, 0, SEEK_END) ? -1 : ftell(f);
  if (n >= 0 && n <= SS_MAX_SAVE && !fseek(f, 0, SEEK_SET) && (data = malloc(n ? (size_t)n : 1)) &&
      fread(data, 1, (size_t)n, f) != (size_t)n) {
    free(data);
    data = NULL;
  }
  fclose(f);
  if (data)
    *size = (size_t)n;
  else
    errno = EIO;
  return data;
}
/* A save chip never written: every byte 0xFF (or 0x00), past mGBA's RTC footer (what's after the last whole 512
 * bytes). An emulator makes one when a game starts with no save; it's no save to keep or send. */
static bool blank(const unsigned char *data, size_t size) {
  size_t n = size - size % 512;
  if (!n)
    n = size;
  for (size_t i = 1; i < n; i++)
    if (data[i] != data[0])
      return false;
  return !n || data[0] == 0xFF || data[0] == 0x00;
}
static void sha_of(const unsigned char *data, size_t size, char out[41]) {
  struct pd_sha1 s;
  pd_sha1_init(&s);
  pd_sha1_update(&s, data, size);
  pd_sha1_hex(&s, out);
}
/* DATA as PATH: a temporary file beside it, then a rename, then read back. */
static bool write_file(const char *path, const void *data, size_t size) {
  char tmp[SS_PATH + 16];
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  FILE *f = fopen(tmp, "wb");
  bool ok = f && fwrite(data, 1, size, f) == size;
  if (f && fclose(f))
    ok = false;
  ok = ok && pocket_replace(tmp, path);
  if (!ok) {
    pocket_remove(tmp);
    return false;
  }
  size_t backSize;
  unsigned char *back = read_all(path, &backSize);
  ok = back && backSize == size && !memcmp(back, data, size);
  free(back);
  return ok;
}
static long long written_at(const char *path) {
  struct stat st;
  return stat(path, &st) ? 0 : (long long)st.st_mtime;
}
static bool read_meta(const char *path, struct ss_meta *m) {
  size_t size;
  unsigned char *text = read_all(path, &size);
  if (!text)
    return false;
  char *z = realloc(text, size + 1);
  if (!z) {
    free(text);
    return false;
  }
  z[size] = 0;
  bool ok = ss_meta_parse(z, m);
  free(z);
  return ok;
}
static bool write_record(const char *records, const char *game, const char *sha) {
  struct ss_meta m;
  memset(&m, 0, sizeof m);
  snprintf(m.sha1, sizeof m.sha1, "%s", sha);
  char path[SS_PATH], text[512];
  ss_record_path(records, game, path, sizeof path);
  ss_meta_format(&m, text, sizeof text);
  pocket_mkdir(records);
  return write_file(path, text, strlen(text));
}
/* The folder's copy: its note in M, its bytes in *DATA (when DATA isn't NULL). 0 no copy, 1 a copy that matches its
 * note, -1 one that doesn't (or can't be read). */
static int folder_copy(const char *folder, const char *game, struct ss_meta *m, unsigned char **data, size_t *size) {
  char sav[SS_PATH], json[SS_PATH];
  ss_paths(folder, game, sav, json, sizeof sav);
  bool hasSav = pocket_exists(sav), hasJson = pocket_exists(json);
  memset(m, 0, sizeof *m);
  if (!hasSav && !hasJson)
    return 0;
  if (!hasSav || !hasJson || !read_meta(json, m))
    return -1;
  size_t n;
  unsigned char *bytes = read_all(sav, &n);
  char sha[41];
  if (!bytes || !n)
    return free(bytes), -1;
  sha_of(bytes, n, sha);
  if (strcmp(sha, m->sha1)) {
    free(bytes);
    return -1;
  }
  if (data)
    *data = bytes, *size = n;
  else
    free(bytes);
  return 1;
}

int ss_check(const char *folder, const char *records, const char *game, const char *save, struct ss_check *out) {
  memset(out, 0, sizeof *out);
  if (!folder || !*folder || !pocket_is_dir(folder))
    return out->state = SS_NO_FOLDER;
  size_t n;
  unsigned char *bytes = read_all(save, &n);
  if (bytes && n && !blank(bytes, n)) {
    out->local = true;
    sha_of(bytes, n, out->localSha);
    out->localTime = written_at(save);
  }
  free(bytes);
  char record[SS_PATH];
  struct ss_meta last;
  ss_record_path(records, game, record, sizeof record);
  if (read_meta(record, &last))
    snprintf(out->last, sizeof out->last, "%s", last.sha1);
  int copy = folder_copy(folder, game, &out->remote, NULL, NULL);
  out->state = ss_decide(out->localSha, out->localTime, copy ? &out->remote : NULL, copy > 0, out->last);
  // SAME: this save is the synced one. MINE NEWER: the folder's copy is behind it (seen, before a first sync), so the
  // close may put this one over it. Either way the record says the folder's copy was seen.
  if ((out->state == SS_SAME || out->state == SS_MINE_NEWER) && strcmp(out->last, out->remote.sha1) &&
      write_record(records, game, out->remote.sha1))
    snprintf(out->last, sizeof out->last, "%s", out->remote.sha1);
  return out->state;
}

bool ss_use_synced(const struct ss_check *check, const char *folder, const char *records, const char *game,
                   const char *save, time_t now, char *err, size_t errSize) {
  struct ss_meta m;
  unsigned char *data = NULL;
  size_t size = 0;
  if (folder_copy(folder, game, &m, &data, &size) <= 0 || strcmp(m.sha1, check->remote.sha1)) {
    free(data);
    snprintf(err, errSize, "The synced save changed or can't be read now. Your save wasn't changed.");
    return false;
  }
  // The save here must still be the one the question was about.
  size_t n;
  errno = 0;
  unsigned char *here = read_all(save, &n);
  char sha[41] = "";
  if (here && n && !blank(here, n))
    sha_of(here, n, sha);
  bool gone = !here && errno == ENOENT;
  free(here);
  if ((!here && !gone) || strcmp(sha, check->localSha)) {
    free(data);
    snprintf(err, errSize, "Your save changed while you were asked. Nothing was replaced.");
    return false;
  }
  if (!pocket_save_backup(save, now)) {
    free(data);
    snprintf(err, errSize, "Couldn't back up your save, so it wasn't replaced.");
    return false;
  }
  bool ok = write_file(save, data, size);
  free(data);
  if (!ok) {
    snprintf(err, errSize, "Couldn't write the synced save. Yours is in SAVE BACKUPS.");
    return false;
  }
  write_record(records, game, m.sha1);
  return true;
}

bool ss_keep_mine(const struct ss_check *check, const char *records, const char *game) {
  return *check->remote.sha1 && write_record(records, game, check->remote.sha1);
}

int ss_push(const char *folder, const char *records, const char *game, const char *save, const char *device,
            const char *app, time_t now) {
  if (!folder || !*folder || !pocket_is_dir(folder))
    return SS_PUSH_FAILED;
  size_t n;
  unsigned char *bytes = read_all(save, &n);
  if (!bytes || !n || blank(bytes, n)) {
    free(bytes);
    return SS_PUSH_NONE;
  }
  struct ss_meta m;
  memset(&m, 0, sizeof m);
  sha_of(bytes, n, m.sha1);
  m.time = written_at(save);
  m.size = (long long)n;
  snprintf(m.device, sizeof m.device, "%s", device ? device : "");
  snprintf(m.app, sizeof m.app, "%s", app ? app : "");
  char record[SS_PATH], last[41] = "";
  struct ss_meta rec;
  ss_record_path(records, game, record, sizeof record);
  if (read_meta(record, &rec))
    snprintf(last, sizeof last, "%s", rec.sha1);
  struct ss_meta there;
  unsigned char *old = NULL;
  size_t oldSize = 0;
  int copy = folder_copy(folder, game, &there, &old, &oldSize);
  int result = SS_PUSHED;
  if (copy < 0 || (copy > 0 && strcmp(there.sha1, m.sha1) && strcmp(there.sha1, last)))
    result = SS_PUSH_HELD; // a copy this device hasn't seen: the next start asks about it
  else if (copy > 0 && !strcmp(there.sha1, m.sha1))
    result = write_record(records, game, m.sha1) ? SS_PUSH_SAME : SS_PUSH_FAILED;
  else if (copy > 0 && !pocket_backup_bytes(save, old, oldSize, now))
    result = SS_PUSH_FAILED;
  if (result == SS_PUSHED) {
    char sav[SS_PATH], json[SS_PATH], text[512];
    ss_paths(folder, game, sav, json, sizeof sav);
    ss_meta_format(&m, text, sizeof text);
    // The save, then its note: a device that reads between the two finds them apart and leaves them alone.
    if (!write_file(sav, bytes, n) || !write_file(json, text, strlen(text)) || !write_record(records, game, m.sha1))
      result = SS_PUSH_FAILED;
  }
  free(old);
  free(bytes);
  return result;
}

void ss_folder_load(const char *ini, char *out, size_t size) {
  out[0] = 0;
  FILE *f = fopen(ini, "rb");
  if (!f)
    return;
  char line[SS_PATH + 16];
  while (fgets(line, sizeof line, f)) {
    line[strcspn(line, "\r\n")] = 0;
    if (!strncmp(line, "folder=", 7))
      snprintf(out, size, "%s", line + 7);
  }
  fclose(f);
}
bool ss_folder_store(const char *ini, const char *folder) {
  char text[SS_PATH + 16];
  snprintf(text, sizeof text, "folder=%s\n", folder ? folder : "");
  return write_file(ini, text, strlen(text));
}

void ss_when(long long when, time_t now, char *out, size_t size) {
  if (when <= 0) {
    snprintf(out, size, "an unknown time");
    return;
  }
  static const char *const MONTHS[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                         "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  time_t t = (time_t)when;
  struct tm at, today;
  pocket_localtime(&t, &at);
  pocket_localtime(&now, &today);
  int hour = at.tm_hour % 12 ? at.tm_hour % 12 : 12;
  if (at.tm_year == today.tm_year)
    snprintf(out, size, "%s %d, %d:%02d %s", MONTHS[at.tm_mon], at.tm_mday, hour, at.tm_min, at.tm_hour < 12 ? "AM" : "PM");
  else
    snprintf(out, size, "%s %d %d, %d:%02d %s", MONTHS[at.tm_mon], at.tm_mday, at.tm_year + 1900, hour, at.tm_min,
             at.tm_hour < 12 ? "AM" : "PM");
}
