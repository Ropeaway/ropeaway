/* PLAY STATUS: see play_status.h. GPL-3.0, see ../NOTICE. */
#include "play_status.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pocket_os.h"

const char *const PLAY_STATUS_WORDS[PLAY_STATUSES] = {"new", "up-next", "playing", "on-hold", "done", "dropped"};
const char *const PLAY_STATUS_NAMES[PLAY_STATUSES] = {"NEW", "UP NEXT", "PLAYING", "ON HOLD", "DONE", "DROPPED"};
const char *const PLAY_STATUS_TITLES[PLAY_STATUSES] = {"New", "Up next", "Playing", "On hold", "Done", "Dropped"};
const char *const PLAY_STATUS_HINTS[PLAY_STATUSES] = {"NOT STARTED", "PLAY IT SOON", "ON IT NOW",
                                                      "PAUSED FOR NOW", "FINISHED", "NOT GOING BACK"};

int play_status_of(const char *word) {
  for (int i = 0; word && i < PLAY_STATUSES; i++)
    if (!strcmp(word, PLAY_STATUS_WORDS[i]))
      return i;
  return -1;
}

void play_record_init(struct play_record *r, const char *game) {
  memset(r, 0, sizeof *r);
  snprintf(r->game, sizeof r->game, "%s", game ? game : "");
  r->status = PLAY_NEW;
  r->caught = -1;
}

/* ---------------------------------------------------------------- the file */

static bool parse_line(char *line, struct play_record *r) {
  char *f[7];
  int n = 0;
  char *s = line;
  while (n < 7) {
    f[n++] = s;
    char *t = strchr(s, '\t');
    if (!t)
      break;
    *t = 0;
    s = t + 1;
  }
  if (n < 7 || !f[0][0])
    return false;
  int status = play_status_of(f[1]);
  if (status < 0)
    return false;
  play_record_init(r, f[0]);
  r->status = status;
  r->set = atoll(f[2]);
  r->byHand = !strcmp(f[3], "hand");
  r->minutes = atoi(f[4]);
  r->caught = atoi(f[5]);
  r->stamp = atoll(f[6]);
  if (r->minutes < 0)
    r->minutes = 0;
  if (r->caught < -1)
    r->caught = -1;
  return true;
}

struct play_record *play_book_find(struct play_book *b, const char *game) {
  for (int i = 0; i < b->n; i++)
    if (!strcmp(b->r[i].game, game))
      return &b->r[i];
  return NULL;
}

void play_book_merge(struct play_book *b, const struct play_record *r) {
  struct play_record *had = play_book_find(b, r->game);
  if (had) {
    if (r->stamp >= had->stamp)
      *had = *r;
    return;
  }
  if (b->n == b->cap) {
    int cap = b->cap ? b->cap * 2 : 16;
    struct play_record *m = realloc(b->r, (size_t)cap * sizeof *m);
    if (!m)
      return;
    b->r = m, b->cap = cap;
  }
  b->r[b->n++] = *r;
}

void play_book_parse(struct play_book *b, const char *text) {
  if (!text)
    return;
  const char *s = text;
  while (*s) {
    const char *e = s;
    while (*e && *e != '\n')
      e++;
    size_t len = (size_t)(e - s);
    if (len && s[len - 1] == '\r')
      len--;
    if (len && *s != '#' && len < 1024) {
      char line[1024];
      memcpy(line, s, len);
      line[len] = 0;
      struct play_record r;
      if (parse_line(line, &r))
        play_book_merge(b, &r);
    }
    s = *e ? e + 1 : e;
  }
}

static int by_game(const void *a, const void *b) {
  return strcmp(((const struct play_record *)a)->game, ((const struct play_record *)b)->game);
}

char *play_book_text(const struct play_book *b) {
  static const char HEAD[] = "# Ropeaway's play status: one line a game (file, status, set, by, minutes, caught, stamp).\n"
                             "# Both apps keep it; a synced folder carries it to your other devices.\n";
  size_t size = sizeof HEAD + (size_t)b->n * 400;
  char *out = malloc(size);
  struct play_record *sorted = b->n ? malloc((size_t)b->n * sizeof *sorted) : NULL;
  if (!out || (b->n && !sorted)) {
    free(out), free(sorted);
    return NULL;
  }
  if (b->n) {
    memcpy(sorted, b->r, (size_t)b->n * sizeof *sorted);
    qsort(sorted, (size_t)b->n, sizeof *sorted, by_game);
  }
  size_t at = (size_t)snprintf(out, size, "%s", HEAD);
  for (int i = 0; i < b->n && at < size; i++) {
    const struct play_record *r = &sorted[i];
    if (!r->game[0] || strchr(r->game, '\t') || strchr(r->game, '\n'))
      continue;
    at += (size_t)snprintf(out + at, size - at, "%s\t%s\t%lld\t%s\t%d\t%d\t%lld\n", r->game,
                           PLAY_STATUS_WORDS[r->status >= 0 && r->status < PLAY_STATUSES ? r->status : 0], r->set,
                           r->byHand ? "hand" : "auto", r->minutes, r->caught, r->stamp);
  }
  free(sorted);
  return out;
}

void play_book_free(struct play_book *b) {
  free(b->r);
  *b = (struct play_book){0};
}

/* ---------------------------------------------------------------- the rules */

void play_status_set(struct play_record *r, int status, long long now, bool byHand) {
  if (status < 0 || status >= PLAY_STATUSES)
    return;
  r->status = status;
  r->set = now;
  r->byHand = byHand;
  r->minutes = 0;
  r->stamp = now;
}

int play_status_auto(struct play_record *r, int minutes, int caught, bool hallOfFame, long long now) {
  if (minutes > 0)
    r->minutes += minutes;
  if (caught >= 0)
    r->caught = caught;
  if (minutes > 0 || caught >= 0)
    r->stamp = now;
  int to = -1;
  if (hallOfFame && r->status != PLAY_DONE && r->status != PLAY_DROPPED)
    to = PLAY_DONE;
  else if ((r->status == PLAY_NEW || r->status == PLAY_UP_NEXT || r->status == PLAY_ON_HOLD) &&
           r->minutes >= PLAY_AUTO_MINUTES && (r->caught < 0 || r->caught >= PLAY_AUTO_CAUGHT))
    to = PLAY_PLAYING;
  if (to >= 0) {
    int keepCaught = r->caught;
    play_status_set(r, to, now, false);
    r->caught = keepCaught;
  }
  return to;
}

void play_clock_input(struct play_clock *c, uint32_t now) {
  play_clock_end(c, now);
  c->lastInput = now;
  c->started = true;
}

void play_clock_end(struct play_clock *c, uint32_t now) {
  if (!c->started)
    return;
  uint32_t dt = now - c->lastInput;
  c->ms += dt > PLAY_IDLE_MS ? PLAY_IDLE_MS : dt;
  c->lastInput = now;
}

int play_clock_minutes(struct play_clock *c) {
  int m = (int)(c->ms / 60000u);
  c->ms -= (uint32_t)m * 60000u;
  return m;
}

/* ---------------------------------------------------------------- files */

const char *play_status_key(const char *gamePath) {
  if (!gamePath)
    return "";
  size_t n = strlen(gamePath);
  while (n > 1 && (gamePath[n - 1] == '/' || gamePath[n - 1] == '\\'))
    n--; // (a folder's path may end in a separator; play_status_folder_file's copy doesn't)
  const char *last = gamePath;
  for (size_t i = 0; i + 1 < n; i++)
    if (gamePath[i] == '/' || gamePath[i] == '\\')
      last = gamePath + i + 1;
  return last;
}

bool play_status_folder_file(const char *gamePath, char *out, size_t size) {
  const char *leaf = play_status_key(gamePath);
  if (leaf == gamePath)
    return false;
  size_t dir = (size_t)(leaf - gamePath); // with its separator
  if (dir + sizeof PLAY_STATUS_FILE > size)
    return false;
  memcpy(out, gamePath, dir);
  snprintf(out + dir, size - dir, "%s", PLAY_STATUS_FILE);
  return true;
}

static char *read_text(const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  char *buf = NULL;
  size_t len = 0, cap = 0;
  for (;;) {
    if (len + 4096 + 1 > cap) {
      cap = cap ? cap * 2 : 8192;
      if (cap > (1u << 22))
        break; // a status file this big isn't ours
      char *m = realloc(buf, cap);
      if (!m)
        break;
      buf = m;
    }
    size_t got = fread(buf + len, 1, 4096, f);
    len += got;
    if (got < 4096)
      break;
  }
  fclose(f);
  if (buf)
    buf[len] = 0;
  return buf;
}

static bool write_text(const char *path, const char *text) {
  char tmp[1200];
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  FILE *f = fopen(tmp, "wb");
  if (!f)
    return false;
  bool ok = fputs(text, f) >= 0;
  if (fclose(f) != 0)
    ok = false;
  if (ok)
    ok = pocket_replace(tmp, path);
  if (!ok)
    pocket_remove(tmp);
  return ok;
}

/* A sync tool's conflict copies of the folder's file: Syncthing's "ropeaway-status.sync-conflict-<when>-<id>.txt". */
struct conflicts {
  char names[8][256];
  int n;
};
static void each_conflict(const char *name, void *user) {
  struct conflicts *c = user;
  static const char PRE[] = "ropeaway-status.sync-conflict-";
  size_t len = strlen(name);
  if (c->n < 8 && !strncmp(name, PRE, sizeof PRE - 1) && len > 4 && !strcmp(name + len - 4, ".txt") && len < 256)
    snprintf(c->names[c->n++], sizeof c->names[0], "%s", name);
}

/* FILE (the folder's) into B, its conflict copies merged in; their names into C when C isn't NULL. */
static void read_folder_book(const char *file, struct play_book *b, struct conflicts *c) {
  char *text = read_text(file);
  play_book_parse(b, text);
  free(text);
  struct conflicts local;
  if (!c)
    c = &local;
  c->n = 0;
  char dir[1100];
  const char *leaf = play_status_key(file);
  size_t dl = (size_t)(leaf - file);
  if (dl == 0 || dl >= sizeof dir)
    return;
  memcpy(dir, file, dl - 1);
  dir[dl - 1] = 0;
  if (!dir[0])
    snprintf(dir, sizeof dir, "/");
  pocket_list_dir(dir, each_conflict, c);
  for (int i = 0; i < c->n; i++) {
    char path[1400];
    snprintf(path, sizeof path, "%.*s%s", (int)dl, file, c->names[i]);
    text = read_text(path);
    play_book_parse(b, text);
    free(text);
  }
}

static void read_data_book(const char *root, struct play_book *b) {
  char path[1100];
  snprintf(path, sizeof path, "%s/%s", root, PLAY_STATUS_DATA);
  char *text = read_text(path);
  play_book_parse(b, text);
  free(text);
}

/* The newer of the folder's (by name) and DATA's (by path) into OUT, named by the file. */
static void pick(const struct play_record *folder, const struct play_record *data, const char *gamePath,
                 struct play_record *out) {
  const struct play_record *r = folder && (!data || folder->stamp >= data->stamp) ? folder : data;
  if (r)
    *out = *r;
  else
    play_record_init(out, NULL);
  snprintf(out->game, sizeof out->game, "%s", play_status_key(gamePath));
}

void play_status_read(const char *root, const char *gamePath, struct play_record *out) {
  struct play_book folder = {0}, data = {0};
  char file[1400];
  if (play_status_folder_file(gamePath, file, sizeof file))
    read_folder_book(file, &folder, NULL);
  if (root)
    read_data_book(root, &data);
  pick(play_book_find(&folder, play_status_key(gamePath)), play_book_find(&data, gamePath), gamePath, out);
  play_book_free(&folder);
  play_book_free(&data);
}

bool play_status_write(const char *root, const char *gamePath, const struct play_record *r) {
  bool any = false;
  struct play_record mine = *r;
  char file[1400];
  if (play_status_folder_file(gamePath, file, sizeof file)) {
    struct play_book b = {0};
    struct conflicts c;
    read_folder_book(file, &b, &c);
    snprintf(mine.game, sizeof mine.game, "%s", play_status_key(gamePath));
    play_book_merge(&b, &mine);
    char *text = play_book_text(&b);
    if (text && write_text(file, text)) {
      any = true;
      size_t dl = (size_t)(play_status_key(file) - file);
      for (int i = 0; i < c.n; i++) { // merged in: the copies go
        char path[1400];
        snprintf(path, sizeof path, "%.*s%s", (int)dl, file, c.names[i]);
        pocket_remove(path);
      }
    }
    free(text);
    play_book_free(&b);
  }
  if (root) {
    struct play_book b = {0};
    read_data_book(root, &b);
    snprintf(mine.game, sizeof mine.game, "%s", gamePath);
    play_book_merge(&b, &mine);
    char *text = play_book_text(&b);
    char path[1100];
    snprintf(path, sizeof path, "%s/%s", root, PLAY_STATUS_DATA);
    if (text && write_text(path, text))
      any = true;
    free(text);
    play_book_free(&b);
  }
  return any;
}

void play_cache_get(struct play_cache *c, const char *root, const char *gamePath, struct play_record *out) {
  if (!c->dataRead && root) {
    read_data_book(root, &c->data);
    c->dataRead = true;
  }
  struct play_book *book = NULL;
  char file[1400];
  if (play_status_folder_file(gamePath, file, sizeof file)) {
    for (int i = 0; i < c->n && !book; i++)
      if (!strcmp(c->f[i].folder, file))
        book = &c->f[i].book;
    if (!book) {
      if (c->n == c->cap) {
        int cap = c->cap ? c->cap * 2 : 8;
        void *m = realloc(c->f, (size_t)cap * sizeof *c->f);
        if (m)
          c->f = m, c->cap = cap;
      }
      if (c->n < c->cap) {
        book = &c->f[c->n].book;
        snprintf(c->f[c->n].folder, sizeof c->f[0].folder, "%s", file);
        *book = (struct play_book){0};
        c->n++;
        read_folder_book(file, book, NULL);
      }
    }
  }
  pick(book ? play_book_find(book, play_status_key(gamePath)) : NULL, play_book_find(&c->data, gamePath), gamePath,
       out);
}

void play_cache_free(struct play_cache *c) {
  for (int i = 0; i < c->n; i++)
    play_book_free(&c->f[i].book);
  free(c->f);
  play_book_free(&c->data);
  *c = (struct play_cache){0};
}
