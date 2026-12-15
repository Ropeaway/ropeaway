/* GPL-3.0, see ../NOTICE. The UI kit: Ropeaway's screens outside a game drawn at the window's own resolution (not
 * the pixel canvas), in the three looks of the redesign: STICKER (cream cards, thick ink outlines, hard shadows,
 * Fredoka), HANDHELD (purple shell, LCD green panels, Pixelify Sans) and NIGHT TRAIL (dim warm near-black, Outfit).
 * Text is sentence case in the look's own font (built into the program, SIL Open Font License, see
 * fonts/OFL-*.txt); shapes are rounded rectangles with smooth edges, outlines and shadows; progress is a rope meter.
 *
 * Every size is in "em": the look's base text size for the window (uk_em). */
#ifndef POCKET_UI_KIT_H
#define POCKET_UI_KIT_H
#include <SDL.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { UK_FACE_FREDOKA, UK_FACE_PIXELIFY, UK_FACE_OUTFIT, UK_FACES };

/* One look's colours (0xRRGGBB) and shapes. */
struct uk_look {
  int theme;                 // the APP THEME it is for
  uint32_t page, pageLow;    // the ground (a fade from top to bottom)
  uint32_t bar, onBar;       // the top bar
  uint32_t panel;            // HANDHELD: the LCD panel inside the shell (0 = none)
  uint32_t card, ink, edge;  // cards, their text, outlines
  uint32_t accent, onAccent; // the main button, a picked tab
  uint32_t sel, onSel;       // a picked card
  uint32_t muted;            // secondary text
  uint32_t shadow;           // the hard shadow's colour
  float edgeW;               // outline width, em
  float radius;              // card corners, em
  float shadowX, shadowY;    // hard shadow offset, em (0 = none)
  float insetShade;          // HANDHELD: a darker strip inside the bottom of buttons, em (0 = none)
  int face;                  // UK_FACE_*
  bool barEdge;              // a rule under the top bar
  bool dimArt;               // NIGHT TRAIL: box art a little darker
  bool lcdArt;               // HANDHELD: box art tinted green
};

/* The look for an APP THEME (app_theme.h) and DARK MODE. THEMES that aren't one of the three get STICKER's. */
void uk_look_for(int appTheme, bool dark, struct uk_look *out);
/* The three new looks (the ones this kit draws the whole game list for). */
bool uk_look_is_new(int appTheme);

/* The base text size in pixels for an output of OW x OH (a 1280 x 800 window: about 25). */
float uk_em(int ow, int oh);
/* MENU SCALE: every uk_em this much bigger or smaller, in percent (90 to 150; 100 the mockups' size). */
void uk_set_scale(int percent);
int uk_scale(void);

/* A face's TrueType file as built into the program (BOLD the SemiBold), and its size in bytes. */
const unsigned char *uk_face_ttf(int face, bool bold, size_t *size);

struct ukit;
/* The kit for a renderer (its fonts' letters are made as they are needed, per size). */
struct ukit *uk_open(SDL_Renderer *r);
void uk_close(struct ukit *u);
SDL_Renderer *uk_renderer(struct ukit *u);

/* Text, UTF-8, its top-left at (X, Y), PX pixels tall (the em box); BOLD the SemiBold. Returns its width. Letters a
 * face lacks are left out. MAXW > 0: cut with "..." to fit. */
float uk_text(struct ukit *u, int face, bool bold, float px, float x, float y, uint32_t rgb, const char *s, float maxw);
float uk_text_alpha(struct ukit *u, int face, bool bold, float px, float x, float y, uint32_t rgb, uint8_t a,
                    const char *s, float maxw);
float uk_text_width(struct ukit *u, int face, bool bold, float px, const char *s);
/* Wraps S into at most MAXLINES lines of width W, the last cut with "..."; draws them LINEH apart. Returns how many. */
int uk_text_wrap(struct ukit *u, int face, bool bold, float px, float x, float y, float w, float lineh, int maxLines,
                 uint32_t rgb, const char *s);

/* A filled rounded rectangle with smooth edges. */
void uk_rrect(SDL_Renderer *r, float x, float y, float w, float h, float rad, uint32_t rgb, uint8_t a);
/* A card of the look: hard shadow, outline, fill. EM for the look's sizes; FILL its inside. */
void uk_card(SDL_Renderer *r, const struct uk_look *l, float em, float x, float y, float w, float h, float rad,
             uint32_t fill, bool shadow);
/* A texture in a rounded rectangle, cropped to fill it (the middle kept). */
void uk_image(SDL_Renderer *r, SDL_Texture *t, float x, float y, float w, float h, float rad, uint8_t light,
              uint32_t tint);
/* The rope meter: a striped rope across FRAC (0..1) of a dark track. */
void uk_rope(SDL_Renderer *r, const struct uk_look *l, float x, float y, float w, float h, float frac);
/* A button or tag: rounded ends, LABEL in the middle. Returns its width. Draws nothing when DRAW is false. */
float uk_button(struct ukit *u, const struct uk_look *l, float em, float x, float y, float h, const char *label,
                uint32_t fill, uint32_t text, bool shadow, bool draw);
/* A tag (a small pill, outlined), like "Hard" or "GBA". Returns its width. */
float uk_tag(struct ukit *u, const struct uk_look *l, float em, float x, float y, const char *label, uint32_t fill,
             uint32_t text);
#endif
