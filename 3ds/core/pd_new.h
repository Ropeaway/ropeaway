// NEW tags (the app's NewFeatures): a just-shipped feature's settings row carries a green NEW for 7 days from the
// first launch of a build that has it. Every new feature gets an id here and the tag on its row.
#pragma once

#include <stdbool.h>

enum pd_new_feature {
    PD_NEW_CHEATS, // SETTINGS > CHEATS (codes, BUILT IN, IMPORT FILE)
    PD_NEW_HOME,   // the HOME tab: SETTINGS > HOME TAB
    PD_NEW_QUICK_HATCH, // GAMEPLAY > QUICK HATCH
    PD_NEW_WILD_PIN,    // GAMEPLAY > WILD PIN
    PD_NEW_SHINY_HUNT,  // the HUNT tab (its MORE tile) and the HUD's SHINY HUNT row
    PD_NEW_SPOILERS,    // SETTINGS > COMPANION > SPOILERS
    PD_NEW_LEVEL_UP,    // SETTINGS > QUALITY OF LIFE > LEVEL UP ALL
    PD_NEW_DOCKED,      // the desktop host's SETTINGS > SCREEN > DOCKED (linux/docked.h)
    PD_NEW_SHARE_CARD,  // the CARD tab's SAVE PICTURE (pd_share.h)
    PD_NEW_APP_THEME,   // the desktop's SETTINGS > APP THEME
    PD_NEW_MISSIONS,    // the MISSIONS tab (its MORE tile)
    PD_NEW_DS_ACHIEVEMENTS, // RetroAchievements in DS games: the game list's SETTINGS > RETROACHIEVEMENTS > ACCOUNT
    PD_NEW_SWITCH_GAME, // SETTINGS > APP > RESUME GAMES' INSTANT and the GAME menu's SWITCH GAME
    PD_NEW_FAME,        // the FAME tab's MORE tile (HALL OF FAME, pd_fame.h)
    PD_NEW_GAME_LOOK,   // SETTINGS > DISPLAY OPTIONS > LOOK
    PD_NEW_SHADER_PRESET, // SETTINGS > DISPLAY OPTIONS > SHADER > PRESET (desktop)
    PD_NEW_ACHIEVEMENTS, // the ACHIEVEMENTS tab (its MORE tile) on the desktop host
    PD_NEW_JOURNEY,     // the JOURNEY tab's MORE tile (pd_journey.h)
    PD_NEW_DISCORD,     // the desktop host's SETTINGS > APP > DISCORD STATUS (linux/discord_rpc.h)
    PD_NEW_CHALLENGES,  // the WEEKLY tab's MORE tile (pd_challenge.h)
    PD_NEW_SLOW_MOTION, // SPEED OPTIONS > SLOW SPEED (and the SLOW HOLD / SLOW TOGGLE hotkeys)
    PD_NEW_SKIP_ANIMS,  // GAMEPLAY > SKIP ANIMATIONS (and the RUN TOGGLE hotkey)
    PD_NEW_SAVE_BACKUPS, // the desktop game list's OPTIONS > SAVE BACKUPS (check and restore)
    PD_NEW_RECAP,       // SETTINGS > APP > RECAP ON START (WHERE WAS I on a game's start after a break)
    PD_NEW_BATTLE_CALC, // damage ranges on the moves and the battle wing's CATCH (LAYOUT > BATTLE RIGHT WING)
    PD_NEW_BUTTON_PROFILES, // a game's OPTIONS > GAME BUTTONS (its own buttons) and CONTROLS > BUTTON PROMPTS
    PD_NEW_BATTLE_BUTTONS, // the desktop host's SETTINGS > BATTLE BUTTONS (FIGHT / POKéMON / RUN over the game)
    PD_NEW_LANGUAGE,    // SETTINGS > APP > LANGUAGE (pd_tr.h)
    PD_NEW_TIPS,        // SETTINGS > APP > TIPS (pd_tips.h)
    PD_NEW_COLLECTION,  // the desktop host's SETTINGS > LIBRARY > COLLECTION (linux/collection.h)
    PD_NEW_VIEW,        // SETTINGS > SCREEN > VIEW (RETRO / MODERN)
    PD_NEW_MY_LOOK,     // the game list's SETTINGS > SCREEN > MY LOOK, and the companion's SIDE BARS
    PD_NEW_CUSTOMIZE,   // the game list's SETTINGS > SCREEN > CUSTOMIZE (linux/customize.h)
    PD_NEW_MYSTERY_DUNGEON, // Red Rescue Team's companion: its game's COMPANION row (INFO, OPTIONS)
    PD_NEW_DS_RESOLUTION, // a DS game's SETTINGS (gear tab) > DS RESOLUTION (melonDS's OpenGL renderer)
    PD_NEW_PC_BOOK,     // a PC fan game's GAME MENU: BAG, DEX and GUIDE (linux/main.c pc_book_page)
    PD_NEW_EDITOR_SECTIONS, // EDIT SAVE's Pokemon screen in sections (was HACK_SAVES' slot, a week past by then)
    PD_NEW_GEN5_SAVES,  // a DS game's EDIT SAVE, which opens Black / White and Black 2 / White 2 saves too
    PD_NEW_SAVE_SLOTS,  // the desktop game list's OPTIONS > SAVE SLOTS (linux/save_slots.h)
    PD_NEW_LOOKS,
    PD_NEW_LIBRARY_VIEW, // the desktop's SETTINGS > SCREEN > LIBRARY VIEW and SELECT on the game list       // the desktop's APP THEME rows STICKER, HANDHELD and NIGHT TRAIL (linux/app_theme.h)
    PD_NEW_HOTKEYS,     // SETTINGS > HOTKEYS by action: keys, combos, FF FASTER / SLOWER, ZOOM TOGGLE (linux/hotkeys.h)
    PD_NEW_FULL_SCREEN, // COMPANION VIEW > FULL SCREEN and its battle cards (linux/battle_cards.h)
    PD_NEW_SETUP_DOCTOR, // the desktop's SETTINGS > APP > SETUP DOCTOR (linux/setup_doctor.h)
    PD_NEW_FULLDEX,     // a game's OPTIONS > PLAYER: ROPEAWAY or FULLDEX (linux/fulldex.h)
    PD_NEW_DATA_PACKS,  // the desktop host's SETTINGS > APP > DATA PACKS (linux/datapack.h)
    PD_NEW_SAVE_IMPORT, // SETTINGS > LIBRARY > IMPORT SAVES and a game's OPTIONS > IMPORT SAVE (linux/save_import.h)
    PD_NEW_TEAM_CHECK,  // GUIDE > NEXT BOSS's TEAM CHECK under the next boss's team (pd_team_check.h)
    PD_NEW_SAFETY_NET,  // the desktop's SETTINGS > GAMEPLAY > SAFETY NET and STATES' SAFETY NET (linux/safety_net.h)
    PD_NEW_SHOWDOWN_PARTY, // PARTY's summary: COPY AS SHOWDOWN and COPY TEAM (pd_showdown.h)
    PD_NEW_POWER_PROFILES, // the desktop's SETTINGS > APP > POWER PROFILE and EDIT PROFILES (linux/power_profile.h)
    PD_NEW_MENU_SCALE,  // the desktop's SETTINGS > SCREEN > MENU SCALE (linux/ui_kit.h uk_set_scale)
    PD_NEW_XDELTA_PACKED, // the desktop's SETTINGS > LIBRARY > PATCH A ROM: xdelta patches xdelta3 compressed (LZMA, DJW)
    PD_NEW_QUICK_WHEEL, // the desktop's SETTINGS > QUICK MENU > OPEN (HOLD) and ACTIONS, and the new tiles
    PD_NEW_NATIVE3DS_WINDOW, // a game's OPTIONS > PLAYER: NATIVE 3DS playing inside the window (X so far)
    PD_NEW_AUTO_COMPANION, // AUTO: PARTY and BAG for a FireRed / Emerald hack nothing knows (pd_autoscan.h)
    PD_NEW_SECOND_SCREEN, // the desktop companion's SETTINGS > COMPANION > SECOND SCREEN (linux/second_screen.h)
    PD_NEW_SAVE_SYNC,   // the desktop's SETTINGS > SAVES > SYNC FOLDER (linux/save_sync.h)
    PD_NEW_N3DS_ONE_SCREEN, // 3DS LAYOUT's ONE SCREEN on a TV: the 3DS games' touch-screen menus on one screen
    PD_NEW_SECOND_SCREEN_DS, // a DS game's SETTINGS (gear tab) > SECOND SCREEN (linux/dsperate/second_screen_ds.h)
    PD_NEW_ONLINE_LINK, // the desktop's LINK PLAY > ONLINE: a link cable to another player through the co-op relay
    PD_NEW_AUTOSAVE,    // the desktop's SETTINGS > GAMEPLAY > AUTOSAVE and its question at the start (linux/autosave.h)
    PD_NEW_MUTE_BUTTON,      // the tab bar's MUTE chip and the quick menu's MUTE: its ACTIONS row and SOUND > MUTE GAME
    PD_NEW_DEFAULT_HOTKEYS,  // the new default hotkeys on the sticks and triggers: HOTKEYS' DISPLAY LAYOUT row
    PD_NEW_NEW_POKEMON, // a GBA game's EDIT SAVE: COPY IT, MAKE AN EGG and MAKE THE OTHER STARTERS (linux/save_edit.h)
    PD_NEW_LAST_FORM_SETS, // a GBA game's EDIT SAVE: PRESETS, NATURE, QUICK EVS and PERFECT go by the last form
    PD_NEW_3DS_SAVES,   // a 3DS game's EDIT SAVE: X / Y and Omega Ruby / Alpha Sapphire saves (n3ds/save_edit_3ds.cpp)
    PD_NEW_GEN7_SAVES,  // a 3DS game's EDIT SAVE: Sun / Moon and Ultra Sun / Ultra Moon saves, signed again (memecrypto.h)
    PD_NEW_BAG_MACHINES, // BAG's TM / HM pocket: each machine's move, its facts and who can learn it (pd_machines.h)
    PD_NEW_BAG_APPLY_ALL, // the companion BAG's party pick: APPLY TO ALL, and healing items greyed when nobody needs one
    PD_NEW_BALL_EDIT,   // EDIT SAVE's BALL: the ball a Pokemon was caught in (GBA and DS games, linux/save_edit.h)
    PD_NEW_QUICK_FLASH_ROD, // the desktop's quick menu FLASH and ROD tiles, as the app's: their QUICK MENU > ACTIONS rows
    PD_NEW_WING_ROOM,   // SETTINGS > SCREEN > WING ROOM: AUTO now steps DS ZOOM from where it stands (pd_screen_rows.h)
    PD_NEW_LAYOUT_SCOPES, // SETTINGS > SCREEN > LAYOUT FOR: COMPANION VIEW per Global, console profile or game (pd_layout_scope.h)
    PD_NEW_OPENS_AS,    // SETTINGS > SCREEN > COMPANION OPENS AS: a side panel, an overlay, full screen or a second display
    PD_NEW_OVERWORLD,   // SETTINGS > SCREEN > OVERWORLD: game only, details, wings you arrange, both screens (pd_overworld.h)
    PD_NEW_BATTLE,      // SETTINGS > SCREEN > BATTLE: battle wings you arrange, full screen cards you place (pd_battle.h)
    PD_NEW_AUTO_LAYOUT, // SETTINGS > SCREEN: OVERWORLD and BATTLE follow AUTO, which goes by the game and the screen
    PD_NEW_AUTO_SCREENS, // SETTINGS > SCREEN: ASPECT, DS LAYOUT, 3DS LAYOUT and a fan game's view follow AUTO too
    PD_NEW_PLAY_STATUS, // a game's OPTIONS > STATUS: NEW, UP NEXT, PLAYING, ON HOLD, DONE, DROPPED (linux/play_status.h)
    PD_NEW_PLAY_ORDERS, // SETTINGS > LIBRARY > PLAY ORDERS: make your own play order with any AI chat (linux/play_order.h)
    PD_NEW_UNCAUGHT_ALERT, // SETTINGS > GAMEPLAY > UNCAUGHT ALERT: a wild one the Pokedex hasn't caught is named (pd_uncaught.h)
    PD_NEW_NUZ_LEVEL_CAP, // the NUZLOCKE tab's LEVEL CAP: the next boss's top level, TEAM rows past it (pd_ui_nuzlocke.c)
    PD_NEW_REPEL_ASK,   // SETTINGS > HUD > REPEL STEPS: "use another?" when the count runs out (linux/repel_ask.h)
    PD_NEW_RESUME_3DS,  // SETTINGS > APP > RESUME GAMES: 3DS games keep their place too (n3ds_frontend.cpp)
    PD_NEW_GAME_WORKS, // a game's WORKS row (what works in it) and the reason under an N/A setting
    PD_NEW_REPORT_BUG,  // the desktop's SETTINGS > APP > REPORT A BUG and SETUP DOCTOR's Report a bug (linux/bug_report.h)
    PD_NEW_SHELF_LOOK,  // SETTINGS > SCREEN > SHELF LOOK: HOME's shelves as cartridges on a shelf (linux/home_screen.h)
    PD_NEW_BY_CONSOLE,  // SETTINGS > BY CONSOLE: a page per console (layout, DS and 3DS RESOLUTION) (linux/main.c)
    PD_NEW_SIDE_MENU,   // a GBA game's SETTINGS > MENU ON THE SIDE: zoomed out, its START menu at the edge (pk_wide.c)
    PD_NEW_CLEAN_FONT,  // MY LOOK > FONT TYPE's CLEAN: the program's own easier to read letters (linux/my_fonts.h)
    PD_NEW_DS_CHEEVOS,  // the desktop DS companion's CHEEVOS tab (RetroAchievements, under MORE) (companion_ui.cpp)
    PD_NEW_HIDDEN_GAMES, // the desktop's SETTINGS > LIBRARY > HIDDEN GAMES: each hidden game with SHOW (linux/main.c)
    PD_NEW_UNLIT_SCREEN, // SETTINGS > FILTER's UNLIT SCREEN on the desktop: the GBA's own unlit look (linux/unlit.h)
    PD_NEW_CLICK_SOUND,  // SETTINGS > SOUND > CLICK SOUND on the desktop: the game's own click (linux/click_sound.h)
    PD_NEW_BATTLE_STYLE, // SETTINGS > COMPANION > BATTLE STYLE on the desktop: GEN 5's battle screen (pd_ui_battle_gen5.c)
    PD_NEW_BATTLE_BOXES, // BATTLE's FULL SCREEN CARDS in a GBA game: the panel in the game's text box (linux/battle_box.h)
    PD_NEW_PLAYER_LOOK, // a FireRed / LeafGreen / Emerald / Ruby / Sapphire game's MAKEOVER > PLAYER LOOK on the desktop (player_look.h)
    PD_NEW_TEXT_LOOK,   // a FireRed / LeafGreen / Emerald game's SETTINGS > MAKEOVER > TEXT LOOK on the desktop (text_look.h)
    PD_NEW_FOLLOWER,    // a GBA game's SETTINGS > MAKEOVER > FOLLOWER on the desktop (linux/follower.h)
    PD_NEW_WING_CARDS,  // OVERWORLD DETAILS' QUICK SET and its new cards: NEXT LEADER, WEAK TO, DEX (pd_overworld.c)
    PD_NEW_CRASH_REPORTS, // the desktop's SETTINGS > APP > CRASH REPORTS: a crash's report offered at the next start (crash_report.h)
    PD_NEW_OVERLAY,       // the desktop's SETTINGS > SCREEN > OVERLAY: a frame round a GB / GBA game (linux/overlay.h)
    PD_NEW_DS_SHINY_ODDS, // a DS game's SETTINGS (gear tab) > SHINY ODDS (app/src/main/cpp/nds/pk_nds_shiny.h)
    PD_NEW_HOME_TABS,     // HOME's PLAY ORDER (phase shelves) and ORIGINALS (its looks) tabs on the desktop (linux/main.c)
    PD_NEW_BUTTON_LOOK,   // SETTINGS > 3DS > BATTLE BUTTON LOOK: Sun .. Ultra Moon's battle buttons (n3ds_usum_look.h)
    PD_NEW_LIBRARY_SYSTEMS, // SETTINGS > LIBRARY > SYSTEMS ON HOME: which systems' games the list shows (linux/main.c)
    PD_NEW_EDIT_MOVES,    // EDIT SAVE's MOVES page: the four moves beside what it can learn now and later (linux/moves_view.h)
    PD_NEW_CONTEST_STATS, // EDIT SAVE's CONTEST STATS page and its READY TO EVOLVE (linux/contest.h)
    PD_NEW_CHEATS_CLEAR,  // CHEATS > REMOVE > REMOVE ALL: every code of the game gone at once (pd_cheats_remove_all)
    PD_NEW_DS_EDGE_MENU,  // SETTINGS > DS > MENU AT THE EDGE: ONE SCREEN's column of a DS game's menu buttons (ds_start.h)
    PD_NEW_HEAL,          // HEAL: the quick menu's tile, the HUD's button and the HEAL PARTY hotkey (linux/field_items.h)
    PD_NEW_COUNT
};

#define PD_NEW_DAYS 7

// Reads [path] (one "id=unix seconds" a line), dates every feature it doesn't have yet [now] and writes it back when
// one was added. Returns the PD_NEW_* bits still new at [now]. A file that can't be read dates them all [now].
unsigned long long pd_new_tags(const char* path, long long now);
// The same from dates in hand (0 = not dated yet: new), for tests and hosts that keep the dates elsewhere.
unsigned long long pd_new_tags_at(const long long since[PD_NEW_COUNT], long long now);
// One feature's tag, any of them: pd_new_tags' bits stop at 64, so a feature from PD_NEW_FIRST_WIDE on is read here.
#define PD_NEW_FIRST_WIDE 64
bool pd_new_on(const char* path, int feature, long long now);
const char* pd_new_key(int feature);
