/* GPL-3.0. WEEKLY CHALLENGES' file (challenges.h). */
#include "challenges.h"
#include "http.h"
#include "pd_challenge.h"
#include "pocket_os.h"
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#ifndef POCKET_CHALLENGES_URL
#define POCKET_CHALLENGES_URL "https://raw.githubusercontent.com/kinetic-hq/pokedaisy/main/challenges/weekly.txt"
#endif

static SDL_atomic_t landed, running;
static char dataDir[1024];

const char *challenges_url(void) {
  const char *u = getenv("POCKET_CHALLENGES_URL");
  return u && *u ? u : POCKET_CHALLENGES_URL;
}

static void file_path(char *out, size_t n, const char *data) { snprintf(out, n, "%s/challenges/weekly.txt", data); }

bool challenges_keep(const char *data, const char *body, size_t len) {
  if (!data || !body || !pd_challenge_file_ok(body, len))
    return false;
  char dir[1100], path[1150], tmp[1160];
  snprintf(dir, sizeof dir, "%s/challenges", data);
  if (!pocket_mkdir(dir))
    return false;
  file_path(path, sizeof path, data);
  snprintf(tmp, sizeof tmp, "%s.part", path);
  FILE *f = fopen(tmp, "wb");
  bool ok = f && fwrite(body, 1, len, f) == len;
  if (f && fclose(f))
    ok = false;
  ok = ok && pocket_replace(tmp, path);
  if (!ok)
    remove(tmp);
  return ok;
}

char *challenges_read(const char *data) {
  char path[1150];
  file_path(path, sizeof path, data);
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  char *text = malloc(PD_CHALLENGE_FILE_MAX + 1);
  size_t got = text ? fread(text, 1, PD_CHALLENGE_FILE_MAX + 1, f) : 0;
  fclose(f);
  if (!text || got > PD_CHALLENGE_FILE_MAX) {
    free(text);
    return NULL;
  }
  text[got] = 0;
  return text;
}

bool challenges_fresh(const char *data, long long maxAge) {
  char path[1150];
  file_path(path, sizeof path, data);
  struct stat st;
  if (stat(path, &st) != 0)
    return false;
  long long age = (long long)time(NULL) - (long long)st.st_mtime;
  return age >= 0 && age < maxAge;
}

static int fetch_thread(void *unused) {
  (void)unused;
  size_t len = 0;
  char *body = http_url_ok(challenges_url()) ? http_get(challenges_url(), NULL, PD_CHALLENGE_FILE_MAX, &len) : NULL;
  if (body && challenges_keep(dataDir, body, len))
    SDL_AtomicSet(&landed, 1);
  free(body);
  SDL_AtomicSet(&running, 0);
  return 0;
}

void challenges_fetch_start(const char *data, bool enabled) {
  if (!enabled || !data || challenges_fresh(data, 6 * 3600) || !SDL_AtomicCAS(&running, 0, 1))
    return;
  snprintf(dataDir, sizeof dataDir, "%s", data);
  SDL_Thread *t = SDL_CreateThread(fetch_thread, "challenges", NULL);
  if (t)
    SDL_DetachThread(t);
  else
    SDL_AtomicSet(&running, 0);
}

bool challenges_fetch_landed(void) { return SDL_AtomicCAS(&landed, 1, 0); }
