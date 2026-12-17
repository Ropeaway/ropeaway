/* COMPANION VIEW layouts, see view_layout.h. GPL-3.0, see ../NOTICE. */
#include "view_layout.h"
#include <string.h>

int view_fit_scale(int w, int h, int frameW, int frameH) {
  if (frameW <= 0 || frameH <= 0)
    return 1;
  int sx = w / frameW, sy = h / frameH, s = sx < sy ? sx : sy;
  return s < 1 ? 1 : s;
}

int view_wing_scale(int screenW, int screenH, int frameW, int frameH, int minPercent) {
  // Each wing keeps minPercent of the width: the game may use the rest.
  int room = screenW - 2 * ((screenW * minPercent + 99) / 100);
  return view_fit_scale(room, screenH, frameW, frameH);
}

static struct view_rect rect(int x, int y, int w, int h) {
  struct view_rect r = {x, y, w < 0 ? 0 : w, h < 0 ? 0 : h};
  return r;
}

int view_wing_room_permille(int room) {
  return room == VIEW_WING_ROOM_WINGS_FIRST ? 167 : room == VIEW_WING_ROOM_BALANCED ? 125 : VIEW_WING_MIN_PERCENT * 10;
}

// The game's least room on each side, in pixels, for a screen SW wide.
static int wing_min(int sw, int room) { return (sw * view_wing_room_permille(room) + 999) / 1000; }

int view_wing_room_pick(int room, int sw, int sh, int fw, int fh) {
  if (room != VIEW_WING_ROOM_AUTO)
    return room >= 0 && room < VIEW_WING_ROOM_AUTO ? room : VIEW_WING_ROOM_BALANCED;
  int scale = view_fit_scale(sw - 2 * wing_min(sw, VIEW_WING_ROOM_WINGS_FIRST), sh, fw, fh);
  return fh * scale * 100 >= sh * VIEW_WING_ROOM_AUTO_PERCENT ? VIEW_WING_ROOM_WINGS_FIRST : VIEW_WING_ROOM_BALANCED;
}

// STRETCH: the placed game grown, each way on its own, by up to VIEW_STRETCH_PERCENT into the room it has.
static void stretch_game(struct view_layout *out, int x0, int y0, int w0, int h0) {
  struct view_rect g = out->game;
  int w = g.w * (100 + VIEW_STRETCH_PERCENT) / 100, h = g.h * (100 + VIEW_STRETCH_PERCENT) / 100;
  w = w > w0 ? w0 : w;
  h = h > h0 ? h0 : h;
  out->game = rect(x0 + (w0 - w) / 2, y0 + (h0 - h) / 2, w, h);
}

// The game at SCALE, centred in the area x0..x0+w0 by y0..y0+h0.
static void place_game(struct view_layout *out, int scale, int x0, int y0, int w0, int h0, int fw, int fh) {
  out->scale = scale;
  out->game = rect(x0 + (w0 - fw * scale) / 2, y0 + (h0 - fh * scale) / 2, fw * scale, fh * scale);
}

// The companion as a window: about 84% of the height, 4:3, no wider than 90% of the screen.
static struct view_rect companion_window(int sw, int sh) {
  int h = sh * 84 / 100 / 3 * 3, w = h * 4 / 3; // an exact 4:3
  if (w > sw * 90 / 100) {
    w = sw * 90 / 100 / 4 * 4;
    h = w * 3 / 4;
  }
  return rect((sw - w) / 2, (sh - h) / 2, w, h);
}

// Panels in the columns beside the game, strips above and below it when the rows there are worth it.
static void wings_around(struct view_layout *out, int sw, int sh) {
  struct view_rect g = out->game;
  out->left = rect(0, 0, g.x, sh);
  out->right = rect(g.x + g.w, 0, sw - g.x - g.w, sh);
  int above = g.y, below = sh - g.y - g.h;
  int min = (sh * VIEW_STRIP_MIN_PERCENT + 99) / 100;
  if (min > VIEW_STRIP_MIN_PX)
    min = VIEW_STRIP_MIN_PX;
  if (above >= min && below >= min) {
    out->top = rect(g.x, 0, g.w, above);
    out->bottom = rect(g.x, g.y + g.h, g.w, below);
  }
}

static void wings(struct view_layout *out, const struct view_state *s) {
  int pick = view_wing_room_pick(s->wingRoom, s->screenW, s->screenH, s->frameW, s->frameH);
  int side = wing_min(s->screenW, pick), room = s->screenW - 2 * side;
  place_game(out, view_fit_scale(room, s->screenH, s->frameW, s->frameH), 0, 0, s->screenW, s->screenH, s->frameW,
             s->frameH);
  if (s->stretch)
    stretch_game(out, side, 0, room, s->screenH);
  wings_around(out, s->screenW, s->screenH);
}

static void full(struct view_layout *out, const struct view_state *s) {
  place_game(out, view_fit_scale(s->screenW, s->screenH, s->frameW, s->frameH), 0, 0, s->screenW, s->screenH,
             s->frameW, s->frameH);
  if (s->stretch)
    stretch_game(out, 0, 0, s->screenW, s->screenH);
  out->expand = true;
  out->hud = true;
}

static void window_over(struct view_layout *out, const struct view_state *s) {
  out->companion = companion_window(s->screenW, s->screenH);
  out->dim = true;
  out->hud = false;
}

int view_panel_width(int sw, int sh) {
  // 16:9 (1.78) and wider keep 42%, narrower screens 46%, so the game keeps a size worth playing at.
  return sw * (sw * 10 > sh * 17 ? VIEW_PANEL_PERCENT_WIDE : VIEW_PANEL_PERCENT) / 100;
}

// What shows while the companion is closed: VIEW's game, wings and cards.
static void closed(int view, const struct view_state *s, struct view_layout *out) {
  if (s->btSet && s->battle && s->battleLook >= 0 && s->battleLook < VIEW_BT_COUNT) {
    if (s->battleLook == VIEW_BT_WINGS) {
      wings(out, s);
      return;
    }
    if (s->battleLook == VIEW_BT_CARDS) {
      // The game never moves; four cards come up over it, each in its place.
      full(out, s);
      out->cards = !s->cardsHidden;
      return;
    }
    // SAME AS OVERWORLD: the battle looks like the field.
    struct view_state field = *s;
    field.battle = false;
    closed(view, &field, out);
    return;
  }
  if (s->owSet && !s->battle && s->overworld >= 0 && s->overworld < VIEW_OW_COUNT) {
    if (s->overworld == VIEW_OW_WINGS)
      wings(out, s);
    else
      full(out, s);
    out->hud = s->overworld == VIEW_OW_DETAILS || s->overworld == VIEW_OW_BOTH;
    return;
  }
  switch (view) {
  case POCKET_VIEW_BATTLE_WINGS:
    if (s->battle)
      wings(out, s);
    else
      full(out, s);
    break;
  case POCKET_VIEW_WINGS:
    wings(out, s);
    break;
  case POCKET_VIEW_FULL_SCREEN:
    // The game never moves; a battle's cards come up over its edges (or in the side bars).
    full(out, s);
    out->cards = s->battle && !s->cardsHidden;
    break;
  default: // GAME ONLY, and the views moved to COMPANION OPENS AS
    full(out, s);
    break;
  }
}

// A side panel on the right (or the left): the game at the largest whole size in what it leaves, nothing over it; with
// the GLASS look the game keeps its place and the panel is see-through over it.
static void side_panel(struct view_layout *out, const struct view_state *s, bool left) {
  int sw = s->screenW, sh = s->screenH, pw = view_panel_width(sw, sh);
  if (!s->panelGlass) {
    struct view_layout game;
    memset(&game, 0, sizeof game);
    place_game(&game, view_fit_scale(sw - pw, sh, s->frameW, s->frameH), left ? pw : 0, 0, sw - pw, sh, s->frameW,
               s->frameH);
    memset(out, 0, sizeof *out);
    out->game = game.game;
    out->scale = game.scale;
  } else {
    out->companionGlass = true;
    out->cards = false;
  }
  out->companion = (struct view_rect){left ? 0 : sw - pw, 0, pw, sh};
  out->companionSlides = true;
  out->companionFrom = left ? VIEW_FROM_LEFT : VIEW_FROM_RIGHT;
  out->hud = false;
}

// Held upright: the game at the top, as big as fits in VIEW_UNDER_GAME_PERCENT of the height, the companion under it.
static void under_game(struct view_layout *out, const struct view_state *s) {
  int sw = s->screenW, sh = s->screenH;
  memset(out, 0, sizeof *out);
  int scale = view_fit_scale(sw, sh * VIEW_UNDER_GAME_PERCENT / 100, s->frameW, s->frameH);
  int gh = s->frameH * scale;
  place_game(out, scale, 0, 0, sw, gh, s->frameW, s->frameH);
  out->companion = (struct view_rect){0, gh, sw, sh - gh};
  out->companionSlides = true;
  out->companionFrom = VIEW_FROM_BOTTOM;
}

void view_layout(int view, const struct view_state *s, struct view_layout *out) {
  memset(out, 0, sizeof *out);
  int opens = s->opensAs >= 0 && s->opensAs < VIEW_OPENS_COUNT ? s->opensAs : VIEW_OPENS_SIDE_RIGHT;
  bool upright = s->screenH > s->screenW;
  if (upright && opens != VIEW_OPENS_SECOND_SCREEN)
    opens = VIEW_OPENS_UNDER_GAME; // held upright the companion sits under the game, whatever the setting says
  bool side = opens == VIEW_OPENS_SIDE_RIGHT || opens == VIEW_OPENS_SIDE_LEFT;
  if (opens == VIEW_OPENS_UNDER_GAME) {
    if (s->companionOpen)
      under_game(out, s);
    else
      closed(POCKET_VIEW_WINDOW, s, out);
    return;
  }
  closed(view, s, out);
  out->companionSecond = opens == VIEW_OPENS_SECOND_SCREEN; // there all the time, the game playing or not
  if (!s->companionOpen && !(side && s->panelLocked))
    return;
  out->cards = false;
  switch (opens) {
  case VIEW_OPENS_SIDE_RIGHT:
  case VIEW_OPENS_SIDE_LEFT:
    side_panel(out, s, opens == VIEW_OPENS_SIDE_LEFT);
    break;
  case VIEW_OPENS_FULL_SCREEN:
    out->companion = (struct view_rect){0, 0, s->screenW, s->screenH};
    out->hud = false;
    break;
  case VIEW_OPENS_SECOND_SCREEN:
    // The game stays as it is here, not dimmed: the companion is on the other display.
    out->hud = false;
    break;
  default: // VIEW_OPENS_OVERLAY
    window_over(out, s);
    break;
  }
}

// Smoothstep on 0..1000.
static int ease(int t) {
  if (t <= 0)
    return 0;
  if (t >= 1000)
    return 1000;
  long long x = t;
  return (int)(x * x * (3000 - 2 * x) / 1000000);
}

static int mix(int a, int b, int t) {
  return a + (int)((long long)(b - a) * t / 1000);
}

struct view_rect view_rect_lerp(struct view_rect a, struct view_rect b, int t) {
  int e = ease(t);
  // A rectangle appearing or going grows from / shrinks to the other's middle: give it B's (or A's) place.
  if (a.w == 0 || a.h == 0)
    a = rect(b.x + b.w / 2, b.y + b.h / 2, 0, 0);
  if (b.w == 0 || b.h == 0)
    b = rect(a.x + a.w / 2, a.y + a.h / 2, 0, 0);
  struct view_rect r = {mix(a.x, b.x, e), mix(a.y, b.y, e), mix(a.w, b.w, e), mix(a.h, b.h, e)};
  return r;
}

void view_layout_lerp(const struct view_layout *a, const struct view_layout *b, int t, struct view_layout *out) {
  struct view_layout r = *b;
  r.game = view_rect_lerp(a->game, b->game, t);
  r.left = view_rect_lerp(a->left, b->left, t);
  r.right = view_rect_lerp(a->right, b->right, t);
  r.top = view_rect_lerp(a->top, b->top, t);
  r.bottom = view_rect_lerp(a->bottom, b->bottom, t);
  r.companion = view_rect_lerp(a->companion, b->companion, t);
  *out = r;
}

void view_default_window(int baseW, int baseH, float dpi, int deskW, int deskH, int *w, int *h) {
  int quarters = dpi > 0 ? (int)(dpi / 96.0f * 4.0f + 0.5f) : 4; // the scale in quarters: 150% is 6
  if (quarters < 4)
    quarters = 4;
  if (quarters > 32)
    quarters = 32; // 800%: past any real screen, a wrong DPI can't make a giant
  int ww = baseW * quarters / 4, wh = baseH * quarters / 4;
  if (deskW > 0 && ww * 10 > deskW * 9) {
    wh = (int)((long long)wh * deskW * 9 / 10 / ww);
    ww = deskW * 9 / 10;
  }
  if (deskH > 0 && wh * 10 > deskH * 9) {
    ww = (int)((long long)ww * deskH * 9 / 10 / wh);
    wh = deskH * 9 / 10;
  }
  if (ww < baseW || wh < baseH) // a desktop smaller than the base: the base, as before
    ww = baseW, wh = baseH;
  *w = ww;
  *h = wh;
}
