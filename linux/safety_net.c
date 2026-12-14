/* SAFETY NET: see safety_net.h. GPL-3.0, see ../NOTICE. */
#include "safety_net.h"

#include "pd_settings.h"

#include <stdio.h>
#include <string.h>

bool safety_net_on(const struct safety_net_gate *g) {
  if (!g || g->hardcore || g->linked)
    return false;
  return pd_settings_safety_net(g->setting, g->nuzlocke);
}

static void put(char *out, size_t n, const char *s) {
  if (out && n)
    snprintf(out, n, "%s", s ? s : "");
}

enum safety_net_kind safety_net_check(struct safety_net *sn, const struct safety_net_seen *in, char *arg,
                                      size_t argSize) {
  put(arg, argSize, "");
  if (!in->battle) {
    sn->inBattle = sn->done = false;
    return SAFETY_NET_NONE;
  }
  if (!sn->inBattle) {
    sn->inBattle = true;
    sn->done = false;
    sn->battleAt = in->now;
  }
  if (sn->done || in->now - sn->battleAt > SAFETY_NET_WINDOW_MS)
    return SAFETY_NET_NONE;
  // A link battle (link play, a co-op battle) never keeps one.
  if (in->flagsKnown && (in->battleTypeFlags & SAFETY_NET_TYPE_LINK))
    return SAFETY_NET_NONE;
  enum safety_net_kind kind = SAFETY_NET_NONE;
  bool trainer = in->flagsKnown ? (in->battleTypeFlags & SAFETY_NET_TYPE_TRAINER) != 0 : in->trainer;
  if (in->foesRead && trainer && in->bossSpecies > 0 && in->foeSpecies == in->bossSpecies &&
      in->foeLevel == in->bossLevel) {
    kind = SAFETY_NET_BOSS;
    put(arg, argSize, in->bossTitle);
  } else if (in->foesRead && in->foeShiny) {
    kind = SAFETY_NET_SHINY;
    put(arg, argSize, in->shinyName);
  } else if (in->flagsKnown && (in->battleTypeFlags & SAFETY_NET_TYPE_LEGENDARY) && !trainer) {
    kind = SAFETY_NET_LEGENDARY;
  }
  if (kind != SAFETY_NET_NONE)
    sn->done = true;
  return kind;
}

void safety_net_label(enum safety_net_kind kind, const char *arg, char *out, size_t n) {
  if (!out || !n)
    return;
  switch (kind) {
  case SAFETY_NET_BOSS: snprintf(out, n, "BEFORE %s", arg ? arg : ""); break;
  case SAFETY_NET_LEGENDARY: snprintf(out, n, "LEGENDARY"); break;
  case SAFETY_NET_SHINY: snprintf(out, n, "SHINY %s", arg ? arg : ""); break;
  default: out[0] = 0; break;
  }
}

bool safety_net_refresh_due(bool have, uint32_t keptAt, uint32_t now) {
  return !have || now - keptAt >= SAFETY_NET_REFRESH_MS;
}

void safety_net_path(char *out, size_t n, const char *root, const char *rom, int i) {
  snprintf(out, n, "%s/states/%s.safety.%d.ss", root, rom, i);
}

int safety_net_next(const time_t when[SAFETY_NET_STATES], int same) {
  if (same >= 0 && same < SAFETY_NET_STATES)
    return same;
  int oldest = 0;
  for (int i = 0; i < SAFETY_NET_STATES; i++) {
    if (!when[i])
      return i;
    if (when[i] < when[oldest])
      oldest = i;
  }
  return oldest;
}

int safety_net_order(const time_t when[SAFETY_NET_STATES], int order[SAFETY_NET_STATES]) {
  int n = 0;
  for (int i = 0; i < SAFETY_NET_STATES; i++) {
    if (!when[i])
      continue;
    int at = n++;
    while (at > 0 && when[order[at - 1]] < when[i]) {
      order[at] = order[at - 1];
      at--;
    }
    order[at] = i;
  }
  return n;
}

static const char *const WORDS[] = {"", "BOSS", "LEGENDARY", "SHINY"};

void safety_net_label_line(enum safety_net_kind kind, const char *arg, char *out, size_t n) {
  if (kind <= SAFETY_NET_NONE || kind > SAFETY_NET_SHINY)
    kind = SAFETY_NET_NONE;
  snprintf(out, n, "%s\t%s", WORDS[kind], kind == SAFETY_NET_LEGENDARY || !arg ? "" : arg);
}

enum safety_net_kind safety_net_label_parse(const char *line, char *arg, size_t argSize) {
  put(arg, argSize, "");
  if (!line)
    return SAFETY_NET_NONE;
  const char *tab = strchr(line, '\t');
  size_t len = tab ? (size_t)(tab - line) : strcspn(line, "\r\n");
  for (int k = SAFETY_NET_BOSS; k <= SAFETY_NET_SHINY; k++)
    if (strlen(WORDS[k]) == len && !strncmp(line, WORDS[k], len)) {
      if (tab && arg && argSize) {
        snprintf(arg, argSize, "%s", tab + 1);
        arg[strcspn(arg, "\r\n")] = 0;
      }
      return (enum safety_net_kind)k;
    }
  return SAFETY_NET_NONE;
}
