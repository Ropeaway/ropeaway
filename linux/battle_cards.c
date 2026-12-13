/* FULL SCREEN's battle cards, see battle_cards.h. GPL-3.0, see ../NOTICE. */
#include "battle_cards.h"

#include <stdio.h>
#include <string.h>

#include "ui_kit.h"

#define CARD_EM 9.5f   // a card's width over the game, em
#define SIDE_MIN_EM 8.f // the least width a card may have in a side bar, em
#define SIDE_MAX_EM 12.f

void battle_cards_place(int sw, int sh, struct view_rect game, struct battle_cards_place *out) {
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
    out->x[1] = sw - right + (right - out->w) / 2;
  } else {
    out->w = CARD_EM * em;
    out->x[0] = pad;
    out->x[1] = sw - pad - out->w;
  }
  // Below the game's own foe box (its top fifth), above its text box (its bottom third).
  out->y = game.y + game.h * 0.22f;
  if (out->y < pad)
    out->y = pad;
  (void)sh;
}

const char *battle_cards_word(int pct) {
  return pct < 0 ? "" : pct == 0 ? "No effect" : pct >= 200 ? "Strong" : pct < 100 ? "Weak" : "";
}

/* The foe card's height for INFO, em. */
static float foe_height(const struct battle_card_info *in) {
  float h = 0.7f + 0.95f + 0.35f; // padding, the name line, the gap
  if (in->maxHp > 0)
    h += 0.55f + 0.35f;
  if (in->kind[0][0] || in->kind[1][0])
    h += 1.25f;
  if (in->hint[0])
    h += 0.85f;
  return h + 0.5f;
}

void battle_cards_draw(struct ukit *u, const struct uk_look *l, int sw, int sh, struct view_rect game,
                       const struct battle_card_info *in) {
  struct battle_cards_place p;
  battle_cards_place(sw, sh, game, &p);
  SDL_Renderer *r = uk_renderer(u);
  float em = p.em, pad = 0.7f * em;
  float big = 0.82f * em, small = 0.62f * em;
  // The foe.
  if (in->foe[0]) {
    float x = p.x[0], y = p.y, w = p.w, h = foe_height(in) * em;
    uk_card(r, l, em, x, y, w, h, l->radius * em, l->card, true);
    float cx = x + pad, cy = y + pad, cw = w - 2 * pad;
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
  // Your moves.
  if (in->moves > 0) {
    float row = 1.3f * em;
    float x = p.x[1], y = p.y, w = p.w, h = (0.7f + 0.9f + in->moves * 1.3f + 0.4f) * em;
    uk_card(r, l, em, x, y, w, h, l->radius * em, l->card, true);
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
}
