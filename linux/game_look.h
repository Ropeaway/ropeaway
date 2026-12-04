/* GPL-3.0, see ../NOTICE. LOOK: THIS GAME on the desktop host (SETTINGS > DISPLAY OPTIONS > LOOK, a DS game's SET tab): a game's own SHADER, COLORS, FILTER, GRID and
 * BRIGHTNESS, kept in DATA/game-looks/<rom file name>.ini while every other setting stays the usual one (or THIS GAME
 * ONLY's). GBA, Game Boy, DS and 3DS games all use it; a DS or 3DS game keeps only what its own SET tab has. */
#ifndef POCKET_GAME_LOOK_H
#define POCKET_GAME_LOOK_H
#include <stdbool.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

struct game_look {
  int shader, colors, filter, grid, brightness;
  char preset[200]; /* SHADER > PRESET's .slangp, under DATA/shaders ("" = none) */
};

/* DATA/game-looks/<name>.ini, name being the ROM's file name (as states and saves are named). */
void game_look_path(char *out, size_t size, const char *root, const char *name);
/* The game's look into *look: true when it has one. A value the file doesn't have, or has out of range, leaves
 * look's own (the usual setting) as it is. */
bool game_look_load(const char *path, struct game_look *look);
/* Writes it (through a .tmp, then moved over), making game-looks/ first. */
bool game_look_save(const char *path, const struct game_look *look);
/* Back to the usual look: the file goes. */
bool game_look_forget(const char *path);
#ifdef __cplusplus
}
#endif
#endif
