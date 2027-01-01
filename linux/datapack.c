/* GPL-3.0. DATA PACKS on the desktop host (datapack.h). */
#include "datapack.h"
#include "http.h"
#include "pd_pack.h"
#include "pocket_os.h"
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#ifndef POCKET_DATAPACK_URL
#define POCKET_DATAPACK_URL "https://raw.githubusercontent.com/otherwurld/ropeaway/datapacks/"
#endif
/* The Ed25519 public key packs are signed with (datapacks/README.md); its private half is the DATAPACK_SIGNING_KEY
 * secret the datapack workflow signs with. Keep it equal to the Android app's DataPacks.PUBLIC_KEY. */
#ifndef POCKET_DATAPACK_KEY
#define POCKET_DATAPACK_KEY "22936677366dd8ab44bd2fe44bfa2b6efa1d9dca61dbb96b6e2e741cf42b2615"
#endif

static SDL_atomic_t landed, running;
static char dataDir[1024];
static struct pd_pack active;
static bool haveActive;

const char *datapack_url(void) {
  const char *u = getenv("POCKET_DATAPACK_URL");
  return u && *u ? u : POCKET_DATAPACK_URL;
}

static bool unhex(const char *s, uint8_t *out, size_t n) {
  if (strlen(s) != n * 2)
    return false;
  for (size_t i = 0; i < n; i++) {
    unsigned v;
    if (sscanf(s + 2 * i, "%2x", &v) != 1)
      return false;
    out[i] = (uint8_t)v;
  }
  return true;
}

const uint8_t *datapack_key(void) {
  static uint8_t key[32];
  static bool done;
  if (!done) {
    const char *env = getenv("POCKET_DATAPACK_KEY"); /* tests sign with a key of their own */
    if (!unhex(env && *env ? env : POCKET_DATAPACK_KEY, key, 32))
      memset(key, 0, sizeof key);
    done = true;
  }
  return key;
}

static bool key_set(const uint8_t *k) {
  for (int i = 0; i < 32; i++)
    if (k[i])
      return true;
  return false;
}

static char *read_file(const char *path, size_t max, size_t *len) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  char *buf = malloc(max + 1);
  size_t got = buf ? fread(buf, 1, max + 1, f) : 0;
  fclose(f);
  if (!buf || got > max) {
    free(buf);
    return NULL;
  }
  buf[got] = 0;
  *len = got;
  return buf;
}

static bool write_file(const char *path, const char *body, size_t len) {
  char tmp[1200];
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

/* The kept pack, checked: true with *out parsed (pd_pack_free it). */
static bool read_kept(const char *data, const uint8_t *key, struct pd_pack *out) {
  char path[1150];
  size_t len = 0, sigLen = 0;
  snprintf(path, sizeof path, "%s/datapacks/pack.txt", data);
  char *text = read_file(path, PD_PACK_FILE_MAX, &len);
  snprintf(path, sizeof path, "%s/datapacks/pack.sig", data);
  char *sig = read_file(path, 1024, &sigLen);
  bool ok = text && sig && key_set(key) && pd_pack_signed(text, len, sig, sigLen, key) && pd_pack_parse(text, len, out);
  free(text);
  free(sig);
  return ok;
}

enum datapack_result datapack_keep(const char *data, const char *text, size_t len, const char *sig, size_t sigLen,
                                   const uint8_t *key) {
  if (!key)
    key = datapack_key();
  if (!data || !text || !sig || !key_set(key) || !pd_pack_signed(text, len, sig, sigLen, key))
    return DATAPACK_UNSIGNED;
  struct pd_pack fresh, kept;
  if (!pd_pack_parse(text, len, &fresh))
    return DATAPACK_BAD;
  long long serial = fresh.serial;
  pd_pack_free(&fresh);
  if (read_kept(data, key, &kept)) {
    long long old = kept.serial;
    pd_pack_free(&kept);
    if (serial <= old)
      return DATAPACK_SAME;
  }
  char dir[1100], path[1150];
  snprintf(dir, sizeof dir, "%s/datapacks", data);
  if (!pocket_mkdir(dir))
    return DATAPACK_IO;
  /* The signature first: a pack.txt without its own pack.sig beside it reads as unsigned and is never used. */
  snprintf(path, sizeof path, "%s/pack.sig", dir);
  if (!write_file(path, sig, sigLen))
    return DATAPACK_IO;
  snprintf(path, sizeof path, "%s/pack.txt", dir);
  if (!write_file(path, text, len))
    return DATAPACK_IO;
  return DATAPACK_KEPT;
}

void datapack_load(const char *data, bool enabled, const char *appVersion) {
  pd_pack_app_version = appVersion;
  pd_pack_active = NULL;
  if (haveActive)
    pd_pack_free(&active);
  haveActive = enabled && data && read_kept(data, datapack_key(), &active);
  if (haveActive)
    pd_pack_active = &active;
}

long long datapack_serial(void) { return haveActive ? active.serial : 0; }
int datapack_games(void) { return haveActive ? active.romCount : 0; }

/* DATA/datapacks/checked: touched after every download that answered, so a pack that hasn't changed isn't fetched again
 * for six hours. */
static bool fresh(const char *data, long long maxAge) {
  char path[1150];
  snprintf(path, sizeof path, "%s/datapacks/checked", data);
  struct stat st;
  if (stat(path, &st) != 0)
    return false;
  long long age = (long long)time(NULL) - (long long)st.st_mtime;
  return age >= 0 && age < maxAge;
}

static int fetch_thread(void *unused) {
  (void)unused;
  char url[600];
  size_t len = 0, sigLen = 0;
  snprintf(url, sizeof url, "%spack.txt", datapack_url());
  char *text = http_url_ok(url) ? http_get(url, NULL, PD_PACK_FILE_MAX, &len) : NULL;
  snprintf(url, sizeof url, "%spack.sig", datapack_url());
  char *sig = text && http_url_ok(url) ? http_get(url, NULL, 1024, &sigLen) : NULL;
  if (text && sig) {
    if (datapack_keep(dataDir, text, len, sig, sigLen, NULL) == DATAPACK_KEPT)
      SDL_AtomicSet(&landed, 1);
    char dir[1100], path[1150];
    snprintf(dir, sizeof dir, "%s/datapacks", dataDir);
    snprintf(path, sizeof path, "%s/checked", dir);
    if (pocket_mkdir(dir))
      write_file(path, "", 0);
  }
  free(text);
  free(sig);
  SDL_AtomicSet(&running, 0);
  return 0;
}

void datapack_fetch_start(const char *data, bool enabled, bool now) {
  if (!enabled || !data || !key_set(datapack_key()) || (!now && fresh(data, 6 * 3600)) ||
      !SDL_AtomicCAS(&running, 0, 1))
    return;
  snprintf(dataDir, sizeof dataDir, "%s", data);
  SDL_Thread *t = SDL_CreateThread(fetch_thread, "datapack", NULL);
  if (t)
    SDL_DetachThread(t);
  else
    SDL_AtomicSet(&running, 0);
}

bool datapack_fetch_landed(void) { return SDL_AtomicCAS(&landed, 1, 0); }
