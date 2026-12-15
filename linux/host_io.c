/* GPL-3.0. Keep upstream pk_savevf.c unchanged; enforce Pocket's error policy
 * around its underlying file. Shared by GB/GBC/GBA, independent of companion.
 */
#include "host_io.h"
#include "../app/src/main/cpp/pk_savevf.h"
#include "pocket_os.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct checked_save {
  struct VFile d;
  struct VFile *inner;
  struct pocket_save_status *status;
};
static bool close_save(struct VFile *vf) {
  struct checked_save *s = (void *)vf;
  bool ok = s->inner->close(s->inner);
  s->status->failed |= !ok;
  s->status->closed = true;
  free(s);
  return ok;
}
static off_t seek_save(struct VFile *vf, off_t at, int whence) {
  struct checked_save *s = (void *)vf;
  off_t n = s->inner->seek(s->inner, at, whence);
  if (n < 0)
    s->status->failed = true;
  return n;
}
static ssize_t read_save(struct VFile *vf, void *out, size_t size) {
  struct checked_save *s = (void *)vf;
  if (s->status->failed)
    return -1;
  off_t pos = s->inner->seek(s->inner, 0, SEEK_CUR);
  ssize_t total = s->inner->size(s->inner);
  ssize_t n = s->inner->read(s->inner, out, size);
  if (pos < 0 || total < 0 || n < 0 ||
      (pos < total &&
       (size_t)n <
           ((size_t)(total - pos) < size ? (size_t)(total - pos) : size)))
    s->status->failed = true;
  return n;
}
static ssize_t line_save(struct VFile *vf, char *out, size_t size) {
  struct checked_save *s = (void *)vf;
  ssize_t n = s->inner->readline(s->inner, out, size);
  if (n < 0)
    s->status->failed = true;
  return n;
}
static ssize_t write_save(struct VFile *vf, const void *data, size_t size) {
  struct checked_save *s = (void *)vf;
  if (s->status->failed)
    return -1;
  ssize_t n = s->inner->write(s->inner, data, size);
  if (n < 0 || (size_t)n != size)
    s->status->failed = true;
  return n;
}
static void *map_save(struct VFile *vf, size_t size, int flags) {
  struct checked_save *s = (void *)vf;
  return s->inner->map(s->inner, size, flags);
}
static void unmap_save(struct VFile *vf, void *p, size_t size) {
  struct checked_save *s = (void *)vf;
  s->inner->unmap(s->inner, p, size);
}
static void truncate_save(struct VFile *vf, size_t size) {
  struct checked_save *s = (void *)vf;
  if (s->status->failed)
    return;
  s->inner->truncate(s->inner, size);
  ssize_t actual = s->inner->size(s->inner);
  if (actual < 0 || (size_t)actual != size)
    s->status->failed = true;
}
static ssize_t size_save(struct VFile *vf) {
  struct checked_save *s = (void *)vf;
  ssize_t size = s->inner->size(s->inner);
  if (size < 0)
    s->status->failed = true;
  return size;
}
static bool sync_save(struct VFile *vf, void *p, size_t size) {
  struct checked_save *s = (void *)vf;
  if (s->status->failed)
    return false;
  bool ok = s->inner->sync(s->inner, p, size);
  if (!ok)
    s->status->failed = true;
  else
    s->status->syncs++;
  return ok;
}
struct VFile *pocket_save_wrap(struct VFile *inner,
                               struct pocket_save_status *status) {
  memset(status, 0, sizeof *status);
  if (!inner) {
    status->failed = true;
    status->closed = true;
    return NULL;
  }
  struct checked_save *s = calloc(1, sizeof *s);
  if (!s) {
    inner->close(inner);
    status->closed = true;
    status->failed = true;
    return NULL;
  }
  s->inner = inner;
  s->status = status;
  s->d = (struct VFile){.close = close_save,
                        .seek = seek_save,
                        .read = read_save,
                        .readline = line_save,
                        .write = write_save,
                        .map = map_save,
                        .unmap = unmap_save,
                        .truncate = truncate_save,
                        .size = size_save,
                        .sync = sync_save};
  struct VFile *result = pk_save_vf(&s->d);
  if (result == &s->d) {
    close_save(result);
    status->failed = true;
    return NULL;
  }
  return result;
}

static unsigned char *read_all(const char *path, size_t *size) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  unsigned char *data = NULL;
  long n = fseek(f, 0, SEEK_END) ? -1 : ftell(f);
  if (n >= 0 && n <= 64 * 1024 * 1024 && !fseek(f, 0, SEEK_SET) &&
      (data = malloc(n ? (size_t)n : 1)) && fread(data, 1, (size_t)n, f) != (size_t)n) {
    free(data);
    data = NULL;
  }
  fclose(f);
  *size = data ? (size_t)n : 0;
  return data;
}
/* Same save data: every save chip's size is a multiple of 512, so anything past
 * the last whole 512 bytes is mGBA's RTC footer, which moves with the clock. */
static bool same_save(const unsigned char *a, size_t an, const unsigned char *b,
                      size_t bn) {
  size_t n = an - an % 512;
  if (!n || n != bn - bn % 512)
    return an == bn && !memcmp(a, b, an);
  return !memcmp(a, b, n);
}
static int newest_first(const void *a, const void *b) {
  return -strcmp(*(char *const *)a, *(char *const *)b);
}
struct backup_names {
  const char *stem;
  char *names[256];
  int count;
};
static void backup_name(const char *name, void *user) {
  struct backup_names *b = user;
  if (b->count < 256 && !strncmp(name, b->stem, strlen(b->stem)) && !strstr(name, ".tmp"))
    b->names[b->count++] = strdup(name);
}
const char *pocket_backup_dir;
int pocket_backup_keep = POCKET_BACKUP_KEEP;
/* Where SAVEPATH's copies go (DIR), what their names start with (STEM, "<name>.backup-") and end with (EXT). */
static void backup_place(const char *savePath, char *dir, size_t dirSize, char *stem, size_t stemSize, char *ext,
                         size_t extSize) {
  const char *slash = strrchr(savePath, '/');
#ifdef _WIN32
  const char *back = strrchr(savePath, '\\');
  if (back && (!slash || back > slash))
    slash = back;
#endif
  const char *file = slash ? slash + 1 : savePath;
  const char *dot = strrchr(file, '.');
  if (pocket_backup_dir)
    snprintf(dir, dirSize, "%s", pocket_backup_dir);
  else
    snprintf(dir, dirSize, "%.*s%s", slash ? (int)(slash - savePath + 1) : 0,
             savePath, POCKET_BACKUP_DIR);
  snprintf(stem, stemSize, "%.*s.backup-", dot && dot != file ? (int)(dot - file) : (int)strlen(file), file);
  snprintf(ext, extSize, "%s", dot && dot != file ? dot + 1 : "sav");
}
/* SAVE's SIZE bytes as SAVEPATH's newest copy, unless the newest copy already holds them. */
static bool backup_data(const char *savePath, const unsigned char *save, size_t size, time_t now) {
  char dir[1100], stem[256], ext[32];
  backup_place(savePath, dir, sizeof dir, stem, sizeof stem, ext, sizeof ext);
  pocket_mkdir(dir);
  struct backup_names found = {.stem = stem};
  pocket_list_dir(dir, backup_name, &found);
  char **names = found.names;
  int count = found.count;
  qsort(names, count, sizeof *names, newest_first);
  bool ok = true, write = true;
  char path[1400], tmp[1500];
  if (count) {
    snprintf(path, sizeof path, "%s/%s", dir, names[0]);
    size_t lastSize;
    unsigned char *last = read_all(path, &lastSize);
    // An RPG Maker save (a fan game's Game.rxdata) has no clock footer: every byte counts.
    bool exact = !strcasecmp(ext, "rxdata") || !strcasecmp(ext, "rvdata") || !strcasecmp(ext, "rvdata2");
    write = !last || (exact ? lastSize != size || memcmp(last, save, size) : !same_save(last, lastSize, save, size));
    free(last);
  }
  if (write) {
    struct tm t;
    char stamp[32];
    pocket_localtime(&now, &t);
    strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &t);
    snprintf(path, sizeof path, "%s/%s%s.%s", dir, stem, stamp, ext);
    // Two copies in one second (the save, then the copy it's replaced by): the later one a second on, never over it.
    for (int tries = 0; pocket_exists(path) && tries < 60; tries++) {
      time_t later = now + tries + 1;
      pocket_localtime(&later, &t);
      strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &t);
      snprintf(path, sizeof path, "%s/%s%s.%s", dir, stem, stamp, ext);
    }
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *out = fopen(tmp, "wb");
    ok = out && fwrite(save, 1, size, out) == size;
    if (out && fclose(out))
      ok = false;
    ok = ok && pocket_replace(tmp, path);
    if (!ok)
      pocket_remove(tmp);
  }
  /* The new copy is the newest; drop what's past the newest KEEP. */
  int keep = pocket_backup_keep > 0 ? pocket_backup_keep : 1;
  for (int i = write && ok ? keep - 1 : keep; i < count; i++) {
    if (i >= 0) {
      snprintf(path, sizeof path, "%s/%s", dir, names[i]);
      pocket_remove(path);
    }
  }
  for (int i = 0; i < count; i++)
    free(names[i]);
  return ok;
}
bool pocket_save_backup(const char *savePath, time_t now) {
  size_t size;
  unsigned char *save = read_all(savePath, &size);
  if (!save)
    return errno == ENOENT;
  bool ok = !size || backup_data(savePath, save, size, now);
  free(save);
  return ok;
}
bool pocket_backup_bytes(const char *savePath, const void *data, size_t size, time_t now) {
  return !size || backup_data(savePath, data, size, now);
}

int pocket_backup_list(const char *savePath, struct pocket_backup *out, int max) {
  char dir[1100], stem[256], ext[32];
  backup_place(savePath, dir, sizeof dir, stem, sizeof stem, ext, sizeof ext);
  struct backup_names found = {.stem = stem};
  pocket_list_dir(dir, backup_name, &found);
  qsort(found.names, found.count, sizeof *found.names, newest_first);
  int n = 0;
  size_t sl = strlen(stem);
  for (int i = 0; i < found.count; i++) {
    // "<stem>YYYYmmdd-HHMMSS.<ext>": the stamp read back as local time.
    const char *at = found.names[i] + sl;
    struct tm t = {0};
    if (n < max && sscanf(at, "%4d%2d%2d-%2d%2d%2d", &t.tm_year, &t.tm_mon, &t.tm_mday, &t.tm_hour, &t.tm_min,
                          &t.tm_sec) == 6) {
      t.tm_year -= 1900;
      t.tm_mon -= 1;
      t.tm_isdst = -1;
      out[n].when = mktime(&t);
      snprintf(out[n].path, sizeof out[n].path, "%s/%s", dir, found.names[i]);
      n++;
    }
    free(found.names[i]);
  }
  return n;
}
bool pocket_backup_restore(const char *savePath, const char *backupPath, time_t now) {
  size_t size;
  unsigned char *copy = read_all(backupPath, &size);
  if (!copy || !size) {
    free(copy);
    return false;
  }
  // The save as it is goes into the backups first (unless the newest already holds it), so nothing is lost.
  if (!pocket_save_backup(savePath, now)) {
    free(copy);
    return false;
  }
  char tmp[1200];
  snprintf(tmp, sizeof tmp, "%s.tmp", savePath);
  FILE *out = fopen(tmp, "wb");
  bool ok = out && fwrite(copy, 1, size, out) == size;
  if (out && fclose(out))
    ok = false;
  ok = ok && pocket_replace(tmp, savePath);
  if (!ok)
    pocket_remove(tmp);
  free(copy);
  return ok;
}
