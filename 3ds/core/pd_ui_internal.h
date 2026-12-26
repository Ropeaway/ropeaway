// Shared by the companion's tab files (pd_ui_*.c): layout, hit ids and the
// small widgets every tab draws with.
#ifndef PD_UI_INTERNAL_H
#define PD_UI_INTERNAL_H

#include <stddef.h>

#include "pd_icons_gen.h"
#include "pd_level_up.h"
#include "pd_spoilers.h"
#include "pd_style.h"
#include "pd_tr.h"
#include "pd_ui.h"

// Where a tab's content starts: the tab bar is along the bottom, like the app's
// (pd_ui_draw hands the tabs the canvas above it).
#define CONTENT_Y MARGIN
#define BAR_Y(c) ((c)->h - 30) // the tab bar: 28 tall, 2 above the edge
#define MARGIN 4
#define ROW_H 18
// How many tabs may sit on the tab bar (UI_BAR_CHOICE, pd_ui.c).
#define UI_BAR_CHOICES 16

// Hit ids.
// The game pd_ui_draw is drawing (its names and types for the widgets that aren't handed it).
extern const struct pd_game* ui_game;

enum {
    HIT_TAB = 100,         // + tab
    // Past HIT_TAB + every tab (PD_TAB_COUNT, up to 30): a tab's chip never shares an id with these.
    HIT_MORE = 130,        // the tab bar's MORE chip
    HIT_FF = 131,
    HIT_MORE_TAB_BAR = 132, // MORE's TAB BAR button
    HIT_SCROLL_BAR = 133,  // a list's bar: dragged, not tapped
    HIT_SHOULDER_L = 134,  // the L / R keys at the tab bar's ends while the buttons are the companion's
    HIT_SHOULDER_R = 135,
    HIT_MUTE = 136,        // the tab bar's MUTE chip
    HIT_SLOT = 200,        // + party slot
    HIT_SUMMARY_MON = 210, // + party slot: the summary's column
    HIT_SUMMARY_TAKE = 221,
    HIT_BACK = 300,
    HIT_SUMMARY_STATS = 301,
    HIT_SUMMARY_INFO = 302,
    HIT_SUMMARY_LEARN = 303,
    HIT_SUMMARY_EVOLVE = 304,
    HIT_SUMMARY_HATCH = 305,
    HIT_SUMMARY_COPY = 306,      // COPY AS SHOWDOWN
    HIT_SUMMARY_COPY_TEAM = 307, // COPY TEAM
    HIT_GUIDE_PIN = 6300, // + GUIDE entry: its PIN / UNPIN (up to 160)
    HIT_BAG_TAB = 400,     // + the bag's pocket tab (ALL first)
    HIT_BAG_LIST = 410,
    HIT_SETTINGS_LIST = 411, // the SETTINGS list (a drag scrolls it)
    HIT_BAG_USE = 490,
    HIT_BAG_GIVE = 491,
    HIT_ITEM_CANCEL = 492,
    HIT_ITEM_ALL = 493,     // APPLY TO ALL, then its USE / CANCEL
    HIT_ITEM_ALL_YES = 494,
    HIT_ITEM_ALL_NO = 495,
    HIT_ITEM_SLOT = 480,   // + party slot
    HIT_ITEM_MOVE = 486,   // + move
    HIT_SETTING = 49000,   // + enum setting_row (up to 1000 rows; it outgrew 600..699)
    HIT_OPTION = 700,      // + pick-list option
    HIT_BAG_SORT = 6090,
    HIT_BOX_SLOT = 6100,   // + slot
    HIT_BOX_PREV = 6140,
    HIT_BOX_NEXT = 6141,
    HIT_BOX_NAME = 6142,
    HIT_BOX_PICK = 6150,   // + box
    HIT_BOX_MESSAGE = 6180,
    HIT_SUMMARY_PC = 6181,
    HIT_BOX_CONFIRM = 6182,
    HIT_BOX_CANCEL = 6183,
    HIT_YES = 800,
    HIT_NO = 801,
    HIT_SCRIM = 802,
    HIT_MAP = 900,         // the map itself (where: the touch's start)
    HIT_MAP_REGION = 901,
    HIT_MAP_ME = 902,
    HIT_MAP_PLACES = 903,
    HIT_MAP_FLY = 904,
    HIT_FLY_TOWN = 1300,   // + town
    HIT_PLACE = 1000,      // + PLACES row
    HIT_DEX_LIST = 1400,
    HIT_DEX_ROW = 30000,   // + national number (up to 2048)
    HIT_DEX_READ_ONLY = 33000, // + national number, focusable for scrolling
    HIT_DEX_TOGGLE = 1900,
    HIT_DEX_PREV = 1901,
    HIT_DEX_NEXT = 1902,
    HIT_DEX_SECTION = 1910, // + section
    HIT_DEX_PAGE = 1920,    // the section's page: a drag scrolls it
    HIT_DEX_FILTER = 1940, // + four filters
    HIT_DEX_CYCLE = 1944,
    HIT_GUIDE_PAGE = 2000, // + page
    HIT_GUIDE_ROW = 2100,  // + entry
    HIT_GUIDE_LIST = 2900,
    HIT_NOTICE_OK = 2901,
    HIT_NOTICE_BACK = 2902,
    HIT_BATTLE_SUGGEST = 3000,
    HIT_BATTLE_INFO = 3001,
    HIT_BATTLE_STATS = 3002, // FOE IVS' STATS
    HIT_FOCUS_TURN = 3003,   // BATTLE FOCUS: the foe's page or yours
    HIT_FOCUS_OWN = 3040,    // + party slot, BATTLE FOCUS' column on your side
    HIT_FOE_SLOT = 3010,   // + foe party index
    HIT_BAG_ROW = 20000,   // + item index
    HIT_BAG_ROW_END = HIT_BAG_ROW + PD_POCKET_COUNT * PD_POCKET_SLOTS,
    HIT_BATTLE_CONTROLS = 3020, // INFO / SUGGESTIONS' way back to the controls
    HIT_BATTLE_FIGHT = 3030,
    HIT_BATTLE_BAG = 3031,
    HIT_BATTLE_RUN = 3032,
    HIT_BATTLE_POKEMON = 3033,
    HIT_BATTLE_CANCEL = 3034,
    HIT_BATTLE_MOVE = 3035, // + move
    HIT_STATE_SLOT = 3050, // + slot
    HIT_STATE_SAVE = 3070,
    HIT_STATE_LOAD = 3071,
    HIT_STATE_UNDO_SAVE = 3072,
    HIT_STATE_UNDO_LOAD = 3073,
    HIT_STATE_SAFETY = 3074, // + SAFETY NET's place in the list (PD_SAFETY_SLOTS)
    HIT_NUZ_ROW = 40000,   // + NUZLOCKE row
    HIT_NUZ_ON = 41100,    // NUZLOCKE's TURN ON
    HIT_NUZ_LIST = 41101,  // its list (a drag scrolls it)
    HIT_CHEAT_ROW = 42000, // + a cheat in SETTINGS > CHEATS (up to 4000)
    HIT_HUNT_ROW = 47000,  // + SHINY HUNT's OPTIONS / EARLIER HUNTS row (up to 300)
    HIT_HUNT_LIST = 47400, // its list (a drag scrolls it)
    HIT_HUNT_START, HIT_HUNT_PLUS, HIT_HUNT_MINUS, HIT_HUNT_TARGET, HIT_HUNT_FOUND, HIT_HUNT_OPTIONS, HIT_HUNT_LOAD,
    HIT_HUNT_RESTART, HIT_HUNT_BACK, HIT_HUNT_PHASES,
    HIT_SPOIL_SHOW = 47500, // SPOILERS: a shut DEX entry's SHOW IT
    HIT_SPOIL_MOVE = 47510, // + a hidden move drawn on DEX > MOVES (up to PD_LEVEL_MOVES_MAX)
    HIT_LVL_STEP = 47600,   // + 0..3: LEVEL UP ALL's PICK A LEVEL -10 / -1 / +1 / +10
    HIT_MIS_ROW = 47700,    // + a mission's index (up to PD_MIS_MAX)
    HIT_MIS_LIST = 47850,   // MISSIONS' list (a drag scrolls it)
    HIT_MIS_FILTER = 47851, // its filter button
    HIT_PMD_LIST = 47860,   // a Mystery Dungeon tab's list (a drag scrolls it)
    HIT_ACH_ROW = 47900,    // + ACHIEVEMENTS' leaderboard row (up to PD_ACH_BOARDS)
    HIT_ACH_LIST = 47990,   // its list (a drag scrolls it)
    HIT_ACH_FILTER, HIT_ACH_BOARDS, HIT_ACH_BACK, HIT_ACH_RETRY,
    HIT_FAME_ROW = 48000,   // + a game in HALL OF FAME's list (up to PD_FAME_MAX)
    HIT_FAME_LIST = 48090,  // its list (a drag scrolls it)
    HIT_JOURNEY_CHIP = 48100, // + a JOURNEY chip (ALL, BADGES, BOSSES, CATCHES, SHINIES, FALLEN)
    HIT_JOURNEY_LIST = 48110, // its list (a drag scrolls it)
    HIT_CHALLENGE_START = 48200, // + a WEEKLY challenge's START
    HIT_CHALLENGE_LIST = 48220,  // its list (a drag scrolls it)
    HIT_HOME_SLOT = 6200,      // + party slot: HOME's party card
    HIT_HOME_MAP = 6210,       // HOME's MAP card
    HIT_HOME_TRAINER = 6211,   // HOME's TRAINER card
    HIT_HOME_SHORTCUT = 6220,  // + enum pd_tab: a HOME shortcut
    HIT_OPEN_CARD = 3100,
    HIT_CARD = 3101,
    HIT_CARD_SHARE = 3102,
    HIT_CARD_FRAME = 3103,
};

enum setting_row {
    SETTING_SCREEN,
    SETTING_FF,
    SETTING_SAVE_STATE,
    SETTING_LOAD_STATE,
    SETTING_LEAVE,
    SETTING_ASPECT,    // hosts with hasExpand
    SETTING_AUTO_ZOOM,
    SETTING_LOOK_AROUND,
    SETTING_DAY_NIGHT,
    SETTING_TAB_BAR,   // opens its page
    SETTING_HUD,       // hosts with hasHud: opens its page
    SETTING_FILTER, // optional host LCD display mask
    SETTING_QUICK_MENU, // hosts with hasQuickMenu: two styles, flips in place
    SETTING_QUICK_BTN,  // hosts with hasButtonRows: cycle X / Y / L2 / R2
    SETTING_COMPANION_BTN,
    SETTING_HUD_BTN,    // also NONE
    SETTING_PERF,      // hosts with hasPerf: flips in place
    SETTING_FF_TOGGLE,
    SETTING_GAME_SPEED,
    SETTING_VOLUME,
    SETTING_MUTE,
    SETTING_DARK,
    SETTING_FF_MODE,
    SETTING_CHEATS,
    SETTING_THEME,
    SETTING_WILD,
    SETTING_AUTO_RUN,
    SETTING_RUN_INDOORS,
    SETTING_INSTANT_TEXT,
    SETTING_REUSABLE_TMS,
    SETTING_TRADE_EVOS,
    SETTING_QUICK_HATCH,
    SETTING_WILD_PIN,
    SETTING_UNCAUGHT_ALERT,
    SETTING_HINTS,
    SETTING_ONE_TAP,
    SETTING_FOE_IVS,
    SETTING_BATTLE_INFO,
    SETTING_BATTLE_VIEW,
    SETTING_BATTLE_FOCUS,
    SETTING_NUZLOCKE,
    SETTING_RESTART,
    SETTING_VIEW,      // hosts with hasCompanionView: opens its pick-list
    SETTING_UPDATES,   // hosts with hasUpdateCheck: flips in place
    SETTING_SHADER,    // hosts with hasShaders: each steps to the next value in place
    SETTING_COLORS,
    SETTING_DIM,
    SETTING_SAVES_BESIDE, // hosts with hasSavesBeside: flips in place, taken at the next game start
    SETTING_FULLSCREEN,   // hosts with hasFullscreen: flips in place, the host follows at once
    SETTING_BUTTON_LAYOUT, // hosts with hasButtonLayout: flips in place
    SETTING_ORIENTATION,  // hosts with hasOrientation: steps in place, the host turns the picture at once
    SETTING_GAME_TOUCH,   // hosts with hasGameTouch: flips in place
    // fullSettings' sub-pages (the app's SPEED OPTIONS, DISPLAY OPTIONS, GAME BUTTONS, HOTKEYS, QUICK MENU): each opens
    // its page in the SETTINGS tab (ui->settingsPage = the row - SETTING_PAGE_SPEED + 1).
    SETTING_PAGE_SPEED,
    SETTING_PAGE_DISPLAY,
    SETTING_PAGE_BUTTONS,
    SETTING_PAGE_HOTKEYS,
    SETTING_PAGE_QUICK,
    SETTING_REWIND,    // androidMenus with hasRewind: flips in place
    SETTING_FF_MUSIC,  // androidMenus with hasFfMusic: SPED-UP / OFF
    SETTING_LEVEL_CAP, // flips in place
    SETTING_RESUME,    // hosts with hasResume: flips in place
    SETTING_RECAP,     // hosts with hasRecap: flips in place
    SETTING_SECOND_SCREEN, // hosts with hasSecondScreen: flips in place
    SETTING_RUMBLE,    // hosts with hasRumble: flips in place
    SETTING_PER_GAME,  // hosts with hasPerGame: PD_ACTION_PER_GAME
    SETTING_GAME_LOOK, // hosts with hasGameLook: PD_ACTION_GAME_LOOK
    SETTING_PRESET,    // hosts with presetName, SHADER on PRESET: PD_ACTION_SHADER_PRESET
    SETTING_POWER,     // hosts with hasPower: POWER PROFILE, AUTO / PLUGGED / BATTERY / DOCKED in turn
    SETTING_SHINY_ODDS, // hasShinyOdds: opens its pick-list
    SETTING_SCENE,     // hasSceneSpeeds: SETTING_SCENE + PD_SCENE_*, each opens its pick-list
    SETTING_SCENE_END = SETTING_SCENE + PD_SCENE_COUNT - 1,
    SETTING_GRID, // hasDisplayFilter: GRID, under FILTER's LCD and LCD PAPER
    SETTING_ZOOM, // hasExpand off ORIGINAL with two or more zoom steps: opens ZOOM's pick-list
    SETTING_PAGE_CHEATS,  // fullSettings with hasCheats: CHEATS' page (PAGE_CHEATS)
    SETTING_CHEAT_PASTE,  // ... its ADD FROM CLIPBOARD
    SETTING_CHEAT_IMPORT, // ... IMPORT FILE
    SETTING_CHEAT_REMOVE, // ... REMOVE / DONE
    SETTING_CHEAT_REMOVE_ALL, // ... REMOVE ALL, while removing
    SETTING_CHEAT_BUILTIN, // ... + a BUILT IN kind
    SETTING_CHEAT_BUILTIN_END = SETTING_CHEAT_BUILTIN + 2,
    SETTING_PAGE_HOME_TAB, // fullSettings: HOME TAB's page (PAGE_HOME_TAB) ...
    SETTING_HOME_CARD,     // ... + a card: 0 PARTY, 1 MAP, 2 TRAINER (SHOWN / HIDDEN)
    SETTING_HOME_CARD_END = SETTING_HOME_CARD + 2,
    SETTING_HOME_SHORTCUT, // ... + an index into UI_BAR_CHOICE: that tab a shortcut or not
    SETTING_HOME_SHORTCUT_END = SETTING_HOME_SHORTCUT + UI_BAR_CHOICES - 1,
    SETTING_SPOILERS, // hosts that keep pd_spoil: SHOW / HIDE, flips in place
    SETTING_LEVEL_UP, // hosts with ui.levelUp on a game it fits: PD_ACTION_LEVEL_UP
    SETTING_SLOW_SPEED, // hosts with hasSlow: SPEED OPTIONS' SLOW SPEED (PD_SLOW_SPEEDS), steps in place
    SETTING_TURBO_RATE, // ... and TURBO RATE (PD_TURBO_RATES), steps in place
    SETTING_SKIP_ANIMS, // hosts with hasSkipAnims: SKIP ANIMATIONS, flips in place
    SETTING_BATTLE_BUTTONS, // hosts with hasBattleButtons: flips in place
    SETTING_LANGUAGE, // hosts with hasLanguage: a pick-list, AUTO first
    SETTING_TIPS,     // hosts with hasTips: ON / OFF, flips in place
    SETTING_APP_VIEW, // hosts with hasView: RETRO / MODERN, flips in place
    SETTING_SIDE_BARS, // hosts with hasMyLook: DEFAULT / BLACK / MY PICTURES (with a bar picture), steps in place
    SETTING_COMPANION_BG, // ... COMPANION BACKGROUND, while there's a picture: DEFAULT / MY PICTURE / SAME AS APP
    SETTING_SAFETY_NET, // hosts with hasSafetyNet: ON / OFF, flips in place (pd_settings_safety_net)
    SETTING_AUTOSAVE,   // hosts with hasAutosave: ON / OFF, flips in place
    SETTING_PAGE_POWER, // hosts with hasPower: EDIT PROFILES' page (PAGE_POWER) ...
    SETTING_POWER_VALUE, // ... + profile * PD_POWER_FIELDS + field: the next choice, in place
    SETTING_POWER_VALUE_END = SETTING_POWER_VALUE + PD_PROFILES * PD_POWER_FIELDS - 1,
    SETTING_QUICK_OPEN,         // hosts with hasQuickWheel: QUICK MENU's OPEN, PRESS / HOLD, flips in place
    SETTING_PAGE_QUICK_ACTIONS, // ... its ACTIONS page (PAGE_QUICK_ACTIONS) ...
    SETTING_QUICK_ACTION,       // ... + a PD_QUICK_*: that tile ON / OFF
    SETTING_QUICK_ACTION_END = SETTING_QUICK_ACTION + PD_QUICK_ACTIONS - 1,
    SETTING_LAYOUT_FOR,    // hosts with layoutScopes: LAYOUT FOR, the next level (Global, the profile, this game)
    SETTING_LAYOUT_FOLLOW, // ... FOLLOW ... AGAIN: the level LAYOUT FOR names lets go of its own COMPANION VIEW
    SETTING_OPENS_AS,      // hosts with hasOpensAs: COMPANION OPENS AS' picker
    SETTING_OPENS_FOLLOW,  // ... FOLLOW ... AGAIN for it (Global: FOLLOW AUTO AGAIN)
    SETTING_PANEL_LOOK,    // ... PANEL LOOK with a side panel: SOLID / GLASS
    SETTING_OVERWORLD,     // hosts with hasOverworld: OVERWORLD's picker
    SETTING_OW_FOLLOW,     // ... FOLLOW ... AGAIN for it
    SETTING_OW_DETAILS,    // ... its DETAILS page (PD_OVERLAY_OW_DETAILS)
    SETTING_BATTLE,        // ... BATTLE's picker
    SETTING_BT_FOLLOW,     // ... FOLLOW ... AGAIN for it
    SETTING_BT_DETAILS,    // ... BATTLE WINGS' DETAILS page (PD_OVERLAY_BT_DETAILS)
    SETTING_BT_CARDS,      // ... FULL SCREEN CARDS' places (PD_OVERLAY_BT_CARDS)
    SETTING_ASPECT_FOLLOW, // hosts with aspectAuto: FOLLOW AUTO AGAIN, ASPECT lets go of the player's pick
    SETTING_SIDE_MENU,     // hosts with hasSideMenu: MENU ON THE SIDE, flips in place
    SETTING_UNLIT,         // hasDisplayFilter: UNLIT SCREEN, under FILTER
    SETTING_CLICK_SOUND,   // hasClickSound: CLICK SOUND, under MUTE GAME
    SETTING_BATTLE_STYLE,  // BATTLE STYLE: GEN 4 / GEN 5, under ONE-TAP MOVES
    SETTING_FOLLOWER,      // hasFollower: MAKEOVER's FOLLOWER
    SETTING_FOLLOWER_HIGHEST, // ... and its IF NO SPRITE (HIGHEST LEVEL / NONE)
    SETTING_PLAYER_LOOK,   // hasPlayerLook: MAKEOVER's PLAYER LOOK, OFF or a hero (a tap: the next)
    SETTING_RIVAL_LOOK,    // hasRivalLook: MAKEOVER's RIVAL LOOK
    SETTING_TEXT_LOOK,     // hasTextLook: MAKEOVER's TEXT LOOK, OFF or the other game's
};
_Static_assert(SETTING_ASPECT_FOLLOW < 1000, "HIT_SETTING + a row stays inside its 49000..49999 range");
// SETTINGS' pages (ui->settingsPage): HOME, then one per SETTING_PAGE_* row in their order.
enum settings_page { PAGE_HOME, PAGE_SPEED, PAGE_DISPLAY, PAGE_BUTTONS, PAGE_HOTKEYS, PAGE_QUICK, PAGE_CHEATS, PAGE_HOME_TAB,
                     PAGE_POWER, PAGE_QUICK_ACTIONS, PAGE_LAST = PAGE_QUICK_ACTIONS };
// SETTINGS > HOME TAB's rows hit (pd_ui_settings.c): true when [id] was one of them.
bool ui_home_tab_act(struct pd_ui* ui, int id);
// SETTINGS > CHEATS' rows hit (pd_ui_settings.c): true when [id] was one of them.
bool ui_cheats_act(struct pd_ui* ui, int id);

int ui_settings_follow(int scroll, int y, int h, int height);

// The tabs TAB BAR offers, in the bar's order.
extern const enum pd_tab UI_BAR_CHOICE[UI_BAR_CHOICES];
const char* ui_tab_label(enum pd_tab t);

// The tab's coloured tile, its game's word on the chip ("BAG"), and whether this game has it.
const struct pd_art* ui_tab_art(enum pd_tab t);
bool ui_tab_available(const struct pd_ui* ui, const struct pd_game* g, enum pd_tab t);
// The tabs off the bar: MORE's page.
void ui_more_page(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g);
// An icon at `scale` canvas pixels a pixel.
void ui_mono(struct pd_canvas* c, const struct pd_mono* icon, int x, int y, int scale, uint32_t color);
void ui_art(struct pd_canvas* c, const struct pd_art* art, int x, int y, int scale);

void ui_add_hit(struct pd_ui* ui, int x, int y, int w, int h, int id);
void ui_add_scroll_hit(struct pd_ui* ui, int x, int y, int w, int h, int id);

// A white framed button; pressed = grey, like the tab chips.
void ui_button(struct pd_ui* ui, struct pd_canvas* c, int x, int y, int w, int h, const char* label, int id);
// The party menu's HP bar: a dark frame, the "HP" tag, a two-tone fill.
void ui_hp_bar(struct pd_canvas* c, int x, int y, int barW, int hp, int maxHp);
void ui_status_badge(struct pd_canvas* c, int x, int y, uint32_t status);
// The green NEW pill (OptionBadge) on a row at [y] whose label starts at [x]: drawn after the label.
void ui_new_badge(struct pd_canvas* c, int x, int y, const char* label);
// Our 7 x 7 held-item satchel.
void ui_held_mark(struct pd_canvas* c, int x, int y);
// A message in a list window across the content area.
void ui_notice(struct pd_canvas* c, const char* title, const char* line1, const char* line2);
// A LABEL  VALUE row, the value from ~42% across (OptionLine).
void ui_row(struct pd_canvas* c, int x, int y, int w, const char* label, const char* value, bool selected);

bool ui_summary_learn(struct pd_ui*);
void ui_party_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                  const struct pd_host_info* host);
void ui_battle_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s);
void ui_bag_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                const struct pd_host_info* host);
bool ui_bag_act(struct pd_ui* ui, int id, const struct pd_snapshot* s);
// The party's slots for USE / GIVE's pick, the ones it can't go to faded.
void ui_item_grid(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s);
void ui_settings_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                     const struct pd_host_info* host);
void ui_map_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                const struct pd_host_info* host);
void ui_guide_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s);
void ui_dex_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s);
void ui_states_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_host_info* host);
bool ui_states_act(struct pd_ui* ui, int id);
void ui_boxes_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s);
bool ui_boxes_act(struct pd_ui* ui, int id, const struct pd_snapshot* s);
void ui_boxes_overlay(struct pd_ui* ui, struct pd_canvas* c);
void ui_box_message(struct pd_ui* ui, struct pd_canvas* c);
void ui_mon_summary(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s, const struct pd_mon* m,
                    const struct pd_mon* const* column, int columnCount, int shown, bool canTake, const char* pcLabel);
void ui_overlay(struct pd_ui* ui, struct pd_canvas* c);
// TAB BAR's / HUD's / MORE's rows: row i picked.
void ui_toggle_act(struct pd_ui* ui, int i);
// The tabs off the bar (MORE's list), in the bar's order.
int ui_configurable_tabs(const struct pd_ui*, enum pd_tab out[UI_BAR_CHOICES]);
int ui_more_tabs(const struct pd_ui* ui, const struct pd_game* g, enum pd_tab out[UI_BAR_CHOICES]);
// How many tabs TAB BAR has on the bar.
int ui_bar_count(const struct pd_ui* ui);
// Overlays drawn by their tab's file (PLACES, the GUIDE notice).
void ui_places_overlay(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g);
void ui_fly_overlay(struct pd_ui* ui, struct pd_canvas* c);
void ui_guide_notice(struct pd_ui* ui, struct pd_canvas* c);

// A tap each tab's file handles; true if it was theirs.
bool ui_map_act(struct pd_ui* ui, int id);
void ui_dex_next_filter(struct pd_ui* ui);
bool ui_dex_act(struct pd_ui* ui, int id);
bool ui_guide_act(struct pd_ui* ui, int id);
bool ui_battle_act(struct pd_ui* ui, int id);
bool ui_card_act(struct pd_ui* ui, int id);
// HOME (pd_ui_home.c): the tab, a tap on it, its chip's icon and its MORE tile.
void ui_home_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                 const struct pd_host_info* host);
bool ui_home_act(struct pd_ui* ui, int id);
extern const struct pd_mono PD_ICON_HOME;
extern const struct pd_art PD_TAB_HOME_ART;
// The region map round the player in (x, y, w, h), one map pixel a canvas pixel where it fits (MAP's art, the player's
// head, the place's cursor); false when the game has no map art.
bool ui_map_window(struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s, int x, int y, int w, int h);
void ui_card_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s);
bool ui_card_tick(struct pd_ui* ui, unsigned ms);

// BATTLE's touch controls (pd_ui_battle_controls.c): whether they show now, the pane, a tap on it.
bool ui_battle_info_on(const struct pd_ui* ui); // BATTLE INFO
bool ui_battle_controls_usable(const struct pd_ui* ui, const struct pd_snapshot* s);
void ui_battle_controls(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s);
bool ui_battle_controls_act(struct pd_ui* ui, int id, const struct pd_snapshot* s);
// BATTLE STYLE > GEN 5 (pd_ui_battle_gen5.c): whether it draws them for this game, and the controls in its look.
bool ui_battle_gen5_on(const struct pd_ui* ui, const struct pd_game* g);
void ui_battle_controls_gen5(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                             bool busy, bool info, bool hints, bool canSwitch);
// The party's slot SUGGESTIONS would send in (not one already out), or -1; a bit per party slot on the field.
int ui_recommended_switch(const struct pd_snapshot* s);
int ui_out_slots(const struct pd_snapshot* s);
// The summary's STATS table (stat, IV bar, EV, nature, hidden power) for [m], [w] wide from (x, y); its bottom.
int ui_mon_stats(struct pd_canvas* c, const struct pd_mon* m, int x, int y, int w);
// NUZLOCKE (pd_ui_nuzlocke.c): the tab, its two overlays and its taps.
void ui_nuzlocke_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                     const struct pd_host_info* host);
void ui_nuzlocke_overlay(struct pd_ui* ui, struct pd_canvas* c);
bool ui_nuzlocke_act(struct pd_ui* ui, int id);
bool ui_nuzlocke_supported(const struct pd_ui* ui);
bool ui_nuzlocke_on(const struct pd_ui* ui);
void ui_nuzlocke_toggle(struct pd_ui* ui);
// SHINY HUNT (pd_ui_hunt.c): the tab, its overlays and its taps; whether the host keeps hunts, and one is going.
void ui_hunt_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s,
                 const struct pd_host_info* host);
void ui_hunt_overlay(struct pd_ui* ui, struct pd_canvas* c);
// LEVEL UP ALL's pop-ups (pd_ui_level_up.c).
void ui_level_up_overlay(struct pd_ui* ui, struct pd_canvas* c);
bool ui_level_up_act(struct pd_ui* ui, int id);
// A message with one button (HIT_YES).
void ui_message_ok(struct pd_ui* ui, struct pd_canvas* c, const char* title, const char* text, const char* ok);
bool ui_hunt_act(struct pd_ui* ui, int id);
bool ui_hunt_available(const struct pd_ui* ui);
bool ui_fame_available(const struct pd_ui* ui);
void ui_fame_tab(struct pd_ui* ui, struct pd_canvas* c);
bool ui_fame_act(struct pd_ui* ui, int id);
extern const struct pd_art PD_TAB_FAME_ART;
bool ui_journey_available(const struct pd_ui* ui);
void ui_journey_tab(struct pd_ui* ui, struct pd_canvas* c);
bool ui_journey_act(struct pd_ui* ui, int id);
extern const struct pd_art PD_TAB_JOURNEY_ART;
bool ui_challenges_available(const struct pd_ui* ui);
void ui_challenges_tab(struct pd_ui* ui, struct pd_canvas* c);
bool ui_challenges_act(struct pd_ui* ui, int id);
extern const struct pd_art PD_TAB_CHALLENGES_ART;
bool ui_hunt_going(const struct pd_ui* ui);
extern const struct pd_art PD_TAB_HUNT_ART;
// ACHIEVEMENTS (pd_ui_achievements.c): the tab, its filter's pick-list and its taps; the tab is there while the host
// has RetroAchievements (ui->achievements).
void ui_achievements_tab(struct pd_ui* ui, struct pd_canvas* c);
void ui_achievements_overlay(struct pd_ui* ui, struct pd_canvas* c);
bool ui_achievements_act(struct pd_ui* ui, int id);
// MISSIONS (pd_ui_missions.c).
void ui_missions_tab(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g);
void ui_missions_overlay(struct pd_ui* ui, struct pd_canvas* c);
bool ui_missions_act(struct pd_ui* ui, int id);
// MYSTERY DUNGEON (pd_ui_pmd.c): TEAM, DUNGEON, JOBS and ITEMS for Red Rescue Team, in the game's own colours.
bool ui_pmd_game(const struct pd_ui* ui, const struct pd_game* g);
bool ui_pmd_tab_available(const struct pd_ui* ui, enum pd_tab t);
const char* ui_pmd_tab_label(enum pd_tab t);
void ui_pmd_tab(struct pd_ui* ui, struct pd_canvas* c);
int* ui_pmd_scroll(struct pd_ui* ui);
bool ui_missions_available(const struct pd_ui* ui);
const char* ui_missions_label(const struct pd_ui* ui); // MISSIONS, or QUESTS where the game says so
extern const struct pd_art PD_TAB_MISSIONS_ART;
// A party slot's gravestone, at (x, y) 11 x 12 times [scale], when NUZLOCKE has [m] out of the run.
void ui_grave_mark(const struct pd_ui* ui, struct pd_canvas* c, const struct pd_mon* m, int x, int y, int scale);
// SETTINGS' pick-list and yes / cancel windows, for other tabs' overlays.
// Returns the y under its list window.
int ui_pick_list(struct pd_ui* ui, struct pd_canvas* c, const char* title, const char* const* options, int n, int current);
void ui_confirm(struct pd_ui* ui, struct pd_canvas* c, const char* title, const char* text, const char* yes);
// PARTY's grid in the canvas; with [out] / [best] its picker: those slots tagged, tapping sends a Pokémon in.
void ui_party_grid(struct pd_ui* ui, struct pd_canvas* c, const struct pd_game* g, const struct pd_snapshot* s, int best, int out);
// A beveled colour button (PlatinumButton), id < 0 = not tappable.
void ui_platinum(struct pd_ui* ui, struct pd_canvas* c, int x, int y, int w, int h, uint32_t fill, uint32_t frame, int id);
// Blends what was just drawn in a rectangle over [before] (w x h pixels saved first): alpha 0-255.
void ui_fade_rect(struct pd_canvas* c, const uint32_t* before, int x, int y, int w, int h, int alpha);
// A type's colour (AppColors.typeColors), and its badge: returns the width.
uint32_t ui_type_color(int type);
uint32_t ui_type_ink(int type);
int ui_type_badge(struct pd_canvas* c, int x, int y, int type);
// One or two small type pills (t2 PD_TYPE_NONE or t1's own = one) in at most max_w: full names where they fit, else
// the first three letters, else only the first type. x is the left edge, or the right one with RIGHT. Returns the
// width drawn (0: nothing fits or no type known); with c NULL it only measures.
int ui_type_pills(struct pd_canvas* c, int x, int y, int t1, int t2, int max_w, bool right);

// The lists' caught / seen mark: a Poké Ball, or a grey one.
void ui_ball(struct pd_canvas* c, int x, int y, bool caught);

// A scrolled list's offset clamped to its content: max(0, total - view).
int ui_clamp_scroll(int scroll, int total, int view);
// The scroll that keeps a row (top..top+h in list pixels) wholly in a view of [view] pixels, moved as little as can be.
int ui_scroll_to(int scroll, int top, int h, int view);
// A thin scroll bar along a list's right edge.
void ui_scroll_bar(struct pd_canvas* c, int x, int y, int h, int scroll, int total, uint32_t color);
// A list's bar to drag (SETTINGS): the rail in x, y, w, h, the thumb for scroll of total with view shown.
#define SCROLL_BAR_W 8
void ui_scroll_rail(struct pd_ui* ui, struct pd_canvas* c, int x, int y, int w, int h, int scroll, int total, int view);

// The low PP warning's colour (pd_move_low_pp: 1 orange, 2 red), else the line's own.
static inline uint32_t pd_pp_color(int low, uint32_t normal) {
    return low >= 2 ? 0xE83838u : low == 1 ? 0xF09020u : normal;
}

// COMPANION VIEW at LAYOUT FOR's level, and a pick there (pd_ui_settings.c).
int pd_ui_view_shown(const struct pd_ui* ui);
// COMPANION OPENS AS as its row shows it (PD_LAYOUT_FOLLOWS: AUTO), a pick at LAYOUT FOR's level, and the one in use
// (AUTO worked out: the host's pick).
int pd_ui_opens_shown(const struct pd_ui* ui);
void pd_ui_opens_pick(struct pd_ui* ui, int opens);
// OVERWORLD's keys (PD_LAYOUT_OVERWORLD, PD_LAYOUT_OW_DETAILS, PD_LAYOUT_OW_SIDES) as LAYOUT FOR's level has them, and
// set there (PD_LAYOUT_FOLLOWS: it follows the level above again); the settings get the values in use.
int pd_ui_ow_shown(const struct pd_ui* ui, int key);
void pd_ui_ow_pick(struct pd_ui* ui, int key, int v);
// OVERWORLD's DETAILS page: a tap on row I, and LEFT / RIGHT on it (DIR -1 / 1: the detail goes to that wing and
// stays there). Returns whether it took the press.
void ui_ow_details_act(struct pd_ui* ui, int i);
// BATTLE's pages: a detail turned on or off (or BALANCE ALL AUTOMATICALLY), moved to a wing; a card stepped on to
// its next place (or PUT THE CARDS BACK).
void ui_bt_details_act(struct pd_ui* ui, int i);
bool ui_bt_details_move(struct pd_ui* ui, int i, int dir);
void ui_bt_cards_act(struct pd_ui* ui, int i);
bool ui_ow_details_move(struct pd_ui* ui, int i, int dir);
// The HUD page's parts in order (SHINY HUNT's count only where the host keeps hunts).
int ui_hud_parts(const struct pd_ui* ui, int* out);
int pd_ui_opens_in_use(const struct pd_ui* ui);
// How many of COMPANION OPENS AS' choices its pickers offer: SECOND SCREEN only with a second display.
int pd_ui_opens_count(const struct pd_ui* ui);
void pd_ui_view_pick(struct pd_ui* ui, int view);

#endif
