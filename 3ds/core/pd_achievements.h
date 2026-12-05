// SPDX-License-Identifier: GPL-3.0-or-later
// What the ACHIEVEMENTS tab (pd_ui_achievements.c, the app's AchievementsScreen.kt) shows: the host fills it from its
// RetroAchievements client (linux/ra.c's ra_sync) and reads back what the tab asks for (a leaderboard's entries,
// TRY AGAIN). Plain data, so the tab draws the same on any host and in tests.
#ifndef PD_ACHIEVEMENTS_H
#define PD_ACHIEVEMENTS_H

#include <stdbool.h>
#include <stdint.h>

#define PD_ACH_MAX 300
#define PD_ACH_SECTIONS 12
#define PD_ACH_BOARDS 64
#define PD_ACH_ENTRIES 12

// Where the game's set stands, in the order the app's messages check it.
enum pd_ach_state {
    PD_ACH_SIGNED_OUT,  // nobody signed in: NOT SIGNED IN
    PD_ACH_OFFLINE,     // the server didn't answer: CAN'T REACH RetroAchievements, TRY AGAIN
    PD_ACH_LOOKING_UP,  // the ROM's hash asked for: LOOKING UP THIS ROM
    PD_ACH_NO_SET,      // the server doesn't know the ROM: NO ACHIEVEMENTS FOR THIS ROM (its hash)
    PD_ACH_UNSUPPORTED, // the server knows it as an unsupported version: NO ACHIEVEMENTS FOR THIS VERSION
    PD_ACH_NONE_YET,    // a known game with no set yet: NO ACHIEVEMENTS YET
    PD_ACH_READY,       // the list
};

struct pd_ach {
    uint32_t id;
    char title[64];
    char desc[160];
    char progress[24]; // "3/10", "" when the achievement isn't measured
    uint8_t percent;   // 0 ... 100, the measured part
    uint16_t points;
    bool unlocked;
    uint8_t section; // an index into sections
};

struct pd_ach_board {
    uint32_t id;
    char title[64];
    char desc[128];
    uint8_t section; // an index into boardSections
};

struct pd_ach_entry {
    uint32_t rank;
    char user[32];
    char score[24];
    bool mine;
};

// A leaderboard's page: the top entries, then the ones round the player (a gap between when they don't meet).
enum pd_ach_board_state { PD_BOARD_LOADING, PD_BOARD_ERROR, PD_BOARD_READY };
struct pd_ach_board_page {
    uint32_t id; // the board open, 0 = none
    int state;   // enum pd_ach_board_state
    struct pd_ach_entry top[PD_ACH_ENTRIES], nearby[PD_ACH_ENTRIES];
    int topCount, nearCount;
    uint32_t total; // how many entries the board has
};

struct pd_achievements {
    int state; // enum pd_ach_state
    char user[32];
    char hash[33];     // the ROM's RetroAchievements hash (NO_SET says it)
    char paused[40];   // "" or why achievements are paused ("CHEATS ON")
    int unlocked, total, points, pointsTotal;
    char sections[PD_ACH_SECTIONS][40];
    int sectionCount;
    struct pd_ach list[PD_ACH_MAX];
    int count;
    char boardSections[PD_ACH_SECTIONS][40];
    int boardSectionCount;
    struct pd_ach_board boards[PD_ACH_BOARDS];
    int boardCount;
    struct pd_ach_board_page page;
    // The tab's asks, taken (and cleared) by the host: a board's entries, and TRY AGAIN.
    uint32_t wantBoard;
    bool wantRetry;
};

#endif
