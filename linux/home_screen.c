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
  if (m->view != HOME_VIEW_SHELVES)
    return m->pick >= 0 && m->pick < m->gameCount ? m->pick : -1;
  if (m->shelf < 0 || m->shelf >= m->shelfCount)
    return -1;
  const struct home_shelf *s = &m->shelves[m->shelf];
  return m->index >= 0 && m->index < s->count ? s->games[m->index] : -1;
}

bool home_move(struct home_model *m, int dx, int dy) {
  if (m->view != HOME_VIEW_SHELVES && m->focus == HOME_FOCUS_SHELF) {
    if (!m->gameCount)
      return false;
    if (m->view == HOME_VIEW_LIST && dx > 0) { // right of the list: the Play bar beside it
      if (m->hero < 0)
        return false;
      m->focus = HOME_FOCUS_BAR, m->bar = HOME_BAR_PLAY;
      return true;
    }
    int step = m->view == HOME_VIEW_GRID ? dx + dy * (m->columns > 0 ? m->columns : 1) : dy;
    int p = m->pick + step;
    if (!step || p < 0 || p >= m->gameCount) {
      if (m->view == HOME_VIEW_GRID && dy > 0 && step && m->pick / m->columns < (m->gameCount - 1) / m->columns) {
        m->pick = m->gameCount - 1; // down onto a short last row
        return true;
      }
      return false;
    }
    m->pick = p;
    return true;
  }
  if (m->view == HOME_VIEW_LIST && m->focus == HOME_FOCUS_BAR && dx < 0 && m->bar == 0) {
    m->focus = HOME_FOCUS_SHELF; // left of Play: the list again
    return true;
  }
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
    if (dy > 0 && (m->shelfCount || m->view != HOME_VIEW_SHELVES)) {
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

/* The ink for text straight on the page: a dark page with dark ink (STICKER's dark side) takes the card's colour. */
static uint32_t page_ink(const struct uk_look *l) {
  uint32_t on = l->panel ? l->panel : l->page;
  float lp = 0.299f * (on >> 16 & 255) + 0.587f * (on >> 8 & 255) + 0.114f * (on & 255);
  float li = 0.299f * (l->ink >> 16 & 255) + 0.587f * (l->ink >> 8 & 255) + 0.114f * (l->ink & 255);
  return lp < 100 && li < 100 ? l->card : l->ink;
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
    // The whole name, from the foot up: as many lines as it takes, up to four.
    float tx = ix + w * 0.07f, tw = iw - w * 0.12f, lh = px * 1.1f;
    int lines = uk_text_wrap(u, l->face, true, px, -10000, -10000, tw, lh, 4, 0xFFFFFF, g->title); // off screen: counts
    if (lines < 1)
      lines = 1;
    uk_text_wrap(u, l->face, true, px, tx, iy + ih - px * 0.4f - lines * lh, tw, lh, 4, 0xFFFFFF, g->title);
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
  { // MENU SCALE can make the bar wider than the window: then the bar alone is drawn smaller, to fit
    float need = 2.4f * em + (m->logo ? 2.35f * em : 0) + uk_text_width(u, l->face, true, 1.2f * em, "Ropeaway") + 1.7f * em;
    static const char *const ALL[] = {"Shelves", "Grid", "List", "Search", "Settings"};
    for (int i = 0; i < 5; i++)
      need += uk_text_width(u, l->face, true, 0.85f * em, ALL[i]) + 1.8f * em;
    if (need > ow)
      em = em * ow / need;
  }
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
  } else if (level < 3 && (*m->where || m->progress >= 0)) // the save's line and the rope side by side
    hh += 0.45f * em + metaPx * 1.35f;
  // Level 3: the save's line joins the top line (meta · where), the rope beside it.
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
  if (level >= 3 && (*m->where || m->progress >= 0)) { // the save's line on the top line, then the rope
    char line[260];
    snprintf(line, sizeof line, "%s%s%s", m->where, *m->meta && *m->where ? " · " : "", m->meta);
    float sX, sW, room = about_beside(u, l, em, x, w, m, level, &sX, &sW) ? sX - colX - 1.0f * em : textW;
    if (room > textW)
      room = textW;
    float mw = uk_text(u, l->face, false, metaPx, colX, cy, l->muted, line, m->progress >= 0 ? room - 7 * em : room) + 0.8f * em;
    float rw = room - mw < 12 * em ? room - mw : 12 * em;
    if (m->progress >= 0 && rw > 3 * em)
      uk_rope(r, l, colX + mw, cy + (metaPx * 1.2f - 0.6f * em) / 2, rw, 0.6f * em, m->progress);
  } else
    uk_text(u, l->face, false, metaPx, colX, cy, l->muted, m->meta, textW);
  cy += metaPx * 1.35f;
  { // a long name is drawn smaller rather than cut (down to 60%)
    float tw0 = uk_text_width(u, l->face, true, titlePx, g->title), tp = titlePx;
    if (tw0 > colW)
      tp = titlePx * colW / tw0 < titlePx * 0.6f ? titlePx * 0.6f : titlePx * colW / tw0;
    uk_text(u, l->face, true, tp, colX, cy + (titlePx - tp) * 0.6f, l->ink, g->title, colW);
  }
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
  } else if (level < 3 && (*m->where || m->progress >= 0)) { // side by side: the save's line, then the rope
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
    float tw = uk_text(u, l->face, true, headPx, x, sy, page_ink(l), sh->title, 0);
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

/* ---------- GRID and LIST ---------- */


/* COLLECTIONS as pills: down a rail (TALL) or along a row. Returns the space it took (width or height). */
static float tab_pills(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w, bool tall,
                       struct home_model *m, bool small) {
  if (m->tabCount < 2 || !m->tabs)
    return 0;
  SDL_Renderer *r = uk_renderer(u);
  float h = (small ? 1.55f : 1.9f) * em, px = (small ? 0.78f : 0.85f) * em, cx = x, cy = y;
  bool night = l->theme == APP_THEME_NIGHT;
  for (int i = 0; i < m->tabCount; i++) {
    const char *t = m->tabs[i];
    float tw = uk_text_width(u, l->face, true, px, t) + 1.6f * em, pw = tall ? w : tw;
    if (!tall && cx + pw > x + w)
      break;
    bool on = i == m->tab;
    float rad = l->theme == APP_THEME_HANDHELD ? 0.3f * em : h / 2;
    if (on) {
      uint32_t fill = night ? l->accent : l->sel;
      if (l->theme == APP_THEME_STICKER)
        uk_card(r, l, em, cx, cy, pw, h, rad, fill, false);
      else
        uk_rrect(r, cx, cy, pw, h, rad, fill, 255);
    }
    uint32_t ink = on ? (night ? l->onAccent : l->onSel) : page_ink(l);
    uk_text_alpha(u, l->face, true, px, cx + 0.8f * em, cy + (h - px * 1.15f) / 2, ink, on ? 255 : 210, t,
                  tall ? pw - 1.6f * em : 0);
    hit(m, cx, cy, pw, h, HOME_HIT_TAB, i, 0);
    if (tall)
      cy += h + 0.25f * em;
    else
      cx += pw + 0.3f * em;
  }
  return tall ? w : h;
}

static const char *kind_of(const struct home_game *g) { return g->tags[0] ? g->tags[0] : ""; }

static void grid_view(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w, float bottom,
                      struct home_model *m) {
  // COLLECTIONS down a rail on the left (a row on top when the window is narrow).
  if (m->tabCount > 1) {
    if (w > 44 * em) {
      float rw = w * 0.17f < 9 * em ? 9 * em : w * 0.17f > 13 * em ? 13 * em : w * 0.17f;
      float used = tab_pills(u, l, em, x, y, rw, true, m, false);
      x += used + 1.0f * em, w -= used + 1.0f * em;
    } else {
      float used = tab_pills(u, l, em, x, y, w, false, m, false);
      y += used + 0.7f * em;
    }
  }
  float gap = 0.9f * em, namePx = 0.85f * em;
  int cols = w > 60 * em ? 7 : w > 44 * em ? 6 : w > 30 * em ? 5 : 4;
  float cw = (w - gap * (cols - 1)) / cols;
  // Covers small enough for two whole rows.
  float under = namePx * 1.15f * 2 + 0.75f * em * 1.3f + 0.4f * em, fit = ((bottom - y) / 2 - under - gap) * 3 / 4;
  if (cw > fit && fit > 4 * em) {
    cw = fit;
    cols = (int)((w + gap) / (cw + gap));
    if (cols < 1)
      cols = 1;
    gap = cols > 1 ? (w - cols * cw) / (cols - 1) : 0;
    if (gap > 2 * em)
      gap = 2 * em;
  }
  float vgap = 0.9f * em, rowH = cw * 4 / 3 + under + vgap;
  int rows = (int)((bottom - y + vgap + 1) / rowH);
  if (rows < 1)
    rows = 1;
  m->columns = cols, m->rows = rows;
  int row = m->pick / cols;
  if (row < m->first)
    m->first = row;
  if (row >= m->first + rows)
    m->first = row - rows + 1;
  int total = (m->gameCount + cols - 1) / cols;
  if (m->first > total - rows)
    m->first = total - rows > 0 ? total - rows : 0;
  uint32_t bg = l->panel ? l->panel : l->page, ink = page_ink(l);
  for (int rr = 0; rr < rows; rr++)
    for (int c = 0; c < cols; c++) {
      int i = (m->first + rr) * cols + c;
      if (i >= m->gameCount)
        break;
      float cx = x + c * (cw + gap), cy = y + rr * rowH;
      struct home_game g = m->games[i];
      if (!g.art && m->art)
        g.art = m->art(i);
      bool f = i == m->pick && m->focus == HOME_FOCUS_SHELF;
      cover(u, l, em, cx, cy, cw, &g, f, bg);
      float ty = cy + cw * 4 / 3 + 0.35f * em;
      // The whole name, on two lines when it needs them (never cut short while it fits in two).
      int nl = uk_text_wrap(u, l->face, true, namePx, cx, ty, cw, namePx * 1.15f, 2, ink, g.title);
      char line[64];
      snprintf(line, sizeof line, "%s · %s", g.console ? g.console : "", kind_of(&g));
      uk_text_alpha(u, l->face, false, 0.75f * em, cx, ty + namePx * 1.15f * (nl > 1 ? 2 : 1) + 0.1f * em, ink, 170,
                    line, cw);
      hit(m, cx, cy, cw, cw * 4 / 3 + under, HOME_HIT_PICK, i, 0);
    }
  if (m->first + rows < total) { // more below: a short rope down the right edge says how far
    float th = bottom - y, fy = y + th * m->first / total, fh = th * rows / total;
    uk_rrect(uk_renderer(u), x + w + 0.35f * em, y, 0.3f * em, th, 0.15f * em, ink, 40);
    uk_rrect(uk_renderer(u), x + w + 0.35f * em, fy, 0.3f * em, fh, 0.15f * em, l->accent, 255);
  }
}

/* LIST's right half: the game in focus, its saves and the Play bar (HOME's hero, laid out down a panel). */
static void list_detail(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w, float h,
                        struct home_model *m) {
  SDL_Renderer *r = uk_renderer(u);
  uk_card(r, l, em, x, y, w, h, l->radius * em, l->card, true);
  if (m->hero < 0 || m->hero >= m->gameCount)
    return;
  const struct home_game *g = &m->games[m->hero];
  float pad = 1.1f * em, cw = w * 0.26f > 8 * em ? 8 * em : w * 0.26f, ix = x + pad, iy = y + pad;
  struct home_game shown = *g;
  if (!shown.art && m->art)
    shown.art = m->art(m->hero);
  cover(u, l, em, ix, iy, cw, &shown, false, l->card);
  float tx = ix + cw + 1.0f * em, tw = x + w - pad - tx, cy = iy;
  float metaPx = 0.78f * em, aboutPx = 0.85f * em, barH = 1.9f * em;
  uk_text(u, l->face, false, metaPx, tx, cy, l->muted, m->meta, tw);
  cy += metaPx * 1.35f;
  float titlePx = 1.6f * em;
  int lines = uk_text_wrap(u, l->face, true, titlePx, tx, cy, tw, titlePx * 1.1f, 3, l->ink, g->title);
  cy += lines * titlePx * 1.1f + 0.1f * em;
  tags_row(u, l, em, tx, cy, tw, g);
  cy += 1.25f * em;
  // The words about it, as many lines as leave room for the saves and the bar.
  float need = (m->slotsShown ? 1.2f * em + 3 * 0.78f * em * 1.3f + 0.9f * em + 0.6f * em : 0) + barH + 1.0f * em;
  float coverBottom = iy + cw * 4 / 3;
  if (*m->about) {
    float room = y + h - pad - need - cy;
    int max = (int)(room / (aboutPx * 1.3f));
    if (max > 5)
      max = 5;
    if (max > 0)
      cy += uk_text_wrap(u, l->face, false, aboutPx, tx, cy, tw, aboutPx * 1.3f, max, l->ink, m->about) * aboutPx * 1.3f;
  }
  if (*m->where) {
    cy += 0.3f * em;
    uk_text(u, l->face, false, metaPx, tx, cy, l->muted, m->where, tw);
    cy += metaPx * 1.35f;
  }
  if (m->progress >= 0) {
    cy += 0.2f * em;
    uk_rope(r, l, tx, cy, tw < 16 * em ? tw : 16 * em, 0.6f * em, m->progress);
    cy += 0.6f * em;
  }
  if (cy < coverBottom)
    cy = coverBottom;
  float fx = x + pad, fw = w - 2 * pad, barY = y + h - pad - barH;
  if (m->slotsShown && barY - cy > 4 * em) {
    cy += 0.7f * em;
    uk_text(u, l->face, true, 1.0f * em, fx, cy, l->ink, "Saves", 0);
    cy += 1.0f * em * 1.35f;
    slot_cards(u, l, em, fx, cy, fw, m, barY - cy < 4.6f * em);
  }
  play_bar(u, l, em, fx, barY, fw, m);
}

static void list_view(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w, float bottom,
                      struct home_model *m) {
  SDL_Renderer *r = uk_renderer(u);
  if (m->tabCount > 1)
    y += tab_pills(u, l, em, x, y, w, false, m, false) + 0.6f * em;
  bool split = w > 40 * em;
  float lw = split ? w * 0.38f : w, rowH = 2.7f * em, px = 0.9f * em;
  int rows = (int)((bottom - y) / rowH);
  if (rows < 1)
    rows = 1;
  m->columns = 1, m->rows = rows;
  if (m->pick < m->first)
    m->first = m->pick;
  if (m->pick >= m->first + rows)
    m->first = m->pick - rows + 1;
  if (m->first > m->gameCount - rows)
    m->first = m->gameCount - rows > 0 ? m->gameCount - rows : 0;
  uint32_t ink = page_ink(l);
  bool night = l->theme == APP_THEME_NIGHT;
  for (int k = 0; k < rows && m->first + k < m->gameCount; k++) {
    int i = m->first + k;
    float ry = y + k * rowH;
    bool on = i == m->pick, focused = on && m->focus == HOME_FOCUS_SHELF;
    float rad = l->theme == APP_THEME_HANDHELD ? 0.25f * em : 0.6f * em;
    uint32_t rowInk = ink;
    if (on) {
      if (focused)
        ring(r, l, em, x, ry + 0.1f * em, lw, rowH - 0.2f * em, rad, l->panel ? l->panel : l->page);
      uint32_t fill = night ? mix(l->card, l->accent, 0.3f) : l->sel;
      uk_rrect(r, x, ry + 0.1f * em, lw, rowH - 0.2f * em, rad, fill, 255);
      rowInk = night ? l->ink : l->onSel;
    }
    struct home_game g = m->games[i];
    if (!g.art && m->art)
      g.art = m->art(i);
    float aw = 1.65f * em, ah = aw * 4 / 3, ax = x + 0.5f * em, ay = ry + (rowH - ah) / 2;
    if (g.art)
      uk_image(r, g.art, ax, ay, aw, ah, 0.2f * em, l->dimArt ? 200 : 255, l->lcdArt ? 0xCFE8B0 : 0);
    else
      uk_rrect(r, ax, ay, aw, ah, 0.2f * em, g.c1 ? g.c1 : 0x2F7A55, 255);
    float tx = ax + aw + 0.6f * em, side = 4.2f * em, tw = x + lw - 0.6f * em - side - tx;
    // The whole name: a long one is drawn smaller to fit, and only past that wraps onto a second line (the tags
    // then make room for it).
    float npx = px, nw = uk_text_width(u, l->face, true, px, g.title);
    if (nw > tw)
      npx = px * tw / nw < px * 0.72f ? px * 0.72f : px * tw / nw;
    bool two = uk_text_width(u, l->face, true, npx, g.title) > tw;
    if (two) {
      uk_text_wrap(u, l->face, true, npx, tx, ry + 0.25f * em, tw, npx * 1.1f, 2, rowInk, g.title);
    } else {
      uk_text(u, l->face, true, npx, tx, ry + 0.3f * em + (px - npx) * 0.5f, rowInk, g.title, 0);
    }
    // The tags under the name, small (as many as fit).
    float cx = tx, ty = ry + 0.3f * em + px * 1.25f, tpx = 0.62f * em;
    if (two)
      cx = tx + tw; // no room for tags under two lines of name
    for (int t = 0; t < HOME_TAGS && g.tags[t]; t++) {
      uint32_t text, fill = tag_fill(l, g.tagKinds[t], &text);
      float tgw = uk_text_width(u, l->face, true, tpx, g.tags[t]) + tpx;
      if (cx + tgw > tx + tw)
        break;
      uk_rrect(r, cx, ty, tgw, tpx * 1.45f, tpx * 0.72f, fill, 255);
      uk_text(u, l->face, true, tpx, cx + tpx / 2, ty + tpx * 0.15f, text, g.tags[t], 0);
      cx += tgw + 0.2f * em;
    }
    float cwid = uk_text_width(u, l->face, true, 0.75f * em, g.console ? g.console : "");
    uk_text_alpha(u, l->face, true, 0.75f * em, x + lw - 0.7f * em - cwid, ry + (rowH - 0.75f * em * 1.15f) / 2, rowInk,
                  180, g.console ? g.console : "", 0);
    hit(m, x, ry, lw, rowH, HOME_HIT_PICK, i, 0);
  }
  if (m->first + rows < m->gameCount || m->first > 0) { // a scroll mark down the list's right edge
    float th = rows * rowH, fy = y + th * m->first / m->gameCount, fh = th * rows / m->gameCount;
    uk_rrect(r, x + lw + 0.3f * em, y, 0.25f * em, th, 0.12f * em, ink, 40);
    uk_rrect(r, x + lw + 0.3f * em, fy, 0.25f * em, fh < em ? em : fh, 0.12f * em, l->accent, 255);
  }
  if (split)
    list_detail(u, l, em, x + lw + 1.2f * em, y, w - lw - 1.2f * em, bottom - y - 0.3f * em, m);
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
  if (m->view != HOME_VIEW_SHELVES && m->gameCount) {
    float bottom = oh - foot - (l->panel ? 0.8f * em : 0);
    if (m->view == HOME_VIEW_GRID)
      grid_view(u, l, em, x + 0.2f * em, y, w - 1.2f * em, bottom, m);
    else
      list_view(u, l, em, x, y, w, bottom, m);
  } else if (m->view == HOME_VIEW_SHELVES && m->tabCount > 1 && m->tabs) {
    // COLLECTIONS ("All 28", "GBA 12", "RPG 21"...) in a row over the hero: the shelves show that one only.
    y += tab_pills(u, l, em, x, y, w, false, m, true) + 0.5f * em;
  }
  if (m->view == HOME_VIEW_SHELVES && m->hero >= 0 && m->hero < m->gameCount) {
    // As much of the hero as leaves room for a whole shelf of covers under it.
    float bottom = oh - foot - (l->panel ? 0.8f * em : 0), row = 1.05f * em * 1.5f + 4.5f * em * 4 / 3 + 1.2f * em;
    int level = 0;
    float sx0, sw0;
    while (level < 3 && y + hero_height(m, em, level, about_beside(u, l, em, x, w, m, level, &sx0, &sw0)) + 0.9f * em + row > bottom)
      level++;
    y += hero(u, l, em, x, y, w, m, level) + 0.9f * em;
  } else if ((m->view == HOME_VIEW_SHELVES || !m->gameCount) && m->empty) {
    float h = 5 * em;
    uk_card(r, l, em, x, y, w, h, l->radius * em, l->card, true);
    uk_text_wrap(u, l->face, false, 1.0f * em, x + 1.2f * em, y + 1.2f * em, w - 2.4f * em, 1.35f * em, 3, l->ink,
                 m->empty);
    y += h + 0.9f * em;
  }
  float bottom = oh - foot - (l->panel ? 0.8f * em : 0);
  if (m->view == HOME_VIEW_SHELVES)
    shelves(u, l, em, x + 0.2f * em, y, w - 0.4f * em, bottom, m);
  if (m->hint) {
    float px = 0.8f * em;
    uk_text_alpha(u, l->face, false, px, pad, oh - foot + (foot - px * 1.2f) / 2, l->theme == APP_THEME_HANDHELD ? 0xCFE8B0 : l->muted, 230,
                  m->hint, ow - 2 * pad);
  }
}

const char *home_short_name(const char *s) {
  if (!s)
    return s;
  // "Pokemon", "Pokémon" (UTF-8 é) or "POKEMON", any case, then a separator.
  const char *p = s;
  static const char *const lead[] = {"pokemon", "pok\xc3\xa9mon", "pok\xc3\x89mon"};
  size_t n = 0;
  for (int i = 0; i < 3 && !n; i++) {
    size_t k = strlen(lead[i]);
    size_t j = 0;
    while (j < k && s[j] && (s[j] >= 'A' && s[j] <= 'Z' ? s[j] + 32 : s[j]) == lead[i][j])
      j++;
    if (j == k)
      n = k;
  }
  if (!n)
    return s;
  p += n;
  if (*p != ' ' && *p != '-' && *p != '_' && *p != ':')
    return s; // "Pokemonia": a word of its own
  while (*p == ' ' || *p == '-' || *p == '_' || *p == ':')
    p++;
  return *p ? p : s;
}
