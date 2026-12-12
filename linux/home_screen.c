/* GPL-3.0, see ../NOTICE. HOME (home_screen.h): the hero card and the shelves, drawn with the UI kit. */
#include "home_screen.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app_theme.h"

static void hit(struct home_model *m, float x, float y, float w, float h, int kind, int a, int b) {
  if (m->hitCount < HOME_HITS)
    m->hits[m->hitCount++] = (struct home_hit){{x, y, w, h}, kind, a, b};
}

const struct home_hit *home_hit_at(const struct home_model *m, float x, float y) {
  for (int i = m->hitCount - 1; i >= 0; i--) {
    const SDL_FRect *r = &m->hits[i].r;
    if (x >= r->x && y >= r->y && x < r->x + r->w && y < r->y + r->h)
      return &m->hits[i];
  }
  return NULL;
}

int home_focused_game(const struct home_model *m) {
  if (m->shelf < 0 || m->shelf >= m->shelfCount)
    return -1;
  const struct home_shelf *s = &m->shelves[m->shelf];
  return m->index >= 0 && m->index < s->count ? s->games[m->index] : -1;
}

bool home_move(struct home_model *m, int dx, int dy) {
  if (m->focus == HOME_FOCUS_SHELF) {
    if (!m->shelfCount)
      return false;
    if (dx) {
      int n = m->shelves[m->shelf].count, i = m->index + dx;
      if (i < 0 || i >= n)
        return false;
      m->index = i;
      return true;
    }
    if (dy > 0) {
      if (m->shelf + 1 >= m->shelfCount)
        return false;
      m->shelf++;
    } else if (dy < 0) {
      if (m->shelf == 0) { // up from the first shelf: the hero's Play bar
        if (m->hero < 0)
          return false;
        m->focus = HOME_FOCUS_BAR;
        m->bar = HOME_BAR_PLAY;
        return true;
      }
      m->shelf--;
    }
    // The same place across, as near as the new shelf allows.
    int n = m->shelves[m->shelf].count;
    m->index = m->index < n ? m->index : n - 1;
    if (m->index < 0)
      m->index = 0;
    return true;
  }
  if (m->focus == HOME_FOCUS_BAR) {
    if (dx) {
      int b = m->bar + dx;
      if (b < 0 || b >= HOME_BAR_BUTTONS)
        return false;
      m->bar = b;
      return true;
    }
    if (dy > 0 && m->shelfCount) {
      m->focus = HOME_FOCUS_SHELF;
      return true;
    }
    if (dy < 0 && m->slotsShown) {
      m->focus = HOME_FOCUS_SLOTS;
      m->slot = m->activeSlot;
      return true;
    }
    return false;
  }
  // HOME_FOCUS_SLOTS
  if (dx) {
    int s = m->slot + dx;
    if (s < 0 || s > 2)
      return false;
    m->slot = s;
    return true;
  }
  if (dy > 0) {
    m->focus = HOME_FOCUS_BAR;
    return true;
  }
  return false;
}

/* ---------- pieces ---------- */

static uint32_t mix(uint32_t a, uint32_t b, float t) {
  int r = (int)((a >> 16 & 255) * (1 - t) + (b >> 16 & 255) * t), g = (int)((a >> 8 & 255) * (1 - t) + (b >> 8 & 255) * t),
      bl = (int)((a & 255) * (1 - t) + (b & 255) * t);
  return (uint32_t)(r << 16 | g << 8 | bl);
}

static void page(SDL_Renderer *r, const struct uk_look *l, int ow, int oh) {
  SDL_Color a = {(Uint8)(l->page >> 16), (Uint8)(l->page >> 8), (Uint8)l->page, 255},
            b = {(Uint8)(l->pageLow >> 16), (Uint8)(l->pageLow >> 8), (Uint8)l->pageLow, 255};
  SDL_Vertex v[4] = {{{0, 0}, a, {0, 0}}, {{(float)ow, 0}, a, {0, 0}}, {{(float)ow, (float)oh}, b, {0, 0}},
                     {{0, (float)oh}, b, {0, 0}}};
  int idx[6] = {0, 1, 2, 0, 2, 3};
  SDL_RenderGeometry(r, NULL, v, 4, idx, 6);
}

/* The focus ring: the accent round a shape, a little outside it, BG (what's behind) between them. Drawn before the
 * shape itself. */
static void ring(SDL_Renderer *r, const struct uk_look *l, float em, float x, float y, float w, float h, float rad,
                 uint32_t bg) {
  float g = 0.14f * em, t = 0.22f * em;
  if (t < 2)
    t = 2;
  uk_rrect(r, x - g - t, y - g - t, w + 2 * (g + t), h + 2 * (g + t), rad + g + t, l->accent, 255);
  uk_rrect(r, x - g, y - g, w + 2 * g, h + 2 * g, rad + g, bg, 255);
}

static void dots(SDL_Renderer *r, float x, float y, float s, uint32_t c) { // "⋯"
  for (int i = 0; i < 3; i++)
    uk_rrect(r, x + i * s * 1.6f, y, s, s, s / 2, c, 200);
}

static uint32_t tag_fill(const struct uk_look *l, int kind, uint32_t *text) {
  bool night = l->theme == APP_THEME_NIGHT, lcd = l->theme == APP_THEME_HANDHELD;
  switch (kind) {
  case HOME_TAG_RED:
    *text = night ? 0x13110E : 0xFFFFFF;
    return night ? 0xA8714F : lcd ? 0xD8392F : 0xD8392F;
  case HOME_TAG_GREEN:
    *text = lcd ? 0xCFE8B0 : night ? 0x13110E : 0x1B2A22;
    return lcd ? 0x1F3A1C : night ? 0x8E9A6E : 0xCFE8B0;
  case HOME_TAG_PURPLE:
    *text = night ? 0x13110E : 0xFFFFFF;
    return night ? 0x8C82A8 : 0x8A83B8;
  case HOME_TAG_TAN:
    *text = 0x1B2A22;
    return night ? 0xB89462 : 0xE8CF98;
  default:
    *text = l->ink;
    return l->card;
  }
}

/* A box art cover, W wide (3:4), with its console badge; a coloured card with the name when there's no art. */
static void cover(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w, const struct home_game *g,
                  bool focused, uint32_t bg) {
  SDL_Renderer *r = uk_renderer(u);
  float h = w * 4 / 3, rad = l->radius * em * 0.6f, ew = l->edgeW * em < 1 ? 1 : l->edgeW * em;
  if (focused)
    ring(r, l, em, x, y, w, h, rad, bg);
  if (l->shadowX)
    uk_rrect(r, x + l->shadowX * em, y + l->shadowY * em, w, h, rad, l->shadow, 255);
  uk_rrect(r, x, y, w, h, rad, l->edge, 255);
  float ix = x + ew, iy = y + ew, iw = w - 2 * ew, ih = h - 2 * ew, ir = rad - ew;
  uint8_t light = l->dimArt ? 200 : 255;
  if (g->art) {
    uk_image(r, g->art, ix, iy, iw, ih, ir, light, l->lcdArt ? 0xCFE8B0 : 0);
  } else {
    // A fade of the game's two colours, its name at the foot.
    uint32_t c1 = g->c1 ? g->c1 : 0x2F7A55, c2 = g->c2 ? g->c2 : 0x7FE0A8;
    if (l->lcdArt)
      c1 = mix(c1, 0x1F3A1C, 0.6f), c2 = mix(c2, 0xCFE8B0, 0.6f);
    if (l->dimArt)
      c1 = mix(c1, 0, 0.25f), c2 = mix(c2, 0, 0.25f);
    uk_rrect(r, ix, iy, iw, ih, ir, c1, 255);
    uk_rrect(r, ix + iw * 0.3f, iy + ih * 0.06f, iw * 0.64f, ih * 0.5f, iw * 0.32f, c2, 150);
    float px = w * 0.13f;
    if (px > 1.0f * em)
      px = 1.0f * em;
    uk_text_wrap(u, l->face, true, px, ix + w * 0.07f, iy + ih - px * 2.5f, iw - w * 0.12f, px * 1.1f, 2, 0xFFFFFF,
                 g->title);
  }
  if (g->console && *g->console) { // the console, a small dark badge in the corner
    float px = w * 0.085f < 0.5f * em ? w * 0.085f : 0.5f * em;
    float tw = uk_text_width(u, l->face, true, px, g->console);
    float bx = x + ew + w * 0.05f, by = y + ew + w * 0.05f;
    uk_rrect(r, bx, by, tw + px, px * 1.4f, px * 0.35f, 0x000000, 140);
    uk_text(u, l->face, true, px, bx + px / 2, by + px * 0.15f, 0xFFFFFF, g->console, 0);
  }
}

static float tags_row(struct ukit *u, const struct uk_look *l, float em, float x, float y, float maxw,
                      const struct home_game *g) {
  float cx = x;
  for (int i = 0; i < HOME_TAGS && g->tags[i]; i++) {
    uint32_t text, fill = tag_fill(l, g->tagKinds[i], &text);
    float w = uk_text_width(u, l->face, true, 0.66f * em, g->tags[i]) + 0.66f * em * 1.1f;
    if (cx + w > x + maxw)
      break;
    cx += uk_tag(u, l, em, cx, y, g->tags[i], fill, text) + 0.25f * em;
  }
  return cx - x;
}

/* ---------- the screen ---------- */

static float top_bar(struct ukit *u, const struct uk_look *l, float em, int ow, struct home_model *m) {
  SDL_Renderer *r = uk_renderer(u);
  float h = 2.7f * em, pad = 1.2f * em;
  if (l->bar != l->page)
    uk_rrect(r, 0, 0, (float)ow, h, 0, l->bar, 255);
  if (l->barEdge)
    uk_rrect(r, 0, h - (l->edgeW * em < 1 ? 1 : l->edgeW * em), (float)ow, l->edgeW * em < 1 ? 1 : l->edgeW * em, 0,
             l->edge, 255);
  float x = pad, mark = 1.9f * em;
  if (m->logo) {
    uk_image(r, m->logo, x, (h - mark) / 2, mark, mark, 0, l->dimArt ? 210 : 255, 0);
    // uk_image crops to fill; the logo is square, so it shows whole.
    x += mark + 0.45f * em;
  }
  float px = 1.2f * em;
  x += uk_text(u, l->face, true, px, x, (h - px * 1.15f) / 2, l->onBar, "Ropeaway", 0);
  // The view switch: Shelves / Grid / List, then search and settings.
  static const char *const VIEWS[] = {"Shelves", "Grid", "List"};
  float bh = 1.75f * em, by = (h - bh) / 2;
  float gx = ow - pad, gw = bh;
  static const char *const GLYPH[] = {"Settings", "Search"};
  for (int i = 0; i < 2; i++) {
    float w = uk_button(u, l, em, 0, 0, bh, GLYPH[i], 0, 0, false, false);
    gx -= w;
    uk_button(u, l, em, gx, by, bh, GLYPH[i], l->card, l->ink, false, true);
    hit(m, gx, by, w, bh, i ? HOME_HIT_SEARCH : HOME_HIT_SETTINGS, 0, 0);
    gx -= 0.45f * em;
  }
  (void)gw;
  gx -= 0.8f * em;
  float sw = 0;
  for (int i = 0; i < 3; i++)
    sw += uk_text_width(u, l->face, true, 0.85f * em, VIEWS[i]) + 1.8f * em;
  float sx = gx - sw;
  for (int i = 0; i < 3; i++) {
    float w = uk_text_width(u, l->face, true, 0.85f * em, VIEWS[i]) + 1.8f * em;
    bool on = m->view == i;
    if (on) {
      uint32_t fill = l->theme == APP_THEME_NIGHT ? l->accent : l->sel, text = l->theme == APP_THEME_NIGHT ? l->onAccent : l->onSel;
      float rad = l->theme == APP_THEME_HANDHELD ? 0.3f * em : bh / 2;
      if (l->theme == APP_THEME_STICKER)
        uk_card(r, l, em, sx, by, w, bh, rad, fill, false);
      else
        uk_rrect(r, sx, by, w, bh, rad, fill, 255);
      uk_text(u, l->face, true, 0.85f * em, sx + 0.9f * em, by + (bh - 0.85f * em * 1.15f) / 2, text, VIEWS[i], 0);
    } else
      uk_text_alpha(u, l->face, true, 0.85f * em, sx + 0.9f * em, by + (bh - 0.85f * em * 1.15f) / 2, l->onBar, 215,
                    VIEWS[i], 0);
    hit(m, sx, by, w, bh, HOME_HIT_VIEW, i, 0);
    sx += w;
  }
  return h;
}

static float slot_cards(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w,
                        struct home_model *m, bool compact) {
  SDL_Renderer *r = uk_renderer(u);
  float gap = 0.5f * em, cw = (w - 2 * gap) / 3, px = 0.78f * em, lh = px * 1.3f,
        ch = (compact ? 2 : 3) * lh + 0.9f * em;
  float rad = l->radius * em * 0.8f;
  for (int i = 0; i < 3; i++) {
    const struct home_slot *s = &m->slots[i];
    float cx = x + i * (cw + gap);
    bool on = i == m->activeSlot, focused = m->focus == HOME_FOCUS_SLOTS && m->slot == i;
    if (focused)
      ring(r, l, em, cx, y, cw, ch, rad, l->card);
    uint32_t fill = on ? l->sel : s->empty ? mix(l->card, l->page, 0.5f) : l->card, ink = on ? l->onSel : l->ink;
    uk_card(r, l, em, cx, y, cw, ch, rad, fill, false);
    float tx = cx + 0.6f * em, ty = y + 0.45f * em, tw = cw - 1.2f * em;
    float nw = uk_text(u, l->face, true, px, tx, ty, ink, s->name, tw - 1.2f * em);
    if (on)
      uk_text_alpha(u, l->face, false, px * 0.85f, tx + nw + 0.3f * em, ty + px * 0.12f, ink, 200, "· selected",
                    tw - nw - 1.6f * em);
    if (!s->empty)
      dots(r, cx + cw - 1.3f * em, ty + px * 0.5f, 0.16f * em, ink);
    uk_text_alpha(u, l->face, false, px, tx, ty + lh, ink, s->empty ? 170 : 255, s->line1, tw);
    if (!compact)
      uk_text_alpha(u, l->face, false, px, tx, ty + 2 * lh, ink, s->empty ? 150 : 190, s->line2, tw);
    hit(m, cx, y, cw, ch, HOME_HIT_SLOT, i, 0);
  }
  return ch;
}

static float play_bar(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w,
                      struct home_model *m) {
  SDL_Renderer *r = uk_renderer(u);
  char play[32];
  snprintf(play, sizeof play, "Play slot %d", m->activeSlot + 1);
  const char *label[HOME_BAR_BUTTONS] = {play, "Edit save", "Box art", "Back up"};
  float h = 1.9f * em, gap = 0.45f * em, cx = x;
  for (int i = 0; i < HOME_BAR_BUTTONS; i++) {
    float bw = uk_button(u, l, em, 0, 0, h, label[i], 0, 0, false, false);
    if (i == HOME_BAR_BACKUP)
      cx = x + w - bw; // Back up at the far end
    bool focused = m->focus == HOME_FOCUS_BAR && m->bar == i;
    if (focused)
      ring(r, l, em, cx, y, bw, h, l->theme == APP_THEME_HANDHELD ? 0.3f * em : h / 2, l->card);
    uint32_t fill = i == HOME_BAR_PLAY ? l->accent : l->card, text = i == HOME_BAR_PLAY ? l->onAccent : l->ink;
    uk_button(u, l, em, cx, y, h, label[i], fill, text, true, true);
    hit(m, cx, y, bw, h, HOME_HIT_BAR, i, 0);
    cx += bw + gap;
  }
  return h;
}

/* Where the words about the game go beside the name and tags at LEVEL: their box (*SX, *SW), or false when
 * there's no room for them there (they go under the tags instead, at level 0 only). */
static bool about_beside(struct ukit *u, const struct uk_look *l, float em, float x, float w,
                         const struct home_model *m, int level, float *sx, float *sw) {
  if (!*m->about || m->hero < 0 || m->hero >= m->gameCount)
    return false;
  const struct home_game *g = &m->games[m->hero];
  float pad = 1.1f * em, cw = (level ? 6.6f : 8.2f) * em, colX = x + pad + cw + 1.3f * em;
  float colW = x + w - pad - colX, textW = colW < 36 * em ? colW : 36 * em;
  float titleW = uk_text_width(u, l->face, true, 1.9f * em, g->title), tagsW = 0;
  for (int i = 0; i < HOME_TAGS && g->tags[i]; i++) {
    float tw = uk_text_width(u, l->face, true, 0.66f * em, g->tags[i]) + 0.66f * em * 1.1f;
    if (tagsW + tw > textW)
      break;
    tagsW += tw + 0.25f * em;
  }
  float x0 = colX + (titleW > tagsW ? titleW : tagsW) + 2.2f * em, room = x + w - pad - x0;
  if (room < 15 * em)
    return false;
  *sw = room > 22 * em ? 22 * em : room;
  *sx = x + w - pad - *sw;
  return true;
}

/* The hero's height at LEVEL: 0 all of it, 1 without the words about the game, 2 without the save's line and rope
 * too (a short window keeps a whole shelf in view). */
static float hero_height(const struct home_model *m, float em, int level, bool beside) {
  float pad = 1.1f * em, cw = (level ? 6.6f : 8.2f) * em, ch = cw * 4 / 3;
  float metaPx = 0.8f * em, titlePx = 1.9f * em, aboutPx = 0.88f * em;
  float hh = metaPx * 1.35f + titlePx * 1.15f + 1.15f * em;
  if (*m->about && !beside && level < 1)
    hh += 0.4f * em + 2 * aboutPx * 1.3f;
  if (level < 2) {
    if (*m->where)
      hh += 0.45f * em + metaPx * 1.35f;
    if (m->progress >= 0)
      hh += 0.25f * em + 0.7f * em;
  } else if (*m->where || m->progress >= 0) // the save's line and the rope side by side
    hh += 0.45f * em + metaPx * 1.35f;
  if (m->slotsShown)
    hh += 0.8f * em + (level < 2 ? 3 : 2) * 0.78f * em * 1.3f + 0.9f * em;
  hh += 0.8f * em + 1.9f * em + 0.2f * em;
  return (hh > ch ? hh : ch) + 2 * pad;
}

static float hero(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w, struct home_model *m,
                  int level) {
  SDL_Renderer *r = uk_renderer(u);
  float pad = 1.1f * em, cw = (level ? 6.6f : 8.2f) * em;
  const struct home_game *g = &m->games[m->hero];
  float colX = x + pad + cw + 1.3f * em, colW = x + w - pad - colX, textW = colW < 36 * em ? colW : 36 * em;
  float metaPx = 0.8f * em, titlePx = 1.9f * em, aboutPx = 0.88f * em;
  float sx0, sw0;
  float h = hero_height(m, em, level, about_beside(u, l, em, x, w, m, level, &sx0, &sw0));
  uk_card(r, l, em, x, y, w, h, l->radius * em, l->card, true);
  struct home_game shown = *g;
  if (!shown.art && m->art)
    shown.art = m->art(m->hero);
  cover(u, l, em, x + pad, y + pad, cw, &shown, false, l->card);
  float cy = y + pad;
  uk_text(u, l->face, false, metaPx, colX, cy, l->muted, m->meta, textW);
  cy += metaPx * 1.35f;
  uk_text(u, l->face, true, titlePx, colX, cy, l->ink, g->title, colW);
  cy += titlePx * 1.15f;
  tags_row(u, l, em, colX, cy + 0.1f * em, textW, g);
  cy += 1.15f * em;
  float sideX = 0, sideW = 0;
  bool beside = about_beside(u, l, em, x, w, m, level, &sideX, &sideW);
  if (beside) // beside the name and tags, where the card is empty anyway
    uk_text_wrap(u, l->face, false, aboutPx, sideX, y + pad, sideW, aboutPx * 1.3f, 4, l->muted, m->about);
  if (*m->about && !beside && level < 1) {
    cy += 0.4f * em;
    uk_text_wrap(u, l->face, false, aboutPx, colX, cy, textW, aboutPx * 1.3f, 2, l->ink, m->about);
    cy += 2 * aboutPx * 1.3f;
  }
  if (level < 2) {
    if (*m->where) {
      cy += 0.45f * em;
      uk_text(u, l->face, false, metaPx, colX, cy, l->muted, m->where, textW);
      cy += metaPx * 1.35f;
    }
    if (m->progress >= 0) {
      cy += 0.25f * em;
      uk_rope(r, l, colX, cy, textW < 18 * em ? textW : 18 * em, 0.7f * em, m->progress);
      cy += 0.7f * em;
    }
  } else if (*m->where || m->progress >= 0) { // side by side: the save's line, then the rope
    cy += 0.45f * em;
    float tw = *m->where ? uk_text(u, l->face, false, metaPx, colX, cy, l->muted, m->where, textW * 0.6f) + 0.8f * em : 0;
    float rw = textW - tw < 14 * em ? textW - tw : 14 * em;
    if (m->progress >= 0 && rw > 3 * em)
      uk_rope(r, l, colX + tw, cy + (metaPx * 1.2f - 0.6f * em) / 2, rw, 0.6f * em, m->progress);
    cy += metaPx * 1.35f;
  }
  if (m->slotsShown) {
    cy += 0.8f * em;
    cy += slot_cards(u, l, em, colX, cy, textW, m, level >= 2);
  }
  cy += 0.8f * em;
  play_bar(u, l, em, colX, cy, textW, m);
  return h;
}

static void shelves(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w, float bottom,
                    struct home_model *m) {
  // Covers a ninth of the width, smaller when that keeps a whole shelf in view under the hero.
  float gap = 0.8f * em, headPx = 1.05f * em;
  float cw = w * 0.11f, fit = (bottom - y - headPx * 1.5f - 1.2f * em) * 3 / 4;
  if (cw > fit)
    cw = fit;
  if (cw < 4.5f * em)
    cw = 4.5f * em;
  float rowH = headPx * 1.5f + cw * 4 / 3 + 0.9f * em;
  // Scroll so the focused shelf is in view (eased a little each frame).
  float want = m->focus == HOME_FOCUS_SHELF ? m->shelf * rowH : 0;
  float view = bottom - y;
  if (want + rowH <= view)
    want = 0;
  else
    want = want + rowH - view;
  m->scroll += (want - m->scroll) * 0.35f;
  if (fabsf(want - m->scroll) < 0.5f)
    m->scroll = want;
  // No clip rectangle (SDL's software renderer drops textured shapes under one): only whole shelves are drawn, and
  // the next one's heading when it fits, to show there's more below.
  int perRow = (int)((w + gap) / (cw + gap));
  if (perRow < 1)
    perRow = 1;
  for (int s = 0; s < m->shelfCount; s++) {
    const struct home_shelf *sh = &m->shelves[s];
    float sy = y + s * rowH - m->scroll;
    if (sy + headPx * 1.5f > bottom || sy < y - 0.5f * em)
      continue;
    float tw = uk_text(u, l->face, true, headPx, x, sy, l->ink, sh->title, 0);
    uk_text(u, l->face, false, 0.75f * em, x + tw + 0.6f * em, sy + headPx * 0.3f, l->muted, sh->why, 0);
    // The focused cover kept in view sideways.
    int first = (int)m->shelfScroll[s];
    if (m->focus == HOME_FOCUS_SHELF && m->shelf == s) {
      if (m->index < first)
        first = m->index;
      if (m->index >= first + perRow)
        first = m->index - perRow + 1;
      m->shelfScroll[s] = (float)first;
    }
    float ry = sy + headPx * 1.5f;
    if (ry + cw * 4 / 3 + 0.3f * em > bottom)
      continue;
    for (int i = first; i < sh->count && i < first + perRow; i++) {
      float cx = x + (i - first) * (cw + gap);
      bool f = m->focus == HOME_FOCUS_SHELF && m->shelf == s && m->index == i;
      struct home_game g = m->games[sh->games[i]];
      if (!g.art && m->art)
        g.art = m->art(sh->games[i]);
      cover(u, l, em, cx, ry, cw, &g, f, l->panel ? l->panel : l->page);
      hit(m, cx, ry, cw, cw * 4 / 3, HOME_HIT_GAME, s, i);
    }
  }
}

void home_draw(struct ukit *u, const struct uk_look *l, int ow, int oh, struct home_model *m) {
  SDL_Renderer *r = uk_renderer(u);
  float em = uk_em(ow, oh);
  m->hitCount = 0;
  SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
  page(r, l, ow, oh);
  float top = top_bar(u, l, em, ow, m);
  float pad = 1.2f * em, x = pad, w = ow - 2 * pad, y = top;
  float foot = m->hint ? 1.9f * em : 0;
  if (l->panel) { // HANDHELD: the shell round an LCD panel
    float px = 0.6f * em;
    uk_card(r, l, em, px, top + px, ow - 2 * px, oh - top - foot - 2 * px, 0.4f * em, l->panel, false);
    x += 0.2f * em, w -= 0.4f * em;
  }
  y += 0.9f * em;
  if (m->hero >= 0 && m->hero < m->gameCount) {
    // As much of the hero as leaves room for a whole shelf of covers under it.
    float bottom = oh - foot - (l->panel ? 0.8f * em : 0), row = 1.05f * em * 1.5f + 4.5f * em * 4 / 3 + 1.2f * em;
    int level = 0;
    float sx0, sw0;
    while (level < 2 && y + hero_height(m, em, level, about_beside(u, l, em, x, w, m, level, &sx0, &sw0)) + 0.9f * em + row > bottom)
      level++;
    y += hero(u, l, em, x, y, w, m, level) + 0.9f * em;
  }
  else if (m->empty) {
    float h = 5 * em;
    uk_card(r, l, em, x, y, w, h, l->radius * em, l->card, true);
    uk_text_wrap(u, l->face, false, 1.0f * em, x + 1.2f * em, y + 1.2f * em, w - 2.4f * em, 1.35f * em, 3, l->ink,
                 m->empty);
    y += h + 0.9f * em;
  }
  float bottom = oh - foot - (l->panel ? 0.8f * em : 0);
  shelves(u, l, em, x + 0.2f * em, y, w - 0.4f * em, bottom, m);
  if (m->hint) {
    float px = 0.8f * em;
    uk_text_alpha(u, l->face, false, px, pad, oh - foot + (foot - px * 1.2f) / 2, l->theme == APP_THEME_HANDHELD ? 0xCFE8B0 : l->muted, 230,
                  m->hint, ow - 2 * pad);
  }
}
