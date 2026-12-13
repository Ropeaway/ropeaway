/* FULL SCREEN's battle cards, see battle_cards.h. GPL-3.0, see ../NOTICE. */
#include "battle_cards.h"

#include <stdio.h>
#include <string.h>

#include "ui_kit.h"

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
