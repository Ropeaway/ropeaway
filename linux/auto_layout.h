/* AUTO layout: what a game is shown as when the player hasn't picked a layout by hand at any level (Global, console
 * profile, this game). Pure: from the game type, the kind of device it plays on and what the game supports, the picks
 * for COMPANION OPENS AS, OVERWORLD, BATTLE, EXPAND, DS LAYOUT, 3DS LAYOUT and the fan game view. No SDL, nothing
 * read from disk; tested by test_auto_layout.c. The Android app has the same table, ids and words in
 * companion/AutoLayout.kt (AutoLayoutTest): change one, change the other.
 * GPL-3.0, see ../NOTICE.
 *
 * The table (rows: game type; columns: device):
 *
 *            phone sideways        tablet sideways        upright          two screens       TV
 *   GBA      battle wings, EXPAND  battle wings, EXPAND   under the game   second screen     full screen cards, EXPAND
 *   GB/GBC   wings                 wings                  under the game   second screen     wings
 *   NDS      TOUCH IN WING         LARGE + SMALL          STACKED          bottom screen     WINGS
 *                                  (ONE SCREEN if followed)
 *   3DS      BOTH SCREENS          BOTH SCREENS           STACKED          bottom screen     ONE SCREEN
 *            (TOUCH IN WING, Gen 6/7)  (WINGS, Gen 6/7)
 *   Fan RPG  wings                 wings                  full width       second screen     full screen
 *
 * When the game can't do the pick:
 *   - no EXPAND known (GBA): ORIGINAL, with wings beside it.
 *   - the companion can't read the game: no wings, the companion as an overlay (or the game alone).
 *   - a DS game whose touch-screen moments aren't followed: never ONE SCREEN, the touch screen always in view.
 *   - a 3DS title the companion doesn't know: no wings.
 *   - a fan game with no companion: the game full screen, panel only.
 *
 * A two-screen DS or 3DS game keeps its touch screen on the bottom screen and plays only its top one on the main
 * screen: DS LAYOUT and 3DS LAYOUT say ONE SCREEN there, for that screen. Battle wings on a DS or 3DS game only where
 * its main screen shows one screen; with both on it, the full screen cards. */
#ifndef POCKET_AUTO_LAYOUT_H
#define POCKET_AUTO_LAYOUT_H
#include <stdbool.h>

/* The game types (the console profiles). */
enum auto_game { AUTO_GAME_GBA, AUTO_GAME_GB, AUTO_GAME_NDS, AUTO_GAME_3DS, AUTO_GAME_FAN, AUTO_GAMES };

/* The kinds of device a game plays on (auto_device_detect). */
enum auto_device {
  AUTO_DEVICE_PHONE,       // a phone held sideways (about 20:9)
  AUTO_DEVICE_TABLET,      // a tablet held sideways (16:10), or a desktop window about that shape
  AUTO_DEVICE_UPRIGHT,     // held upright: taller than wide
  AUTO_DEVICE_TWO_SCREENS, // a second screen the game uses (a Thor or an RP Duo with SINGLE SCREEN off)
  AUTO_DEVICE_TV,          // the game on an external display, played with a controller (DOCKED's AUTO rule)
  AUTO_DEVICES
};

/* What the game supports. */
struct auto_support {
  bool expand;         // GBA: EXPAND knows this game (it can be shown wide)
  bool companionReads; // the companion reads this game (its support isn't "unsupported")
  bool dsFollowed;     // NDS: its touch-screen moments are followed (the touch screen can float in when wanted)
  bool dsPieces;       // NDS: DsPieces knows its touch screens. Kept for TOUCH PIECES, which AUTO doesn't pick yet
  bool n3dsGen6;       // 3DS: the title is one N3dsGen6 knows (Gen 6 / 7)
  bool fanCompanion;   // fan RPG: it has a companion
};

/* COMPANION OPENS AS (task 39's ids, in its order). UNDER THE GAME isn't a choice: held upright, the companion sits
 * under the game whatever the setting says. */
enum auto_opens_as {
  AUTO_OPENS_SIDE_PANEL_RIGHT,
  AUTO_OPENS_SIDE_PANEL_LEFT,
  AUTO_OPENS_OVERLAY,
  AUTO_OPENS_FULL_SCREEN,
  AUTO_OPENS_SECOND_SCREEN,
  AUTO_OPENS_UNDER_GAME,
  AUTO_OPENS_COUNT
};

/* OVERWORLD (task 40's ids). */
enum auto_overworld {
  AUTO_OVERWORLD_GAME_ONLY,
  AUTO_OVERWORLD_SINGLE_SCREEN_DETAILS,
  AUTO_OVERWORLD_WINGS,
  AUTO_OVERWORLD_BOTH_SCREENS,
  AUTO_OVERWORLD_COUNT
};

/* BATTLE (task 41's ids). */
enum auto_battle { AUTO_BATTLE_WINGS, AUTO_BATTLE_FULL_SCREEN_CARDS, AUTO_BATTLE_SAME_AS_OVERWORLD, AUTO_BATTLE_COUNT };

/* DS LAYOUT, by the Android app's saved ids (companion/DsLayoutSettings.kt DsLayout); the desktop saves other numbers
 * (dsperate/ds_layout.h DSL_*): auto_ds_desktop. AUTO_NONE: not a DS game. */
#define AUTO_NONE (-1)
enum auto_ds {
  AUTO_DS_ONE_SCREEN = 0,
  AUTO_DS_SIDE_BY_SIDE = 1,
  AUTO_DS_LARGE_SMALL = 2,
  AUTO_DS_PICTURE_IN_PICTURE = 3,
  AUTO_DS_STACKED = 4,
  AUTO_DS_TOUCH_IN_WING = 5,
  AUTO_DS_WINGS = 6,
  AUTO_DS_TOUCH_PIECES = 7,
  AUTO_DS_COUNT = 8
};

/* 3DS LAYOUT: the same numbers on both apps (n3ds/n3ds_layout.h L_*, n3ds/N3dsScreenLayout.kt). */
enum auto_3ds {
  AUTO_3DS_BOTH_SCREENS = 0,
  AUTO_3DS_ONE_SCREEN = 1,
  AUTO_3DS_PICTURE_IN_PICTURE = 2,
  AUTO_3DS_LARGE_SMALL = 3,
  AUTO_3DS_STACKED = 4,
  AUTO_3DS_SIDE_BY_SIDE = 5,
  AUTO_3DS_TOUCH_IN_WING = 6,
  AUTO_3DS_WINGS = 7,
  AUTO_3DS_COUNT = 8
};

/* The fan game view (Android fangame/FanLayout.kt FanView, keys "wings", "full", "panel"; the desktop's pc_game). */
enum auto_fan { AUTO_FAN_WINGS, AUTO_FAN_FULL_SCREEN, AUTO_FAN_PANEL, AUTO_FAN_COUNT };

/* What the game lacked that the picks went around (auto_picks.fellBack). */
enum {
  AUTO_FELL_NO_EXPAND = 1 << 0,
  AUTO_FELL_NO_COMPANION_READ = 1 << 1,
  AUTO_FELL_NOT_FOLLOWED = 1 << 2,
  AUTO_FELL_NO_3DS_TITLE = 1 << 3,
  AUTO_FELL_NO_FAN_COMPANION = 1 << 4,
};

struct auto_picks {
  int opensAs;   // enum auto_opens_as
  int overworld; // enum auto_overworld
  int battle;    // enum auto_battle
  bool expand;   // EXPAND on (else ORIGINAL)
  int ds;        // enum auto_ds, or AUTO_NONE
  int n3ds;      // enum auto_3ds, or AUTO_NONE
  int fan;       // enum auto_fan, or AUTO_NONE
  int fellBack;  // AUTO_FELL_* bits
};

/* What the device-class detector looks at. w x h: the game's screen in pixels as it's held now. smallestDp: Android's
 * smallest screen width in dp (0 on the desktop: the shape decides). secondScreen: the game has a second screen to
 * use (Android: Screens.forGame isn't null). gameOnExternal: the game's own screen is an external display
 * (Screens.isExternal; the desktop: docked_screen's external). controller: a game controller is connected. */
struct auto_device_signals {
  int w, h;
  int smallestDp;
  bool secondScreen;
  bool gameOnExternal;
  bool controller;
};

/* A tablet from this smallest width in dp; without one, a screen narrower than 19:10 (16:10, 16:9) is a tablet's. */
#define AUTO_TABLET_DP 600
#define AUTO_PHONE_ASPECT_X100 190

static inline int auto_device_detect(struct auto_device_signals s) {
  // DOCKED's AUTO rule (docked.h): a TV or monitor with a controller.
  if (s.gameOnExternal && s.controller)
    return AUTO_DEVICE_TV;
  if (s.secondScreen)
    return AUTO_DEVICE_TWO_SCREENS;
  if (s.h > s.w)
    return AUTO_DEVICE_UPRIGHT;
  if (s.smallestDp > 0)
    return s.smallestDp >= AUTO_TABLET_DP ? AUTO_DEVICE_TABLET : AUTO_DEVICE_PHONE;
  if (s.h <= 0)
    return AUTO_DEVICE_TABLET;
  return (long)s.w * 100 >= (long)s.h * AUTO_PHONE_ASPECT_X100 ? AUTO_DEVICE_PHONE : AUTO_DEVICE_TABLET;
}

/* The game's main screen shows one console screen (the DS's or 3DS's top one alone, or a one-screen console). */
static inline bool auto_one_screen_ds(int ds) { return ds == AUTO_DS_ONE_SCREEN || ds == AUTO_DS_WINGS; }
static inline bool auto_one_screen_3ds(int l) { return l == AUTO_3DS_ONE_SCREEN || l == AUTO_3DS_WINGS; }

static inline struct auto_picks auto_layout_resolve(int game, int device, struct auto_support s) {
  struct auto_picks p = {AUTO_OPENS_SIDE_PANEL_RIGHT, AUTO_OVERWORLD_SINGLE_SCREEN_DETAILS, AUTO_BATTLE_WINGS, false,
                         AUTO_NONE, AUTO_NONE, AUTO_NONE, 0};
  if (game < 0 || game >= AUTO_GAMES)
    game = AUTO_GAME_GBA;
  if (device < 0 || device >= AUTO_DEVICES)
    device = AUTO_DEVICE_TABLET;
  const bool upright = device == AUTO_DEVICE_UPRIGHT, two = device == AUTO_DEVICE_TWO_SCREENS;

  // Whether the companion has anything to show for this game.
  bool reads = s.companionReads;
  if (game == AUTO_GAME_3DS) {
    if (!s.n3dsGen6)
      p.fellBack |= AUTO_FELL_NO_3DS_TITLE;
    reads = reads && s.n3dsGen6;
  } else if (game == AUTO_GAME_FAN) {
    reads = s.fanCompanion;
    if (!reads)
      p.fellBack |= AUTO_FELL_NO_FAN_COMPANION;
  }
  if (!s.companionReads && game != AUTO_GAME_FAN)
    p.fellBack |= AUTO_FELL_NO_COMPANION_READ;

  // COMPANION OPENS AS: under the game upright, on the second screen with two, an overlay over a game it can't read.
  if (upright)
    p.opensAs = AUTO_OPENS_UNDER_GAME;
  else if (two)
    p.opensAs = AUTO_OPENS_SECOND_SCREEN;
  else if (!reads)
    p.opensAs = AUTO_OPENS_OVERLAY;

  switch (game) {
  case AUTO_GAME_GBA:
    if (!upright) {
      p.expand = s.expand;
      if (!s.expand)
        p.fellBack |= AUTO_FELL_NO_EXPAND;
    }
    // ORIGINAL leaves room beside the game: wings in it.
    p.overworld = !reads ? AUTO_OVERWORLD_GAME_ONLY
                  : (!upright && !s.expand) ? AUTO_OVERWORLD_WINGS
                                            : AUTO_OVERWORLD_SINGLE_SCREEN_DETAILS;
    p.battle = (upright || !reads)             ? AUTO_BATTLE_SAME_AS_OVERWORLD
               : device == AUTO_DEVICE_TV ? AUTO_BATTLE_FULL_SCREEN_CARDS
                                          : AUTO_BATTLE_WINGS;
    break;

  case AUTO_GAME_GB:
    p.overworld = !reads ? AUTO_OVERWORLD_GAME_ONLY : upright ? AUTO_OVERWORLD_SINGLE_SCREEN_DETAILS : AUTO_OVERWORLD_WINGS;
    p.battle = (upright || !reads) ? AUTO_BATTLE_SAME_AS_OVERWORLD : AUTO_BATTLE_WINGS;
    break;

  case AUTO_GAME_NDS: {
    if (!s.dsFollowed)
      p.fellBack |= AUTO_FELL_NOT_FOLLOWED;
    int ds;
    switch (device) {
    case AUTO_DEVICE_PHONE: ds = AUTO_DS_TOUCH_IN_WING; break;
    case AUTO_DEVICE_TABLET: ds = s.dsFollowed ? AUTO_DS_ONE_SCREEN : AUTO_DS_LARGE_SMALL; break;
    case AUTO_DEVICE_UPRIGHT: ds = AUTO_DS_STACKED; break;
    case AUTO_DEVICE_TWO_SCREENS: ds = AUTO_DS_ONE_SCREEN; break; // the touch screen on the bottom screen
    default: ds = s.dsFollowed ? AUTO_DS_WINGS : AUTO_DS_TOUCH_IN_WING; break; // TV
    }
    if (!reads) {
      // No companion panels in the wings.
      if (ds == AUTO_DS_TOUCH_IN_WING)
        ds = AUTO_DS_LARGE_SMALL;
      else if (ds == AUTO_DS_WINGS)
        ds = AUTO_DS_ONE_SCREEN;
    }
    // ONE SCREEN can't bring in a touch screen it doesn't follow: keep it small in the corner (DsLayout.forGame).
    if (!two && ds == AUTO_DS_ONE_SCREEN && !s.dsFollowed)
      ds = AUTO_DS_PICTURE_IN_PICTURE;
    p.ds = ds;
    // EXPAND where it knows the cart and the game isn't held upright, as for a GBA game.
    if (!upright) {
      p.expand = s.expand;
      if (!s.expand)
        p.fellBack |= AUTO_FELL_NO_EXPAND;
    }
    p.overworld = two                       ? AUTO_OVERWORLD_BOTH_SCREENS
                  : ds == AUTO_DS_WINGS     ? AUTO_OVERWORLD_WINGS
                  : ds == AUTO_DS_ONE_SCREEN ? (reads ? AUTO_OVERWORLD_SINGLE_SCREEN_DETAILS : AUTO_OVERWORLD_GAME_ONLY)
                                            : AUTO_OVERWORLD_BOTH_SCREENS;
    p.battle = (upright || !reads)               ? AUTO_BATTLE_SAME_AS_OVERWORLD
               : (two || auto_one_screen_ds(ds)) ? AUTO_BATTLE_WINGS
                                                 : AUTO_BATTLE_FULL_SCREEN_CARDS;
    break;
  }

  case AUTO_GAME_3DS: {
    int l;
    switch (device) {
    case AUTO_DEVICE_PHONE: l = reads ? AUTO_3DS_TOUCH_IN_WING : AUTO_3DS_BOTH_SCREENS; break;
    case AUTO_DEVICE_TABLET: l = reads ? AUTO_3DS_WINGS : AUTO_3DS_BOTH_SCREENS; break;
    case AUTO_DEVICE_UPRIGHT: l = AUTO_3DS_STACKED; break;
    default: l = AUTO_3DS_ONE_SCREEN; break; // two screens (the touch screen on the bottom one), TV
    }
    p.n3ds = l;
    p.overworld = two                       ? AUTO_OVERWORLD_BOTH_SCREENS
                  : l == AUTO_3DS_WINGS      ? AUTO_OVERWORLD_WINGS
                  : l == AUTO_3DS_ONE_SCREEN ? (reads ? AUTO_OVERWORLD_SINGLE_SCREEN_DETAILS : AUTO_OVERWORLD_GAME_ONLY)
                                             : AUTO_OVERWORLD_BOTH_SCREENS;
    p.battle = (upright || !reads)               ? AUTO_BATTLE_SAME_AS_OVERWORLD
               : (two || auto_one_screen_3ds(l)) ? AUTO_BATTLE_WINGS
                                                 : AUTO_BATTLE_FULL_SCREEN_CARDS;
    break;
  }

  default: // AUTO_GAME_FAN
    p.fan = !reads ? AUTO_FAN_PANEL
            : (device == AUTO_DEVICE_PHONE || device == AUTO_DEVICE_TABLET) ? AUTO_FAN_WINGS
                                                                              : AUTO_FAN_FULL_SCREEN;
    p.overworld = p.fan == AUTO_FAN_WINGS ? AUTO_OVERWORLD_WINGS : AUTO_OVERWORLD_GAME_ONLY;
    // FULL SCREEN brings the wings back in a battle.
    p.battle = (upright || !reads) ? AUTO_BATTLE_SAME_AS_OVERWORLD : AUTO_BATTLE_WINGS;
    break;
  }
  return p;
}

/* The words, as the settings show them (the same on Android). */
static inline const char *auto_game_name(int v) {
  static const char *const n[AUTO_GAMES] = {"GBA", "GB / GBC", "NDS", "3DS", "FAN RPG"};
  return v >= 0 && v < AUTO_GAMES ? n[v] : "";
}
static inline const char *auto_device_name(int v) {
  static const char *const n[AUTO_DEVICES] = {"PHONE SIDEWAYS", "TABLET SIDEWAYS", "UPRIGHT", "TWO SCREENS", "TV"};
  return v >= 0 && v < AUTO_DEVICES ? n[v] : "";
}
static inline const char *auto_opens_as_name(int v) {
  static const char *const n[AUTO_OPENS_COUNT] = {"SIDE PANEL, RIGHT", "SIDE PANEL, LEFT", "OVERLAY",
                                                  "FULL SCREEN",       "SECOND SCREEN",    "UNDER THE GAME"};
  return v >= 0 && v < AUTO_OPENS_COUNT ? n[v] : "";
}
static inline const char *auto_overworld_name(int v) {
  static const char *const n[AUTO_OVERWORLD_COUNT] = {"GAME ONLY", "SINGLE SCREEN WITH DETAILS", "WINGS",
                                                      "BOTH SCREENS"};
  return v >= 0 && v < AUTO_OVERWORLD_COUNT ? n[v] : "";
}
static inline const char *auto_battle_name(int v) {
  static const char *const n[AUTO_BATTLE_COUNT] = {"BATTLE WINGS", "FULL SCREEN CARDS", "SAME AS OVERWORLD"};
  return v >= 0 && v < AUTO_BATTLE_COUNT ? n[v] : "";
}
static inline const char *auto_ds_name(int v) {
  static const char *const n[AUTO_DS_COUNT] = {"ONE SCREEN", "SIDE BY SIDE",  "LARGE + SMALL", "PICTURE IN PICTURE",
                                               "STACKED",    "TOUCH IN WING", "WINGS",         "TOUCH PIECES"};
  return v >= 0 && v < AUTO_DS_COUNT ? n[v] : "";
}
static inline const char *auto_3ds_name(int v) {
  static const char *const n[AUTO_3DS_COUNT] = {"BOTH SCREENS", "ONE SCREEN",   "PICTURE IN PICTURE", "LARGE + SMALL",
                                                "STACKED",      "SIDE BY SIDE", "TOUCH IN WING",      "WINGS"};
  return v >= 0 && v < AUTO_3DS_COUNT ? n[v] : "";
}
static inline const char *auto_fan_name(int v) {
  static const char *const n[AUTO_FAN_COUNT] = {"WINGS", "FULL SCREEN", "PANEL ONLY"};
  return v >= 0 && v < AUTO_FAN_COUNT ? n[v] : "";
}

/* An auto_ds as the desktop's DS LAYOUT number (dsperate/ds_layout.h: DSL_ONE 0, DSL_PIP 1, DSL_WING 2, DSL_STACKED 3,
 * DSL_SIDE 4, DSL_LARGE 5, DSL_WINGS 6, DSL_SPLIT 7, TOUCH PIECES). AUTO_NONE stays AUTO_NONE. */
static inline int auto_ds_desktop(int ds) {
  static const int d[AUTO_DS_COUNT] = {0, 4, 5, 1, 3, 2, 6, 7};
  return ds >= 0 && ds < AUTO_DS_COUNT ? d[ds] : AUTO_NONE;
}
#endif
