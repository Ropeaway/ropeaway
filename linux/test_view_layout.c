/* COMPANION VIEW and COMPANION OPENS AS layouts on the handhelds' screens. GPL-3.0, see ../NOTICE. */
#include "battle_cards.h"
#include "view_layout.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(c)                                                                                                       \
  do {                                                                                                                 \
    if (!(c)) {                                                                                                        \
      fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c);                                                          \
      failures++;                                                                                                      \
    }                                                                                                                  \
  } while (0)

static struct view_state gba(int w, int h) {
  struct view_state s = {w, h, 240, 160, false, false, false, VIEW_WING_ROOM_GAME_FIRST, false, false,
                         VIEW_OPENS_OVERLAY, false, false, 0};
  return s;
}

static bool view_has_side(const struct view_layout *l) { return l->left.w || l->right.w || l->top.w || l->bottom.w; }

static bool inside(struct view_rect r, int w, int h) {
  return r.x >= 0 && r.y >= 0 && r.x + r.w <= w && r.y + r.h <= h;
}

static bool centred(struct view_rect r, int w, int h) {
  int dx = r.x * 2 + r.w - w, dy = r.y * 2 + r.h - h;
  return dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1;
}

// Battle wings: the scale, centring, the 12% wings and the strips only where the rows are worth it.
static void battle_wings(int w, int h, int scale, bool strips) {
  struct view_state s = gba(w, h);
  s.battle = true;
  struct view_layout l;
  view_layout(POCKET_VIEW_BATTLE_WINGS, &s, &l);
  CHECK(l.scale == scale);
  CHECK(l.game.w == 240 * scale && l.game.h == 160 * scale);
  CHECK(centred(l.game, w, h));
  CHECK(l.left.w * 100 >= w * VIEW_WING_MIN_PERCENT && l.right.w * 100 >= w * VIEW_WING_MIN_PERCENT);
  CHECK(l.left.x == 0 && l.left.x + l.left.w == l.game.x && l.right.x == l.game.x + l.game.w);
  CHECK(l.right.x + l.right.w == w && l.left.h == h && l.right.h == h);
  CHECK((l.top.h > 0) == strips && (l.bottom.h > 0) == strips);
  if (strips)
    CHECK(l.top.y + l.top.h == l.game.y && l.bottom.y == l.game.y + l.game.h && l.bottom.y + l.bottom.h == h);
  CHECK(!l.expand && !l.dim && l.companion.w == 0);
  // One scale up wouldn't leave the wings their share.
  CHECK(240 * (scale + 1) > w - 2 * ((w * VIEW_WING_MIN_PERCENT + 99) / 100) || 160 * (scale + 1) > h);
  // Walking, the same view gives the game the whole screen.
  s.battle = false;
  view_layout(POCKET_VIEW_BATTLE_WINGS, &s, &l);
  CHECK(l.expand && l.hud && l.left.w == 0 && l.right.w == 0 && centred(l.game, w, h));
  CHECK(l.scale == view_fit_scale(w, h, 240, 160));
}

/* The first window: the base at 100% (or an unknown DPI), grown with the display's scale, kept inside the desktop. */
static void default_window(void) {
  int w, h;
  view_default_window(512, 384, 96, 1920, 1080, &w, &h);
  CHECK(w == 512 && h == 384);
  view_default_window(512, 384, 0, 0, 0, &w, &h);
  CHECK(w == 512 && h == 384);
  view_default_window(512, 384, 144, 3840, 2160, &w, &h); // 4K at 150%
  CHECK(w == 768 && h == 576);
  view_default_window(512, 384, 192, 3840, 2160, &w, &h); // 4K at 200%
  CHECK(w == 1024 && h == 768);
  view_default_window(512, 384, 120, 2560, 1440, &w, &h); // 1440p at 125%
  CHECK(w == 640 && h == 480);
  view_default_window(512, 384, 384, 1280, 720, &w, &h); // 400% on a small desktop: 90% of its height, same shape
  CHECK(h == 648 && w == 864);
  view_default_window(512, 384, 192, 400, 300, &w, &h); // smaller than the base: the base
  CHECK(w == 512 && h == 384);
  view_default_window(512, 384, 50, 1920, 1080, &w, &h); // under 100%: never smaller
  CHECK(w == 512 && h == 384);
}

// Every view with every COMPANION OPENS AS, open or not, in a battle or not, a side panel locked or not.
static void every_view(int w, int h) {
  for (int v = 0; v < POCKET_VIEWS; v++)
    for (int o = 0; o < VIEW_OPENS_SECOND_SCREEN + 1; o++)
      for (int bits = 0; bits < 16; bits++) {
        struct view_state s = gba(w, h);
        s.opensAs = o;
        s.companionOpen = bits & 1;
        s.battle = bits & 2;
        s.panelLocked = bits & 4;
        s.panelGlass = bits & 8;
        struct view_layout l;
        view_layout(v, &s, &l);
        CHECK(l.scale >= 1 && l.game.w == 240 * l.scale && l.game.h == 160 * l.scale);
        CHECK(inside(l.game, w, h) && inside(l.left, w, h) && inside(l.right, w, h));
        CHECK(inside(l.top, w, h) && inside(l.bottom, w, h) && inside(l.companion, w, h));
        bool side = o == VIEW_OPENS_SIDE_RIGHT || o == VIEW_OPENS_SIDE_LEFT;
        bool shown = s.companionOpen || (side && s.panelLocked);
        CHECK(l.companionSecond == (o == VIEW_OPENS_SECOND_SCREEN));
        if (!shown) {
          CHECK(l.companion.w == 0 && !l.dim);
        } else if (side) {
          int pw = view_panel_width(w, h);
          CHECK(l.companion.w == pw && l.companion.h == h && l.companionSlides && !l.dim);
          CHECK(l.companion.x == (o == VIEW_OPENS_SIDE_LEFT ? 0 : w - pw));
          CHECK(l.companionFrom == (o == VIEW_OPENS_SIDE_LEFT ? VIEW_FROM_LEFT : VIEW_FROM_RIGHT));
          CHECK(l.companionGlass == s.panelGlass);
          if (!s.panelGlass) {
            // Nothing covers the game: it sits in what the panel leaves, centred there, at the biggest whole size.
            if (o == VIEW_OPENS_SIDE_RIGHT)
              CHECK(l.game.x + l.game.w <= l.companion.x && centred(l.game, w - pw, h));
            else
              CHECK(l.game.x >= pw && centred((struct view_rect){l.game.x - pw, l.game.y, l.game.w, l.game.h}, w - pw, h));
            CHECK(l.scale == view_fit_scale(w - pw, h, 240, 160) && !view_has_side(&l) && !l.cards);
          }
        } else if (o == VIEW_OPENS_OVERLAY) {
          CHECK(l.dim && centred(l.companion, w, h) && l.companion.w * 3 == l.companion.h * 4 && !l.cards);
        } else if (o == VIEW_OPENS_FULL_SCREEN) {
          CHECK(l.companion.x == 0 && l.companion.y == 0 && l.companion.w == w && l.companion.h == h && !l.cards);
        } else {
          CHECK(l.companion.w == 0 && !l.dim && !l.cards); // SECOND SCREEN: the game stays as it was, not dimmed
        }
        // Panels never cover the game.
        CHECK(l.left.w == 0 || l.left.x + l.left.w <= l.game.x);
        CHECK(l.right.w == 0 || l.right.x >= l.game.x + l.game.w);
      }
}

// COMPANION OPENS AS per screen: the side panel's share and the game's scale beside it, GBA and Game Boy, and held
// upright the companion under the game whatever was picked.
static void opens_as(int w, int h, int panelPercent, int gbaScale, int gbScale) {
  struct view_state s = gba(w, h);
  s.companionOpen = true;
  s.opensAs = VIEW_OPENS_SIDE_RIGHT;
  struct view_layout l;
  view_layout(POCKET_VIEW_WINDOW, &s, &l);
  CHECK(view_panel_width(w, h) == w * panelPercent / 100);
  CHECK(l.scale == gbaScale);
  s.frameW = 160;
  s.frameH = 144;
  view_layout(POCKET_VIEW_BATTLE_WINGS, &s, &l);
  CHECK(l.scale == gbScale && l.game.x + l.game.w <= l.companion.x);
  // The moved-away views are laid out as GAME ONLY.
  struct view_layout plain;
  s.frameW = 240;
  s.frameH = 160;
  view_layout(POCKET_VIEW_WINDOW, &s, &plain);
  for (int v = POCKET_VIEW_SIDE_PANEL; v <= POCKET_VIEW_STEP_BACK; v++) {
    if (v == POCKET_VIEW_WINGS)
      continue;
    view_layout(v, &s, &l);
    CHECK(!memcmp(&l, &plain, sizeof l));
  }
}

static void upright(int w, int h, int scale) {
  for (int o = 0; o < VIEW_OPENS_COUNT; o++) {
    struct view_state s = gba(w, h);
    s.opensAs = o;
    s.companionOpen = true;
    struct view_layout l;
    view_layout(POCKET_VIEW_BATTLE_WINGS, &s, &l);
    if (o == VIEW_OPENS_SECOND_SCREEN) {
      CHECK(l.companionSecond && l.companion.w == 0);
      continue;
    }
    CHECK(l.scale == scale && l.game.y == 0 && centred((struct view_rect){l.game.x, 0, l.game.w, h}, w, h));
    CHECK(l.companion.x == 0 && l.companion.y == l.game.h && l.companion.w == w && l.companion.y + l.companion.h == h);
    CHECK(l.companionFrom == VIEW_FROM_BOTTOM && !l.dim);
    s.companionOpen = false;
    view_layout(POCKET_VIEW_BATTLE_WINGS, &s, &l);
    CHECK(l.companion.w == 0 && !view_has_side(&l));
  }
}

/* OVERWORLD decides the field once set: GAME ONLY with no HUD, SINGLE SCREEN WITH DETAILS (and BOTH SCREENS on one
 * screen) as GAME ONLY with the HUD, WINGS as COMPANION VIEW's WINGS; a battle keeps COMPANION VIEW's look. */
static void overworld(int w, int h) {
  struct view_state s = gba(w, h);
  struct view_layout plain, wings, l;
  view_layout(POCKET_VIEW_WINDOW, &s, &plain);
  view_layout(POCKET_VIEW_WINGS, &s, &wings);
  s.owSet = true;
  for (int v = 0; v < 2; v++) { // whatever COMPANION VIEW says
    int view = v ? POCKET_VIEW_BATTLE_WINGS : POCKET_VIEW_WINDOW;
    s.overworld = VIEW_OW_GAME_ONLY;
    view_layout(view, &s, &l);
    CHECK(!l.hud && !view_has_side(&l) && !memcmp(&l.game, &plain.game, sizeof l.game));
    s.overworld = VIEW_OW_DETAILS;
    view_layout(view, &s, &l);
    CHECK(l.hud && !view_has_side(&l) && !memcmp(&l.game, &plain.game, sizeof l.game));
    s.overworld = VIEW_OW_BOTH;
    view_layout(view, &s, &l);
    CHECK(l.hud && !memcmp(&l.game, &plain.game, sizeof l.game));
    s.overworld = VIEW_OW_WINGS;
    view_layout(view, &s, &l);
    CHECK(!l.hud && view_has_side(&l) && !memcmp(&l.game, &wings.game, sizeof l.game));
    // The game at a whole-number size, the wings either side of it.
    CHECK(l.game.w == 240 * l.scale && l.left.w > 0 && l.right.w > 0 && l.left.x + l.left.w <= l.game.x);
  }
  // A battle: COMPANION VIEW's own look, OVERWORLD or not.
  s.battle = true;
  s.overworld = VIEW_OW_GAME_ONLY;
  struct view_layout fight, before;
  view_layout(POCKET_VIEW_BATTLE_WINGS, &s, &fight);
  s.owSet = false;
  view_layout(POCKET_VIEW_BATTLE_WINGS, &s, &before);
  CHECK(!memcmp(&fight, &before, sizeof fight));
}

static void animation(void) {
  struct view_rect a = {0, 0, 1920, 1080}, b = {240, 60, 1440, 960};
  struct view_rect r = view_rect_lerp(a, b, 0);
  CHECK(r.x == a.x && r.w == a.w);
  r = view_rect_lerp(a, b, 1000);
  CHECK(r.x == b.x && r.y == b.y && r.w == b.w && r.h == b.h);
  r = view_rect_lerp(a, b, 500);
  CHECK(r.w == (a.w + b.w) / 2);
  // Eased: a quarter of the time is less than a quarter of the way.
  r = view_rect_lerp(a, b, 250);
  CHECK(r.x - a.x < (b.x - a.x) / 4);
  // A panel appearing grows from its own middle.
  struct view_rect none = {0, 0, 0, 0}, panel = {0, 0, 240, 1080};
  r = view_rect_lerp(none, panel, 0);
  CHECK(r.w == 0 && r.x == 120);
  r = view_rect_lerp(none, panel, 1000);
  CHECK(r.w == 240 && r.x == 0);
  CHECK(VIEW_ANIMATION_MS == 400);
}

int main(void) {
  overworld(1920, 1080); // 16:9
  overworld(1920, 1200); // 16:10
  overworld(1280, 800);
  // FULL SCREEN: the game never moves for a battle; the cards come up with it, go with the companion or R3, and
  // stay on the screen and clear of the game's middle at 16:9, 16:10 and the Deck, GBA and Game Boy alike.
  {
    static const int sizes[][2] = {{1920, 1080}, {1280, 720}, {1920, 1200}, {1280, 800}, {2560, 1600}};
    static const int frames[][2] = {{240, 160}, {160, 144}};
    for (int i = 0; i < 5; i++)
      for (int f = 0; f < 2; f++) {
        struct view_state s = gba(sizes[i][0], sizes[i][1]);
        s.frameW = frames[f][0];
        s.frameH = frames[f][1];
        struct view_layout walk, fight;
        view_layout(POCKET_VIEW_FULL_SCREEN, &s, &walk);
        s.battle = true;
        view_layout(POCKET_VIEW_FULL_SCREEN, &s, &fight);
        CHECK(!walk.cards && fight.cards);
        CHECK(!memcmp(&walk.game, &fight.game, sizeof walk.game));
        CHECK(!view_has_side(&fight));
        struct battle_cards_place p;
        battle_cards_place(s.screenW, s.screenH, fight.game, false, &p);
        struct battle_card_info full = {.foe = "X", .maxHp = 1, .kind = {"A", "B"}, .hint = "H", .moves = 4};
        float g0 = (float)fight.game.y, gh = (float)fight.game.h;
        CHECK(p.w >= 8 * p.em);
        CHECK(p.x[0] >= 0 && p.x[1] + p.w <= s.screenW && p.x[0] + p.w <= p.x[1]);
        CHECK(p.side != p.compact);
        for (int k = 0; k < 2; k++)
          CHECK(p.y[k] >= 0 && p.y[k] + battle_cards_moves_em(&full) * p.em <= s.screenH);
        // Never over the game's middle third.
        CHECK(p.x[0] + p.w <= fight.game.x + fight.game.w / 3.f);
        CHECK(p.x[1] >= fight.game.x + fight.game.w * 2 / 3.f);
        if (p.side)
          CHECK(p.x[0] + p.w <= fight.game.x && p.x[1] >= fight.game.x + fight.game.w);
        else {
          // Over the game: the foe's card under the foe's box and above the text box, the moves' card above your
          // box (right of the middle, from 46% down).
          CHECK(p.y[0] >= g0 + gh * 0.38f && p.y[0] + battle_cards_foe_em(&full, true) * p.em <= g0 + gh * 0.70f);
          CHECK(p.y[1] + battle_cards_moves_em(&full) * p.em <= g0 + gh * 0.46f);
        }
        // BATTLE BUTTONS reach into the right bar: the moves' card goes under the foe's in the left one.
        struct battle_cards_place pb;
        battle_cards_place(s.screenW, s.screenH, fight.game, true, &pb);
        if (pb.side)
          CHECK(pb.movesUnder && pb.x[1] == pb.x[0] &&
                pb.y[0] + (battle_cards_foe_em(&full, false) + 0.6f + battle_cards_moves_em(&full)) * pb.em <= s.screenH);
        s.cardsHidden = true;
        view_layout(POCKET_VIEW_FULL_SCREEN, &s, &fight);
        CHECK(!fight.cards);
        s.cardsHidden = false;
        s.companionOpen = true;
        view_layout(POCKET_VIEW_FULL_SCREEN, &s, &fight);
        CHECK(!fight.cards && fight.companion.w > 0 && fight.dim);
      }
    CHECK(!strcmp(battle_cards_word(200), "Strong") && !strcmp(battle_cards_word(50), "Weak"));
    CHECK(!strcmp(battle_cards_word(0), "No effect") && !*battle_cards_word(100) && !*battle_cards_word(-1));
  }
  // WING ROOM: BALANCED keeps GBA 6x with 240 px wings on 1080p and 1200p, WINGS FIRST gives the wings 320+.
  {
    static const int sizes[][3] = {{1920, 1080, 6}, {1920, 1200, 6}, {2560, 1600, 8}};
    for (int i = 0; i < 3; i++) {
      struct view_state s = gba(sizes[i][0], sizes[i][1]);
      s.battle = true;
      struct view_layout l;
      s.wingRoom = VIEW_WING_ROOM_BALANCED;
      view_layout(POCKET_VIEW_BATTLE_WINGS, &s, &l);
      CHECK(l.scale == sizes[i][2] && l.left.w >= sizes[i][0] / 8 && l.right.w >= sizes[i][0] / 8);
      s.wingRoom = VIEW_WING_ROOM_WINGS_FIRST;
      view_layout(POCKET_VIEW_BATTLE_WINGS, &s, &l);
      CHECK(l.left.w * 6 >= sizes[i][0] && l.right.w * 6 >= sizes[i][0] && l.scale < sizes[i][2]);
      // STRETCH: never more than VIEW_STRETCH_PERCENT past the game's shape, and inside the room.
      s.stretch = true;
      view_layout(POCKET_VIEW_BATTLE_WINGS, &s, &l);
      CHECK(l.game.w * 100 <= 240 * l.scale * (100 + VIEW_STRETCH_PERCENT));
      CHECK(l.game.h * 100 <= 160 * l.scale * (100 + VIEW_STRETCH_PERCENT));
      CHECK(l.game.h <= sizes[i][1] && centred(l.game, sizes[i][0], sizes[i][1]));
    }
    // AUTO: WINGS FIRST only when the game still fills 80% of the height.
    CHECK(view_wing_room_pick(VIEW_WING_ROOM_AUTO, 1920, 1080, 240, 160) == VIEW_WING_ROOM_BALANCED);  // 5x: 74%
    CHECK(view_wing_room_pick(VIEW_WING_ROOM_AUTO, 1920, 1080, 160, 144) == VIEW_WING_ROOM_WINGS_FIRST); // 7x: 93%
    CHECK(view_wing_room_pick(VIEW_WING_ROOM_GAME_FIRST, 1920, 1080, 160, 144) == VIEW_WING_ROOM_GAME_FIRST);
    CHECK(view_wing_room_pick(9, 1920, 1080, 240, 160) == VIEW_WING_ROOM_BALANCED);
    puts("PASS wing room and stretch");
  }

  battle_wings(1920, 1080, 6, true);  // ROG Ally: 1440x960, 60 rows over and under (VIEW_STRIP_MIN_PX 48)
  battle_wings(1280, 720, 4, false);  // 960x640, 40 rows: too little for a bar
  battle_wings(1920, 1200, 6, true);  // Legion Go 2, OneXPlayer: 120 rows each side
  battle_wings(2560, 1600, 8, true);  // Legion Go: 1920x1280
  battle_wings(1280, 800, 4, true);   // Steam Deck: 960x640
  battle_wings(2560, 1440, 8, true);  // 1440p: 1920x1280, 80 rows each side
  battle_wings(3840, 2160, 12, true); // 4K: 2880x1920, 120 rows each side, as 1080p's 6x doubled
  const int screens[][2] = {{1920, 1080}, {1920, 1200}, {2560, 1600}, {1280, 800}, {2560, 1440}, {3840, 2160}};
  for (int i = 0; i < 6; i++)
    every_view(screens[i][0], screens[i][1]);
  every_view(2400, 1080); // a phone held sideways
  opens_as(1920, 1080, 42, 4, 6); // 16:9: GBA 6x drops to 4x beside the panel
  opens_as(1920, 1200, 46, 4, 6); // 16:10
  opens_as(2400, 1080, 42, 5, 7); // a phone sideways (20:9)
  opens_as(2560, 1600, 46, 5, 8); // a tablet sideways
  opens_as(1280, 800, 46, 2, 4);  // Steam Deck
  upright(1080, 2400, 4);         // a phone upright: the game 960x640 on top
  upright(1600, 2560, 6);         // a tablet upright
  puts("PASS companion opens as");
  animation();
  CHECK(view_fit_scale(10, 10, 240, 160) == 1);
  CHECK(view_fit_scale(3840, 2160, 240, 160) == 13 && view_fit_scale(3840, 2160, 160, 144) == 15);
  default_window();
  if (failures) {
    fprintf(stderr, "FAIL view layout: %d\n", failures);
    return 1;
  }
  printf("PASS view layout: every view with every COMPANION OPENS AS on 7 screens (4K too), upright, first window size\n");
  return 0;
}
