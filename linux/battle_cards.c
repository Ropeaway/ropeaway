/* FULL SCREEN CARDS, see battle_cards.h. GPL-3.0, see ../NOTICE. */
#include "battle_cards.h"

#include <stdio.h>
#include <string.h>

#include "ui_kit.h"
#include "bezel.h"
#include "settings_view.h"
#include "../3ds/core/pd_battle.h"
#include "../3ds/core/pd_binput.h"
#include "../3ds/core/pd_snapshot.h"
#include "../3ds/core/pd_tables.h"
#include "../3ds/core/pd_ui.h"

#define CARD_EM 9.5f   // a card's width over the game, em
#define SIDE_MIN_EM 8.f // the least width a card may have in a side bar, em
#define SIDE_MAX_EM 12.f

void battle_cards_place(int sw, int sh, struct view_rect game, bool buttons, struct battle_cards_place *out) {
  memset(out, 0, sizeof *out);
  float em = sw / 50.f < sh / 31.f ? sw / 50.f : sh / 31.f; // uk_em's rule
  float pad = 0.8f * em;
  float left = (float)game.x, right = (float)(sw - game.x - game.w);
  float bar = left < right ? left : right;
  out->em = em;
  if (bar - 2 * pad >= SIDE_MIN_EM * em) {
    out->side = true;
    out->w = bar - 2 * pad < SIDE_MAX_EM * em ? bar - 2 * pad : SIDE_MAX_EM * em;
    out->x[0] = (left - out->w) / 2;
    out->y[0] = game.y + game.h * 0.22f;
    out->movesUnder = buttons;
    out->x[1] = buttons ? out->x[0] : sw - right + (right - out->w) / 2;
    out->y[1] = out->y[0];
  } else {
    out->compact = true;
    out->w = CARD_EM * em;
    out->x[0] = pad;
    out->y[0] = game.y + game.h * 0.40f; // under the foe's box (two of them in a double), over your creature's back
    out->x[1] = sw - pad - out->w;
    out->y[1] = game.y + game.h * 0.02f; // the top right corner, over the edge of the sky
  }
  for (int k = 0; k < 2; k++)
    if (out->y[k] < pad)
      out->y[k] = pad;
  (void)sh;
}

const char *battle_cards_word(int pct) {
  return pct < 0 ? "" : pct == 0 ? "No effect" : pct >= 200 ? "Strong" : pct < 100 ? "Weak" : "";
}

float battle_cards_foe_em(const struct battle_card_info *in, bool compact) {
  float h = 0.7f + 0.5f; // padding
  if (!compact) {
    h += 0.95f + 0.35f; // the name line, the gap
    if (in->maxHp > 0)
      h += 0.55f + 0.35f;
  }
  if (in->kind[0][0] || in->kind[1][0])
    h += 1.25f;
  if (in->hint[0])
    h += 0.85f;
  return h;
}

float battle_cards_moves_em(const struct battle_card_info *in) { return 0.7f + 0.9f + in->moves * 1.3f + 0.4f; }

static void foe_card(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w, bool compact,
                     const struct battle_card_info *in) {
  SDL_Renderer *r = uk_renderer(u);
  float pad = 0.7f * em, big = 0.82f * em, small = 0.62f * em;
  uk_card(r, l, em, x, y, w, battle_cards_foe_em(in, compact) * em, l->radius * em, l->card, true);
  float cx = x + pad, cy = y + pad, cw = w - 2 * pad;
  if (!compact) {
    char lv[16] = "";
    if (in->level > 0)
      snprintf(lv, sizeof lv, "Lv %d", in->level);
    float lw = lv[0] ? uk_text_width(u, l->face, false, small, lv) : 0;
    uk_text(u, l->face, true, big, cx, cy, l->ink, in->foe, cw - lw - 0.4f * em);
    if (lv[0])
      uk_text(u, l->face, false, small, cx + cw - lw, cy + (big - small) * 0.8f, l->muted, lv, 0);
    cy += 0.95f * em + 0.35f * em;
    if (in->maxHp > 0) {
      float f = (float)in->hp / (float)in->maxHp;
      uk_rope(r, l, cx, cy, cw, 0.55f * em, f < 0 ? 0 : f > 1 ? 1 : f);
      cy += 0.9f * em;
    }
  }
  if (in->kind[0][0] || in->kind[1][0]) {
    float tx = cx;
    for (int k = 0; k < 2; k++)
      if (in->kind[k][0] && (k == 0 || strcmp(in->kind[1], in->kind[0])))
        tx += uk_tag(u, l, em, tx, cy, in->kind[k], l->card, l->ink) + 0.35f * em;
    cy += 1.25f * em;
  }
  if (in->hint[0])
    uk_text(u, l->face, false, small, cx, cy, l->muted, in->hint, cw);
}

static void moves_card(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w,
                       const struct battle_card_info *in) {
  SDL_Renderer *r = uk_renderer(u);
  float pad = 0.7f * em, small = 0.62f * em, row = 1.3f * em;
  uk_card(r, l, em, x, y, w, battle_cards_moves_em(in) * em, l->radius * em, l->card, true);
  float cx = x + pad, cy = y + pad, cw = w - 2 * pad;
  uk_text(u, l->face, false, small, cx, cy, l->muted, "Your moves", cw);
  cy += 0.9f * em;
  for (int i = 0; i < in->moves && i < BATTLE_CARD_MOVES; i++, cy += row) {
    const char *word = battle_cards_word(in->pct[i]);
    // A tag's width as uk_tag draws it.
    float tw = *word ? uk_text_width(u, l->face, true, 0.66f * em, word) + 0.66f * em * 1.1f : 0;
    uk_text(u, l->face, false, 0.72f * em, cx, cy + 0.12f * em, l->ink, in->move[i], cw - (tw ? tw + 0.4f * em : 0));
    if (*word) {
      bool strong = in->pct[i] >= 200;
      uk_tag(u, l, em, cx + cw - tw, cy, word, strong ? l->accent : l->card, strong ? l->onAccent : l->muted);
    }
  }
}

/* ---------- DS games (FULL SCREEN over ONE SCREEN) ---------- */

#define BAND_CARD_EM 8.5f // the foe's card at the band's left end, em

static float card_em(int sw, int sh) { return sw / 50.f < sh / 31.f ? sw / 50.f : sh / 31.f; }

int battle_cards_band_room(int sw, int sh, struct view_rect game, const struct battle_card_info *in) {
  struct battle_cards_place p;
  battle_cards_place(sw, sh, game, false, &p);
  if (p.side)
    return 0;
  // The em the card will have: as battle_cards_place_ds scales it to the band (ONE SCREEN's 52 DS px under GAME), so
  // the strip's buttons only give up the room the card really takes.
  float em = card_em(sw, sh), h = battle_cards_foe_em(in, false), room = 52.f * (float)game.h / 192.f * 0.86f;
  if (h * em > room)
    em = room / h;
  return (int)(BAND_CARD_EM * em + 1.3f * em);
}

void battle_cards_place_ds(int sw, int sh, struct view_rect game, struct view_rect band,
                           const struct battle_card_info *in, struct battle_cards_ds *out) {
  memset(out, 0, sizeof *out);
  battle_cards_place(sw, sh, game, false, &out->p);
  bool foe = in->foe[0] != 0;
  if (out->p.side) {
    // The bars: both cards, from a fifth of the way down; the band (when it's up) stays clear.
    out->show[0] = foe;
    out->show[1] = in->moves > 0;
    if (band.h > 0) {
      float bottom = (float)band.y - 0.5f * out->p.em;
      float h[2] = {battle_cards_foe_em(in, false) * out->p.em, battle_cards_moves_em(in) * out->p.em};
      for (int k = 0; k < 2; k++)
        if (out->p.y[k] + h[k] > bottom)
          out->p.y[k] = bottom - h[k] < game.y ? (float)game.y : bottom - h[k];
      for (int k = 0; k < 2; k++)
        if (out->p.y[k] + h[k] > bottom)
          out->show[k] = false;
    }
    return;
  }
  // The band's left end, the card as tall as the band lets it be.
  out->p.compact = false;
  if (band.h <= 0 || !foe)
    return;
  float em = out->p.em, h = battle_cards_foe_em(in, false);
  float room = (float)band.h * 0.86f;
  if (h * em > room)
    em = room / h;
  out->p.em = em;
  out->p.w = BAND_CARD_EM * em;
  out->p.x[0] = band.x + 0.8f * em;
  out->p.y[0] = band.y + ((float)band.h - h * em) / 2;
  out->show[0] = out->inBand = true;
}

void battle_cards_draw_ds(struct ukit *u, const struct uk_look *l, int sw, int sh, struct view_rect game,
                          struct view_rect band, const struct battle_card_info *in) {
  struct battle_cards_ds d;
  battle_cards_place_ds(sw, sh, game, band, in, &d);
  if (d.show[0])
    foe_card(u, l, d.p.em, d.p.x[0], d.p.y[0], d.p.w, false, in);
  if (d.show[1])
    moves_card(u, l, d.p.em, d.p.x[1], d.p.y[1], d.p.w, in);
}

void battle_cards_move_tag(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w, int pct) {
  const char *word = battle_cards_word(pct);
  if (!*word)
    return;
  float tw = uk_text_width(u, l->face, true, 0.66f * em, word) + 0.66f * em * 1.1f;
  bool strong = pct >= 200;
  // Riding the button's top edge, so it never touches a two-word name in the middle.
  // Strong in the accent; Weak and No effect dark on light, so they read as plainly as Strong does.
  uk_tag(u, l, em, x + w - tw - 0.25f * em, y - 0.45f * em, word, strong ? l->accent : l->ink,
         strong ? l->onAccent : l->card);
}

void battle_cards_fill_source(const struct pd_snapshot *s, const struct pd_battle_source *src,
                              struct battle_card_info *in) {
  memset(in, 0, sizeof *in);
  const struct pd_battle_mon *foe = &s->battlers[PD_POS_OPPONENT_LEFT], *mine = &s->battlers[PD_POS_PLAYER_LEFT];
  if (!src || foe->species <= 0 || s->isDouble)
    return;
  const char *name = src->species(src->ctx, foe->species);
  snprintf(in->foe, sizeof in->foe, "%s", name && *name ? name : "?");
  settings_view_case(in->foe, true);
  in->trainer = s->isTrainer;
  if (mine->species > 0) {
    const char *you = src->species(src->ctx, mine->species);
    snprintf(in->you, sizeof in->you, "%s", you && *you ? you : "?");
    settings_view_case(in->you, true);
    in->youLevel = mine->level;
    in->youHp = mine->hp;
    in->youMaxHp = mine->maxHp;
  }
  in->level = foe->level;
  in->hp = foe->hp;
  in->maxHp = foe->maxHp;
  int t1 = PD_TYPE_NONE, t2 = PD_TYPE_NONE;
  src->speciesTypes(src->ctx, foe->species, &t1, &t2);
  if (t1 == PD_TYPE_NONE && foe->type1 != PD_TYPE_NONE) // the battle's own types where the table has none
    t1 = foe->type1, t2 = foe->type2;
  if (t2 == t1)
    t2 = PD_TYPE_NONE;
  int kinds[2] = {t1, t2};
  for (int k = 0; k < 2; k++) {
    const char *n = kinds[k] != PD_TYPE_NONE ? pd_type_name(NULL, kinds[k]) : NULL;
    if (n && *n && strcmp(n, "???")) {
      snprintf(in->kind[k], sizeof in->kind[k], "%s", n);
      settings_view_case(in->kind[k], true);
    }
  }
  if (!s->isTrainer) { // a wild one
    const char *st = pd_status_label(foe->status);
    bool deep = !strcmp(st, "SLP") || !strcmp(st, "FRZ");
    const char *hint = bezel_catch_hint(foe->hp, foe->maxHp, deep, *st && !deep);
    if (!strncmp(hint, "CATCH: ", 7))
      hint += 7;
    if (*hint) {
      snprintf(in->hint, sizeof in->hint, "Catch: %s", hint);
      for (char *c = in->hint + 7; *c; c++)
        *c = (char)(*c >= 'A' && *c <= 'Z' ? *c - 'A' + 'a' : *c);
    }
  }
  for (int i = 0; i < PD_NUM_MOVES && mine->species > 0 && in->moves < BATTLE_CARD_MOVES; i++) {
    if (!mine->moves[i])
      continue;
    int n = in->moves++;
    const char *m = src->move(src->ctx, mine->moves[i]);
    snprintf(in->move[n], sizeof in->move[n], "%s", m && *m ? m : "?");
    settings_view_case(in->move[n], true);
    int t = src->moveType(src->ctx, mine->moves[i]);
    int power = src->movePower ? src->movePower(src->ctx, mine->moves[i]) : 1;
    in->pct[n] = t < 0 || t == PD_TYPE_NONE || power == 0 ? -1 : pd_type_multiplier_pct(NULL, t, t1, t2);
  }
}

/* ---------- FULL SCREEN CARDS ---------- */

#define SLOT_CARD_EM 12.f // a card's width, em
#define SLOT_BUTTON_EM 2.1f // a big button's height, em
#define SLOT_GAP_EM 0.4f

static float side_em(const struct battle_card_info *in) {
  return 0.7f + 0.95f + 0.35f + (in->youMaxHp > 0 ? 0.55f + 0.35f : 0) + 0.5f;
}
static float grid_em(void) { return 0.7f + 2 * SLOT_BUTTON_EM + SLOT_GAP_EM + 0.7f; }

void battle_cards_slots(int sw, int sh, int cards, const struct battle_card_info *in, struct battle_cards_slots *out) {
  memset(out, 0, sizeof *out);
  float em = card_em(sw, sh), pad = 0.8f * em;
  float w = SLOT_CARD_EM * em;
  if (w > (sw - 4 * pad) / 3)
    w = (sw - 4 * pad) / 3; // three across always fit
  out->em = em;
  float h[PD_BT_CARD_COUNT] = {battle_cards_foe_em(in, false) * em, side_em(in) * em, grid_em() * em,
                               grid_em() * em};
  bool show[PD_BT_CARD_COUNT] = {in->foe[0] != 0, in->you[0] != 0, in->foe[0] != 0, in->moves > 0};
  for (int c = 0; c < PD_BT_CARD_COUNT; c++) {
    int slot = pd_bt_card_slot(cards, c), col = slot % 3;
    bool top = slot < 3;
    out->w[c] = w;
    out->h[c] = h[c];
    out->x[c] = col == 0 ? pad : col == 1 ? (sw - w) / 2 : sw - pad - w;
    out->y[c] = top ? pad : sh - pad - h[c];
    out->show[c] = show[c];
  }
}

int battle_cards_slot_at(int sw, int sh, float x, float y) {
  int col = x < sw / 3.f ? 0 : x < 2 * sw / 3.f ? 1 : 2;
  return (y < sh / 2.f ? 0 : 3) + col;
}

/* The four buttons of a two-by-two grid in card C: button k's box. */
static void grid_button(const struct battle_cards_slots *s, int c, int k, float *x, float *y, float *w, float *h) {
  float em = s->em, pad = 0.7f * em, gap = SLOT_GAP_EM * em;
  *w = (s->w[c] - 2 * pad - gap) / 2;
  *h = SLOT_BUTTON_EM * em;
  *x = s->x[c] + pad + (k % 2) * (*w + gap);
  *y = s->y[c] + pad + (k / 2) * (*h + gap);
}

int battle_cards_hit(const struct battle_cards_slots *s, const struct battle_card_info *in, float x, float y,
                     int *button) {
  if (button)
    *button = -1;
  for (int c = PD_BT_CARD_COUNT - 1; c >= 0; c--) {
    if (!s->show[c] || x < s->x[c] || y < s->y[c] || x >= s->x[c] + s->w[c] || y >= s->y[c] + s->h[c])
      continue;
    if (button && (c == PD_BTC_COMMANDS || c == PD_BTC_MOVES))
      for (int k = 0; k < BATTLE_CARD_BUTTONS; k++) {
        float bx, by, bw, bh;
        grid_button(s, c, k, &bx, &by, &bw, &bh);
        if (c == PD_BTC_MOVES && k >= in->moves)
          continue;
        if (x >= bx && y >= by && x < bx + bw && y < by + bh)
          *button = k;
      }
    return c;
  }
  return -1;
}

static void side_card(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w,
                      const struct battle_card_info *in) {
  SDL_Renderer *r = uk_renderer(u);
  float pad = 0.7f * em, big = 0.82f * em, small = 0.62f * em;
  uk_card(r, l, em, x, y, w, side_em(in) * em, l->radius * em, l->card, true);
  float cx = x + pad, cy = y + pad, cw = w - 2 * pad;
  char lv[16] = "";
  if (in->youLevel > 0)
    snprintf(lv, sizeof lv, "Lv %d", in->youLevel);
  float lw = lv[0] ? uk_text_width(u, l->face, false, small, lv) : 0;
  uk_text(u, l->face, true, big, cx, cy, l->ink, in->you, cw - lw - 0.4f * em);
  if (lv[0])
    uk_text(u, l->face, false, small, cx + cw - lw, cy + (big - small) * 0.8f, l->muted, lv, 0);
  cy += 0.95f * em + 0.35f * em;
  if (in->youMaxHp > 0) {
    float f = (float)in->youHp / (float)in->youMaxHp;
    uk_rope(r, l, cx, cy, cw, 0.55f * em, f < 0 ? 0 : f > 1 ? 1 : f);
  }
}

/* FIGHT / BAG / PARTY / RUN, or the moves: a two-by-two grid of big buttons (a list to read without COMMANDS). */
static void grid_card(struct ukit *u, const struct uk_look *l, const struct battle_cards_slots *s, int c,
                      const struct battle_card_info *in, bool commands) {
  SDL_Renderer *r = uk_renderer(u);
  float em = s->em;
  uk_card(r, l, em, s->x[c], s->y[c], s->w[c], s->h[c], l->radius * em, l->card, true);
  static const char *const ACTIONS[BATTLE_CARD_BUTTONS] = {"FIGHT", "BAG", "PARTY", "RUN"};
  for (int k = 0; k < BATTLE_CARD_BUTTONS; k++) {
    float bx, by, bw, bh;
    grid_button(s, c, k, &bx, &by, &bw, &bh);
    const char *label = c == PD_BTC_COMMANDS ? ACTIONS[k] : k < in->moves ? in->move[k] : "";
    if (!*label)
      continue;
    bool off = c == PD_BTC_COMMANDS && k == PD_ACT_RUN && in->trainer;
    bool main = c == PD_BTC_COMMANDS && k == PD_ACT_FIGHT && commands;
    uint32_t fill = main ? l->accent : commands && !off ? l->sel : l->page;
    uint32_t ink = main ? l->onAccent : off ? l->muted : commands ? l->onSel : l->ink;
    uk_card(r, l, em * 0.6f, bx, by, bw, bh, l->radius * em * 0.8f, fill, commands && !off);
    float px = (c == PD_BTC_COMMANDS ? 0.82f : 0.7f) * em, tw = uk_text_width(u, l->face, true, px, label);
    float maxw = bw - 0.6f * em;
    float tx = bx + (bw - (tw < maxw ? tw : maxw)) / 2;
    uk_text(u, l->face, true, px, tx, by + (bh - px) / 2 - 0.05f * em, ink, label, maxw);
    if (c == PD_BTC_MOVES)
      battle_cards_move_tag(u, l, em, bx, by + 0.2f * em, bw, in->pct[k]);
  }
}

static void draw_card(struct ukit *u, const struct uk_look *l, const struct battle_cards_slots *s, int c,
                      const struct battle_card_info *in, bool commands) {
  switch (c) {
  case PD_BTC_FOE: foe_card(u, l, s->em, s->x[c], s->y[c], s->w[c], false, in); break;
  case PD_BTC_SIDE: side_card(u, l, s->em, s->x[c], s->y[c], s->w[c], in); break;
  default: grid_card(u, l, s, c, in, commands); break;
  }
}

void battle_cards_draw_slots(struct ukit *u, const struct uk_look *l, int sw, int sh, int cards,
                             const struct battle_card_info *in, bool commands, int lifted, float lx, float ly) {
  struct battle_cards_slots s;
  battle_cards_slots(sw, sh, cards, in, &s);
  for (int c = 0; c < PD_BT_CARD_COUNT; c++)
    if (s.show[c] && c != lifted)
      draw_card(u, l, &s, c, in, commands);
  if (lifted >= 0 && lifted < PD_BT_CARD_COUNT && s.show[lifted]) {
    // The card being dragged follows the pointer, held by its middle, over the others.
    s.x[lifted] = lx - s.w[lifted] / 2;
    s.y[lifted] = ly - s.h[lifted] / 2;
    draw_card(u, l, &s, lifted, in, commands);
  }
}
