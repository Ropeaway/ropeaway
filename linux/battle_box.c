/* BATTLE BOXES, see battle_box.h. GPL-3.0, see ../NOTICE. */
#include "battle_box.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "ui_kit.h"
#include "settings_view.h"
#include "../3ds/core/pd_battle_calc.h"
#include "../3ds/core/pd_snapshot.h"
#include "../3ds/core/pd_tables.h"
#include "../3ds/core/pd_ui.h"

/* The panel's own colours: the same on every look, so the kinds' tints read the same everywhere (both apps). */
#define BOX_FILL 0x15120f
#define BOX_INK 0xf3ece0
#define BOX_MUTED 0xb9ad9a
#define BOX_DARK 0x1c1b19
#define BOX_BACK 0x2b2620
#define BOX_FOCUS 0xffffff

/* The GBA's text box: its bottom 48 of 160 lines. The foe's box ends about 30% down, 6% in from the left. */
#define TEXT_BOX_TOP (112.f / 160.f)
#define GB_TEXT_BOX_TOP (96.f / 144.f)

struct view_rect battle_box_core(struct view_rect pic) {
  struct view_rect c = pic;
  int w = pic.h * 3 / 2;
  if (w < pic.w) { // EXPAND's wide battle: the game's own picture is its middle
    c.x = pic.x + (pic.w - w) / 2;
    c.w = w;
  } else if (w > pic.w) { // never taller than 3:2 (STRETCH): keep the width, the boxes follow the height anyway
    c.w = pic.w;
  }
  return c;
}

struct view_rect battle_box_core_gb(struct view_rect pic) {
  struct view_rect c = pic;
  int w = pic.h * 10 / 9;
  if (w < pic.w) {
    c.x = pic.x + (pic.w - w) / 2;
    c.w = w;
  } else if (w > pic.w) {
    c.w = pic.w;
  }
  return c;
}

static const struct {
  const char *name;
  uint32_t rgb;
} KINDS[] = {
    {"normal", 0xd8d6cc},   {"fire", 0xee8130},   {"water", 0x6390f0}, {"electric", 0xf7d02c}, {"grass", 0x7ac74c},
    {"ice", 0x96d9d6},      {"fighting", 0xb0653a}, {"poison", 0xa33ea1}, {"ground", 0xe2bf65}, {"flying", 0xa98ff3},
    {"psychic", 0xf95587},  {"bug", 0xa6b91a},    {"rock", 0xb6a136},  {"ghost", 0x735797},   {"dragon", 0x6f35fc},
    {"dark", 0x705746},     {"steel", 0xb7b7ce},  {"fairy", 0xd685ad}, {"sound", 0x5fb8c9},    {"light", 0xf3e9a6},
};

uint32_t battle_box_kind_rgb(const char *kind) {
  if (!kind || !*kind)
    return 0;
  char low[16];
  size_t n = 0;
  for (; kind[n] && n + 1 < sizeof low; n++)
    low[n] = (char)tolower((unsigned char)kind[n]);
  low[n] = 0;
  for (size_t i = 0; i < sizeof KINDS / sizeof *KINDS; i++)
    if (!strcmp(KINDS[i].name, low))
      return KINDS[i].rgb;
  return 0;
}

/* A kind whose colour is light: its label is dark. */
static bool light_kind(uint32_t c) {
  int r = (int)(c >> 16 & 255), g = (int)(c >> 8 & 255), b = (int)(c & 255);
  return r * 299 + g * 587 + b * 114 > 150000;
}

const char *battle_box_word(int pct) {
  return pct < 0 ? "" : pct == 0 ? "No effect" : pct >= 200 ? "Super effective" : pct < 100 ? "Not very effective"
                                                                                  : "Effective";
}

static uint32_t mix(uint32_t a, uint32_t b, float f) { // f of a, the rest b
  uint32_t out = 0;
  for (int s = 0; s <= 16; s += 8) {
    float ca = (float)(a >> s & 255), cb = (float)(b >> s & 255);
    out |= (uint32_t)(ca * f + cb * (1 - f) + 0.5f) << s;
  }
  return out;
}

static void battle_box_layout(const struct battle_box_info *in, struct battle_box_place *out);

void battle_box_place(struct view_rect core, const struct battle_box_info *in, struct battle_box_place *out) {
  memset(out, 0, sizeof *out);
  float at = in->gb ? GB_TEXT_BOX_TOP : TEXT_BOX_TOP;
  float top = (float)core.y + (float)core.h * at, h = (float)core.h * (1 - at);
  float inset = (float)core.h * 0.012f;
  out->x = (float)core.x + inset;
  out->y = top + inset;
  out->w = (float)core.w - 2 * inset;
  out->h = h - 2 * inset;
  out->em = out->h / 6.4f;
  // The foe's tag: under the game's foe box, at the picture's left. Only while the foe is on screen:
  // a fainted one's box is gone, so its tag goes too.
  bool fainted = in->card.maxHp > 0 && in->card.hp <= 0;
  if (in->card.foe[0] && !fainted && !in->foeAway && (in->card.kind[0][0] || in->card.hint[0])) {
    out->tag = true;
    out->tem = (float)core.h / 26.f;
    out->tx = (float)core.x + (float)core.w * 0.06f;
    out->ty = (float)core.y + (float)core.h * (in->gb ? 0.25f : 0.305f); // under the foe's HP box
  }
  battle_box_layout(in, out);
}

/* The buttons inside the panel OUT already has (x, y, w, h, em). */
static void battle_box_layout(const struct battle_box_info *in, struct battle_box_place *out) {
  if (in->menu == BATTLE_BOX_NONE || !in->card.foe[0])
    return;
  out->panel = true;
  float pad = out->em * 0.55f, gap = out->em * 0.45f;
  float ix = out->x + pad, iy = out->y + pad, iw = out->w - 2 * pad, ih = out->h - 2 * pad;
  float bh = (ih - gap) / 2;
  if (in->menu == BATTLE_BOX_ACTIONS) {
    float bw2 = iw * 0.55f; // the buttons' half
    out->mx = ix;
    out->mw = iw - bw2 - gap;
    float bx = ix + iw - bw2, cw = (bw2 - gap) / 2;
    out->buttons = 4;
    for (int k = 0; k < 4; k++) {
      out->bx[k] = bx + (float)(k % 2) * (cw + gap);
      out->by[k] = iy + (float)(k / 2) * (bh + gap);
      out->bw[k] = cw;
      out->bh[k] = bh;
    }
  } else {
    float back = out->em * 2.6f, bx = ix + back + gap, cw = (iw - back - gap - gap) / 2;
    int n = in->moves < 1 ? 1 : in->moves > 4 ? 4 : in->moves;
    out->buttons = BATTLE_BOX_BACK + 1;
    for (int k = 0; k < 4; k++) {
      // Fewer than four moves: the ones there take the row (one alone, the whole box).
      bool wide = (n == 1 && k == 0) || (n == 3 && k == 2);
      out->bx[k] = bx + (float)(k % 2) * (cw + gap);
      out->by[k] = n == 1 ? iy : iy + (float)(k / 2) * (bh + gap);
      out->bw[k] = k < n ? (wide ? 2 * cw + gap : cw) : 0;
      out->bh[k] = n == 1 ? ih : bh;
    }
    out->bx[BATTLE_BOX_BACK] = ix;
    out->by[BATTLE_BOX_BACK] = iy;
    out->bw[BATTLE_BOX_BACK] = back;
    out->bh[BATTLE_BOX_BACK] = ih;
  }
}

void battle_box_place_rect(struct view_rect panel, const struct battle_box_info *in, struct battle_box_place *out) {
  memset(out, 0, sizeof *out);
  out->x = (float)panel.x;
  out->y = (float)panel.y;
  out->w = (float)panel.w;
  out->h = (float)panel.h;
  out->em = out->h / 6.4f;
  battle_box_layout(in, out);
}

int battle_box_hit(const struct battle_box_place *p, float x, float y) {
  if (!p->panel)
    return -1;
  for (int k = 0; k < p->buttons; k++)
    if (p->bw[k] > 0 && x >= p->bx[k] && x < p->bx[k] + p->bw[k] && y >= p->by[k] && y < p->by[k] + p->bh[k])
      return k;
  return -1;
}

/* The highlight round a box the game's cursor is on. */
static void focus_ring(SDL_Renderer *r, float x, float y, float w, float h, float rad, float em) {
  float o = em * 0.16f;
  uk_rrect(r, x - o * 2.2f, y - o * 2.2f, w + o * 4.4f, h + o * 4.4f, rad + o * 2.2f, BOX_FOCUS, 60);
  uk_rrect(r, x - o, y - o, w + 2 * o, h + 2 * o, rad + o, BOX_FOCUS, 255);
}

static void chip(struct ukit *u, int face, float em, float x, float y, const char *label, uint32_t fill, float *w) {
  SDL_Renderer *r = uk_renderer(u);
  float px = em * 0.62f, tw = uk_text_width(u, face, true, px, label), cw = tw + em * 0.7f, ch = em * 0.95f;
  uk_rrect(r, x, y, cw, ch, em * 0.25f, fill ? fill : 0xd8d6cc, 255);
  uk_text(u, face, true, px, x + em * 0.35f, y + (ch - px) / 2 - px * 0.08f, light_kind(fill ? fill : 0xd8d6cc) ? 0x222222 : 0xffffff,
          label, 0);
  *w = cw;
}

static const char *const ACT_NAME[4] = {"FIGHT", "BAG", "POKéMON", "RUN"};
static const char *const ACT_SUB[4] = {"Your moves", "Items", "Switch", "Escape"};
static const uint32_t ACT_TOP[4] = {0xff6a5a, 0xffc35a, 0x7ad66a, 0x6aa8ff}, ACT_LOW[4] = {0xe2412f, 0xeaa12a, 0x4cb43c,
                                                                                          0x3f7de6};

void battle_box_draw(struct ukit *u, const struct uk_look *l, const struct battle_box_place *p,
                     const struct battle_box_info *in) {
  SDL_Renderer *r = uk_renderer(u);
  int face = l->face;
  if (p->tag) { // the foe's kinds and catch chance, under its box
    float em = p->tem, x = p->tx + em * 0.45f, y = p->ty + em * 0.3f, cw = 0, w = em * 0.9f;
    for (int k = 0; k < 2; k++)
      if (in->card.kind[k][0])
        w += uk_text_width(u, face, true, em * 0.62f, in->card.kind[k]) + em * 1.0f;
    const char *hint = in->card.trainer ? "" : in->card.hint;
    if (*hint)
      w += uk_text_width(u, face, true, em * 0.7f, hint) + em * 0.3f;
    uk_rrect(r, p->tx, p->ty, w, em * 1.55f, em * 0.5f, BOX_FILL, 240);
    for (int k = 0; k < 2; k++)
      if (in->card.kind[k][0]) {
        chip(u, face, em, x, y, in->card.kind[k], battle_box_kind_rgb(in->card.kind[k]), &cw);
        x += cw + em * 0.3f;
      }
    if (*hint)
      uk_text(u, face, true, em * 0.7f, x + em * 0.1f, y + em * 0.08f, 0xffcf5a, hint, 0);
  }
  if (!p->panel)
    return;
  float em = p->em, rad = em * 0.6f;
  uk_rrect(r, p->x, p->y, p->w, p->h, em * 0.8f, BOX_FILL, 255);
  if (in->menu == BATTLE_BOX_ACTIONS) {
    char line[64];
    snprintf(line, sizeof line, "What will %s do?", in->card.you[0] ? in->card.you : "you");
    float tx = p->mx + em * 0.3f, ty = p->y + p->h * 0.5f - em * 1.2f;
    uk_text(u, face, true, em * 1.0f, tx, ty, BOX_INK, line, p->mw - em * 0.3f);
    char vs[64];
    snprintf(vs, sizeof vs, "vs %s", in->card.foe);
    float vx = tx + uk_text(u, face, false, em * 0.7f, tx, ty + em * 1.45f, BOX_MUTED, vs, p->mw * 0.6f) + em * 0.4f, cw;
    for (int k = 0; k < 2; k++)
      if (in->card.kind[k][0] && vx < p->mx + p->mw - em * 3) {
        chip(u, face, em * 0.9f, vx, ty + em * 1.38f, in->card.kind[k], battle_box_kind_rgb(in->card.kind[k]), &cw);
        vx += cw + em * 0.25f;
      }
    for (int k = 0; k < 4; k++) {
      bool off = k == 3 && in->card.trainer;
      if (in->cursor == k)
        focus_ring(r, p->bx[k], p->by[k], p->bw[k], p->bh[k], rad, em);
      // A two-tone button: the lighter top half over the darker colour.
      uk_rrect(r, p->bx[k], p->by[k], p->bw[k], p->bh[k], rad, ACT_LOW[k], off ? 90 : 255);
      uk_rrect(r, p->bx[k], p->by[k], p->bw[k], p->bh[k] * 0.55f, rad, ACT_TOP[k], off ? 90 : 255);
      bool lightText = k == 1 || k == 2;
      uint32_t ink = lightText ? BOX_DARK : 0xffffff;
      float big = em * 1.05f, small = em * 0.6f;
      float nw = uk_text_width(u, face, true, big, ACT_NAME[k]);
      const char *sub = off ? "Not in trainer battles" : ACT_SUB[k];
      float sw = uk_text_width(u, face, false, small, sub);
      float cy = p->by[k] + (p->bh[k] - big - small * 1.3f) / 2;
      uk_text_alpha(u, face, true, big, p->bx[k] + (p->bw[k] - nw) / 2, cy, ink, off ? 120 : 255, ACT_NAME[k], p->bw[k]);
      uk_text_alpha(u, face, false, small, p->bx[k] + (p->bw[k] - (sw < p->bw[k] ? sw : p->bw[k])) / 2, cy + big * 1.1f,
                    ink, off ? 150 : 200, sub, p->bw[k] - em * 0.3f);
    }
    return;
  }
  // The moves: Back, then each move tinted by its kind.
  {
    float bx = p->bx[BATTLE_BOX_BACK], by = p->by[BATTLE_BOX_BACK], bw = p->bw[BATTLE_BOX_BACK],
          bh = p->bh[BATTLE_BOX_BACK];
    uk_rrect(r, bx, by, bw, bh, rad, BOX_BACK, 255);
    float aw = uk_text_width(u, face, true, em * 0.75f, "Back");
    uk_text(u, face, true, em * 0.75f, bx + (bw - aw) / 2, by + bh / 2 - em * 0.4f, BOX_INK, "Back", bw);
  }
  for (int k = 0; k < 4 && k < in->moves; k++) {
    const struct battle_box_move *m = &in->mv[k];
    float x = p->bx[k], y = p->by[k], w = p->bw[k], h = p->bh[k];
    if (w <= 0)
      continue;
    uint32_t kc = battle_box_kind_rgb(m->kind);
    if (!kc)
      kc = 0xd8d6cc;
    if (in->cursor == k)
      focus_ring(r, x, y, w, h, rad, em);
    uk_rrect(r, x, y, w, h, rad, mix(kc, 0x000000, 0.7f), 255);          // the edge
    uk_rrect(r, x + em * 0.1f, y + em * 0.1f, w - em * 0.2f, h - em * 0.2f, rad * 0.85f, kc, 255); // the stripe
    uk_rrect(r, x + em * 0.5f, y + em * 0.1f, w - em * 0.6f, h - em * 0.2f, rad * 0.7f, mix(kc, 0xffffff, 0.26f), 255);
    float px = x + em * 0.85f, pw = w - em * 1.3f, big = em * 0.95f, small = em * 0.62f;
    float lineY = y + (h - big - small * 1.5f) / 2;
    float cw = 0;
    if (m->kind[0]) { // the kind's label at the right of the name line
      float kw = uk_text_width(u, face, true, em * 0.62f, m->kind) + em * 0.7f;
      chip(u, face, em, px + pw - kw, lineY + em * 0.02f, m->kind, kc, &cw);
    }
    uk_text(u, face, true, big, px, lineY, BOX_DARK, m->name, pw - cw - em * 0.3f);
    const char *word = battle_box_word(m->pct);
    uint32_t wc = m->pct >= 200 ? 0x0b7a2e : m->pct == 0 ? 0x6a6a6a : m->pct > 0 && m->pct < 100 ? 0xa3462a : 0x444444;
    float ly = lineY + big * 1.2f;
    float ww = *word ? uk_text(u, face, true, small, px, ly, wc, word, pw * 0.6f) : 0;
    char right[48];
    bool ranged = (in->cursor == k || in->cursor < 0) && m->range[0]; // no cursor (a DS game's touch): every box
    if (m->maxPp > 0)
      snprintf(right, sizeof right, "%s%sPP %d/%d", ranged ? m->range : "", ranged ? "  " : "", m->pp, m->maxPp);
    else
      snprintf(right, sizeof right, "%s%sPP %d", ranged ? m->range : "", ranged ? "  " : "", m->pp);
    float rw = uk_text_width(u, face, false, small, right);
    if (rw < pw - ww - em * 0.4f)
      uk_text(u, face, false, small, px + pw - rw, ly, 0x3a3a36, right, 0);
  }
}

void battle_box_fill_source(const struct pd_snapshot *s, const struct pd_battle_source *src, enum battle_box_menu menu,
                            struct battle_box_info *out) {
  memset(out, 0, sizeof *out);
  out->cursor = -1; // the DS games are touched: no cursor to follow
  battle_cards_fill_source(s, src, &out->card);
  out->menu = out->card.foe[0] ? menu : BATTLE_BOX_NONE;
  const struct pd_battle_mon *foe = &s->battlers[PD_POS_OPPONENT_LEFT], *mine = &s->battlers[PD_POS_PLAYER_LEFT];
  if (!src || !out->card.foe[0] || mine->species <= 0)
    return;
  int t1 = PD_TYPE_NONE, t2 = PD_TYPE_NONE;
  src->speciesTypes(src->ctx, foe->species, &t1, &t2);
  if (t1 == PD_TYPE_NONE && foe->type1 != PD_TYPE_NONE)
    t1 = foe->type1, t2 = foe->type2;
  if (t2 == t1)
    t2 = PD_TYPE_NONE;
  // The game's four move buttons stand in its own order, an empty slot keeping its place (the touch screen's).
  for (int i = 0; i < PD_NUM_MOVES && i < BATTLE_CARD_MOVES; i++) {
    int id = mine->moves[i];
    if (!id)
      break;
    struct battle_box_move *m = &out->mv[out->moves++];
    const char *name = src->move(src->ctx, id);
    snprintf(m->name, sizeof m->name, "%s", name && *name ? name : "?");
    settings_view_case(m->name, true);
    int t = src->moveType(src->ctx, id), power = src->movePower ? src->movePower(src->ctx, id) : 1;
    const char *kn = t >= 0 && t != PD_TYPE_NONE ? pd_type_name(NULL, t) : NULL;
    if (kn && *kn && strcmp(kn, "???")) {
      snprintf(m->kind, sizeof m->kind, "%s", kn);
      settings_view_case(m->kind, true);
    }
    int pct = t < 0 || t == PD_TYPE_NONE || power == 0 ? -1 : pd_type_multiplier_pct(NULL, t, t1, t2);
    m->pct = pct;
    m->pp = mine->pp[i];
    int lo, hi;
    if (pct >= 0 && src->moveKind && src->gen >= 4 &&
        pd_damage_calc_gen(src->gen, mine, foe, power, t, src->moveKind(src->ctx, id), pct, &lo, &hi))
      pd_damage_text(lo, hi, foe->hp, foe->maxHp, m->range, sizeof m->range);
  }
}
