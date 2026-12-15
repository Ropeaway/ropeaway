/* GPL-3.0, see ../NOTICE. The on-screen keyboard (a name, a key, a search) in the three new looks: the field and the
 * keys on the UI kit, inside the card of a settings_view page drawn bare. The pixel keyboard's rows, keys and taps. */
#ifndef POCKET_KEYBOARD_VIEW_H
#define POCKET_KEYBOARD_VIEW_H
#include <SDL.h>
#include <stdbool.h>
#include <stddef.h>

#include "ui_kit.h"

enum { KV_COLS = 10, KV_ROWS = 5 }; // four rows of letters, then the wide keys

struct keyboard_view {
  const char *field;                // what the field shows (a star a letter for a password)
  size_t cursor;                    // bytes of FIELD before the cursor
  bool caret;                       // the cursor drawn (it blinks)
  const char *const *rows;          // KV_ROWS - 1 rows of KV_COLS letters
  const char *const *wide;          // the last row's four keys
  bool lower;                       // the letters in small letters
  int row, col, pressed;            // the key under the cursor; the key a finger is on (row * KV_COLS + col, -1 none)
  SDL_FRect fieldBox;               // after a draw: the field, for taps
  float textX, textPx;              // after a draw: where the field's text starts, and its size
  SDL_FRect keys[KV_ROWS][KV_COLS]; // after a draw: each key (w = 0: none)
};

/* The field and the keys inside BODY (a bare settings_view's card) on a window OW x OH. */
void keyboard_view_draw(struct ukit *u, const struct uk_look *l, int ow, int oh, SDL_FRect body,
                        struct keyboard_view *v);
/* The key at (X, Y) from the last draw (row * KV_COLS + col), or -1. */
int keyboard_view_hit(const struct keyboard_view *v, float x, float y);
/* Where a tap at X in the field puts the cursor: the byte offset of the nearest gap between letters of TEXT. */
size_t keyboard_view_cursor_at(struct ukit *u, const struct uk_look *l, const struct keyboard_view *v,
                               const char *text, float x);
#endif
