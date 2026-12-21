/* GPL-3.0, see ../NOTICE. CLICK SOUND: see click_sound.h. */
#include "click_sound.h"

#include "ff_music.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static char dir[1100], file[1200];
static uint32_t gameCrc;
static int16_t *pcm;
static size_t frames, at;
static int playGain;
static bool ownLoaded;

static void forget(void) {
  free(pcm);
  pcm = NULL;
  frames = at = 0;
  file[0] = 0;
}

void click_sound_game(const char *root, uint32_t crc) {
  forget();
  snprintf(dir, sizeof dir, "%s/sfx", root ? root : ".");
  gameCrc = crc;
  ownLoaded = false;
}

static void load(const char *path) {
  forget();
  snprintf(file, sizeof file, "%s", path);
  if (!(pcm = ffm_wav_read(file, &frames)))
    file[0] = 0;
}

/* The newest click any game rendered. */
static void borrow(void) {
  DIR *d = opendir(dir);
  struct dirent *e;
  struct stat st;
  long long newest = -1;
  char best[1400] = "";
  while (d && (e = readdir(d))) {
    size_t n = strlen(e->d_name);
    if (n < 11 || strcmp(e->d_name + n - 11, "-select.wav"))
      continue;
    char path[1400];
    snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
    if (!stat(path, &st) && st.st_size > 44 && (long long)st.st_mtime > newest) {
      newest = (long long)st.st_mtime;
      snprintf(best, sizeof best, "%s", path);
    }
  }
  if (d)
    closedir(d);
  if (best[0])
    load(best);
}

bool click_sound_play(int gain) {
  // Until this game's own click is in hand, it's looked for on each press: its render core may have made it since.
  if (!ownLoaded) {
    char own[1200];
    struct stat st;
    snprintf(own, sizeof own, "%s/%08x-select.wav", dir, (unsigned)gameCrc);
    if (gameCrc && !stat(own, &st) && st.st_size > 44) {
      load(own);
      ownLoaded = pcm != NULL;
    }
    if (!pcm)
      borrow();
  }
  if (!pcm || gain <= 0)
    return false;
  at = 0;
  playGain = gain;
  return true;
}

static int16_t clip16(int v) { return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }

void click_sound_mix(int16_t *out, size_t n) {
  if (!pcm || !out)
    return;
  for (size_t i = 0; i < n && at < frames; i++, at++) {
    out[2 * i] = clip16(out[2 * i] + pcm[2 * at] * playGain / 256);
    out[2 * i + 1] = clip16(out[2 * i + 1] + pcm[2 * at + 1] * playGain / 256);
  }
}

size_t click_sound_take(int16_t *out, size_t max) {
  size_t n = pcm && at < frames ? frames - at : 0;
  if (n > max)
    n = max;
  memset(out, 0, n * 4);
  click_sound_mix(out, n);
  return n;
}

const char *click_sound_file(void) { return file; }
