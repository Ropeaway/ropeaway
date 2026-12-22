/* GPL-3.0, see ../NOTICE. HOME (home_screen.h): the hero card and the shelves, drawn with the UI kit. */
#include "home_screen.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app_theme.h"

/* A cover's height for its width: 2:3, SteamGridDB's tall grid (600x900), so a full cover shows whole. */
#define COVER_H 1.5f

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

int home_items(const struct home_model *m, int *out, int max) {
  int n = 0, total = m->order ? m->orderCount : m->gameCount;
  if (!m->sectionCount) {
    for (int i = 0; i < total && n < max; i++)
      out[n++] = i;
    return n;
  }
  for (int s = 0; s < m->sectionCount; s++) {
    const struct home_section *sec = &m->sections[s];
    if (n < max)
      out[n++] = -1 - s;
    if (sec->collapsed)
      continue;
    for (int i = sec->first; i < sec->first + sec->count && i < total && n < max; i++)
      out[n++] = i;
  }
  return n;
}

static int place_game(const struct home_model *m, int place) {
  int total = m->order ? m->orderCount : m->gameCount;
  if (place < 0 || place >= total)
    return -1;
  return m->order ? m->order[place] : place;
}

int home_item_game(const struct home_model *m, int item) {
  static int items[HOME_ITEMS];
  int n = home_items(m, items, HOME_ITEMS);
  return item >= 0 && item < n ? place_game(m, items[item]) : -1;
}

int home_item_of_game(const struct home_model *m, int game) {
  static int items[HOME_ITEMS];
  int n = home_items(m, items, HOME_ITEMS), total = m->order ? m->orderCount : m->gameCount;
  for (int i = 0; i < n; i++)
    if (items[i] >= 0 && place_game(m, items[i]) == game)
      return i;
  for (int p = 0; p < total; p++) // in a folded group: its header
    if (place_game(m, p) == game)
      for (int s = 0; s < m->sectionCount; s++)
        if (p >= m->sections[s].first && p < m->sections[s].first + m->sections[s].count)
          for (int i = 0; i < n; i++)
            if (items[i] == -1 - s)
              return i;
  return -1;
}

int home_focused_section(const struct home_model *m) {
  static int items[HOME_ITEMS];
  if (m->view == HOME_VIEW_SHELVES || !m->sectionCount)
    return -1;
  int n = home_items(m, items, HOME_ITEMS);
  return m->pick >= 0 && m->pick < n && items[m->pick] < 0 ? -1 - items[m->pick] : -1;
}

int home_focused_game(const struct home_model *m) {
  if (m->view != HOME_VIEW_SHELVES)
    return home_item_game(m, m->pick);
  if (m->shelf < 0 || m->shelf >= m->shelfCount)
    return -1;
  const struct home_shelf *s = &m->shelves[m->shelf];
  return m->index >= 0 && m->index < s->count ? s->games[m->index] : -1;
}

/* GRID / LIST's rows for COLS covers a row: a header alone, then its games COLS at a time. ROW0[r] is a row's first
 * item, ROWN[r] how many; returns the rows. */
static int item_rows(const struct home_model *m, int cols, int *row0, int *rown, int max) {
  static int items[HOME_ITEMS];
  int n = home_items(m, items, HOME_ITEMS), rows = 0;
  if (cols < 1)
    cols = 1;
  for (int i = 0; i < n && rows < max;) {
    row0[rows] = i;
    int k = 1;
    if (items[i] >= 0)
      while (k < cols && i + k < n && items[i + k] >= 0)
        k++;
    rown[rows++] = k;
    i += k;
  }
  return rows;
}

bool home_move(struct home_model *m, int dx, int dy) {
  if (m->focus == HOME_FOCUS_CONTROLS) { // the view switch, Sort, Group and Filter
    if (dx) {
      int c = m->control + dx;
      if (c < 0 || c >= HOME_CONTROLS)
        return false;
      m->control = c;
      return true;
    }
    if (dy > 0) {
      if (m->view == HOME_VIEW_SHELVES && m->hero >= 0)
        m->focus = m->slotsShown ? HOME_FOCUS_SLOTS : HOME_FOCUS_BAR, m->slot = m->activeSlot, m->bar = HOME_BAR_PLAY;
      else if (m->view == HOME_VIEW_SHELVES && !m->shelfCount)
        return false;
      else
        m->focus = HOME_FOCUS_SHELF;
      return true;
    }
    return false;
  }
  if (m->view != HOME_VIEW_SHELVES && m->focus == HOME_FOCUS_SHELF) {
    static int row0[HOME_ITEMS], rown[HOME_ITEMS];
    int cols = m->view == HOME_VIEW_GRID && m->columns > 0 ? m->columns : 1;
    int rows = item_rows(m, cols, row0, rown, HOME_ITEMS);
    if (!rows) {
      if (dy < 0)
        m->focus = HOME_FOCUS_CONTROLS, m->control = m->view;
      return dy < 0;
    }
    int r = 0;
    while (r + 1 < rows && row0[r + 1] <= m->pick)
      r++;
    if (m->view == HOME_VIEW_LIST && dx > 0) { // right of the list: the Play bar beside it
      if (m->hero < 0)
        return false;
      m->focus = HOME_FOCUS_BAR, m->bar = HOME_BAR_PLAY;
      return true;
    }
    if (dx) {
      int p = m->pick + dx;
      if (m->view != HOME_VIEW_GRID || p < 0 || p >= row0[rows - 1] + rown[rows - 1])
        return false;
      m->pick = p;
      return true;
    }
    if (dy) {
      int nr = r + dy;
      if (nr < 0) { // up from the top: the controls
        m->focus = HOME_FOCUS_CONTROLS, m->control = m->view;
        return true;
      }
      if (nr >= rows)
        return false;
      int col = m->pick - row0[r];
      m->pick = row0[nr] + (col < rown[nr] ? col : rown[nr] - 1);
      return true;
    }
    return false;
  }
  if (m->view == HOME_VIEW_LIST && m->focus == HOME_FOCUS_BAR && dx < 0 && m->bar == 0) {
    m->focus = HOME_FOCUS_SHELF; // left of Play: the list again
    return true;
  }
  if (m->focus == HOME_FOCUS_SHELF) {
    if (!m->shelfCount)
      return false;
    if (dx) {
      const struct home_shelf *sh = &m->shelves[m->shelf];
      int n = sh->count + (sh->showAll > 0 ? 1 : 0), i = m->index + dx; // the last: Show all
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
      if (m->shelf == 0) { // up from the first shelf: the hero's Play bar (the controls when there's no hero)
        if (m->hero < 0) {
          m->focus = HOME_FOCUS_CONTROLS, m->control = m->view;
          return true;
        }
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
    if (dy < 0) {
      m->focus = HOME_FOCUS_CONTROLS, m->control = m->view;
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
  if (dy < 0) {
    m->focus = HOME_FOCUS_CONTROLS, m->control = m->view;
    return true;
  }
  return false;
}

/* ---------- pieces ---------- */

static float pill(struct ukit *u, const struct uk_look *l, float em, float x, float y, float h, const char *label,
                  bool on, bool focused, uint32_t bg, bool draw);

static float maxf1(float em) { return em * 0.06f < 1 ? 1 : em * 0.06f; }

static uint32_t mix(uint32_t a, uint32_t b, float t) {
  int r = (int)((a >> 16 & 255) * (1 - t) + (b >> 16 & 255) * t), g = (int)((a >> 8 & 255) * (1 - t) + (b >> 8 & 255) * t),
      bl = (int)((a & 255) * (1 - t) + (b & 255) * t);
  return (uint32_t)(r << 16 | g << 8 | bl);
}

/* An unlit pill's fill: the card, or on HANDHELD's panel (the card's own colour) a shade off it. */
static uint32_t off_fill(const struct uk_look *l) { return l->panel ? mix(l->panel, l->ink, 0.14f) : l->card; }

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

/* A box art cover, W wide (2:3, SteamGridDB's 600x900 grid), with its console badge; a coloured card with the name when there's no art. */
static void cover(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w, const struct home_game *g,
                  bool focused, uint32_t bg) {
  SDL_Renderer *r = uk_renderer(u);
  float h = w * COVER_H, rad = l->radius * em * 0.6f, ew = l->edgeW * em < 1 ? 1 : l->edgeW * em;
  if (focused)
    ring(r, l, em, x, y, w, h, rad, bg);
  if (l->shadowX)
    uk_rrect(r, x + l->shadowX * em, y + l->shadowY * em, w, h, rad, l->shadow, 255);
  uk_rrect(r, x, y, w, h, rad, l->edge, 255);
  float ix = x + ew, iy = y + ew, iw = w - 2 * ew, ih = h - 2 * ew, ir = rad - ew;
  uint8_t light = l->dimArt ? 200 : 255;
  int tw = 0, th = 0;
  if (g->art && !SDL_QueryTexture(g->art, NULL, NULL, &tw, &th) && tw > 0 && th > 0 &&
      fabsf((float)tw / th / (iw / ih) - 1) > 0.12f) {
    // Not a tall cover (a square GBA box, a wide banner): the whole picture, centred on the game's colour, not cut.
    uk_rrect(r, ix, iy, iw, ih, ir, l->lcdArt ? mix(g->c1 ? g->c1 : 0x2F7A55, 0x1F3A1C, 0.6f) : g->c1 ? g->c1 : 0x2F7A55,
             255);
    float pw = iw, ph = iw * th / tw;
    if (ph > ih)
      ph = ih, pw = ih * tw / th;
    uk_image(r, g->art, ix + (iw - pw) / 2, iy + (ih - ph) / 2, pw, ph, ir * 0.5f, light, l->lcdArt ? 0xCFE8B0 : 0);
  } else if (g->art) {
    uk_image(r, g->art, ix, iy, iw, ih, ir, light, l->lcdArt ? 0xCFE8B0 : 0);
  } else {
    // A fade of the game's two colours, its name at the foot.
    uint32_t c1 = g->c1 ? g->c1 : 0x2F7A55, c2 = g->c2 ? g->c2 : 0x7FE0A8;
    if (l->lcdArt)
      c1 = mix(c1, 0x1F3A1C, 0.6f), c2 = mix(c2, 0xCFE8B0, 0.6f);
    if (l->dimArt)
      c1 = mix(c1, 0, 0.25f), c2 = mix(c2, 0, 0.25f);
    uk_rrect(r, ix, iy, iw, ih, ir, c1, 255);
    uk_rrect(r, ix + iw * 0.3f, iy + iw * 0.08f, iw * 0.64f, iw * 0.64f, iw * 0.32f, c2, 150);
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
  if (g->dim) // a game not in the folder (ORIGINALS' COMPLETE look): faded under the page's colour
    uk_rrect(r, x, y, w, h, rad, l->page, 150);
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

/* The top bar's free stretch between the name and Search (the controls go there when they fit). */
static float barFree0, barFree1;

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
  barFree0 = x + 1.2f * em;
  // Search and settings on the right (the view switch is in the controls under the bar).
  float bh = 1.75f * em, by = (h - bh) / 2;
  float gx = ow - pad;
  static const char *const GLYPH[] = {"Settings", "Search"};
  for (int i = 0; i < 2; i++) {
    float w = uk_button(u, l, em, 0, 0, bh, GLYPH[i], 0, 0, false, false);
    gx -= w;
    uk_button(u, l, em, gx, by, bh, GLYPH[i], l->card, l->ink, false, true);
    hit(m, gx, by, w, bh, i ? HOME_HIT_SEARCH : HOME_HIT_SETTINGS, 0, 0);
    gx -= 0.45f * em;
  }
  barFree1 = gx - 0.6f * em;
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
  const char *label[HOME_BAR_BUTTONS] = {"Play", "Edit save", "Box art", "Back up"};
  float h = 1.9f * em, gap = 0.45f * em, cx = x;
  if (m->barHidden)
    return h;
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
  float pad = 1.1f * em, cw = (level ? 6.6f : 8.2f) * em, ch = cw * COVER_H;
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
  } else { // the line stops short of a synopsis drawn beside it
    float sX, sW, room = about_beside(u, l, em, x, w, m, level, &sX, &sW) ? sX - colX - 1.0f * em : textW;
    uk_text(u, l->face, false, metaPx, colX, cy, l->muted, m->meta, room < textW ? room : textW);
  }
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

/* SHELF LOOK > CARTRIDGES: a game as its console's cartridge standing on the shelf, its box art as the label. The
 * shapes are plain ones of our own (no maker's marks or mouldings): a tall cart for GB / GBC, a wide one for GBA, a
 * small card for DS (with a corner tab for 3DS) and a disc in its case for a PC fan game. Each stands on the foot of a
 * slot W wide and CART_H x W tall (shorter than a cover's, so more shelves fit), the covers' focus and taps kept. */
#define CART_H 1.12f
enum { CART_TALL, CART_WIDE, CART_CARD, CART_CARD_TAB, CART_DISC };
static int cart_kind(const char *console) {
  if (!console)
    return CART_TALL;
  if (!strcmp(console, "GBA"))
    return CART_WIDE;
  if (!strcmp(console, "NDS"))
    return CART_CARD;
  if (!strcmp(console, "3DS"))
    return CART_CARD_TAB;
  if (!strcmp(console, "RPG") || !strcmp(console, "PC"))
    return CART_DISC;
  return CART_TALL;
}

static float luma(uint32_t c) { return 0.299f * (c >> 16 & 255) + 0.587f * (c >> 8 & 255) + 0.114f * (c & 255); }

/* The label: the art (cropped to fill), or the game's colours with its name. */
static void cart_label(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w, float h, float rad,
                       const struct home_game *g) {
  SDL_Renderer *r = uk_renderer(u);
  if (g->art) {
    uk_image(r, g->art, x, y, w, h, rad, l->dimArt ? 200 : 255, l->lcdArt ? 0xCFE8B0 : 0);
    return;
  }
  uint32_t c1 = g->c1 ? g->c1 : 0x2F7A55, c2 = g->c2 ? g->c2 : 0x7FE0A8;
  if (l->lcdArt)
    c1 = mix(c1, 0x1F3A1C, 0.6f), c2 = mix(c2, 0xCFE8B0, 0.6f);
  if (l->dimArt)
    c1 = mix(c1, 0, 0.25f), c2 = mix(c2, 0, 0.25f);
  uk_rrect(r, x, y, w, h, rad, c1, 255);
  uk_rrect(r, x + w * 0.55f, y + h * 0.08f, w * 0.4f, w * 0.4f, w * 0.2f, c2, 150);
  float px = w * 0.16f;
  if (px > 0.9f * em)
    px = 0.9f * em;
  float lh = px * 1.1f;
  int lines = uk_text_wrap(u, l->face, true, px, -10000, -10000, w * 0.86f, lh, 3, 0xFFFFFF, g->title);
  if (lines < 1)
    lines = 1;
  uk_text_wrap(u, l->face, true, px, x + w * 0.07f, y + h - px * 0.35f - lines * lh, w * 0.86f, lh, 3, 0xFFFFFF,
               g->title);
}

static void cart(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w, const struct home_game *g,
                 bool focused, uint32_t bg) {
  SDL_Renderer *r = uk_renderer(u);
  int kind = cart_kind(g->console);
  static const float CW[] = {0.84f, 1.0f, 0.74f, 0.74f, 0.94f}, CH[] = {0.96f, 0.64f, 0.82f, 0.82f, 1.02f};
  static const uint32_t BODY[] = {0xB8B5AD, 0x5A5764, 0x34353B, 0x3C3D45, 0x24262C};
  float cw = w * CW[kind], ch = w * CH[kind];
  float cx = x + (w - cw) / 2, cy = y + w * CART_H - ch - (focused ? 0.35f * em : 0); // the focused one lifted
  uint32_t body = mix(BODY[kind], g->c1 ? g->c1 : 0x2F7A55, 0.28f); // each game's cart a shade of its own colour
  if (l->lcdArt)
    body = mix(body, 0x1F3A1C, 0.5f);
  if (l->dimArt)
    body = mix(body, 0, 0.25f);
  uint32_t dark = mix(body, 0, 0.45f), light = mix(body, 0xFFFFFF, 0.22f);
  uint32_t onBody = luma(body) > 140 ? mix(body, 0, 0.7f) : mix(body, 0xFFFFFF, 0.75f);
  float rad = cw * 0.06f, ew = maxf1(em);
  if (kind == CART_DISC) {
    // The disc peeking out of the top of its case.
    float dr = cw * 0.4f, dx = cx + cw / 2, dy = cy + dr * 0.9f;
    if (focused)
      ring(r, l, em, cx, cy, cw, ch, rad, bg);
    uk_rrect(r, dx - dr, dy - dr, 2 * dr, 2 * dr, dr, l->dimArt ? 0x8D9096 : 0xC9CCD3, 255);
    uk_rrect(r, dx - dr * 0.72f, dy - dr * 0.72f, dr * 1.44f, dr * 1.44f, dr * 0.72f, l->dimArt ? 0x9EA2AA : 0xE2E5EB, 255);
    uk_rrect(r, dx - dr * 0.16f, dy - dr * 0.16f, dr * 0.32f, dr * 0.32f, dr * 0.16f, bg, 255);
    float by = cy + dr * 0.9f, bh = ch - dr * 0.9f; // the case
    uk_rrect(r, cx, by, cw, bh, rad, dark, 255);
    uk_rrect(r, cx + ew, by + ew, cw - 2 * ew, bh - 2 * ew, rad - ew, body, 255);
    float m = cw * 0.07f;
    cart_label(u, l, em, cx + m * 1.6f, by + m, cw - m * 2.6f, bh - 2 * m, rad * 0.4f, g);
    uk_rrect(r, cx + m * 0.45f, by + m, m * 0.5f, bh - 2 * m, m * 0.25f, light, 255); // the case's hinge
    return;
  }
  if (kind == CART_CARD_TAB) // the little tab on the card's corner
    uk_rrect(r, cx + cw * 0.7f, cy - ch * 0.05f, cw * 0.2f, ch * 0.12f, ch * 0.03f, dark, 255);
  if (focused)
    ring(r, l, em, cx, cy, cw, ch, rad, bg);
  uk_rrect(r, cx + cw * 0.04f, cy + ch - ew, cw * 0.92f, ew * 2, ew, 0, 90); // its shadow on the plank
  uk_rrect(r, cx, cy, cw, ch, rad, dark, 255);
  uk_rrect(r, cx + ew, cy + ew, cw - 2 * ew, ch - 2 * ew, rad - ew, body, 255);
  uk_rrect(r, cx + ew, cy + ew, cw - 2 * ew, ch * 0.05f, rad - ew, light, 255); // light on its top edge
  if (kind == CART_TALL) {
    for (int i = 0; i < 3; i++) // grip lines along the top
      uk_rrect(r, cx + cw * 0.18f, cy + ch * (0.05f + 0.03f * i), cw * 0.64f, ew, 0, dark, 160);
    float lx = cx + cw * 0.1f, ly = cy + ch * 0.17f, lw = cw * 0.8f, lh = ch * 0.56f;
    uk_rrect(r, lx - ew, ly - ew, lw + 2 * ew, lh + 2 * ew, rad * 0.5f, dark, 255);
    cart_label(u, l, em, lx, ly, lw, lh, rad * 0.4f, g);
    float px = cw * 0.1f < 0.62f * em ? cw * 0.1f : 0.62f * em;
    if (g->art) // the name under the art (a label with no art has it already)
      uk_text_wrap(u, l->face, true, px, lx, ly + lh + px * 0.45f, lw, px * 1.05f, 2, onBody, g->title);
  } else if (kind == CART_WIDE) {
    float lx = cx + cw * 0.12f, ly = cy + ch * 0.12f, lw = cw * 0.76f, lh = ch * 0.62f;
    uk_rrect(r, lx - ew, ly - ew, lw + 2 * ew, lh + 2 * ew, rad * 0.5f, dark, 255);
    cart_label(u, l, em, lx, ly, lw, lh, rad * 0.4f, g);
    for (int i = 0; i < 3; i++) { // grips at both ends
      uk_rrect(r, cx + cw * 0.035f, cy + ch * (0.3f + 0.1f * i), cw * 0.05f, ew, 0, dark, 160);
      uk_rrect(r, cx + cw * 0.915f, cy + ch * (0.3f + 0.1f * i), cw * 0.05f, ew, 0, dark, 160);
    }
    float px = ch * 0.12f < 0.6f * em ? ch * 0.12f : 0.6f * em;
    if (g->art)
      uk_text_alpha(u, l->face, true, px, lx, ly + lh + (ch * 0.26f - px) / 2 - ew, onBody, 255, g->title, lw);
  } else { // a card: its label over most of the face, a ridge along the top
    uk_rrect(r, cx + cw * 0.12f, cy + ch * 0.06f, cw * 0.5f, ch * 0.04f, 0, dark, 180);
    cart_label(u, l, em, cx + cw * 0.09f, cy + ch * 0.15f, cw * 0.82f, ch * 0.76f, rad * 0.5f, g);
  }
}

/* The plank a row of cartridges stands on: its top, then its darker front. */
static void plank(SDL_Renderer *r, const struct uk_look *l, float em, float x, float y, float w) {
  uint32_t top = mix(l->card, 0x9A7350, l->lcdArt ? 0.25f : 0.55f);
  if (l->dimArt)
    top = mix(top, 0, 0.3f);
  uint32_t front = mix(top, 0, 0.35f);
  uk_rrect(r, x - 0.3f * em, y - 0.1f * em, w + 0.6f * em, 0.35f * em, 0.1f * em, top, 255);
  uk_rrect(r, x - 0.3f * em, y + 0.2f * em, w + 0.6f * em, 0.38f * em, 0.12f * em, front, 255);
}

static void shelves(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w, float bottom,
                    struct home_model *m) {
  // Covers a ninth of the width, smaller when that keeps a whole shelf in view under the hero.
  float gap = 0.8f * em, headPx = 1.05f * em, slotH = m->carts ? CART_H : COVER_H; // a slot's height for its width
  float cw = w * 0.11f, fit = (bottom - y - headPx * 1.5f - 1.2f * em) / slotH;
  if (cw > fit)
    cw = fit;
  if (cw < 4.0f * em) // 6 em tall at least
    cw = 4.0f * em;
  float rowH = headPx * 1.5f + cw * slotH + 0.9f * em;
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
    float bh = 1.45f * em, pw = sh->showAll > 0 ? pill(u, l, em, 0, 0, bh, "Show all", false, false, 0, false) : 0;
    if (sh->tint) { // PLAY ORDER's phase: a band of its colour, fading to the right, behind the heading and covers
      SDL_Renderer *r = uk_renderer(u);
      float bandH = rowH - 0.35f * em, bx0 = x - 0.6f * em, bw = w + 1.2f * em;
      for (int k = 0; k < 8; k++)
        uk_rrect(r, bx0 + bw * k / 8.0f, sy - 0.45f * em, bw / 8.0f + (k < 7 ? 1 : 0), bandH,
                 k == 0 || k == 7 ? 0.6f * em : 0, sh->tint, (uint8_t)(150 - k * 16));
    }
    float tw = uk_text(u, l->face, true, headPx, x, sy, page_ink(l), sh->title, 0);
    uk_text(u, l->face, false, 0.75f * em, x + tw + 0.6f * em, sy + headPx * 0.3f, sh->tint ? page_ink(l) : l->muted,
            sh->why, w - tw - 0.6f * em - pw - 0.8f * em);
    if (sh->showAll > 0) { // "Show all": the shelf's games in GRID or LIST
      float bx = x + w - pw;
      pill(u, l, em, bx, sy - 0.15f * em, bh, "Show all", false, false, l->panel ? l->panel : l->page, true);
      hit(m, bx, sy - 0.15f * em, pw, bh, HOME_HIT_SHOWALL, s, 0);
    }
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
    if (ry + cw * slotH + 0.3f * em > bottom)
      continue;
    int tiles = sh->count + (sh->showAll > 0 ? 1 : 0);
    if (m->carts)
      plank(uk_renderer(u), l, em, x, ry + cw * slotH, w);
    for (int i = first; i < tiles && i < first + perRow; i++) {
      float cx = x + (i - first) * (cw + gap);
      bool f = m->focus == HOME_FOCUS_SHELF && m->shelf == s && m->index == i;
      if (i == sh->count) { // the shelf's end: a Show all card
        SDL_Renderer *r = uk_renderer(u);
        float h = cw * slotH, rad = l->radius * em * 0.6f;
        if (f)
          ring(r, l, em, cx, ry, cw, h, rad, l->panel ? l->panel : l->page);
        uk_card(r, l, em, cx, ry, cw, h, rad, l->card, false);
        float px = 1.0f * em;
        int sl = uk_text_wrap(u, l->face, true, px, cx + 0.8f * em, ry + h / 2 - px * 1.2f, cw - 1.6f * em, px * 1.15f, 2,
                              l->ink, "Show all");
        uk_text_alpha(u, l->face, false, 0.75f * em, cx + 0.8f * em, ry + h / 2 + px * (sl > 1 ? 1.45f : 0.3f), l->ink, 170,
                      sh->why, cw - 1.6f * em);
        hit(m, cx, ry, cw, h, HOME_HIT_SHOWALL, s, 0);
        continue;
      }
      struct home_game g = m->games[sh->games[i]];
      if (!g.art && m->art)
        g.art = m->art(sh->games[i]);
      if (m->carts)
        cart(u, l, em, cx, ry, cw, &g, f, l->panel ? l->panel : l->page);
      else
        cover(u, l, em, cx, ry, cw, &g, f, l->panel ? l->panel : l->page);
      if (sh->numberFrom > 0) { // PLAY ORDER: its place, on a dark chip at the cover's top right
        char num[12];
        snprintf(num, sizeof num, "%d", sh->numberFrom + i);
        float npx = 0.95f * em, nw = uk_text_width(u, l->face, true, npx, num) + 0.9f * em, nh = npx * 1.5f;
        float nx = cx + cw - nw - 0.35f * em, ny = ry + 0.35f * em;
        uk_rrect(uk_renderer(u), nx, ny, nw, nh, nh / 2, sh->tint ? sh->tint : 0x000000, 235);
        uk_text(u, l->face, true, npx, nx + 0.45f * em, ny + (nh - npx * 1.15f) / 2, 0xFFFFFF, num, 0);
      }
      hit(m, cx, ry, cw, cw * slotH, HOME_HIT_GAME, s, i);
    }
  }
}

/* ---------- the controls, group headers and the SORT AND GROUP sheet ---------- */

static uint32_t on_fill(const struct uk_look *l) { return l->theme == APP_THEME_NIGHT ? l->accent : l->sel; }
static uint32_t on_ink(const struct uk_look *l) { return l->theme == APP_THEME_NIGHT ? l->onAccent : l->onSel; }

/* A pill: lit (ON), else a card; its focus ring when FOCUSED. Returns its width (only measured when DRAW is false). */
static float pill(struct ukit *u, const struct uk_look *l, float em, float x, float y, float h, const char *label,
                  bool on, bool focused, uint32_t bg, bool draw) {
  float px = 0.82f * em, w = uk_text_width(u, l->face, true, px, label) + 1.6f * em;
  if (!draw)
    return w;
  SDL_Renderer *r = uk_renderer(u);
  float rad = l->theme == APP_THEME_HANDHELD ? 0.3f * em : h / 2;
  if (focused)
    ring(r, l, em, x, y, w, h, rad, bg);
  uint32_t fill = on ? on_fill(l) : off_fill(l);
  if (l->theme == APP_THEME_STICKER)
    uk_card(r, l, em, x, y, w, h, rad, fill, false);
  else
    uk_rrect(r, x, y, w, h, rad, fill, 255);
  uk_text(u, l->face, true, px, x + 0.8f * em, y + (h - px * 1.15f) / 2, on ? on_ink(l) : l->ink, label, 0);
  return w;
}

/* A small triangle: pointing down (open) or right (folded). */
static void chevron(SDL_Renderer *r, float x, float y, float s, bool open, uint32_t c) {
  SDL_Color k = {(Uint8)(c >> 16), (Uint8)(c >> 8), (Uint8)c, 255};
  SDL_Vertex v[3];
  if (open) {
    v[0] = (SDL_Vertex){{x, y + s * 0.2f}, k, {0, 0}};
    v[1] = (SDL_Vertex){{x + s, y + s * 0.2f}, k, {0, 0}};
    v[2] = (SDL_Vertex){{x + s / 2, y + s * 0.8f}, k, {0, 0}};
  } else {
    v[0] = (SDL_Vertex){{x + s * 0.2f, y}, k, {0, 0}};
    v[1] = (SDL_Vertex){{x + s * 0.8f, y + s / 2}, k, {0, 0}};
    v[2] = (SDL_Vertex){{x + s * 0.2f, y + s}, k, {0, 0}};
  }
  SDL_RenderGeometry(r, NULL, v, 3, NULL, 0);
}

/* The controls under the bar: "View" and the Shelves / Grid / List switch, then Sort, Group and Filter. Returns its
 * height. */
/* The Sort, Group and Filter pills' words; COMPACT: the short ones (Sort without its order, Group alone when none). */
static void control_labels(const struct home_model *m, bool compact, const char **out) {
  out[0] = compact && m->sortShort[0] ? m->sortShort : m->sortLabel[0] ? m->sortLabel : "Sort";
  out[1] = m->groupLabel[0] ? m->groupLabel : "Group";
  if (compact && !strcmp(out[1], "Group: None"))
    out[1] = "Group";
  out[2] = m->filterLabel[0] ? m->filterLabel : "Filter";
}


/* How wide the controls are (control_row's layout). */
static float control_width(struct ukit *u, const struct uk_look *l, float em, const struct home_model *m, bool inBar,
                           bool compact) {
  static const char *const VIEWS[] = {"Shelves", "Grid", "List"};
  float px = 0.82f * em, w = (inBar ? 0 : uk_text_width(u, l->face, false, 0.78f * em, "View") + 0.5f * em) + 0.3f * em +
                                1.0f * em;
  for (int i = 0; i < 3; i++)
    w += uk_text_width(u, l->face, true, px, VIEWS[i]) + 1.6f * em;
  const char *labels[3];
  control_labels(m, compact, labels);
  for (int i = 0; i < 3; i++)
    w += uk_text_width(u, l->face, true, px, labels[i]) + 1.6f * em + 0.45f * em;
  return w;
}

static float control_row(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w,
                         struct home_model *m, float *endX, bool inBar, bool compact) {
  static const char *const VIEWS[] = {"Shelves", "Grid", "List"};
  SDL_Renderer *r = uk_renderer(u);
  float h = 1.75f * em, px = 0.82f * em, cx = x;
  uint32_t ink = inBar ? l->onBar : page_ink(l), bg = inBar ? l->bar : l->panel ? l->panel : l->page;
  bool focusRow = m->focus == HOME_FOCUS_CONTROLS;
  if (!inBar) // in the bar the switch stands on its own
    cx += uk_text_alpha(u, l->face, false, 0.78f * em, cx, y + (h - 0.78f * em * 1.15f) / 2, ink, 190, "View", 0) + 0.5f * em;
  // The switch: one card, the view open lit inside it.
  float segw[3], all = 0;
  for (int i = 0; i < 3; i++)
    all += segw[i] = uk_text_width(u, l->face, true, px, VIEWS[i]) + 1.6f * em;
  float rad = l->theme == APP_THEME_HANDHELD ? 0.3f * em : h / 2;
  if (l->theme == APP_THEME_STICKER)
    uk_card(r, l, em, cx, y, all + 0.3f * em, h, rad, l->card, false);
  else
    uk_rrect(r, cx, y, all + 0.3f * em, h, rad, inBar ? l->card : off_fill(l), 255);
  float sx = cx + 0.15f * em;
  for (int i = 0; i < 3; i++) {
    bool on = m->view == i, f = focusRow && m->control == i;
    float sh = h - 0.3f * em, sy = y + 0.15f * em, srad = l->theme == APP_THEME_HANDHELD ? 0.25f * em : sh / 2;
    if (f)
      ring(r, l, em, sx, sy, segw[i], sh, srad, on ? l->card : l->card);
    if (on || f)
      uk_rrect(r, sx, sy, segw[i], sh, srad, on ? on_fill(l) : l->card, 255);
    uk_text(u, l->face, true, px, sx + 0.8f * em, y + (h - px * 1.15f) / 2, on ? on_ink(l) : l->ink, VIEWS[i], 0);
    hit(m, sx, y, segw[i], h, HOME_HIT_VIEW, i, 0);
    sx += segw[i];
  }
  cx += all + 0.3f * em + 1.0f * em;
  const char *labels[3];
  control_labels(m, compact, labels);
  for (int i = 0; i < 3; i++) {
    float pw = pill(u, l, em, 0, 0, h, labels[i], false, false, bg, false);
    if (cx + pw > x + w)
      break;
    bool lit = i == 2 ? m->filtered : i == 1 ? strcmp(labels[1], "Group: None") && strcmp(labels[1], "Group") : false;
    pill(u, l, em, cx, y, h, labels[i], lit, focusRow && m->control == HOME_CONTROL_SORT + i, bg, true);
    hit(m, cx, y, pw, h, HOME_HIT_CONTROL, HOME_CONTROL_SORT + i, 0);
    cx += pw + 0.45f * em;
  }
  *endX = cx;
  return h;
}

/* A group's header: the fold triangle, its title and how many games. Opaque, so it can stay pinned over the rows. */
static void section_header(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w, float hh,
                           const struct home_model *m, int s, bool focused) {
  SDL_Renderer *r = uk_renderer(u);
  const struct home_section *sec = &m->sections[s];
  uint32_t bg = l->panel ? l->panel : l->page, ink = page_ink(l);
  uk_rrect(r, x - 0.3f * em, y, w + 0.6f * em, hh, 0, bg, 255);
  float rad = l->theme == APP_THEME_HANDHELD ? 0.25f * em : 0.5f * em, by = y + 0.15f * em, bh = hh - 0.3f * em;
  if (focused) {
    ring(r, l, em, x, by, w, bh, rad, bg);
    uk_rrect(r, x, by, w, bh, rad, mix(bg, l->accent, 0.18f), 255);
  }
  float px = 1.0f * em, ty = y + (hh - px * 1.15f) / 2;
  chevron(r, x + 0.4f * em, y + (hh - 0.7f * em) / 2, 0.7f * em, !sec->collapsed, ink);
  float tw = uk_text(u, l->face, true, px, x + 1.5f * em, ty, ink, sec->title, 0);
  char n[32];
  snprintf(n, sizeof n, sec->count == 1 ? "1 game" : "%d games", sec->count);
  float nw = uk_text_alpha(u, l->face, false, 0.75f * em, x + 1.5f * em + tw + 0.6f * em, ty + px * 0.22f, ink, 170, n, 0);
  float lx = x + 1.5f * em + tw + 0.6f * em + nw + 0.8f * em;
  if (lx < x + w - 0.5f * em) // a hairline to the right edge
    uk_rrect(r, lx, y + hh / 2, x + w - 0.5f * em - lx, maxf1(em), 0, ink, 45);
  hit((struct home_model *)m, x, y, w, hh, HOME_HIT_SECTION, s, 0);
}

/* The SORT AND GROUP or FILTER sheet: a card over the page, a row a choice (a title, then its chips, wrapping), Done
 * last. When it's taller than the window, its rows scroll under the title, the chip in focus kept in view. */
static void sheet(struct ukit *u, const struct uk_look *l, float em, int ow, int oh, struct home_model *m) {
  SDL_Renderer *r = uk_renderer(u);
  uk_rrect(r, 0, 0, (float)ow, (float)oh, 0, 0x000000, 120);
  hit(m, 0, 0, (float)ow, (float)oh, HOME_HIT_SCRIM, 0, 0);
  float w = ow * 0.72f > 48 * em ? 48 * em : ow * 0.72f, pad = 1.3f * em, ch = 1.75f * em, gap = 0.45f * em;
  if (w < ow - 2 * em && w < 26 * em)
    w = ow - 2 * em;
  float iw = w - 2 * pad, head = 1.4f * em * 1.3f + 0.4f * em;
  // Measure: each row's title then its chips, wrapping; where the chip in focus is.
  float body = 0, focusTop = 0, focusBottom = 0;
  for (int i = 0; i < m->sheetRowCount; i++) {
    const struct home_sheet_row *row = &m->sheet[i];
    float top = body;
    if (row->title)
      body += 0.8f * em * 1.4f;
    float cx = 0;
    for (int c = 0; c < row->count; c++) {
      float pw = pill(u, l, em, 0, 0, ch, row->chips[c], false, false, l->card, false);
      if (cx > 0 && cx + pw > iw)
        body += ch + gap, cx = 0;
      if (m->sheetRow == i && m->sheetChip == c)
        focusTop = top, focusBottom = body + ch;
      cx += pw + gap;
    }
    body += ch + gap + 0.5f * em;
  }
  body -= 0.5f * em;
  float hgt = pad + head + body + pad;
  if (hgt > oh - 2 * em)
    hgt = oh - 2 * em;
  float view = hgt - 2 * pad - head; // the rows' window
  float maxScroll = body - view > 0 ? body - view : 0;
  if (focusTop < m->sheetScroll) // the chip in focus in view, its row's title too when it fits
    m->sheetScroll = focusTop;
  if (focusBottom - m->sheetScroll > view)
    m->sheetScroll = focusBottom - view;
  m->sheetScroll = m->sheetScroll < 0 ? 0 : m->sheetScroll > maxScroll ? maxScroll : m->sheetScroll;
  float x = (ow - w) / 2, y = (oh - hgt) / 2;
  uk_card(r, l, em, x, y, w, hgt, l->radius * em, l->card, true);
  hit(m, x, y, w, hgt, HOME_HIT_SHEET, 0, 0);
  uk_text(u, l->face, true, 1.4f * em, x + pad, y + pad, l->ink, m->sheetTitle ? m->sheetTitle : "Sort and group", 0);
  float top = y + pad + head, bottom = top + view;
  SDL_Rect clip = {(int)x, (int)top, (int)w, (int)(view + 1)};
  SDL_RenderSetClipRect(r, &clip);
  float cy = top - m->sheetScroll;
  for (int i = 0; i < m->sheetRowCount; i++) {
    const struct home_sheet_row *row = &m->sheet[i];
    if (row->title) {
      uk_text(u, l->face, true, 0.8f * em, x + pad, cy, l->muted, row->title, 0);
      cy += 0.8f * em * 1.4f;
    }
    float cx = x + pad;
    for (int c = 0; c < row->count; c++) {
      float pw = pill(u, l, em, 0, 0, ch, row->chips[c], false, false, l->card, false);
      if (cx > x + pad && cx + pw > x + pad + iw)
        cx = x + pad, cy += ch + gap;
      if (cy + ch > top && cy < bottom) {
        bool f = m->sheetRow == i && m->sheetChip == c;
        // Off chips on the card: the page's colour, so they show against it.
        float rad = l->theme == APP_THEME_HANDHELD ? 0.3f * em : ch / 2;
        if (f)
          ring(r, l, em, cx, cy, pw, ch, rad, l->card);
        if (row->on[c])
          pill(u, l, em, cx, cy, ch, row->chips[c], true, false, l->card, true);
        else {
          uk_rrect(r, cx, cy, pw, ch, rad, mix(l->card, l->ink, 0.08f), 255);
          uk_text(u, l->face, true, 0.82f * em, cx + 0.8f * em, cy + (ch - 0.82f * em * 1.15f) / 2, l->ink, row->chips[c], 0);
        }
        float hy = cy < top ? top : cy, hb = cy + ch > bottom ? bottom : cy + ch;
        hit(m, cx, hy, pw, hb - hy, HOME_HIT_CHIP, i, c);
      }
      cx += pw + gap;
    }
    cy += ch + gap + 0.5f * em;
  }
  SDL_RenderSetClipRect(r, NULL);
  if (maxScroll > 0) { // a thin bar: where the rows are
    float bh = view * view / body, by = top + (view - bh) * (m->sheetScroll / maxScroll);
    uk_rrect(r, x + w - 0.55f * em, by, 0.25f * em, bh, 0.125f * em, l->ink, 70);
  }
}

/* ---------- GRID and LIST ---------- */


/* COLLECTIONS as pills: down a rail (TALL) or along a row. Returns the space it took (width or height). */
/* The collections drawn already this frame, in the controls' row (when they fit there). */
static bool tabsInline;

static float tabs_width(struct ukit *u, const struct uk_look *l, float em, const struct home_model *m) {
  float w = 0;
  for (int i = 0; i < m->tabCount && m->tabs; i++)
    w += uk_text_width(u, l->face, true, 0.78f * em, m->tabs[i]) + 1.6f * em + 0.3f * em;
  return w;
}

static float tab_pills(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w, bool tall,
                       struct home_model *m, bool small) {
  if (m->tabCount < 2 || !m->tabs || tabsInline)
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

/* Which group an item is in (-1: none). */
static int section_of(const struct home_model *m, int code) {
  if (code < 0)
    return -1 - code;
  for (int s = 0; s < m->sectionCount; s++)
    if (code >= m->sections[s].first && code < m->sections[s].first + m->sections[s].count)
      return s;
  return -1;
}

/* GRID and LIST's rows from FIRST down to BOTTOM: ROWH a row of games, HH a group's header. Under groups the
 * header of the group at the top stays pinned there (drawn by the caller): the rows start under it. Keeps the
 * focused row in view; returns the first row drawn and how many through *SHOWN. */
static int rows_in_view(struct home_model *m, const int *row0, const int *items, int rows, float top,
                        float bottom, float rowH, float hh, int *shown) {
  int fr = 0;
  while (fr + 1 < rows && row0[fr + 1] <= m->pick)
    fr++;
  if (m->first > rows - 1)
    m->first = rows - 1;
  if (m->first < 0)
    m->first = 0;
  if (fr < m->first)
    m->first = fr;
  float room = bottom - top - (m->sectionCount ? hh : 0);
  for (;;) { // the focused row must fit under the pinned header
    int start = m->first + (m->sectionCount && items[row0[m->first]] < 0 ? 1 : 0);
    float used = 0;
    for (int r = start; r <= fr; r++)
      used += items[row0[r]] < 0 ? hh : rowH;
    if (used <= room || m->first >= fr)
      break;
    m->first++;
  }
  // As far down as fits; pulled back up when the end leaves room.
  for (;;) {
    int start = m->first + (m->sectionCount && items[row0[m->first]] < 0 ? 1 : 0);
    float used = 0;
    for (int r = start; r < rows; r++)
      used += items[row0[r]] < 0 ? hh : rowH;
    if (m->first == 0 || used + (items[row0[m->first - 1]] < 0 ? hh : rowH) > room)
      break;
    m->first--;
  }
  int start = m->first + (m->sectionCount && items[row0[m->first]] < 0 ? 1 : 0), n = 0;
  float used = 0;
  for (int r = start; r < rows; r++) {
    float rh = items[row0[r]] < 0 ? hh : rowH;
    if (used + rh > room + 0.5f)
      break;
    used += rh, n++;
  }
  *shown = n;
  return start;
}

static void grid_view(struct ukit *u, const struct uk_look *l, float em, float x, float y, float w, float bottom,
                      struct home_model *m) {
  // COLLECTIONS down a rail on the left (a row on top when the window is narrow).
  if (m->tabCount > 1 && !tabsInline) {
    if (w > 44 * em) {
      float rw = w * 0.17f < 9 * em ? 9 * em : w * 0.17f > 13 * em ? 13 * em : w * 0.17f;
      float used = tab_pills(u, l, em, x, y, rw, true, m, false);
      x += used + 1.0f * em, w -= used + 1.0f * em;
    } else {
      float used = tab_pills(u, l, em, x, y, w, false, m, false);
      y += used + 0.7f * em;
    }
  }
  float gap = 0.9f * em, namePx = 0.85f * em, hh = 2.2f * em;
  int cols = w > 60 * em ? 7 : w > 44 * em ? 6 : w > 30 * em ? 5 : 4;
  float cw = (w - gap * (cols - 1)) / cols;
  // Covers small enough for two whole rows (grouped: with the next group's header between them, besides the pinned one).
  float under = namePx * 1.15f * 2 + 0.75f * em * 1.3f + 0.4f * em,
        fit = ((bottom - y - (m->sectionCount ? 2 * hh : 0)) / 2 - under - gap) / COVER_H;
  if (cw > fit && fit > 4 * em) {
    cw = fit;
    cols = (int)((w + gap) / (cw + gap));
    if (cols < 1)
      cols = 1;
    gap = cols > 1 ? (w - cols * cw) / (cols - 1) : 0;
    if (gap > 2 * em)
      gap = 2 * em;
  }
  float vgap = 0.9f * em, rowH = cw * COVER_H + under + vgap;
  m->columns = cols;
  static int items[HOME_ITEMS], row0[HOME_ITEMS], rown[HOME_ITEMS];
  home_items(m, items, HOME_ITEMS);
  int rows = item_rows(m, cols, row0, rown, HOME_ITEMS);
  if (!rows)
    return;
  int shown, start = rows_in_view(m, row0, items, rows, y, bottom, rowH, hh, &shown);
  m->rows = shown;
  uint32_t bg = l->panel ? l->panel : l->page, ink = page_ink(l);
  float cy = y + (m->sectionCount ? hh : 0);
  for (int rr = start; rr < start + shown; rr++) {
    if (items[row0[rr]] < 0) {
      int s = -1 - items[row0[rr]];
      section_header(u, l, em, x, cy, w, hh, m, s, m->focus == HOME_FOCUS_SHELF && m->pick == row0[rr]);
      cy += hh;
      continue;
    }
    for (int c = 0; c < rown[rr]; c++) {
      int it = row0[rr] + c, gi = place_game(m, items[it]);
      if (gi < 0)
        continue;
      float cx = x + c * (cw + gap);
      struct home_game g = m->games[gi];
      if (!g.art && m->art)
        g.art = m->art(gi);
      bool f = it == m->pick && m->focus == HOME_FOCUS_SHELF;
      cover(u, l, em, cx, cy, cw, &g, f, bg);
      float ty = cy + cw * COVER_H + 0.35f * em;
      // The whole name, on two lines when it needs them (never cut short while it fits in two).
      int nl = uk_text_wrap(u, l->face, true, namePx, cx, ty, cw, namePx * 1.15f, 2, ink, g.title);
      char line[64];
      snprintf(line, sizeof line, "%s · %s", g.console ? g.console : "", kind_of(&g));
      uk_text_alpha(u, l->face, false, 0.75f * em, cx, ty + namePx * 1.15f * (nl > 1 ? 2 : 1) + 0.1f * em, ink, 170,
                    line, cw);
      hit(m, cx, cy, cw, cw * COVER_H + under, HOME_HIT_PICK, it, 0);
    }
    cy += rowH;
  }
  if (m->sectionCount) { // the group at the top, pinned
    int s = section_of(m, items[row0[m->first]]);
    if (s >= 0) {
      int hi = -1;
      for (int i = 0; i < HOME_ITEMS && hi < 0 && i <= row0[rows - 1]; i++)
        if (items[i] == -1 - s)
          hi = i;
      section_header(u, l, em, x, y, w, hh, m, s, m->focus == HOME_FOCUS_SHELF && m->pick == hi);
    }
  }
  if (start > 0 || start + shown < rows) { // more: a short rope down the right edge says how far
    float th = bottom - y, fy = y + th * start / rows, fh = th * shown / rows;
    uk_rrect(uk_renderer(u), x + w + 0.35f * em, y, 0.3f * em, th, 0.15f * em, ink, 40);
    uk_rrect(uk_renderer(u), x + w + 0.35f * em, fy, 0.3f * em, fh < em ? em : fh, 0.15f * em, l->accent, 255);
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
  float coverBottom = iy + cw * COVER_H;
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
  if (m->tabCount > 1 && !tabsInline)
    y += tab_pills(u, l, em, x, y, w, false, m, false) + 0.6f * em;
  bool split = w > 40 * em;
  float lw = split ? w * 0.38f : w, rowH = 2.7f * em, px = 0.9f * em, hh = 2.2f * em;
  static int items[HOME_ITEMS], row0[HOME_ITEMS], rown[HOME_ITEMS];
  home_items(m, items, HOME_ITEMS);
  m->columns = 1;
  int rows = item_rows(m, 1, row0, rown, HOME_ITEMS);
  int shown = 0, start = rows ? rows_in_view(m, row0, items, rows, y, bottom, rowH, hh, &shown) : 0;
  m->rows = shown;
  uint32_t ink = page_ink(l);
  bool night = l->theme == APP_THEME_NIGHT;
  float ry = y + (m->sectionCount ? hh : 0);
  for (int k = start; k < start + shown; k++) {
    int i = row0[k];
    if (items[i] < 0) {
      section_header(u, l, em, x, ry, lw, hh, m, -1 - items[i], m->focus == HOME_FOCUS_SHELF && m->pick == i);
      ry += hh;
      continue;
    }
    int gi = place_game(m, items[i]);
    if (gi < 0)
      continue;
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
    struct home_game g = m->games[gi];
    if (!g.art && m->art)
      g.art = m->art(gi);
    float aw = 1.65f * em, ah = aw * COVER_H, ax = x + 0.5f * em, ay = ry + (rowH - ah) / 2;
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
    ry += rowH;
  }
  if (m->sectionCount && rows) { // the group at the top, pinned
    int s = section_of(m, items[row0[m->first]]);
    if (s >= 0) {
      int hi = -1;
      for (int i = 0; i <= row0[rows - 1] && hi < 0; i++)
        if (items[i] == -1 - s)
          hi = i;
      section_header(u, l, em, x, y, lw, hh, m, s, m->focus == HOME_FOCUS_SHELF && m->pick == hi);
    }
  }
  if (rows && (start > 0 || start + shown < rows)) { // a scroll mark down the list's right edge
    float th = bottom - y, fy = y + th * start / rows, fh = th * shown / rows;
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
  y += 0.7f * em;
  float endX, ch;
  tabsInline = false;
  bool compact = barFree0 + control_width(u, l, em, m, true, false) > barFree1;
  float cw = control_width(u, l, em, m, true, compact);
  if (barFree0 + cw <= barFree1) { // in the bar, beside the name (short words when the long ones don't fit)
    control_row(u, l, em, barFree0, (top - 1.75f * em) / 2, cw, m, &endX, true, compact);
    y += 0.2f * em;
  } else {
    ch = control_row(u, l, em, x + 0.2f * em, y, w - 0.4f * em, m, &endX, false, false);
    // The collections on the same row when they fit (not beside GRID's rail).
    bool rail = m->view == HOME_VIEW_GRID && w - 1.2f * em > 44 * em;
    if (m->tabCount > 1 && m->tabs && !rail && endX + 1.0f * em + tabs_width(u, l, em, m) <= x + w) {
      tab_pills(u, l, em, endX + 1.0f * em, y + (ch - 1.55f * em) / 2, x + w - endX - 1.0f * em, false, m, true);
      tabsInline = true;
    }
    y += ch + 0.8f * em;
  }
  if (m->view != HOME_VIEW_SHELVES && m->gameCount) {
    float bottom = oh - foot - (l->panel ? 0.8f * em : 0);
    if (m->view == HOME_VIEW_GRID)
      grid_view(u, l, em, x + 0.2f * em, y, w - 1.2f * em, bottom, m);
    else
      list_view(u, l, em, x, y, w, bottom, m);
  } else if (m->view == HOME_VIEW_SHELVES && m->tabCount > 1 && m->tabs && !tabsInline) {
    // COLLECTIONS ("All 28", "GBA 12", "RPG 21"...) in a row over the hero: the shelves show that one only.
    y += tab_pills(u, l, em, x, y, w, false, m, true) + 0.5f * em;
  }
  if (m->view == HOME_VIEW_SHELVES && m->hero >= 0 && m->hero < m->gameCount) {
    // As much of the hero as leaves room for a whole shelf of covers under it.
    float bottom = oh - foot - (l->panel ? 0.8f * em : 0), row = 1.05f * em * 1.5f + 4.5f * em * (m->carts ? CART_H : COVER_H) + 1.2f * em;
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
  if (m->sheetOpen)
    sheet(u, l, em, ow, oh, m);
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
