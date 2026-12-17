// LAYOUT FOR: the layout settings (COMPANION VIEW today; more join PD_LAYOUT_KEYS later) can be set Global, for a
// console profile (GBA, GB/GBC, NDS, 3DS, FAN RPG) or for one game, and the most specific level that has a value wins.
// A level with no value of its own follows the level above it, and can be made to follow it again.
//
// Global is the usual settings file's value. A profile keeps its values in its own small file, a game in another
// (the host says where: the desktop's DATA/layout-profiles/<id>.ini and DATA/game-settings/<rom>.layout.ini). The
// Android app keeps the same levels, ids and order in companion/LayoutScopes.kt, with keys in its preferences.
#pragma once

#include <stdbool.h>

enum pd_layout_profile { PD_LPROFILE_GBA, PD_LPROFILE_GB, PD_LPROFILE_NDS, PD_LPROFILE_3DS, PD_LPROFILE_FAN, PD_LPROFILES };

enum pd_layout_level { PD_LEVEL_GLOBAL, PD_LEVEL_PROFILE, PD_LEVEL_GAME, PD_LEVELS };

enum pd_layout_key {
    PD_LAYOUT_VIEW,  // COMPANION VIEW, an enum pd_companion_view
    PD_LAYOUT_OPENS, // COMPANION OPENS AS, an enum pd_opens_as; Global may follow AUTO (PD_LAYOUT_FOLLOWS)
    PD_LAYOUT_OVERWORLD,  // OVERWORLD, an enum pd_overworld (pd_overworld.h); Global may follow AUTO
    PD_LAYOUT_OW_DETAILS, // ... its details, a bit per enum pd_ow_detail
    PD_LAYOUT_OW_SIDES,   // ... and the wings' pins, two bits a detail
    PD_LAYOUT_BATTLE,     // BATTLE, an enum pd_battle (pd_battle.h); Global may follow AUTO
    PD_LAYOUT_BT_DETAILS, // ... BATTLE WINGS' details, a bit per enum pd_bt_detail
    PD_LAYOUT_BT_SIDES,   // ... their pins, two bits a detail
    PD_LAYOUT_BT_CARDS,   // ... and FULL SCREEN CARDS' places, three bits a card
    PD_LAYOUT_KEYS
};

#define PD_LAYOUT_FOLLOWS (-1) // a profile's or a game's value that isn't set: it follows the level above
// Above Global, for a key whose Global can follow it (COMPANION OPENS AS, OVERWORLD, BATTLE): the AUTO layout
// (linux/auto_layout.h), which the host works out. pd_layout_value_at then gives PD_LAYOUT_FOLLOWS with *from
// PD_LEVEL_AUTO.
#define PD_LEVEL_AUTO (-1)

// A profile's or a game's own values: PD_LAYOUT_FOLLOWS where it has none.
struct pd_layout_layer {
    int v[PD_LAYOUT_KEYS];
    bool moved; // a game's file: THIS GAME ONLY's own value was moved in once (the host's one-time move)
};

struct pd_layout_scopes {
    int global[PD_LAYOUT_KEYS];
    struct pd_layout_layer profile, game;
    int profileId; // the running game's enum pd_layout_profile, -1 with no game (the library)
    bool hasGame;  // a game is running: THIS GAME is a level
    int editing;   // LAYOUT FOR: the level the layout rows change, an enum pd_layout_level
    bool profileDirty, gameDirty; // a level changed since its file was written
};

// The ids both apps share ("gba", "gb", "nds", "3ds", "fan"; "global", "profile", "game"; "view", "opens",
// "overworld", "details", "sides", "battle", "battle_details", "battle_sides", "cards").
const char* pd_layout_profile_id(int profile);
// What a profile is called on screen: "GBA", "GB/GBC", "NDS", "3DS", "FAN RPG".
const char* pd_layout_profile_name(int profile);
const char* pd_layout_level_id(int level);
const char* pd_layout_key_id(int key);
// The profile of a game type (enum pd_screen_kind): both 3DS players share the 3DS profile.
int pd_layout_profile_of_kind(int screenKind);
// Whether v is a value the key can take.
bool pd_layout_valid(int key, int v);
// Whether the key's Global can follow AUTO (COMPANION OPENS AS, OVERWORLD, BATTLE), so Global has no value of its own
// until one is picked.
bool pd_layout_auto_above(int key);

// AUTO's pick of a key that can follow it, for the running game on this screen (linux/auto_layout.h, the app's
// AutoLayout.kt): the host keeps it up to date (a game starting, the window or display changing, a controller coming
// or going). Until it does: SIDE PANEL, RIGHT, SINGLE SCREEN WITH DETAILS and BATTLE WINGS, the defaults before AUTO.
void pd_layout_set_auto(int key, int v);
int pd_layout_auto(int key);
// A key's value with AUTO worked out: V when the key can take it, else AUTO's pick (PD_LAYOUT_FOLLOWS on a key that
// can't follow AUTO: its first value).
int pd_layout_resolved(int key, int v);

void pd_layout_layer_clear(struct pd_layout_layer* layer);
// Starts the levels for a game of [profile] (-1: none) with or without a game, Global's values from the settings.
void pd_layout_begin(struct pd_layout_scopes* s, const int global[PD_LAYOUT_KEYS], int profile, bool hasGame);

// The levels there are now: Global, the profile with one, the game with one.
bool pd_layout_level_there(const struct pd_layout_scopes* s, int level);
// LAYOUT FOR's next level, round again.
int pd_layout_next_level(const struct pd_layout_scopes* s);
// What a level is called on screen: "GLOBAL", "GBA PROFILE", "THIS GAME", "AUTO" for PD_LEVEL_AUTO (into buf).
const char* pd_layout_level_name(const struct pd_layout_scopes* s, int level, char* buf, int size);

// The value a level gives: its own, or the one above's when it has none. *from (may be NULL) = the level it comes from.
int pd_layout_value_at(const struct pd_layout_scopes* s, int key, int level, int* from);
// The value in use: the most specific level that has one.
int pd_layout_in_use(const struct pd_layout_scopes* s, int key, int* from);
// The level has its own value (Global always has, but for a key that can follow AUTO).
bool pd_layout_own(const struct pd_layout_scopes* s, int key, int level);
// Sets the level's own value (PD_LAYOUT_FOLLOWS on a profile or game, or on Global for a key that can follow AUTO:
// follows the level above again).
void pd_layout_set(struct pd_layout_scopes* s, int key, int level, int v);
// The level LAYOUT FOR starts at: where the in-use COMPANION VIEW comes from, so a change is seen at once.
int pd_layout_start_level(const struct pd_layout_scopes* s);

// The level a level follows: the game's console profile (or Global) for the game, Global for the profile, AUTO for
// Global (PD_LEVEL_AUTO; only a key that can follow it has that).
int pd_layout_above(const struct pd_layout_scopes* s, int level);

// The one-time move of THIS GAME ONLY's COMPANION VIEW and COMPANION OPENS AS (the desktop kept the view in that game's
// own settings file; reading it moved an old view's opening to COMPANION OPENS AS, pd_opens_move): a game whose level
// hasn't had them yet takes them as its own, unless the levels above already give them (opens PD_OPENS_AUTO: none).
// True when the game's level changed (its file is then to be written, moved or not, so the move happens once).
bool pd_layout_move_in(struct pd_layout_scopes* s, int gameOnlyView, int gameOnlyOpens);

// A layer's file: "view=3" lines, "moved=1"; a missing or bad value follows. False when the file can't be read.
bool pd_layout_layer_load(const char* path, struct pd_layout_layer* layer);
// Writes it (through a .tmp, moved over); a layer with no values and not moved takes its file away.
bool pd_layout_layer_save(const char* path, const struct pd_layout_layer* layer);
// The layer has no values of its own.
bool pd_layout_layer_empty(const struct pd_layout_layer* layer);
