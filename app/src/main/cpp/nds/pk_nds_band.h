// ONE SCREEN's battle band and X menu panel for a DS game, made by the desktop's own code (linux/dsperate/ds_band.h, laid
// out as FullDex's one-screen view), so the Android app shows the same buttons in the same places. A band goes to the app
// as a list of numbers (companion/ui/DsBand.kt reads it):
//   the places that take a press: how many, then for each its box in the window and its button on the touch screen
//     (x, y, w, h, x, y, w, h; a place that isn't there has w 0);
//   the panel under the buttons: x, y, w, h, colour, 1 with a border;
//   the pictures: how many, then for each the place it shows (-1: only a picture), x, y, w, h, its own w and h, its
//     PK_NDS_BAND_* bits, its outline's colour, and its pixels (ARGB).
#pragma once
#include <cstdint>
#include <vector>

struct PkNdsFieldGame;
struct DsPieceGame;

enum { PK_NDS_BAND_COMMANDS = 1, PK_NDS_BAND_MOVES = 2, PK_NDS_BAND_MENU = 3 };
enum { PK_NDS_BAND_SHADED = 1, PK_NDS_BAND_RING = 2, PK_NDS_BAND_BRACKETS = 4, PK_NDS_BAND_CARD = 8 };

// What a game's bands are cut from: Gen 4's battle buttons, HeartGold / SoulSilver's X menu, or Gen 5's of both.
struct PkNdsBandGame {
    const DsPieceGame* battle = nullptr;
    const DsPieceGame* menu = nullptr;
    bool gen5 = false, sequel = false;
    bool any() const { return battle || menu || gen5; }
};
PkNdsBandGame pk_nds_band_game(const PkNdsFieldGame* field, const PkNdsFieldGame* battleField, const char code[4]);

struct PkNdsBandAsk {
    int what = 0;                 // PK_NDS_BAND_COMMANDS / MOVES / MENU
    int x = 0, y = 0, w = 0, h = 0;   // the top screen in the window
    int windowW = 0;              // the window's width
    int right = 0;                // the picture's right edge (the window's with EXPAND)
    int chosen = -1;              // the place the controller is on (Gen 5's cursor is the game's own)
};

// Where the battle's message ends on the top screen (ARGB): all Gen 5's band takes from it.
int pk_nds_band_message_end(const uint32_t* top);
// The X menu's buttons are on the touch screen now (ARGB pixels).
bool pk_nds_band_menu_drawn(const PkNdsBandGame& game, const uint32_t* touch);
// The band for ask, from both screens (ARGB); empty when its buttons aren't on the touch screen.
void pk_nds_band_make(const PkNdsBandGame& game, const PkNdsBandAsk& ask, const uint32_t* top, const uint32_t* touch,
    std::vector<int32_t>& out);
