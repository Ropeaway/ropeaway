/* AUTO layout (auto_layout.h): every cell of the table, every fallback, the device-class detector and the words.
 * The Android app's AutoLayoutTest checks the same cells. */
#include "auto_layout.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static const struct auto_support ALL = {true, true, true, true, true, true};

static struct auto_picks pick(int game, int device) { return auto_layout_resolve(game, device, ALL); }

static void expect(struct auto_picks p, int opensAs, int overworld, int battle, bool expand, int ds, int n3ds, int fan) {
  assert(p.opensAs == opensAs);
  assert(p.overworld == overworld);
  assert(p.battle == battle);
  assert(p.expand == expand);
  assert(p.ds == ds);
  assert(p.n3ds == n3ds);
  assert(p.fan == fan);
}

enum { R = AUTO_OPENS_SIDE_PANEL_RIGHT, OV = AUTO_OPENS_OVERLAY, SS = AUTO_OPENS_SECOND_SCREEN, UG = AUTO_OPENS_UNDER_GAME };
enum { GO = AUTO_OVERWORLD_GAME_ONLY, SD = AUTO_OVERWORLD_SINGLE_SCREEN_DETAILS, WI = AUTO_OVERWORLD_WINGS, BS = AUTO_OVERWORLD_BOTH_SCREENS };
enum { BW = AUTO_BATTLE_WINGS, FC = AUTO_BATTLE_FULL_SCREEN_CARDS, SO = AUTO_BATTLE_SAME_AS_OVERWORLD };
#define N AUTO_NONE

static void table(void) {
  // GBA: battle wings with EXPAND sideways, the companion under the game upright, on the second screen with two,
  // full screen cards on a TV.
  expect(pick(AUTO_GAME_GBA, AUTO_DEVICE_PHONE), R, SD, BW, true, N, N, N);
  expect(pick(AUTO_GAME_GBA, AUTO_DEVICE_TABLET), R, SD, BW, true, N, N, N);
  expect(pick(AUTO_GAME_GBA, AUTO_DEVICE_UPRIGHT), UG, SD, SO, false, N, N, N);
  expect(pick(AUTO_GAME_GBA, AUTO_DEVICE_TWO_SCREENS), SS, SD, BW, true, N, N, N);
  expect(pick(AUTO_GAME_GBA, AUTO_DEVICE_TV), R, SD, FC, true, N, N, N);
  // GB / GBC: wings.
  expect(pick(AUTO_GAME_GB, AUTO_DEVICE_PHONE), R, WI, BW, false, N, N, N);
  expect(pick(AUTO_GAME_GB, AUTO_DEVICE_TABLET), R, WI, BW, false, N, N, N);
  expect(pick(AUTO_GAME_GB, AUTO_DEVICE_UPRIGHT), UG, SD, SO, false, N, N, N);
  expect(pick(AUTO_GAME_GB, AUTO_DEVICE_TWO_SCREENS), SS, WI, BW, false, N, N, N);
  expect(pick(AUTO_GAME_GB, AUTO_DEVICE_TV), R, WI, BW, false, N, N, N);
  // NDS: TOUCH IN WING on a phone (both screens: cards in a battle), ONE SCREEN on a tablet for a followed game,
  // STACKED upright, the touch screen on the bottom screen with two, WINGS on a TV.
  expect(pick(AUTO_GAME_NDS, AUTO_DEVICE_PHONE), R, BS, FC, false, AUTO_DS_TOUCH_IN_WING, N, N);
  expect(pick(AUTO_GAME_NDS, AUTO_DEVICE_TABLET), R, SD, BW, false, AUTO_DS_ONE_SCREEN, N, N);
  expect(pick(AUTO_GAME_NDS, AUTO_DEVICE_UPRIGHT), UG, BS, SO, false, AUTO_DS_STACKED, N, N);
  expect(pick(AUTO_GAME_NDS, AUTO_DEVICE_TWO_SCREENS), SS, BS, BW, false, AUTO_DS_ONE_SCREEN, N, N);
  expect(pick(AUTO_GAME_NDS, AUTO_DEVICE_TV), R, WI, BW, false, AUTO_DS_WINGS, N, N);
  // 3DS, a Gen 6 / 7 title: TOUCH IN WING on a phone, WINGS on a tablet, STACKED upright, ONE SCREEN with two and TV.
  expect(pick(AUTO_GAME_3DS, AUTO_DEVICE_PHONE), R, BS, FC, false, N, AUTO_3DS_TOUCH_IN_WING, N);
  expect(pick(AUTO_GAME_3DS, AUTO_DEVICE_TABLET), R, WI, BW, false, N, AUTO_3DS_WINGS, N);
  expect(pick(AUTO_GAME_3DS, AUTO_DEVICE_UPRIGHT), UG, BS, SO, false, N, AUTO_3DS_STACKED, N);
  expect(pick(AUTO_GAME_3DS, AUTO_DEVICE_TWO_SCREENS), SS, BS, BW, false, N, AUTO_3DS_ONE_SCREEN, N);
  expect(pick(AUTO_GAME_3DS, AUTO_DEVICE_TV), R, SD, BW, false, N, AUTO_3DS_ONE_SCREEN, N);
  // Fan RPG: wings sideways, full width upright, the companion on the second screen, full screen on a TV.
  expect(pick(AUTO_GAME_FAN, AUTO_DEVICE_PHONE), R, WI, BW, false, N, N, AUTO_FAN_WINGS);
  expect(pick(AUTO_GAME_FAN, AUTO_DEVICE_TABLET), R, WI, BW, false, N, N, AUTO_FAN_WINGS);
  expect(pick(AUTO_GAME_FAN, AUTO_DEVICE_UPRIGHT), UG, GO, SO, false, N, N, AUTO_FAN_FULL_SCREEN);
  expect(pick(AUTO_GAME_FAN, AUTO_DEVICE_TWO_SCREENS), SS, GO, BW, false, N, N, AUTO_FAN_FULL_SCREEN);
  expect(pick(AUTO_GAME_FAN, AUTO_DEVICE_TV), R, GO, BW, false, N, N, AUTO_FAN_FULL_SCREEN);
  // Nothing fell back with everything supported.
  for (int g = 0; g < AUTO_GAMES; g++)
    for (int d = 0; d < AUTO_DEVICES; d++)
      assert(pick(g, d).fellBack == 0);
}

static void fallbacks(void) {
  struct auto_support s;
  struct auto_picks p;

  // No EXPAND: ORIGINAL with wings; upright doesn't count it.
  s = ALL, s.expand = false;
  p = auto_layout_resolve(AUTO_GAME_GBA, AUTO_DEVICE_PHONE, s);
  expect(p, R, WI, BW, false, N, N, N);
  assert(p.fellBack == AUTO_FELL_NO_EXPAND);
  expect(auto_layout_resolve(AUTO_GAME_GBA, AUTO_DEVICE_TV, s), R, WI, FC, false, N, N, N);
  p = auto_layout_resolve(AUTO_GAME_GBA, AUTO_DEVICE_UPRIGHT, s);
  expect(p, UG, SD, SO, false, N, N, N);
  assert(p.fellBack == 0);

  // The companion can't read the game: no wings, an overlay (the second screen still gets it, upright it's under).
  s = ALL, s.companionReads = false;
  p = auto_layout_resolve(AUTO_GAME_GBA, AUTO_DEVICE_PHONE, s);
  expect(p, OV, GO, SO, true, N, N, N);
  assert(p.fellBack == AUTO_FELL_NO_COMPANION_READ);
  expect(auto_layout_resolve(AUTO_GAME_GBA, AUTO_DEVICE_TWO_SCREENS, s), SS, GO, SO, true, N, N, N);
  expect(auto_layout_resolve(AUTO_GAME_GB, AUTO_DEVICE_TABLET, s), OV, GO, SO, false, N, N, N);
  expect(auto_layout_resolve(AUTO_GAME_GB, AUTO_DEVICE_UPRIGHT, s), UG, GO, SO, false, N, N, N);
  expect(auto_layout_resolve(AUTO_GAME_NDS, AUTO_DEVICE_PHONE, s), OV, BS, SO, false, AUTO_DS_LARGE_SMALL, N, N);
  expect(auto_layout_resolve(AUTO_GAME_NDS, AUTO_DEVICE_TV, s), OV, GO, SO, false, AUTO_DS_ONE_SCREEN, N, N);
  expect(auto_layout_resolve(AUTO_GAME_3DS, AUTO_DEVICE_TABLET, s), OV, BS, SO, false, N, AUTO_3DS_BOTH_SCREENS, N);

  // A DS game that isn't followed: never ONE SCREEN, the touch screen always in view.
  s = ALL, s.dsFollowed = false;
  p = auto_layout_resolve(AUTO_GAME_NDS, AUTO_DEVICE_TABLET, s);
  expect(p, R, BS, FC, false, AUTO_DS_LARGE_SMALL, N, N);
  assert(p.fellBack == AUTO_FELL_NOT_FOLLOWED);
  expect(auto_layout_resolve(AUTO_GAME_NDS, AUTO_DEVICE_TV, s), R, BS, FC, false, AUTO_DS_TOUCH_IN_WING, N, N);
  expect(auto_layout_resolve(AUTO_GAME_NDS, AUTO_DEVICE_PHONE, s), R, BS, FC, false, AUTO_DS_TOUCH_IN_WING, N, N);
  // With two screens its touch screen is on the bottom one anyway.
  expect(auto_layout_resolve(AUTO_GAME_NDS, AUTO_DEVICE_TWO_SCREENS, s), SS, BS, BW, false, AUTO_DS_ONE_SCREEN, N, N);
  // Neither followed nor read: no wings on a TV, and no ONE SCREEN: both screens, one large.
  s.companionReads = false;
  p = auto_layout_resolve(AUTO_GAME_NDS, AUTO_DEVICE_TV, s);
  assert(p.ds == AUTO_DS_LARGE_SMALL);
  assert(p.fellBack == (AUTO_FELL_NOT_FOLLOWED | AUTO_FELL_NO_COMPANION_READ));
  // TOUCH PIECES isn't AUTO's: DsPieces knowing the game changes nothing yet.
  s = ALL, s.dsPieces = false;
  for (int d = 0; d < AUTO_DEVICES; d++)
    assert(auto_layout_resolve(AUTO_GAME_NDS, d, s).ds == pick(AUTO_GAME_NDS, d).ds);

  // A 3DS title the companion doesn't know: no wings, an overlay.
  s = ALL, s.n3dsGen6 = false;
  p = auto_layout_resolve(AUTO_GAME_3DS, AUTO_DEVICE_PHONE, s);
  expect(p, OV, BS, SO, false, N, AUTO_3DS_BOTH_SCREENS, N);
  assert(p.fellBack == AUTO_FELL_NO_3DS_TITLE);
  expect(auto_layout_resolve(AUTO_GAME_3DS, AUTO_DEVICE_TABLET, s), OV, BS, SO, false, N, AUTO_3DS_BOTH_SCREENS, N);
  expect(auto_layout_resolve(AUTO_GAME_3DS, AUTO_DEVICE_TV, s), OV, GO, SO, false, N, AUTO_3DS_ONE_SCREEN, N);
  expect(auto_layout_resolve(AUTO_GAME_3DS, AUTO_DEVICE_UPRIGHT, s), UG, BS, SO, false, N, AUTO_3DS_STACKED, N);

  // A fan game with no companion: full screen, panel only, wherever it plays.
  s = ALL, s.fanCompanion = false;
  for (int d = 0; d < AUTO_DEVICES; d++) {
    p = auto_layout_resolve(AUTO_GAME_FAN, d, s);
    assert(p.fan == AUTO_FAN_PANEL && p.overworld == GO && p.battle == SO);
    assert(p.fellBack == AUTO_FELL_NO_FAN_COMPANION);
  }
  // A fan game's companion is its own: the console companion's flag doesn't touch it.
  s = ALL, s.companionReads = false;
  expect(auto_layout_resolve(AUTO_GAME_FAN, AUTO_DEVICE_PHONE, s), R, WI, BW, false, N, N, AUTO_FAN_WINGS);

  // Out of range reads as a GBA on a tablet.
  expect(auto_layout_resolve(9, 9, ALL), R, SD, BW, true, N, N, N);
}

static void detector(void) {
  // A phone sideways (2400 x 1080, 411 dp) and upright; a tablet (2560 x 1600, 800 dp).
  assert(auto_device_detect((struct auto_device_signals){2400, 1080, 411, false, false, false}) == AUTO_DEVICE_PHONE);
  assert(auto_device_detect((struct auto_device_signals){1080, 2400, 411, false, false, false}) == AUTO_DEVICE_UPRIGHT);
  assert(auto_device_detect((struct auto_device_signals){2560, 1600, 800, false, false, false}) == AUTO_DEVICE_TABLET);
  assert(auto_device_detect((struct auto_device_signals){1600, 2560, 800, false, false, false}) == AUTO_DEVICE_UPRIGHT);
  // A Thor with SINGLE SCREEN off (Screens.forGame has the bottom screen); with it on, a phone-sized 16:9.
  assert(auto_device_detect((struct auto_device_signals){1920, 1080, 360, true, false, true}) == AUTO_DEVICE_TWO_SCREENS);
  assert(auto_device_detect((struct auto_device_signals){1920, 1080, 360, false, false, true}) == AUTO_DEVICE_PHONE);
  // A TV: the game on an external display with a controller; without the controller it isn't one.
  assert(auto_device_detect((struct auto_device_signals){1920, 1080, 0, false, true, true}) == AUTO_DEVICE_TV);
  assert(auto_device_detect((struct auto_device_signals){1920, 1080, 0, true, true, true}) == AUTO_DEVICE_TV);
  assert(auto_device_detect((struct auto_device_signals){1920, 1080, 0, false, true, false}) == AUTO_DEVICE_TABLET);
  // The desktop (no dp): 16:10 and 16:9 windows are a tablet's shape, an ultrawide or 20:9 a phone's.
  assert(auto_device_detect((struct auto_device_signals){1920, 1200, 0, false, false, false}) == AUTO_DEVICE_TABLET);
  assert(auto_device_detect((struct auto_device_signals){1920, 1080, 0, false, false, false}) == AUTO_DEVICE_TABLET);
  assert(auto_device_detect((struct auto_device_signals){2400, 1080, 0, false, false, false}) == AUTO_DEVICE_PHONE);
  assert(auto_device_detect((struct auto_device_signals){3440, 1440, 0, false, false, false}) == AUTO_DEVICE_PHONE);
  // A square fold counts as sideways; a window not laid out yet as a tablet.
  assert(auto_device_detect((struct auto_device_signals){2208, 2208, 673, false, false, false}) == AUTO_DEVICE_TABLET);
  assert(auto_device_detect((struct auto_device_signals){0, 0, 0, false, false, false}) == AUTO_DEVICE_TABLET);
}

static void words(void) {
  assert(!strcmp(auto_opens_as_name(AUTO_OPENS_SIDE_PANEL_RIGHT), "SIDE PANEL, RIGHT"));
  assert(!strcmp(auto_opens_as_name(AUTO_OPENS_SECOND_SCREEN), "SECOND SCREEN"));
  assert(!strcmp(auto_overworld_name(SD), "SINGLE SCREEN WITH DETAILS"));
  assert(!strcmp(auto_battle_name(FC), "FULL SCREEN CARDS"));
  assert(!strcmp(auto_device_name(AUTO_DEVICE_TV), "TV"));
  assert(!strcmp(auto_game_name(AUTO_GAME_GB), "GB / GBC"));
  assert(!strcmp(auto_fan_name(AUTO_FAN_PANEL), "PANEL ONLY"));
  assert(!strcmp(auto_3ds_name(AUTO_3DS_TOUCH_IN_WING), "TOUCH IN WING"));
  assert(!strcmp(auto_opens_as_name(42), "") && !strcmp(auto_ds_name(-1), ""));
  // The desktop's DS LAYOUT numbers, by its own names (dsperate/ds_layout.h ds_layout_name).
  static const char *const desktop[] = {"ONE SCREEN", "PICTURE IN PICTURE", "TOUCH IN WING", "STACKED",
                                        "SIDE BY SIDE", "LARGE + SMALL", "WINGS", "TOUCH PIECES"};
  for (int ds = 0; ds < AUTO_DS_COUNT; ds++)
    assert(!strcmp(desktop[auto_ds_desktop(ds)], auto_ds_name(ds)));
  assert(auto_ds_desktop(AUTO_NONE) == AUTO_NONE);
}

/* DS LAYOUT, 3DS LAYOUT, ASPECT and a fan game's view that follow AUTO: what the desktop host gives its players. A
 * window on a TV (DOCKED: an external screen, a controller) is the TV column; a window sideways or upright is the
 * screen's. DS LAYOUT ON TV and 3DS LAYOUT ON TV start here too until the player picks one. */
static void desktop_follow(void) {
  struct auto_device_signals tv = {.w = 1920, .h = 1080, .gameOnExternal = true, .controller = true};
  struct auto_device_signals sideways = {.w = 1280, .h = 720};
  struct auto_device_signals upright = {.w = 720, .h = 1280};
  assert(auto_device_detect(tv) == AUTO_DEVICE_TV);
  // The TV column: a GBA game full screen with EXPAND, a GB game in wings, DS WINGS, 3DS ONE SCREEN, a fan game full
  // screen.
  struct auto_picks p = auto_layout_resolve(AUTO_GAME_GBA, auto_device_detect(tv), ALL);
  assert(p.expand && p.battle == FC);
  p = auto_layout_resolve(AUTO_GAME_GB, auto_device_detect(tv), ALL);
  assert(!p.expand && p.overworld == WI);
  assert(auto_ds_desktop(auto_layout_resolve(AUTO_GAME_NDS, auto_device_detect(tv), ALL).ds) == 6); // DSL_WINGS
  assert(auto_layout_resolve(AUTO_GAME_3DS, auto_device_detect(tv), ALL).n3ds == AUTO_3DS_ONE_SCREEN);
  assert(auto_layout_resolve(AUTO_GAME_FAN, auto_device_detect(tv), ALL).fan == AUTO_FAN_FULL_SCREEN);
  // A DS game whose touch screen isn't followed: TOUCH IN WING on the TV instead.
  struct auto_support notFollowed = ALL;
  notFollowed.dsFollowed = false;
  assert(auto_ds_desktop(auto_layout_resolve(AUTO_GAME_NDS, AUTO_DEVICE_TV, notFollowed).ds) == 2); // DSL_WING
  // A window: ONE SCREEN and BOTH SCREENS... as the handheld picks went before AUTO (a 16:9 window is a tablet's),
  // STACKED upright; ASPECT EXPAND sideways, ORIGINAL upright or for a game EXPAND doesn't know.
  assert(auto_device_detect(sideways) == AUTO_DEVICE_TABLET && auto_device_detect(upright) == AUTO_DEVICE_UPRIGHT);
  assert(auto_ds_desktop(auto_layout_resolve(AUTO_GAME_NDS, auto_device_detect(sideways), ALL).ds) == 0); // DSL_ONE
  assert(auto_ds_desktop(auto_layout_resolve(AUTO_GAME_NDS, auto_device_detect(upright), ALL).ds) == 3); // DSL_STACKED
  assert(auto_layout_resolve(AUTO_GAME_3DS, auto_device_detect(sideways), ALL).n3ds == AUTO_3DS_WINGS);
  assert(auto_layout_resolve(AUTO_GAME_GBA, auto_device_detect(sideways), ALL).expand);
  assert(!auto_layout_resolve(AUTO_GAME_GBA, auto_device_detect(upright), ALL).expand);
  struct auto_support noExpand = ALL;
  noExpand.expand = false;
  p = auto_layout_resolve(AUTO_GAME_GBA, auto_device_detect(sideways), noExpand);
  assert(!p.expand && (p.fellBack & AUTO_FELL_NO_EXPAND) && p.overworld == WI); // ORIGINAL with wings
  assert(auto_layout_resolve(AUTO_GAME_FAN, auto_device_detect(sideways), ALL).fan == AUTO_FAN_WINGS);
}

int main(void) {
  table();
  desktop_follow();
  fallbacks();
  detector();
  words();
  printf("auto layout: ok\n");
  return 0;
}
