/* GPL-3.0, see ../NOTICE. The launch splash: Ropeaway's logo inside a rope ring that draws itself round it (its top
 * half red, its bottom half white, the logo's cap colours), on the page colour of the APP THEME in force, before the
 * game list opens. About a second and a half; any key, button, click or touch skips it, and REDUCE MOTION shows it
 * still for a moment instead. Drawn at the window's own resolution (not the pixel canvas), so the logo stays smooth. */
#ifndef POCKET_LAUNCH_SPLASH_H
#define POCKET_LAUNCH_SPLASH_H
#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

#define SPLASH_MS 1600       // the whole splash
#define SPLASH_STILL_MS 700  // REDUCE MOTION: the finished picture, this long
#define SPLASH_RING_FROM 100 // the ring starts drawing...
#define SPLASH_RING_TO 900   // ...and is whole here
#define SPLASH_LOGO_FROM 650 // the logo pops in over this stretch
#define SPLASH_LOGO_TO 1050

struct splash_colors {
  uint32_t page, pageLow; // the page: a fade from top to bottom (0xRRGGBB)
  uint32_t red, white;    // the ring's two halves
  uint32_t outline;       // the dark rim round the ring
  uint8_t logoLight;      // the logo's brightness, 255 = as drawn (NIGHT TRAIL dims it)
};

/* The colours for an APP THEME (app_theme.h) and DARK MODE. NIGHT TRAIL dims the ring too. */
void splash_colors_for(int appTheme, bool dark, struct splash_colors *out);

/* How much of the ring is drawn at MS (0..1, eased), and how far the logo has popped in (scale and alpha 0..1). */
float splash_ring_at(Uint32 ms);
void splash_logo_at(Uint32 ms, float *scale, float *alpha);

/* An arc of the ring as triangles into OUT (at most MAX vertices; returns how many): the band from radius R - THICK/2
 * to R + THICK/2 round (CX, CY), from angle FROM to TO (radians, 0 = right, growing clockwise on screen). */
int splash_arc(float cx, float cy, float r, float thick, float from, float to, uint32_t color, SDL_Vertex *out,
               int max);

/* The logo (the PNG built into the program) as a texture, or NULL. */
SDL_Texture *splash_logo(SDL_Renderer *renderer);

/* One frame of the splash at MS into an OW x OH output (the renderer's own pixels). LOGO may be NULL. */
void splash_draw(SDL_Renderer *renderer, SDL_Texture *logo, int ow, int oh, const struct splash_colors *c, Uint32 ms);
#endif
