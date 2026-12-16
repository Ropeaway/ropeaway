// SCREEN rows per game type: which display and layout rows do something for which kind of game, so SETTINGS shows a
// row only where it works (a GBA game's companion has no GAME TOUCH: only a DS game reads it). The Android app keeps
// a table with the same ids (app/.../companion/ScreenRows.kt), each app marking where its own players read a row.
// Hidden rows keep their saved values: this only decides what is drawn.
#pragma once

#include <stdbool.h>

enum pd_screen_kind { PD_SCREEN_GBA, PD_SCREEN_GB, PD_SCREEN_NDS, PD_SCREEN_N3DS, PD_SCREEN_NATIVE_3DS, PD_SCREEN_FAN, PD_SCREEN_KINDS };

enum pd_screen_row {
    PD_SROW_FILTER,      // FILTER (LCD, LCD PAPER, SCANLINES, CRT, SUBPIXEL)
    PD_SROW_GRID,        // GRID, under an LCD filter
    PD_SROW_BRIGHTNESS,  // BRIGHTNESS
    PD_SROW_GAME_TOUCH,  // GAME TOUCH: the DS touch screen under the mouse or the screen's touch
    PD_SROW_DS_LAYOUT,   // DS LAYOUT
    PD_SROW_3DS_LAYOUT,  // 3DS LAYOUT
    PD_SROW_TOUCH_GROWS, // TOUCH GROWS, TOUCH IN WING's touch screen
    PD_SROW_WING_ROOM,   // WING ROOM, the wings beside the game
    PD_SCREEN_ROWS
};

#define PD_SCREEN_BIT(k) (1u << (k))
#define PD_SCREEN_GB_GBA (PD_SCREEN_BIT(PD_SCREEN_GBA) | PD_SCREEN_BIT(PD_SCREEN_GB))
#define PD_SCREEN_3DS (PD_SCREEN_BIT(PD_SCREEN_N3DS) | PD_SCREEN_BIT(PD_SCREEN_NATIVE_3DS))

// The game kinds each row works for (the display audit, checked against the players' code).
static const unsigned pd_screen_row_kinds[PD_SCREEN_ROWS] = {
    [PD_SROW_FILTER] = PD_SCREEN_GB_GBA,
    [PD_SROW_GRID] = PD_SCREEN_GB_GBA,
    [PD_SROW_BRIGHTNESS] = PD_SCREEN_GB_GBA,
    [PD_SROW_GAME_TOUCH] = PD_SCREEN_BIT(PD_SCREEN_NDS),
    [PD_SROW_DS_LAYOUT] = PD_SCREEN_BIT(PD_SCREEN_NDS),
    [PD_SROW_3DS_LAYOUT] = PD_SCREEN_3DS,
    [PD_SROW_TOUCH_GROWS] = PD_SCREEN_BIT(PD_SCREEN_NDS) | PD_SCREEN_3DS,
    [PD_SROW_WING_ROOM] = PD_SCREEN_GB_GBA | PD_SCREEN_BIT(PD_SCREEN_NDS) | PD_SCREEN_3DS,
};

// The ids both apps share, for tests and notes.
static const char* const pd_screen_row_ids[PD_SCREEN_ROWS] = {
    "filter", "grid", "brightness", "game_touch", "ds_layout", "n3ds_layout", "touch_grows", "wing_room",
};
static const char* const pd_screen_kind_ids[PD_SCREEN_KINDS] = {"gba", "gb", "nds", "n3ds", "native", "fan"};

static inline bool pd_screen_row_shown(int row, int kind) {
    return row >= 0 && row < PD_SCREEN_ROWS && kind >= 0 && kind < PD_SCREEN_KINDS &&
           (pd_screen_row_kinds[row] & PD_SCREEN_BIT(kind)) != 0;
}
