/* GPL-3.0, see ../NOTICE. Game info (game_info.h). */
#include "game_info.h"

#include <string.h>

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
