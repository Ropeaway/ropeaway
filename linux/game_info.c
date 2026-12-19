/* GPL-3.0, see ../NOTICE. Game info (game_info.h). */
#include "game_info.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "game_info_gen.h"
#include "pd_pack.h"

void game_info_plain(const char *name, char *out, size_t size) {
  // A build's version at the end ("Rhythm 1.7.0", "v2.1.0") isn't part of the name: stop before it.
  const char *end = name + strlen(name);
  while (end > name && end[-1] == ' ')
    end--;
  const char *w = end;
  while (w > name && w[-1] != ' ')
    w--;
  if (w > name) {
    const char *q = w + (*w == 'v' || *w == 'V');
    bool dot = false, ok = q < end && *q >= '0' && *q <= '9';
    for (const char *c = q; ok && c < end; c++)
      if (*c == '.')
        dot = true;
      else if (!(*c >= '0' && *c <= '9') && !(c == end - 1 && *c >= 'a' && *c <= 'z'))
        ok = false;
    if (ok && dot)
      end = w;
  }
  size_t n = 0;
  int depth = 0; // inside (...) or [...]: a version or a title id, never part of the name
  if (!size)
    return;
  for (const unsigned char *p = (const unsigned char *)name; p < (const unsigned char *)end && *p && n + 1 < size; p++) {
    char ch = 0;
    if (*p == '(' || *p == '[')
      depth++;
    else if ((*p == ')' || *p == ']') && depth > 0)
      depth--;
    else if (depth > 0)
      continue;
    else if (*p >= 'a' && *p <= 'z')
      ch = (char)*p;
    else if (*p >= 'A' && *p <= 'Z')
      ch = (char)(*p - 'A' + 'a');
    else if (*p >= '0' && *p <= '9')
      ch = (char)*p;
    else if (p[0] == 0xC3 && (p[1] == 0xA9 || p[1] == 0x89)) { // é, É
      ch = 'e';
      p++;
    }
    if (ch)
      out[n++] = ch;
  }
  out[n] = 0;
  if (!strncmp(out, "pokemon", 7) && out[7])
    memmove(out, out + 7, n - 7 + 1);
}

/* A DATA PACK's info entry as a game_info (its strings stay the pack's). One slot a pack entry, rebuilt when the
 * active pack changes. */
static const struct game_info *from_pack(const struct pd_pack_info *in) {
  static struct game_info slots[PD_PACK_INFOS_MAX];
  static unsigned builtFor;
  if (!pd_pack_active || in < pd_pack_active->infos || in >= pd_pack_active->infos + pd_pack_active->infoCount)
    return NULL;
  if (builtFor != pd_pack_active->id) {
    memset(slots, 0, sizeof slots);
    builtFor = pd_pack_active->id;
  }
  struct game_info *g = &slots[in - pd_pack_active->infos];
  if (g->id)
    return g;
  memset(g, 0, sizeof *g);
  g->id = in->id, g->title = in->title, g->kind = in->kind, g->system = in->system, g->base = in->base;
  g->region = in->region, g->author = in->author, g->version = in->version, g->status = in->status;
  g->difficulty = in->difficulty, g->creatures = in->creatures, g->starters = in->starters;
  g->windows = "", g->android = "", g->synopsis = in->synopsis, g->checked = "";
  for (int k = 0; k < in->nameCount && k < GAME_INFO_NAMES; k++)
    g->names[k] = in->names[k];
  for (int k = 0; k < in->tagCount && k < GAME_INFO_TAGS; k++)
    g->tags[k] = in->tags[k];
  return g;
}

const struct game_info *game_info_find(const char *name) {
  char plain[256];
  game_info_plain(name ? name : "", plain, sizeof plain);
  if (!plain[0])
    return NULL;
  // A DATA PACK's entry first: it is a newer write-up (or a game the built-in list doesn't have yet).
  const struct pd_pack_info *in = pd_pack_find_info(pd_pack_active, plain, pd_pack_app_version);
  if (in)
    return from_pack(in);
  for (int i = 0; i < GAME_INFO_COUNT; i++)
    for (int k = 0; k < GAME_INFO_NAMES && GAME_INFO[i].names[k]; k++)
      if (!strcmp(GAME_INFO[i].names[k], plain))
        return &GAME_INFO[i];
  return NULL;
}

const char *game_info_support_text(const char *level) {
  static const char *const words[][2] = {{"Full", "Full companion"},       {"Partly", "Partial companion"},
                                         {"Beta", "Beta"},                  {"Play only", "Play only"},
                                         {"Untested", "Plays, untested"},   {"No", "Not playable in Ropeaway"}};
  for (size_t i = 0; level && i < sizeof words / sizeof *words; i++)
    if (!strcmp(level, words[i][0]))
      return words[i][1];
  return "";
}

int game_info_count(void) { return GAME_INFO_COUNT; }
const struct game_info *game_info_at(int i) { return i >= 0 && i < GAME_INFO_COUNT ? &GAME_INFO[i] : NULL; }

int game_info_play_rank(const struct game_info *gi) {
  if (!gi || !gi->id)
    return -1;
  for (int i = 0; i < GAME_PLAY_ORDER_COUNT; i++)
    if (!strcmp(GAME_PLAY_ORDER[i], gi->id))
      return i;
  return -1;
}

const struct game_info *game_info_by_id(const char *id) {
  for (int i = 0; id && i < GAME_INFO_COUNT; i++)
    if (!strcmp(GAME_INFO[i].id, id)) {
      // Through its first name, so a DATA PACK's entry (a newer version, say) wins as it does for the card.
      const struct game_info *gi = game_info_find(GAME_INFO[i].names[0]);
      return gi && !strcmp(gi->id, id) ? gi : &GAME_INFO[i];
    }
  return NULL;
}

static int build_cmp(const void *key, const void *b) {
  return strcmp((const char *)key, ((const struct game_build *)b)->fingerprint);
}

const struct game_build *game_build_find(const char *fingerprint) {
  if (!fingerprint || !*fingerprint || !GAME_BUILDS_COUNT)
    return NULL;
  return bsearch(fingerprint, GAME_BUILDS, (size_t)GAME_BUILDS_COUNT, sizeof GAME_BUILDS[0], build_cmp);
}

static long long file_size(const char *dir, const char *name) {
  char p[1200];
  struct stat st;
  snprintf(p, sizeof p, "%s/%s", dir, name);
  return !stat(p, &st) && S_ISREG(st.st_mode) ? (long long)st.st_size : -1;
}

bool game_build_pc_fingerprint(const char *dir, char *out, size_t size) {
  if (!dir || !out || !size)
    return false;
  *out = 0;
  // A few games keep a stub Scripts.rxdata that loads scripts from a folder: its size says nothing about the build.
  long long n = file_size(dir, "Data/Scripts.rxdata");
  if (n >= 10240) {
    snprintf(out, size, "scripts:%lld", n);
    return true;
  }
  static const char *const archives[] = {"Game.rgssad", "Game.rgss2a", "Game.rgss3a"};
  for (size_t i = 0; i < sizeof archives / sizeof archives[0]; i++)
    if ((n = file_size(dir, archives[i])) > 0) {
      snprintf(out, size, "rgssad:%lld", n);
      return true;
    }
  return false;
}

bool game_build_pc_file_version(const char *dir, char *out, size_t size) {
  if (!dir || !out || !size)
    return false;
  *out = 0;
  char p[1200], line[64] = "";
  snprintf(p, sizeof p, "%s/version.txt", dir);
  FILE *f = fopen(p, "r");
  if (!f)
    return false;
  bool got = fgets(line, sizeof line, f) != NULL;
  fclose(f);
  if (!got)
    return false;
  char *s = line;
  if ((unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF)
    s += 3; // a BOM
  s[strcspn(s, "\r\n")] = 0;
  if (*s == 'v' || *s == 'V')
    s++;
  // Only a bare version ("6.0.0", "1.2"): digits and dots, a digit first and last.
  size_t len = strlen(s);
  if (!len || len >= size || !isdigit((unsigned char)s[0]) || !isdigit((unsigned char)s[len - 1]))
    return false;
  for (size_t i = 0; i < len; i++)
    if (!isdigit((unsigned char)s[i]) && s[i] != '.')
      return false;
  memcpy(out, s, len + 1);
  return true;
}
