/* COMPANION VIEW and COMPANION OPENS AS: where the game, the companion and the
 * side panels go on a 16:9 / 16:10 screen. COMPANION VIEW says what shows while
 * the companion is closed (wings, cards, the game alone), COMPANION OPENS AS where
 * the open companion goes. Pure arithmetic, no SDL, tested by test_view_layout.c.
 * GPL-3.0, see ../NOTICE.
 *
 * Every rectangle is in screen pixels. The game's picture always sits at a
 * whole-number scale and stays centred in the room it has: beside a side panel,
 * in what the panel leaves. */
#ifndef POCKET_VIEW_LAYOUT_H
#define POCKET_VIEW_LAYOUT_H
#include <stdbool.h>

/* In enum pd_companion_view's order (SETTINGS > COMPANION VIEW), main.c checks. */
enum pocket_view {
  POCKET_VIEW_BATTLE_WINGS, // walking: EXPAND full screen; battle: wings
  POCKET_VIEW_WINDOW,       // GAME ONLY: the game full screen
  POCKET_VIEW_SIDE_PANEL,   // moved to COMPANION OPENS AS (SIDE PANEL, RIGHT): laid out as GAME ONLY
  POCKET_VIEW_WINGS,        // party left, map or battle right, all the time
  POCKET_VIEW_GLASS_DRAWER, // moved to COMPANION OPENS AS (the side panel's GLASS look): as GAME ONLY
  POCKET_VIEW_STEP_BACK,    // moved to COMPANION OPENS AS (SIDE PANEL, RIGHT): as GAME ONLY
  POCKET_VIEW_FULL_SCREEN,  // the game always full screen; a battle gets the look's cards (battle_cards.c) over it
  POCKET_VIEWS,
};

/* COMPANION OPENS AS, in enum pd_opens_as's order (auto_layout.h's AUTO_OPENS_* too). UNDER THE GAME is AUTO's pick
 * on a screen held upright, and what any choice does there. */
enum view_opens {
  VIEW_OPENS_SIDE_RIGHT,
  VIEW_OPENS_SIDE_LEFT,
  VIEW_OPENS_OVERLAY,
  VIEW_OPENS_FULL_SCREEN,
  VIEW_OPENS_SECOND_SCREEN,
  VIEW_OPENS_UNDER_GAME,
  VIEW_OPENS_COUNT,
};

/* Where the opening companion comes in from. */
enum view_from { VIEW_FROM_MIDDLE, VIEW_FROM_RIGHT, VIEW_FROM_LEFT, VIEW_FROM_BOTTOM };

struct view_rect {
  int x, y, w, h;
};

/* What the host knows this frame. */
struct view_state {
  int screenW, screenH; // the window's pixels
  int frameW, frameH;   // the game's own picture: 240x160 (GBA), 160x144 (GB)
  bool companionOpen;   // the companion has the buttons (the game waits)
  bool battle;          // a battle is on
  bool panelLocked;     // a side panel stays beside the game, closed too (the game plays beside it)
  int wingRoom;         // WING ROOM: VIEW_WING_ROOM_* (0, GAME FIRST, is the old layout)
  bool stretch;         // STRETCH: the game may lose its shape by up to VIEW_STRETCH_PERCENT to fill its room
  bool cardsHidden;     // FULL SCREEN CARDS: HIDE CARDS put the battle cards away
  int opensAs;          // COMPANION OPENS AS: a VIEW_OPENS_*
  bool panelGlass;      // a side panel's GLASS look: see-through over the game, which keeps its size
  bool owSet;           // OVERWORLD decides what shows off a battle (else COMPANION VIEW does, as before) ...
  int overworld;        // ... a VIEW_OW_*: GAME ONLY (no HUD), DETAILS (the HUD), WINGS, BOTH (as DETAILS here)
  bool btSet;           // BATTLE decides what shows in a battle (else COMPANION VIEW does, as before) ...
  int battleLook;       // ... a VIEW_BT_*: BATTLE WINGS, FULL SCREEN CARDS, SAME AS OVERWORLD
};

/* BATTLE, in enum pd_battle's order (pd_battle.h). */
enum view_battle { VIEW_BT_WINGS, VIEW_BT_CARDS, VIEW_BT_SAME, VIEW_BT_COUNT };

/* OVERWORLD, in enum pd_overworld's order (pd_overworld.h). Battles go by BATTLE (view_battle). */
enum view_overworld { VIEW_OW_GAME_ONLY, VIEW_OW_DETAILS, VIEW_OW_WINGS, VIEW_OW_BOTH, VIEW_OW_COUNT };

struct view_layout {
  struct view_rect game; // the game's own picture (EXPAND's window, when on, is centred on it at `scale`)
  int scale;             // its whole-number scale
  bool expand;           // EXPAND may fill the screen around it (when the game supports it)
  bool hud;              // the overworld HUD may show
  bool dim;              // dim the game (a companion over it)
  struct view_rect left, right;     // the side panels: party / battle or map (w = 0: none)
  struct view_rect top, bottom;     // the info strips above and below the game (h = 0: none)
  struct view_rect companion;       // the full companion (w = 0: closed)
  bool companionGlass;              // drawn see-through (a side panel's GLASS look)
  bool companionSlides;             // enters from its edge (companionFrom), not from its middle
  int companionFrom;                // a VIEW_FROM_*
  bool companionSecond;             // SECOND SCREEN: the companion is on the other display (companion.w = 0 here)
  bool cards;                       // FULL SCREEN: the battle cards show
};

/* The share of the screen's width each wing keeps at least (BATTLE WINGS, WINGS). */
#define VIEW_WING_MIN_PERCENT 12
// WING ROOM: each wing's least share of the width, per mille. GAME FIRST keeps the old 12%; BALANCED about 240 px at
// 1920 wide (GBA 6x on 1080p and 1200p); WINGS FIRST about 320 px there.
// AUTO (the default): WINGS FIRST when the game it leaves still fills VIEW_WING_ROOM_AUTO_PERCENT of the screen's
// height (a Game Boy game on 16:9, most games on 16:10), else BALANCED.
enum { VIEW_WING_ROOM_GAME_FIRST, VIEW_WING_ROOM_BALANCED, VIEW_WING_ROOM_WINGS_FIRST, VIEW_WING_ROOM_AUTO,
       VIEW_WING_ROOMS };
#define VIEW_WING_ROOM_AUTO_PERCENT 80
int view_wing_room_pick(int room, int screenW, int screenH, int frameW, int frameH);
#define VIEW_STRETCH_PERCENT 5
int view_wing_room_permille(int room);
/* Strips go above and below the game only when that many percent of the height is free each side. */
#define VIEW_STRIP_MIN_PERCENT 8
#define VIEW_STRIP_MIN_PX 48 // or this much room, whichever is less: a 16:9 screen's ~5% is enough for a bar
/* A side panel's share of the screen's width: on 16:9 and wider, else (16:10, 4:3). */
#define VIEW_PANEL_PERCENT_WIDE 42
#define VIEW_PANEL_PERCENT 46
/* Held upright: the game's share of the height at most, the companion under it. */
#define VIEW_UNDER_GAME_PERCENT 55
/* How long a size change animates, in milliseconds. */
#define VIEW_ANIMATION_MS 400

/* The window's first size (not full screen, no POCKET_WINDOW): baseW x baseH grown by the display's scale (dpi / 96,
 * Windows' 100% being 96; 0 = unknown, as 1) in quarter steps, so a 4K screen at 150% or 200% gets a window as big
 * to the eye as 1080p at 100% does, never smaller than the base and never past 90% of the desktop (deskW x deskH,
 * 0 = unknown), keeping its shape. */
void view_default_window(int baseW, int baseH, float dpi, int deskW, int deskH, int *w, int *h);
/* The largest whole scale for a frameW x frameH game in w x h; at least 1. */
int view_fit_scale(int w, int h, int frameW, int frameH);
/* The largest whole scale leaving at least minPercent of the width free on each side. */
int view_wing_scale(int screenW, int screenH, int frameW, int frameH, int minPercent);
/* A side panel's width on a screen sw x sh. */
int view_panel_width(int sw, int sh);
/* The layout of VIEW for STATE. */
void view_layout(int view, const struct view_state *state, struct view_layout *out);
/* A rectangle t of the way (0..1000) from A to B, eased in and out. */
struct view_rect view_rect_lerp(struct view_rect a, struct view_rect b, int t);
/* The whole layout t of the way (0..1000) from A to B (rectangles only; flags are B's). */
void view_layout_lerp(const struct view_layout *a, const struct view_layout *b, int t, struct view_layout *out);
#endif
