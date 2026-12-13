/* FULL SCREEN's battle cards, see battle_cards.h. GPL-3.0, see ../NOTICE. */
#include "battle_cards.h"

#include <stdio.h>
#include <string.h>

#include "ui_kit.h"
#include "bezel.h"
#include "settings_view.h"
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

void battle_cards_draw(struct ukit *u, const struct uk_look *l, int sw, int sh, struct view_rect game, bool buttons,
                       const struct battle_card_info *in) {
  struct battle_cards_place p;
  battle_cards_place(sw, sh, game, buttons, &p);
  bool foe = in->foe[0] && (!p.compact || in->kind[0][0] || in->kind[1][0] || in->hint[0]);
  if (foe)
    foe_card(u, l, p.em, p.x[0], p.y[0], p.w, p.compact, in);
  // Battle buttons draw over the game's right side and already list the moves, so with no side bar to stack in the
  // moves card stays away (as on Android).
  if (in->moves > 0 && !(p.compact && buttons)) {
    float y = p.movesUnder && foe ? p.y[0] + (battle_cards_foe_em(in, p.compact) + 0.6f) * p.em : p.y[1];
    moves_card(u, l, p.em, p.x[1], y, p.w, in);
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
