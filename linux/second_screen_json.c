/* SECOND SCREEN's state as JSON (second_screen_json.h): what the wings show, from the same read of the game. */
#include "second_screen_json.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "battle_cards.h"
#include "pd_guide.h"
#include "pd_snapshot.h"
#include "pd_spoilers.h"
#include "pd_style.h"
#include "pd_tables.h"
#include "pd_ui.h"
#include "pd_ui_internal.h"
#include "second_screen.h"

#define BAG_ITEMS_MAX 400 // the whole bag's rows the page gets (a pocket holds up to 256)
#define WILD_MAX 24
#define ITEMS_MAX 8

void ss_put(struct ss_out *o, const char *fmt, ...) {
  if (o->full)
    return;
  va_list ap;
  va_start(ap, fmt);
  int k = vsnprintf(o->p + o->n, o->size - o->n, fmt, ap);
  va_end(ap);
  if (k < 0 || (size_t)k >= o->size - o->n) {
    o->full = true;
    o->p[o->n] = 0;
    return;
  }
  o->n += (size_t)k;
}
void ss_put_str(struct ss_out *o, const char *key, const char *text, bool first) {
  char esc[256];
  second_screen_json_escape(text ? text : "", esc, sizeof esc);
  ss_put(o, "%s\"%s\":\"%s\"", first ? "" : ",", key, esc);
}
void ss_put_color(struct ss_out *o, const char *key, uint32_t rgb, bool first) {
  ss_put(o, "%s\"%s\":\"#%06x\"", first ? "" : ",", key, (unsigned)(rgb & 0xFFFFFF));
}
/* A kind's name, or NULL for none (and for Gen 4's "???", which no creature is). */
static const char *kind_name(const struct pd_game *g, int type) {
  const char *n = type >= 0 && type != PD_TYPE_NONE ? pd_type_name(g, type) : NULL;
  return n && *n && strcmp(n, "???") ? n : NULL;
}
/* A kind as {"n":"NAME","c":"#rrggbb"}. */
static void put_kind(struct ss_out *o, const struct pd_game *g, int type, bool first) {
  const char *n = kind_name(g, type);
  if (!n)
    return;
  ss_put(o, "%s{", first ? "" : ",");
  ss_put_str(o, "n", n, true);
  ss_put_color(o, "c", ui_type_color(type), false);
  ss_put(o, "}");
}
void ss_put_kinds(struct ss_out *o, const struct pd_game *g, int t1, int t2) {
  ss_put(o, ",\"kinds\":[");
  bool any = false;
  if (kind_name(g, t1)) {
    put_kind(o, g, t1, true);
    any = true;
  }
  if (t2 != t1)
    put_kind(o, g, t2, !any);
  ss_put(o, "]");
}
static void look(struct ss_out *o) {
  ss_put(o, "\"look\":{");
  bool first = true;
  if (pd_cur) {
    ss_put_color(o, "title", pd_cur->titleFill, first);
    ss_put_color(o, "titleText", pd_cur->titleText, false);
    ss_put_color(o, "list", pd_cur->listFill, false);
    ss_put_color(o, "label", pd_cur->label, false);
    ss_put_color(o, "value", pd_cur->value, false);
    ss_put_color(o, "muted", pd_cur->muted, false);
    ss_put_color(o, "divider", pd_cur->divider, false);
    ss_put_color(o, "frame", pd_cur->frameDark, false);
    ss_put_color(o, "backA", PD_BACKDROP_A, false);
    ss_put_color(o, "backB", PD_BACKDROP_B, false);
    ss_put_color(o, "band", PD_BACKDROP_BAND, false);
    first = false;
  }
  ss_put(o, "%s\"dark\":%s,\"modern\":%s}", first ? "" : ",", pd_dark ? "true" : "false", pd_modern ? "true" : "false");
}

static void party(struct ss_out *o, const struct pd_game *g, const struct pd_snapshot *s) {
  ss_put(o, ",\"party\":[");
  for (int i = 0; i < s->partyCount && i < PD_PARTY_SIZE; i++) {
    const struct pd_mon *m = &s->party[i];
    bool egg = m->egg || m->species == PD_SPECIES_EGG;
    char species[48] = "";
    if (egg)
      snprintf(species, sizeof species, "EGG");
    else
      pd_species_name(g, m->species, species, sizeof species);
    ss_put(o, "%s{", i ? "," : "");
    ss_put_str(o, "name", m->nickname[0] ? m->nickname : species, true);
    ss_put_str(o, "species", species, false);
    ss_put(o, ",\"level\":%d,\"hp\":%d,\"maxHp\":%d,\"egg\":%s,\"shiny\":%s", egg ? 0 : m->level, egg ? 0 : m->hp,
        egg ? 0 : m->maxHp, egg ? "true" : "false", m->shiny && !egg ? "true" : "false");
    if (!egg) {
      ss_put_str(o, "status", m->hp <= 0 && m->maxHp > 0 ? "FNT" : pd_status_label(m->status), false);
      int t1 = PD_TYPE_NONE, t2 = PD_TYPE_NONE;
      if (m->hasTypes)
        t1 = m->type1, t2 = m->type2;
      else
        pd_species_type_pair(g, m->species, &t1, &t2);
      ss_put_kinds(o, g, t1, t2);
      if (m->hasHeldItem && m->heldItem > 0)
        ss_put_str(o, "item", pd_item_name(g, m->heldItem), false);
      ss_put(o, ",\"moves\":[");
      bool any = false;
      for (int k = 0; k < PD_NUM_MOVES; k++) {
        if (m->moves[k] <= 0)
          continue;
        char name[40];
        pd_move_name(g, m->moves[k], name, sizeof name);
        ss_put(o, "%s{", any ? "," : "");
        ss_put_str(o, "n", name, true);
        ss_put(o, ",\"pp\":%d", m->pp[k]);
        int t = pd_move_type(g, m->moves[k]);
        if (t >= 0 && t != PD_TYPE_NONE)
          ss_put_color(o, "c", ui_type_color(t), false);
        ss_put(o, "}");
        any = true;
      }
      ss_put(o, "]");
    }
    ss_put(o, "}");
  }
  ss_put(o, "]");
}

static void bag(struct ss_out *o, const struct pd_game *g, const struct pd_snapshot *s) {
  if (!s->bagOk) {
    ss_put(o, ",\"bag\":null");
    return;
  }
  ss_put(o, ",\"bag\":[");
  int rows = 0;
  bool firstPocket = true;
  for (int p = 0; p < PD_POCKET_COUNT; p++) {
    const struct pd_pocket_items *pk = &s->bag[p];
    if (pk->count <= 0)
      continue;
    ss_put(o, "%s{", firstPocket ? "" : ",");
    ss_put_str(o, "pocket", pd_pocket_name(p), true);
    ss_put(o, ",\"items\":[");
    bool any = false;
    for (int i = 0; i < pk->count && i < PD_POCKET_SLOTS && rows < BAG_ITEMS_MAX; i++) {
      const struct pd_item *it = &pk->items[i];
      if (!it->id)
        continue;
      const char *name = pd_item_name(g, it->id);
      char fallback[16];
      if (!name || !*name) {
        snprintf(fallback, sizeof fallback, "ITEM %u", (unsigned)it->id);
        name = fallback;
      }
      ss_put(o, "%s{", any ? "," : "");
      ss_put_str(o, "n", name, true);
      ss_put(o, ",\"q\":%u}", (unsigned)it->quantity);
      any = true;
      rows++;
    }
    ss_put(o, "]}");
    firstPocket = false;
  }
  ss_put(o, "]");
}

static void guide(struct ss_out *o, const struct pd_game *g, const struct pd_snapshot *s) {
  ss_put(o, ",\"guide\":{");
  const char *place = pd_mapsec_name(g, s->mapsec);
  ss_put_str(o, "place", place, true);
  if (s->money >= 0)
    ss_put(o, ",\"money\":%ld", s->money);
  if (g->cfg && g->cfg->badgeFlag > 0) {
    int badges = 0;
    for (int i = 0; i < 8; i++)
      badges += pd_flag(s, g->cfg->badgeFlag + i);
    ss_put(o, ",\"badges\":%d", badges);
  }
  if (s->playHours || s->playMinutes)
    ss_put(o, ",\"time\":\"%d:%02d\"", s->playHours, s->playMinutes);
  if (s->dexOk && s->dexCount > 0) {
    int seen = 0, caught = 0;
    for (int i = 0; i < s->dexCount && i / 8 < PD_DEX_BYTES; i++) {
      seen += s->dexSeen[i / 8] >> (i % 8) & 1;
      caught += s->dexCaught[i / 8] >> (i % 8) & 1;
    }
    ss_put(o, ",\"dex\":{\"caught\":%d,\"seen\":%d}", caught, seen);
  }
  // NEXT BOSS and its team (the wing's), a kind not seen yet hidden while SPOILERS hide.
  char boss[40] = "";
  struct pd_team_mon team[PD_TEAM_MAX];
  int n = pd_ui_next_boss_team(g, s, boss, sizeof boss, team);
  if (n > 0 && boss[0]) {
    int cap = 0;
    for (int i = 0; i < n; i++)
      cap = team[i].level > cap ? team[i].level : cap;
    ss_put(o, ",\"boss\":{");
    ss_put_str(o, "name", boss, true);
    ss_put(o, ",\"cap\":%d,\"team\":[", cap);
    for (int i = 0; i < n; i++) {
      char species[48];
      bool hidden = pd_spoil_unseen(g, s, team[i].species);
      if (hidden)
        snprintf(species, sizeof species, "???");
      else
        pd_species_name(g, team[i].species, species, sizeof species);
      ss_put(o, "%s{", i ? "," : "");
      ss_put_str(o, "n", species, true);
      ss_put(o, ",\"level\":%d", team[i].level % 1000);
      if (!hidden) {
        int t1, t2;
        pd_species_type_pair(g, team[i].species, &t1, &t2);
        ss_put_kinds(o, g, t1, t2);
      }
      ss_put(o, "}");
    }
    ss_put(o, "]}");
  }
  // HERE: the area's wild kinds and their levels, the caught ones ticked.
  int caught = 0, kinds = 0;
  if (pd_ui_caught_here(g, s, &caught, &kinds) && kinds > 0) {
    int species[WILD_MAX], minLv[WILD_MAX], maxLv[WILD_MAX];
    bool got[WILD_MAX];
    int w = pd_ui_wild_levels_here(g, s, species, got, minLv, maxLv, WILD_MAX);
    ss_put(o, ",\"here\":{\"caught\":%d,\"kinds\":%d,\"wild\":[", caught, kinds);
    for (int i = 0; i < w; i++) {
      char name[48];
      if (pd_spoil_unseen(g, s, species[i]))
        snprintf(name, sizeof name, "?");
      else
        pd_species_name(g, species[i], name, sizeof name);
      ss_put(o, "%s{", i ? "," : "");
      ss_put_str(o, "n", name, true);
      ss_put(o, ",\"min\":%d,\"max\":%d,\"caught\":%s}", minLv[i], maxLv[i], got[i] ? "true" : "false");
    }
    ss_put(o, "]}");
  }
  // ITEMS HERE: what's still to pick up in the area.
  char items[ITEMS_MAX][32];
  int left = pd_ui_area_items(g, s, false, items, ITEMS_MAX);
  if (left >= 0) {
    ss_put(o, ",\"items\":{\"left\":%d,\"names\":[", left);
    for (int i = 0; i < left && i < ITEMS_MAX; i++) {
      char esc[80];
      second_screen_json_escape(items[i], esc, sizeof esc);
      ss_put(o, "%s\"%s\"", i ? "," : "", esc);
    }
    ss_put(o, "]}");
  }
  char tip[160];
  if (pd_ui_area_tip(g, s, tip, sizeof tip))
    ss_put_str(o, "tip", tip, false);
  ss_put(o, "}");
}

static void battle(struct ss_out *o, const struct pd_game *g, const struct pd_snapshot *s,
                   const struct battle_card_info *card) {
  if (!s->inBattle || !card || !card->foe[0]) {
    ss_put(o, ",\"battle\":%s", s->inBattle ? "{\"double\":true}" : "null");
    return;
  }
  const struct pd_battle_mon *foe = &s->battlers[PD_POS_OPPONENT_LEFT], *mine = &s->battlers[PD_POS_PLAYER_LEFT];
  ss_put(o, ",\"battle\":{");
  ss_put_str(o, "foe", card->foe, true);
  ss_put(o, ",\"level\":%d,\"hp\":%d,\"maxHp\":%d,\"wild\":%s", card->level, card->hp, card->maxHp,
      s->foeCount <= 0 ? "true" : "false");
  ss_put_kinds(o, g, foe->type1, foe->type2);
  if (card->hint[0])
    ss_put_str(o, "hint", card->hint, false);
  ss_put(o, ",\"moves\":[");
  for (int i = 0, k = 0; i < PD_NUM_MOVES && k < card->moves; i++) {
    if (!mine->moves[i])
      continue;
    ss_put(o, "%s{", k ? "," : "");
    ss_put_str(o, "n", card->move[k], true);
    ss_put(o, ",\"pct\":%d", card->pct[k]);
    int t = pd_move_type(g, mine->moves[i]);
    if (t >= 0 && t != PD_TYPE_NONE)
      ss_put_color(o, "c", ui_type_color(t), false);
    ss_put(o, "}");
    k++;
  }
  ss_put(o, "]}");
}

struct gba_state {
  const struct pd_game *g;
  const struct pd_snapshot *s;
  const struct battle_card_info *card;
};
static void gba_body(struct ss_out *o, void *ctx) {
  const struct gba_state *st = ctx;
  party(o, st->g, st->s);
  bag(o, st->g, st->s);
  guide(o, st->g, st->s);
  battle(o, st->g, st->s, st->card);
}
size_t second_screen_json(char *outBuf, size_t size, const struct pd_game *g, const struct pd_snapshot *s,
                          const struct battle_card_info *card, int seq) {
  struct gba_state st = {g, s, card};
  bool ok = g && s && s->valid;
  return second_screen_json_frame(outBuf, size, g && g->title ? g->title : "", seq, ok, ok ? gba_body : NULL, &st);
}

size_t second_screen_json_frame(char *outBuf, size_t size, const char *title, int seq, bool ok,
                                void (*body)(struct ss_out *, void *), void *ctx) {
  struct ss_out o = {outBuf, size, 0, false};
  if (!outBuf || size < 64)
    return 0;
  outBuf[0] = 0;
  ss_put(&o, "{\"v\":1,\"seq\":%d,", seq);
  ss_put_str(&o, "game", title ? title : "", true);
  ss_put(&o, ",");
  look(&o);
  ss_put(&o, ",\"ok\":%s", ok ? "true" : "false");
  if (body)
    body(&o, ctx);
  ss_put(&o, "}");
  if (o.full) { // too much for the buffer: the facts that always fit
    o.n = 0;
    o.full = false;
    outBuf[0] = 0;
    ss_put(&o, "{\"v\":1,\"seq\":%d,", seq);
    ss_put_str(&o, "game", title ? title : "", true);
    ss_put(&o, ",");
    look(&o);
    ss_put(&o, ",\"ok\":false}");
  }
  return o.full ? 0 : o.n;
}
