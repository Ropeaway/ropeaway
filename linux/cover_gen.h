/* GPL-3.0, see ../NOTICE. GENERATED COVERS: a tall 600 x 900 cover for a GBA game nobody has tall art for, made from
 * the player's own ROM (its title screen, its player's picture) and the key Pokemon's official artwork. */
#ifndef POCKET_COVER_GEN_H
#define POCKET_COVER_GEN_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { COVER_W = 600, COVER_H = 900, COVER_SCREEN_W = 240, COVER_SCREEN_H = 160, COVER_PIC = 64 };

/* What a cover is made of. Pixels are 0xAARRGGBB (alpha 0 = clear). */
struct cover_parts {
  bool hasTitle; // the title screen, as the game shows it
  uint32_t title[COVER_SCREEN_W * COVER_SCREEN_H];
  bool hasPlayer; // the player's trainer picture
  uint32_t player[COVER_PIC * COVER_PIC];
  const uint32_t *art; // the key Pokemon's artwork (any size), or NULL
  int artW, artH;
  bool hasSprite; // ... else its front sprite from the ROM
  uint32_t sprite[COVER_PIC * COVER_PIC];
};

/* The title screen: the ROM run with no save and no sound, START pressed once to skip the intro, and of the frames
 * seen the one most like a title (the most logo yellow in its top part). False when the core can't run it. */
bool cover_gen_title(const char *romPath, uint32_t *out);
/* The player's trainer picture: the ROM's trainer picture table (found by its shape) at the player's place in an
 * Emerald- or FireRed-made game (hacks swap their own hero in there). False when there's none to find. */
bool cover_gen_player(const uint8_t *rom, size_t len, uint32_t *out);
/* The National Dex number of the Pokemon on the box of the game the ROM's header names (Emerald 384 ...), 0 none. */
int cover_gen_mascot(const uint8_t *rom, size_t len);
/* Where the title screen's logo is: the box around its yellow, grown to take in its outline and the words under
 * it. False when the screen has no logo yellow. */
bool cover_gen_logo_box(const uint32_t *title, int *x, int *y, int *w, int *h);
/* The cover, COVER_W x COVER_H, from its parts. */
void cover_gen_compose(const struct cover_parts *p, uint32_t *out);
/* A PNG of w x h 0xAARRGGBB pixels (opaque RGB), malloc'd; NULL on failure. */
unsigned char *cover_gen_png(const uint32_t *px, int w, int h, size_t *len);
/* All of it for a GBA ROM: the parts (the artwork from the web, kept in CACHE_DIR/<number>.png once fetched), then the
 * cover as a PNG, malloc'd. NULL when the ROM can't be read or run. */
unsigned char *cover_gen_make(const char *romPath, const char *cacheDir, size_t *len);
#endif
