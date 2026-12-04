// SHARE CARD (the desktop's CARD tab, SAVE PICTURE): one picture of a save to post anywhere - the game's own trainer
// card (pd_card, drawn from the player's ROM) beside the party, the trainer's name and the game, on a coloured frame.
// Pixel art at PD_SHARE_W x PD_SHARE_H; the host writes it PD_SHARE_SCALE times larger (1200 x 630, the size link
// previews use).
#ifndef PD_SHARE_INCLUDED
#define PD_SHARE_INCLUDED

#include <stdbool.h>
#include <stdint.h>

#include "pd_game.h"
#include "pd_snapshot.h"

#define PD_SHARE_W 400
#define PD_SHARE_H 210
#define PD_SHARE_SCALE 3

// The frame round the picture. Stored by the host (append only).
enum pd_share_frame { PD_SHARE_DUSK, PD_SHARE_SUNSET, PD_SHARE_MEADOW, PD_SHARE_SLATE, PD_SHARE_FRAMES };
extern const char* const pd_share_frame_names[PD_SHARE_FRAMES];

// What goes beside the card.
struct pd_share_info {
    char trainer[24]; // UTF-8; "" = left out
    char game[40];    // the game's name without its series prefix
    int partyCount;
    int species[6], level[6];
    bool shiny[6];
    bool champion;    // a Hall of Fame entry on the card's back
    char date[16];    // "2026-12-04"; "" = left out
};

// The picture from parts: card = the card's own pixels (cw x ch, 0 = see-through; NULL = no card), out =
// PD_SHARE_W x PD_SHARE_H, 0xRRGGBB. g (may be NULL) draws the party's icons; without it a ball stands in.
void pd_share_compose(const struct pd_game* g, const uint32_t* card, int cw, int ch, const struct pd_share_info* info,
                      int frame, uint32_t* out);

// The whole picture for this save: its card (front), its party and names. False when the game has no card here.
bool pd_share_render(const struct pd_game* g, const struct pd_snapshot* s, int frame, const char* date, uint32_t* out);

// out (PD_SHARE_W x PD_SHARE_H) made PD_SHARE_SCALE times larger, pixel for pixel, into big.
void pd_share_upscale(const uint32_t* out, uint32_t* big);

#endif
