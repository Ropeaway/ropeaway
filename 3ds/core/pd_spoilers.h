// SPDX-License-Identifier: GPL-3.0-or-later
// SPOILERS (the app's Spoilers.kt): play without spoilers. Per game, SETTINGS > COMPANION > SPOILERS is SHOW or HIDE,
// and while it hides, each screen keeps to what the game has shown the player: a Pokemon not seen is "-----" or "???",
// a level-up move past the level the player has it at is "???", NEXT BOSS shows the next one only. Seen = the save's
// Pokedex seen marks, the species the companion read (party, battles), and what the player tapped open (SHOW IT, a
// hidden move). A save that never answered is asked once a run: an early save once it's been in the game a moment, else
// the first time the DEX or the GUIDE opens. Never answered = SHOW.
//
// The running game's state is pd_spoil (NULL = nothing hidden: hosts that don't keep it); the host keeps its text.
#ifndef PD_SPOILERS_H
#define PD_SPOILERS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct pd_game;
struct pd_snapshot;

#define PD_SPOIL_UNANSWERED (-1)
#define PD_SPOIL_SHOW 0
#define PD_SPOIL_HIDE 1
#define PD_SPOIL_SPECIES 4096 // species ids kept (an expansion game's run past 1,500)
#define PD_SPOIL_MOVES 512    // hidden moves tapped open, kept per game
#define PD_SPOIL_ASK_AFTER 3  // samples in the game before an early save is asked

struct pd_spoil_move {
    uint16_t species, level, move;
};

struct pd_spoilers {
    int choice; // PD_SPOIL_UNANSWERED, _SHOW or _HIDE
    uint8_t seen[PD_SPOIL_SPECIES / 8];  // the species the companion read
    uint8_t shown[PD_SPOIL_SPECIES / 8]; // the species tapped open (SHOW IT)
    int moveCount;
    struct pd_spoil_move moves[PD_SPOIL_MOVES]; // the moves tapped open
    uint8_t levels[PD_SPOIL_SPECIES]; // the highest level of each species in the party (each sample's; not kept)
    bool dirty;      // the text changed: the host writes it
    bool asked;      // asked this run, whatever the answer
    int inGameSamples;
    bool asking;     // the question is up (the companion's PD_OVERLAY_SPOILERS)
};

// The running game's, or NULL.
extern struct pd_spoilers* pd_spoil;

// A game's text (NULL or "" = never answered, nothing seen); the run's state starts over.
void pd_spoilers_load(struct pd_spoilers* sp, const char* text);
// "v1", then "choice", "seen" (comma-separated species) and "move" lines. Returns the whole text's length, written as far
// as len allows (always ended).
size_t pd_spoilers_encode(const struct pd_spoilers* sp, char* out, size_t len);

// HIDE is on for the running game.
bool pd_spoil_hiding(void);
// SETTINGS > SPOILERS, or the question's answer.
void pd_spoil_set(bool hide);
// The question went by unanswered: asked again on a later run.
void pd_spoil_dismiss(void);

// Whether [species] (the game's id) counts as seen. Not hiding: the Pokedex's mark, or everything with no Pokedex read
// (the screens' old rule). Hiding: the mark, the companion read it, or it was tapped open.
bool pd_spoil_seen(const struct pd_game* g, const struct pd_snapshot* s, int species);
// The same for a national number (0 = none).
bool pd_spoil_seen_national(const struct pd_game* g, const struct pd_snapshot* s, int national);
// Hiding and [species] not seen: a name to keep back.
bool pd_spoil_unseen(const struct pd_game* g, const struct pd_snapshot* s, int species);
// SHOW IT: [species] stays shown in this game.
void pd_spoil_reveal_species(int species);

// The highest level the player has [species] at in the party; 0 = none.
int pd_spoil_known_level(int species);
// Whether a level-up move at [level] is still to come: level 1 moves are known from the start, a move on evolving
// (level 0) once you have one. Not hiding: never.
bool pd_spoil_move_ahead(int species, int level, int move);
void pd_spoil_reveal_move(int species, int level, int move);

// Each sample of the running game: the species read go on the seen list, and a new save that never answered is asked.
void pd_spoil_sample(const struct pd_game* g, const struct pd_snapshot* s);
// The DEX or the GUIDE opened: a save that never answered is asked over it, once a run.
void pd_spoil_page_opened(void);

#endif
