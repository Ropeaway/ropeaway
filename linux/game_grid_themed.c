/* GPL-3.0, see ../NOTICE. APP THEME's own layouts of the game list (app_theme.h): the same games, focus, bar, tabs,
 * touch and art hand-off as the grid (game_grid.c), drawn three other ways.
 *  - SHELF (SHOWCASE, CAROUSEL): one row of covers that slides sideways. SHOWCASE puts the picked game's name large
 *    above the row over a glow in its system's colour, with the bar's buttons across the top; CAROUSEL puts square
 *    tiles in the middle, the name under them and the bar's buttons along the foot as icon keys.
 *  - LIST (RETRO): the games by name in a window, an arrow at the picked one, its art and details in a window beside.
 * scrollY is the row's sideways scroll in SHELF and the list's in LIST (canvas pixels either way). */
#include "app_theme.h"
#include "boxart.h"
#include "game_grid.h"
#include "game_grid_parts.h"
#include "pd_style.h"

#include <stdio.h>
#include <string.h>

#define ROW_X 16   // the row's first tile, from the left
#define ROW_GAP 10 // between tiles
#define LIST_ROW 18
#define HINT_H 16

/* The theme's colours. A theme without windows of its own (every one but RETRO's style) drawn in LIST (LIBRARY VIEW)
 * gets them from its tiles: the window its tile's fill, the rims its tile's edge. */
static const struct app_palette *pal(const struct game_grid *g) {
  const struct app_palette *p = &g->theme->pal[pd_dark ? 1 : 0];
  if (p->window || p->windowLow || p->rim)
    return p;
  static struct app_palette filled;
  filled = *p;
  filled.window = filled.windowLow = p->tile;
  filled.rim = filled.rimInner = p->tileEdge;
  return &filled;
}

/* a towards b by k (0-255). */
static uint32_t mix(uint32_t a, uint32_t b, int k) {
  uint32_t out = 0;
  for (int sh = 0; sh <= 16; sh += 8) {
    int x = (int)(a >> sh & 0xFF), y = (int)(b >> sh & 0xFF);
    out |= (uint32_t)((x * (255 - k) + y * k) / 255) << sh;
  }
  return out;
}

/* A fade from top to bottom, a row at a time. */
static void fade(struct pd_canvas *c, int x, int y, int w, int h, uint32_t top, uint32_t bottom) {
  for (int r = 0; r < h; r++)
    pd_fill(c, x, y + r, w, 1, h > 1 ? mix(top, bottom, r * 255 / (h - 1)) : top);
}

/* Where everything goes, from the canvas's size alone (tile_at and move need it between draws). */
struct geo {
  int w, h;
  int barY, barH;
  int tabsY; // -1: no tabs
  int contentTop, bottom;
  // SHELF
  int rowY, tileW, tileH, heroBottom, nameY;
  // LIST
  int listX, listY, listW, listH, rows, previewX, previewW;
};

static bool has_tabs(const struct game_grid *g) {
  return g->tabs && g->tabCount > 1;
}

static void geo_of(const struct game_grid *g, int w, int h, struct geo *o) {
  memset(o, 0, sizeof *o);
  o->w = w;
  o->h = h;
  int hint = g->hint ? HINT_H : 0;
  const struct app_theme *t = g->theme;
  if (game_grid_layout(g) == APP_LAYOUT_LIST) {
    o->barY = 8;
    o->barH = 18;
    o->tabsY = has_tabs(g) ? 34 : -1;
    o->contentTop = has_tabs(g) ? 52 : 34;
    o->bottom = h - hint - 4;
    o->listX = 6;
    o->listY = o->contentTop;
    o->listW = w * 56 / 100 - 6;
    o->listH = o->bottom - o->contentTop;
    o->rows = (o->listH - 12) / LIST_ROW;
    if (o->rows < 1)
      o->rows = 1;
    o->previewX = o->listX + o->listW + 6;
    o->previewW = w - 6 - o->previewX;
    return;
  }
  o->bottom = h - hint;
  if (t->barBelow) { // CAROUSEL: the title and clock along the top, the keys along the foot
    o->barH = 24;
    o->barY = o->bottom - 8 - o->barH;
    o->tabsY = has_tabs(g) ? 26 : -1;
    o->contentTop = has_tabs(g) ? 46 : 28;
    // The row 8 under the tabs (its ring's room), the name and tags 10 under the row (40 tall), 14 over the keys.
    int avail = o->barY - 14 - 40 - 10 - (o->contentTop + 8);
    o->tileH = avail > 240 ? 240 : avail < 40 ? 40 : avail;
    o->tileW = g->artStyle == BOXART_STYLE_TALL ? o->tileH * 2 / 3 : o->tileH; // ART STYLE's shape, as SHOWCASE
    o->rowY = o->contentTop + 8 + (avail - o->tileH) / 2;
    o->nameY = o->rowY + o->tileH + 10;
    return;
  }
  // SHOWCASE: the bar across the top, the big name, the row near the foot
  o->barY = 4;
  o->barH = 18;
  o->tabsY = has_tabs(g) ? 28 : -1;
  o->contentTop = has_tabs(g) ? 48 : 30;
  int avail = o->bottom - o->contentTop;
  o->tileH = avail * 46 / 100;
  if (o->tileH > 260)
    o->tileH = 260;
  if (o->tileH < 40)
    o->tileH = 40;
  o->tileW = g->artStyle == BOXART_STYLE_TALL ? o->tileH * 2 / 3 : o->tileH;
  o->rowY = o->bottom - 12 - o->tileH;
  o->heroBottom = o->rowY - 12;
}

static int shelf_left(const struct geo *o, int i) {
  return ROW_X + i * (o->tileW + ROW_GAP);
}

static int max_scroll(const struct game_grid *g, const struct geo *o) {
  if (game_grid_layout(g) == APP_LAYOUT_LIST) {
    int over = g->count - o->rows;
    return over > 0 ? over * LIST_ROW : 0;
  }
  int content = g->count ? shelf_left(o, g->count - 1) + o->tileW + ROW_X : 0;
  return content > o->w ? content - o->w : 0;
}

static void clamp_scroll(struct game_grid *g, const struct geo *o) {
  int m = max_scroll(g, o);
  if (g->scrollY > m)
    g->scrollY = m;
  if (g->scrollY < 0)
    g->scrollY = 0;
}

/* Keep the picked game in view: in the row half a tile of the next one showing past it, in the list its whole row. */
static void follow(struct game_grid *g, const struct geo *o) {
  if (!g->count)
    return;
  if (game_grid_layout(g) == APP_LAYOUT_LIST) {
    int top = g->selected * LIST_ROW;
    if (top < g->scrollY)
      g->scrollY = top;
    if (top + LIST_ROW > g->scrollY + o->rows * LIST_ROW)
      g->scrollY = top + LIST_ROW - o->rows * LIST_ROW;
    return;
  }
  int peek = (o->tileW + ROW_GAP) / 2;
  int left = shelf_left(o, g->selected) - ROW_X, right = shelf_left(o, g->selected) + o->tileW + ROW_X;
  if (left - peek < g->scrollY)
    g->scrollY = left - peek;
  if (right + peek > g->scrollY + o->w)
    g->scrollY = right + peek - o->w;
}

static const char *short_name(const struct game_grid_item *it) {
  // Every game here is a Pokémon game: the rest of the name says which.
  const char *name = it->name ? it->name : "";
  if (!strncmp(name, "Pok\xC3\xA9mon ", 9) && name[9])
    name += 9;
  return name;
}

static int tag(struct pd_canvas *c, int x, int y, const char *text, uint32_t color, bool square) {
  int w = pd_text_width(text) + 6;
  if (square)
    pd_fill(c, x, y, w, 12, color);
  else
    pd_round_rect(c, x, y, w, 12, 3, color);
  pd_text(c, x + 3, y - 3, text, 0xFFFFFF, PD_NO_SHADOW);
  return w;
}

static const char *kind_of(const struct game_grid_item *it, uint32_t *color) {
  bool pc = it->system == BOXART_PC;
  *color = pc ? 0x7A55B8 : it->hack ? 0xD9822B : 0x2E9E6A;
  return pc ? "FAN GAME" : it->hack ? "ROMHACK" : "ORIGINAL";
}

static const char *const SUPPORT[] = {NULL, "FULL", "PARTLY", "PLAY ONLY"};
static const uint32_t SUPPORT_COLORS[] = {0, 0x1F8F9E, 0xB7791F, 0x5B6270};

/* The game's tags in a row from x (the system, the kind, the support), then its version in `muted`; the row's width.
 * With c NULL only measures. */
static int tags_row(struct pd_canvas *c, int x, int y, const struct game_grid_item *it, uint32_t muted, bool square) {
  struct pd_canvas none;
  uint32_t px;
  if (!c) { // measure: draw nowhere
    pd_canvas_init(&none, 1, 1, &px);
    pd_clip(&none, 0, 0, 0, 0);
    c = &none;
  }
  int x0 = x;
  if (it->tag) {
    x += tag(c, x, y, it->tag, it->tagColor, square) + 4;
  } else {
    uint32_t kc;
    const char *kind = kind_of(it, &kc);
    x += tag(c, x, y, game_grid_system_name(it->system), game_grid_system_color(it->system), square) + 4;
    x += tag(c, x, y, kind, kc, square) + 4;
    if (it->support > 0 && it->support <= 3)
      x += tag(c, x, y, SUPPORT[it->support], SUPPORT_COLORS[it->support], square) + 4;
  }
  if (it->version && *it->version)
    x += pd_text(c, x + 2, y - 3, it->version, muted, PD_NO_SHADOW) + 6;
  return x - x0 - 4;
}

/* The art's well until a picture covers it: the system's colour, the name in the middle (the grid's title card). */
static void title_card(struct pd_canvas *c, int x, int y, int w, int h, int r, const struct game_grid_item *it) {
  uint32_t sc = game_grid_system_color(it->system);
  uint32_t well = pd_dark ? ((sc >> 2) & 0x3F3F3F) + 0x0A0A0A : (sc & 0xFEFEFE) / 2 + 0x7F7F7F;
  uint32_t band = pd_dark ? ((sc >> 1) & 0x7F7F7F) : (sc & 0xFEFEFE) / 2 + 0x5F5F5F;
  if (r)
    pd_round_rect(c, x, y, w, h, r, well);
  else
    pd_fill(c, x, y, w, h, well);
  pd_fill(c, x, y + h * 3 / 10, w, h * 4 / 10, band);
  pd_fill(c, x, y + h * 3 / 10, w, 1, sc);
  pd_fill(c, x, y + h * 7 / 10 - 1, w, 1, sc);
  const char *name = short_name(it);
  int cs[3], ce[3];
  int n = game_grid_wrap(name, w - 10, 3, cs, ce);
  int top = y + h / 2 - n * 12 / 2 - 3;
  for (int l = 0; l < n; l++) {
    char line[256];
    snprintf(line, sizeof line, "%.*s", ce[l] - cs[l], name + cs[l]);
    int lw = pd_text_width(line);
    if (lw > w - 6)
      pd_text_fit(c, x + 3, top + l * 12, w - 6, line, 0xFFFFFF, 0x202020);
    else
      pd_text(c, x + (w - lw) / 2, top + l * 12, line, 0xFFFFFF, 0x202020);
  }
  const char *foot = it->system == BOXART_PC ? "PC FAN GAME" : game_grid_system_name(it->system);
  if (h >= 48)
    pd_text(c, x + (w - pd_text_width(foot)) / 2, y + h - 16, foot, pd_dark ? 0x9AA3B2 : 0xFFFFFF, PD_NO_SHADOW);
}

static void add_art(struct game_grid *g, int index, int x, int y, int w, int h, int clipX, int clipY, int clipW,
                    int clipH) {
  if (g->artCount >= GAME_GRID_ART_MAX)
    return;
  struct game_grid_art *a = &g->art[g->artCount++];
  a->x = x, a->y = y, a->w = w, a->h = h, a->index = index;
  a->clipX = clipX, a->clipY = clipY, a->clipW = clipW, a->clipH = clipH;
}

/* The icon keys' pictures, 12 x 12: '#' is the ink. */
static const char *const GLYPHS[][12] = {
    [GAME_GRID_GLYPH_SEARCH] = {"...####.....", "..#....#....", ".#......#...", ".#......#...", ".#......#...",
                                ".#......#...", "..#....#....", "...####.#...", "........##..", ".........##.",
                                "..........##", "............"},
    [GAME_GRID_GLYPH_SORT] = {"............", "#######..#..", "#######..#..", ".........#..", "#####....#..",
                              "#####....#..", ".........#..", "###......#..", "###......#..", "........###.",
                              ".........#..", "............"},
    [GAME_GRID_GLYPH_SYNC] = {".....##.....", ".....##.....", ".....##.....", ".....##.....", "..########..",
                              "...######...", "....####....", ".....##.....", "............", "#..........#",
                              "#..........#", "############"},
    [GAME_GRID_GLYPH_FOLDER] = {"............", ".####.......", "#....#......", "#.....######", "#..........#",
                                "############", "#..........#", "#..........#", "#..........#", "#..........#",
                                "############", "............"},
    [GAME_GRID_GLYPH_GEAR] = {".....##.....", "..#.####.#..", ".##########.", "..###..###..", ".###....###.",
                              "####....####", "####....####", ".###....###.", "..###..###..", ".##########.",
                              "..#.####.#..", ".....##....."},
};

static void glyph(struct pd_canvas *c, int x, int y, int which, uint32_t ink) {
  if (which <= GAME_GRID_GLYPH_NONE || which >= GAME_GRID_GLYPH_THEME)
    return;
  for (int r = 0; r < 12; r++)
    for (int col = 0; col < 12; col++)
      if (GLYPHS[which][r][col] == '#')
        pd_fill(c, x + col, y + r, 1, 1, ink);
}

static bool is_icon(const char *s) {
  return s && s[0] == '\x01';
}

/* What a bar button says out loud (a key's label): the theme switch by name. */
static const char *bar_label(const char *s) {
  if (is_icon(s))
    return !strcmp(s + 1, "MOON") ? "LIGHT MODE" : "DARK MODE";
  return s;
}

/* The clock, and the battery before it, right-aligned at `right`; the left edge. */
static int status(struct pd_canvas *c, const struct game_grid *g, int right, int y, uint32_t ink, uint32_t muted) {
  if (!g->theme->clock)
    return right;
  if (g->clock && *g->clock) {
    int w = pd_text_width(g->clock);
    pd_text(c, right - w, y, g->clock, ink, PD_NO_SHADOW);
    right -= w + 8;
  }
  if (g->battery >= 0) {
    char pct[8];
    snprintf(pct, sizeof pct, "%d%%", g->battery > 100 ? 100 : g->battery);
    int w = pd_text_width(pct);
    pd_text(c, right - w, y, pct, muted, PD_NO_SHADOW);
    right -= w + 3;
    // a little cell: its body, its tip, its charge
    int bx = right - 15, by = y + 5;
    pd_fill(c, bx, by, 13, 7, muted);
    pd_fill(c, bx + 1, by + 1, 11, 5, pal(g)->page);
    pd_fill(c, bx + 13, by + 2, 2, 3, muted);
    int fillW = 11 * (g->battery > 100 ? 100 : g->battery) / 100;
    pd_fill(c, bx + 1, by + 1, fillW, 5, g->battery <= 15 ? 0xE5484D : ink);
    right = bx - 8;
  }
  if (g->leaf) { // POWER PROFILE: BATTERY
    right -= 8;
    pd_leaf(c, right, y + 4, muted, pal(g)->page);
    right -= 8;
  }
  return right;
}

/* The logo and the name at (x, y) in the room left of `right` (the name left out when it doesn't fit). */
static void title(struct pd_canvas *c, const struct game_grid *g, int x, int y, int right, uint32_t ink,
                  uint32_t shadow) {
  int tx = x + game_grid_logo(c, x, y) + 6;
  const char *name = g->title ? g->title : "";
  pd_clip(c, 0, 0, 0, 0);
  int w = pd_heading(c, 0, 0, name, ink, shadow);
  pd_unclip(c);
  if (tx + w <= right)
    pd_heading(c, tx, y - 1, name, ink, shadow);
}

/* A button drawn as its icon: the theme switch always, the rest when their words don't fit (`small`) and they have one. */
static bool as_icon(const struct game_grid *g, int i, bool small) {
  return is_icon(g->bar[i]) || (small && g->barGlyphs && g->barGlyphs[i] > GAME_GRID_GLYPH_NONE);
}

/* The bar's width with words (pad round each, space between): too wide for `room` and the buttons go to icons. */
static bool bar_small(const struct game_grid *g, int pad, int space, int iconW, int room) {
  int w = 0;
  for (int i = 0; i < g->barCount && i < 8; i++)
    w += (is_icon(g->bar[i]) ? iconW : pd_text_width(g->bar[i]) + pad) + space;
  return w > room;
}

/* Pill buttons right-aligned at `right` (SHOWCASE's top bar); the left edge they leave. */
static int pill_bar(struct game_grid *g, struct pd_canvas *c, const struct geo *o, int right) {
  const struct app_palette *p = pal(g);
  bool small = bar_small(g, 16, 5, o->barH + 6, right - ROW_X - 16 - 40);
  for (int i = g->barCount - 1; i >= 0 && i < 8; i--) {
    bool icon = as_icon(g, i, small);
    int w = icon ? o->barH + 6 : pd_text_width(g->bar[i]) + 16;
    int x = right - w;
    bool on = g->focus == GAME_GRID_BAR && i == g->barSelected;
    uint32_t fill = on ? p->accent : p->tile, ink = on ? p->onAccent : p->text;
    if (!on)
      pd_round_rect(c, x, o->barY, w, o->barH, 8, p->tileEdge);
    pd_round_rect(c, x + (on ? 0 : 1), o->barY + (on ? 0 : 1), w - (on ? 0 : 2), o->barH - (on ? 0 : 2), 8, fill);
    if (is_icon(g->bar[i]))
      game_grid_icon(c, x + (w - 12) / 2, o->barY + (o->barH - 12) / 2, !strcmp(g->bar[i] + 1, "MOON"),
                     on ? p->onAccent : pd_dark ? 0xF2D46A : p->text);
    else if (icon)
      glyph(c, x + (w - 12) / 2, o->barY + (o->barH - 12) / 2, g->barGlyphs[i], ink);
    else
      pd_text(c, x + 8, o->barY - 1, g->bar[i], ink, PD_NO_SHADOW);
    g->barX[i] = x;
    g->barW[i] = w;
    right = x - 5;
  }
  return right;
}

/* CAROUSEL's keys along the foot, centred: a rounded square each with its icon (a pill with words where a button has
 * none). */
static void key_bar(struct game_grid *g, struct pd_canvas *c, const struct geo *o) {
  const struct app_palette *p = pal(g);
  int n = g->barCount < 8 ? g->barCount : 8, widths[8], total = 0;
  for (int i = 0; i < n; i++) {
    bool pic = is_icon(g->bar[i]) || (g->barGlyphs && g->barGlyphs[i] > GAME_GRID_GLYPH_NONE);
    widths[i] = pic ? o->barH : pd_text_width(g->bar[i]) + 16;
    total += widths[i] + (i ? 12 : 0);
  }
  int x = (o->w - total) / 2;
  for (int i = 0; i < n; i++) {
    int w = widths[i];
    bool on = g->focus == GAME_GRID_BAR && i == g->barSelected;
    if (on) {
      pd_round_rect(c, x - 3, o->barY - 3, w + 6, o->barH + 6, 9, p->ring);
      pd_round_rect(c, x - 1, o->barY - 1, w + 2, o->barH + 2, 8, p->page);
    }
    pd_round_rect(c, x, o->barY, w, o->barH, 7, on ? p->accent : p->tileEdge);
    pd_round_rect(c, x + 1, o->barY + 1, w - 2, o->barH - 2, 6, on ? p->accent : p->tile);
    uint32_t ink = on ? p->onAccent : p->text;
    int gx = x + (w - 12) / 2, gy = o->barY + (o->barH - 12) / 2;
    if (is_icon(g->bar[i]))
      game_grid_icon(c, gx, gy, !strcmp(g->bar[i] + 1, "MOON"), on ? ink : pd_dark ? 0xF2D46A : p->text);
    else if (g->barGlyphs && g->barGlyphs[i] > GAME_GRID_GLYPH_NONE)
      glyph(c, gx, gy, g->barGlyphs[i], ink);
    else
      pd_text(c, x + 8, o->barY + 1, g->bar[i], ink, PD_NO_SHADOW);
    g->barX[i] = x;
    g->barW[i] = w;
    x += w + 12;
  }
}

/* COLLECTIONS' tabs in the theme's way: SHOWCASE words with a line under the picked one, CAROUSEL pills, RETRO words
 * with the picked one in a block of the cursor's colour. A row wider than the window slides so the picked tab shows. */
static void tabs(struct game_grid *g, struct pd_canvas *c, const struct geo *o, uint32_t shadow) {
  const struct app_palette *p = pal(g);
  int style = g->theme->style;
  g->tabY = o->tabsY;
  g->tabH = 16;
  int n = g->tabCount < GAME_GRID_TABS_MAX ? g->tabCount : GAME_GRID_TABS_MAX;
  int keyW0 = g->tabKeys[0] ? pd_text_width(g->tabKeys[0]) + 8 : 0;
  int keyW1 = g->tabKeys[1] ? pd_text_width(g->tabKeys[1]) + 8 : 0;
  int pad = style == APP_THEME_CAROUSEL ? 14 : 10, space = style == APP_THEME_SHOWCASE ? 10 : 4;
  int widths[GAME_GRID_TABS_MAX], total = 0, before = 0;
  for (int i = 0; i < n; i++) {
    widths[i] = pd_text_width(g->tabs[i]) + pad;
    if (i < g->tabSelected)
      before += widths[i] + space;
    total += widths[i] + space;
  }
  int margin = style == APP_THEME_RETRO ? 10 : ROW_X;
  int room = o->w - margin * 2 - keyW0 - keyW1, shift = 0;
  if (total > room) {
    int sel = g->tabSelected >= 0 && g->tabSelected < n ? widths[g->tabSelected] : 0;
    shift = before + sel / 2 - room / 2;
    if (shift > total - room)
      shift = total - room;
    if (shift < 0)
      shift = 0;
  }
  int left = margin + keyW0, x = left - shift;
  pd_clip(c, left, g->tabY, room, g->tabH);
  for (int i = 0; i < n; i++) {
    bool on = i == g->tabSelected;
    int w = widths[i];
    if (style == APP_THEME_SHOWCASE) {
      pd_text(c, x + pad / 2, g->tabY - 3, g->tabs[i], on ? p->text : p->muted, PD_NO_SHADOW);
      if (on)
        pd_fill(c, x + pad / 2, g->tabY + 13, w - pad, 2, p->ring);
    } else if (style == APP_THEME_CAROUSEL) {
      pd_round_rect(c, x, g->tabY, w, g->tabH, 7, on ? p->accent : p->tileEdge);
      if (!on)
        pd_round_rect(c, x + 1, g->tabY + 1, w - 2, g->tabH - 2, 6, p->tile);
      pd_text(c, x + pad / 2, g->tabY - 2, g->tabs[i], on ? p->onAccent : p->text, PD_NO_SHADOW);
    } else {
      if (on)
        pd_fill(c, x, g->tabY, w, g->tabH, p->accent);
      pd_text(c, x + pad / 2, g->tabY - 2, g->tabs[i], on ? p->onAccent : p->text, on ? PD_NO_SHADOW : shadow);
    }
    g->tabX[i] = x < left ? left : x;
    g->tabW[i] = (x + w > left + room ? left + room : x + w) - g->tabX[i];
    x += w + space;
  }
  pd_unclip(c);
  if (g->tabKeys[0])
    pd_text(c, margin, g->tabY - 2, g->tabKeys[0], p->muted, PD_NO_SHADOW);
  if (g->tabKeys[1]) {
    int end = x - space < left + room ? x - space : left + room;
    pd_text(c, end + 6, g->tabY - 2, g->tabKeys[1], p->muted, PD_NO_SHADOW);
  }
}

/* What an empty list says, in the content's room. */
static void empty(const struct game_grid *g, struct pd_canvas *c, int x, int y, int w, uint32_t ink, uint32_t muted,
                  uint32_t shadow) {
  if (g->emptyTitle) {
    pd_heading(c, x, y, g->emptyTitle, ink, shadow);
    if (g->emptyText)
      pd_text_wrap(c, x, y + 22, w, 16, 3, g->emptyText, muted, shadow);
    return;
  }
  pd_heading(c, x, y, "NO GAMES YET", ink, shadow);
  pd_text_wrap(c, x, y + 22, w, 16, 3, "Pick GAME FOLDERS to add the folders your games are in.", muted, shadow);
  if (g->emptyPath) {
    char line[300];
    snprintf(line, sizeof line, "Or put them in %s", g->emptyPath);
    pd_text_fit(c, x, y + 58, w, line, muted, shadow);
  }
}

/* A name as large as it fits: twice the size in up to `lines` lines when it fits in maxW, else once. Returns the height
 * used; with draw false only measures. */
static int big_name(struct pd_canvas *c, int x, int y, int maxW, const char *name, uint32_t ink, uint32_t shadow,
                    int lines, bool center, bool draw) {
  int cs[3], ce[3];
  int n = game_grid_wrap(name, maxW / 2, lines, cs, ce);
  bool fits = true;
  for (int l = 0; l < n; l++) {
    char line[256];
    snprintf(line, sizeof line, "%.*s", ce[l] - cs[l], name + cs[l]);
    if (pd_text_width(line) * 2 > maxW)
      fits = false;
  }
  if (!fits) {
    if (draw) {
      int w = pd_text_width(name);
      pd_text_fit(c, center && w < maxW ? x + (maxW - w) / 2 : x, y, maxW, name, ink, shadow);
    }
    return 14;
  }
  for (int l = 0; draw && l < n; l++) {
    char line[256];
    snprintf(line, sizeof line, "%.*s", ce[l] - cs[l], name + cs[l]);
    int w = pd_text_width(line) * 2;
    pd_text_scaled(c, center ? x + (maxW - w) / 2 : x, y + l * 26 - 6, line, ink, shadow, 2);
  }
  return n * 26 - 4;
}

static void draw_shelf(struct game_grid *g, struct pd_canvas *c, const struct geo *o) {
  const struct app_palette *p = pal(g);
  bool showcase = !g->theme->barBelow;
  const struct game_grid_item *sel = g->count ? &g->items[g->selected] : NULL;
  if (showcase) {
    if (!pd_look_backdrop(c)) // MY LOOK's APP BACKGROUND, else the theme's page
      fade(c, 0, 0, o->w, o->h, p->page, p->pageLow);
    // A glow in the picked game's system colour from the left, fading out across and down.
    if (sel) {
      uint32_t sc = game_grid_system_color(sel->system);
      int gw = o->w * 3 / 4, gh = o->rowY + o->tileH / 2, strength = pd_dark ? 110 : 70;
      for (int y = 0; y < gh && y < c->h; y++) {
        int ky = 255 - y * 255 / (gh ? gh : 1);
        for (int x = 0; x < gw && x < c->w; x++) {
          int k = (255 - x * 255 / gw) * ky / 255 * strength / 255;
          uint32_t *px = &c->px[y * c->w + x];
          *px = mix(*px, sc, k * k / 255);
        }
      }
    }
  } else if (!pd_look_backdrop(c)) {
    pd_fill(c, 0, 0, o->w, o->h, p->page);
  }
  g->artCount = 0;
  // The row: art only, the picked tile a little larger inside a ring.
  int clipTop = o->rowY - 8, clipH = o->tileH + 16;
  for (int i = 0; i < g->count; i++) {
    int x = shelf_left(o, i) - g->scrollY, y = o->rowY, w = o->tileW, h = o->tileH;
    if (x + w + 8 < 0 || x - 8 > o->w)
      continue;
    bool on = g->focus == GAME_GRID_TILES && i == g->selected;
    if (on && showcase) {
      x -= 4, y -= 4, w += 8, h += 8;
      pd_round_rect(c, x - 3, y - 3, w + 6, h + 6, 6, p->ring);
      pd_round_rect(c, x - 1, y - 1, w + 2, h + 2, 5, p->page);
    } else if (on) {
      pd_round_rect(c, x - 5, y - 5, w + 10, h + 10, 9, p->ring);
      pd_round_rect(c, x - 2, y - 2, w + 4, h + 4, 7, p->page);
    }
    title_card(c, x, y, w, h, showcase ? 4 : 6, &g->items[i]);
    if (!on && !showcase)
      pd_fill(c, x, y + h, w, 1, p->tileEdge);
    add_art(g, i, x, y, w, h, 0, clipTop, o->w, clipH);
  }
  if (showcase) {
    // The picked game large over the glow: where it is in the list, its name, its tags.
    if (sel) {
      int x = ROW_X + 4, maxW = o->w * 70 / 100;
      char where[48];
      snprintf(where, sizeof where, "%d OF %d", g->selected + 1, g->count);
      int nameH = big_name(c, 0, 0, maxW, short_name(sel), p->text, PD_NO_SHADOW, 2, false, false);
      int block = 14 + nameH + 8 + 12;
      int top = o->heroBottom - block;
      if (top < o->contentTop + 2)
        top = o->contentTop + 2;
      pd_text(c, x, top - 3, where, p->muted, PD_NO_SHADOW);
      big_name(c, x, top + 14, maxW, short_name(sel), p->text, PD_NO_SHADOW, 2, false, true);
      tags_row(c, x, top + 14 + nameH + 8, sel, p->muted, false);
    } else {
      empty(g, c, ROW_X + 4, o->contentTop + 20, o->w - ROW_X * 2 - 8, p->text, p->muted, PD_NO_SHADOW);
    }
    int right = status(c, g, o->w - ROW_X, o->barY - 1, p->text, p->muted);
    right = pill_bar(g, c, o, right - 4);
    title(c, g, ROW_X, o->barY + 1, right - 6, p->text, PD_NO_SHADOW);
  } else {
    // Under the row: the picked game's name and tags, or the picked key's name.
    int y = o->nameY;
    if (g->focus == GAME_GRID_BAR && g->barSelected >= 0 && g->barSelected < g->barCount) {
      const char *label = bar_label(g->bar[g->barSelected]);
      big_name(c, ROW_X, y, o->w - ROW_X * 2, label, p->accent, PD_NO_SHADOW, 1, true, true);
    } else if (sel) {
      int h = big_name(c, ROW_X, y, o->w - ROW_X * 2, short_name(sel), p->text, PD_NO_SHADOW, 1, true, true);
      int tw = tags_row(NULL, 0, 0, sel, p->muted, false);
      tags_row(c, (o->w - tw) / 2, y + h + 6, sel, p->muted, false);
    } else {
      empty(g, c, ROW_X + 4, o->contentTop + 20, o->w - ROW_X * 2 - 8, p->text, p->muted, PD_NO_SHADOW);
    }
    // A thin line over the keys, then the keys.
    pd_fill(c, ROW_X, o->barY - 10, o->w - ROW_X * 2, 1, p->tileEdge);
    key_bar(g, c, o);
    int right = status(c, g, o->w - ROW_X, 3, p->text, p->muted);
    title(c, g, ROW_X, 5, right - 6, p->text, PD_NO_SHADOW);
  }
  if (o->tabsY >= 0)
    tabs(g, c, o, PD_NO_SHADOW);
  if (g->hint)
    pd_text_fit(c, ROW_X, o->h - HINT_H - 2, o->w - ROW_X * 2, g->hint, p->muted, PD_NO_SHADOW);
}

/* RETRO's window: a dark line, a light rim, a dark line inside it, then a fade from window to windowLow. */
static void retro_window(struct pd_canvas *c, const struct app_palette *p, int x, int y, int w, int h) {
  pd_round_rect(c, x, y, w, h, 3, p->tileEdge);
  pd_round_rect(c, x + 1, y + 1, w - 2, h - 2, 2, p->rim);
  pd_fill(c, x + 3, y + 3, w - 6, h - 6, p->rimInner);
  fade(c, x + 4, y + 4, w - 8, h - 8, p->window, p->windowLow);
}

static void draw_list(struct game_grid *g, struct pd_canvas *c, const struct geo *o) {
  const struct app_palette *p = pal(g);
  uint32_t shadow = pd_dark ? 0x05081C : 0xD9CDB0;
  if (!pd_look_backdrop(c))
    fade(c, 0, 0, o->w, o->h, p->page, p->pageLow);
  g->artCount = 0;
  // The top window: the name at the left, the bar's buttons as words at the right, an arrow at the picked one.
  retro_window(c, p, 6, 4, o->w - 12, 26);
  int right = o->w - 14;
  bool small = bar_small(g, 10, 6, 22, right - 12 - 16 - 40);
  for (int i = g->barCount - 1; i >= 0 && i < 8; i--) {
    bool icon = as_icon(g, i, small);
    bool on = g->focus == GAME_GRID_BAR && i == g->barSelected;
    int w = (icon ? 12 : pd_text_width(g->bar[i])) + 10;
    int x = right - w;
    if (on)
      pd_triangle(c, x, o->barY + 5, 4, PD_RIGHT, p->accent);
    if (is_icon(g->bar[i]))
      game_grid_icon(c, x + 8, o->barY + 3, !strcmp(g->bar[i] + 1, "MOON"), on ? p->accent : p->text);
    else if (icon)
      glyph(c, x + 8, o->barY + 3, g->barGlyphs[i], on ? p->accent : p->text);
    else
      pd_text(c, x + 8, o->barY - 1, g->bar[i], on ? p->accent : p->text, shadow);
    g->barX[i] = x;
    g->barW[i] = w;
    right = x - 6;
  }
  title(c, g, 12, 9, right - 6, p->accent, shadow);
  if (o->tabsY >= 0)
    tabs(g, c, o, shadow);
  // The list window.
  retro_window(c, p, o->listX, o->listY, o->listW, o->listH);
  int ix = o->listX + 6, iw = o->listW - 12, iy = o->listY + 6;
  if (!g->count) {
    empty(g, c, ix + 4, iy + 8, iw - 8, p->text, p->muted, shadow);
  } else {
    pd_clip(c, ix, iy, iw, o->rows * LIST_ROW);
    int first = g->scrollY / LIST_ROW;
    for (int r = 0; r <= o->rows && first + r < g->count; r++) {
      int i = first + r, ry = iy + r * LIST_ROW - g->scrollY % LIST_ROW;
      const struct game_grid_item *it = &g->items[i];
      bool on = i == g->selected;
      if (on)
        pd_fill(c, ix, ry, iw, LIST_ROW, mix(p->window, p->rim, pd_dark ? 50 : 110));
      if (on && g->focus == GAME_GRID_TILES)
        pd_triangle(c, ix + 3, ry + 5, 5, PD_RIGHT, p->accent);
      const char *sys = game_grid_system_name(it->system);
      int sw = pd_text_width(sys);
      pd_text(c, ix + iw - 6 - sw, pd_text_y(ry, LIST_ROW), sys, p->muted, shadow);
      pd_text_fit(c, ix + 14, pd_text_y(ry, LIST_ROW), iw - 30 - sw, short_name(it), on ? p->accent : p->text, shadow);
    }
    pd_unclip(c);
    int m = max_scroll(g, o);
    if (m > 0) {
      int track = o->rows * LIST_ROW, th = track * o->rows / g->count;
      if (th < 8)
        th = 8;
      pd_fill(c, ix + iw - 2, iy + (track - th) * g->scrollY / m, 2, th, p->muted);
    }
  }
  // The preview window: the picked game's art, then its name and tags.
  retro_window(c, p, o->previewX, o->listY, o->previewW, o->listH);
  if (g->count && o->previewW > 40) {
    const struct game_grid_item *it = &g->items[g->selected];
    int px = o->previewX + 10, pw = o->previewW - 20, py = o->listY + 10;
    int room = o->listH - 20 - 62;
    int aw = pw, ah = g->artStyle == BOXART_STYLE_TALL ? aw * 3 / 2 : aw;
    if (ah > room) {
      ah = room;
      aw = g->artStyle == BOXART_STYLE_TALL ? ah * 2 / 3 : ah;
    }
    if (ah > 16) {
      int ax = px + (pw - aw) / 2;
      pd_fill(c, ax - 1, py - 1, aw + 2, ah + 2, p->tileEdge);
      title_card(c, ax, py, aw, ah, 0, it);
      add_art(g, g->selected, ax, py, aw, ah, 0, 0, o->w, o->h);
      py += ah + 8;
    }
    int cs[3], ce[3];
    const char *name = short_name(it);
    int n = game_grid_wrap(name, pw, 2, cs, ce);
    for (int l = 0; l < n; l++) {
      char line[256];
      snprintf(line, sizeof line, "%.*s", ce[l] - cs[l], name + cs[l]);
      pd_text_fit(c, px, py - 3 + l * 13, pw, line, p->text, shadow);
    }
    py += n * 13 + 4;
    // Two rows of tags where one won't fit: the system and kind, then the support and version.
    struct game_grid_item a = *it, b = *it;
    a.support = 0, a.version = NULL;
    if (tags_row(NULL, 0, 0, it, p->muted, true) <= pw) {
      tags_row(c, px, py, it, p->muted, true);
    } else {
      tags_row(c, px, py, &a, p->muted, true);
      if (!it->tag && (it->support > 0 || (it->version && *it->version))) {
        int x = px;
        if (b.support > 0 && b.support <= 3)
          x += tag(c, x, py + 15, SUPPORT[b.support], SUPPORT_COLORS[b.support], true) + 4;
        if (b.version && *b.version)
          pd_text_fit(c, x + 2, py + 12, px + pw - x - 2, b.version, p->muted, PD_NO_SHADOW);
      }
    }
  }
  if (g->hint)
    pd_text_fit(c, 10, o->h - HINT_H - 2, o->w - 20, g->hint, p->text, shadow);
  // Scanlines: every other row a shade darker (the art goes on top, clean).
  for (int y = 1; y < c->h; y += 2)
    for (int x = 0; x < c->w; x++) {
      uint32_t *px = &c->px[y * c->w + x];
      *px = mix(*px, 0x000000, pd_dark ? 46 : 18);
    }
}

void game_grid_themed_draw(struct game_grid *g, struct pd_canvas *c) {
  struct geo o;
  geo_of(g, c->w, c->h, &o);
  g->drawnW = c->w;
  g->drawnH = c->h;
  g->barY = o.barY;
  g->barH = o.barH;
  if (g->selected >= g->count)
    g->selected = g->count ? g->count - 1 : 0;
  if (g->follow && g->focus == GAME_GRID_TILES)
    follow(g, &o);
  g->follow = false;
  clamp_scroll(g, &o);
  // What the host reads: the wheel steps by about half a tile in the row, two rows in the list.
  if (game_grid_layout(g) == APP_LAYOUT_LIST) {
    g->columns = 1;
    g->tileW = o.listW;
    g->tileH = LIST_ROW * 3;
    g->gap = LIST_ROW;
    g->gridTop = o.listY;
    g->gridBottom = o.listY + o.listH;
    draw_list(g, c, &o);
  } else {
    g->columns = g->count > 0 ? g->count : 1;
    g->tileW = o.tileW;
    g->tileH = g->artH = o.tileH;
    g->gap = ROW_GAP;
    g->gridTop = o.rowY;
    g->gridBottom = o.rowY + o.tileH;
    draw_shelf(g, c, &o);
  }
}

void game_grid_themed_move(struct game_grid *g, int dx, int dy) {
  struct geo o;
  geo_of(g, g->drawnW, g->drawnH, &o);
  bool list = game_grid_layout(g) == APP_LAYOUT_LIST;
  // Toward the bar: up in the list and SHOWCASE (the bar is on top), down in CAROUSEL (its keys are at the foot).
  int toBar = g->theme->barBelow ? 1 : -1;
  if (g->focus == GAME_GRID_BAR) {
    if (dx && g->barCount)
      g->barSelected = (g->barSelected + dx + g->barCount) % g->barCount;
    if (dy == -toBar && g->count)
      g->focus = GAME_GRID_TILES;
    return;
  }
  if (!g->count) {
    if (dy == toBar && g->barCount)
      g->focus = GAME_GRID_BAR;
    return;
  }
  if (list) {
    if (dy < 0 && g->selected == 0) {
      if (g->barCount)
        g->focus = GAME_GRID_BAR;
      return;
    }
    int step = dy + dx * o.rows; // LEFT / RIGHT a window's worth
    int next = g->selected + step;
    if (next < 0)
      next = 0;
    if (next >= g->count)
      next = g->count - 1;
    g->selected = next;
    return;
  }
  if (dy == toBar && g->barCount) {
    g->focus = GAME_GRID_BAR;
    return;
  }
  int next = g->selected + dx;
  if (next >= 0 && next < g->count)
    g->selected = next;
}

void game_grid_themed_scroll(struct game_grid *g, int d) {
  struct geo o;
  geo_of(g, g->drawnW, g->drawnH, &o);
  g->scrollY += d;
  clamp_scroll(g, &o);
}

int game_grid_themed_tile_at(const struct game_grid *g, int x, int y) {
  struct geo o;
  geo_of(g, g->drawnW, g->drawnH, &o);
  if (game_grid_layout(g) == APP_LAYOUT_LIST) {
    int ix = o.listX + 6, iw = o.listW - 12, iy = o.listY + 6;
    if (x < ix || x >= ix + iw || y < iy || y >= iy + o.rows * LIST_ROW)
      return -1;
    int i = (y - iy + g->scrollY) / LIST_ROW;
    return i >= 0 && i < g->count ? i : -1;
  }
  if (y < o.rowY - 4 || y >= o.rowY + o.tileH + 4)
    return -1;
  for (int i = 0; i < g->count; i++) {
    int tx = shelf_left(&o, i) - g->scrollY;
    if (x >= tx - ROW_GAP / 2 && x < tx + o.tileW + ROW_GAP / 2)
      return i;
  }
  return -1;
}
