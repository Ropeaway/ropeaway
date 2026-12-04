/* GPL-3.0. The game picture's SHADER and COLORS (SETTINGS > SCREEN on the Linux / Windows host), done on the CPU
 * so they work on every SDL renderer (Direct3D, OpenGL, software):
 * - SHADER: OFF (whole pixels, as before), SHARP (a whole-pixel prescale smoothed the last bit to the screen, like
 *   libretro's sharp-bilinear: even pixels at any size), xBRZ (Zenju's xBRZ, third_party/xbrz: rounded edges),
 *   PRESET (any RetroArch slang preset, on the GPU: slang.h);
 * - COLORS: ORIGINAL, HANDHELD (the GBA's / DS's own LCD, libretro's gba-color / nds-color, public domain),
 *   OLED (ours: true black, a little less saturation and peak white, for OLED panels), BACKLIT (the backlit GBA SP
 *   AGS-101, libretro's sp101-color) and VBA (VBA-M's and No$GBA's soft colours, libretro's vba-color); the last two
 *   are Pokefan531's and hunterk's, public domain.
 * Nothing here touches the emulator's frame: it reads it and draws a copy. */
#ifndef POCKET_SHADER_H
#define POCKET_SHADER_H
#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* PRESET: a RetroArch slang preset (slang.h, pocket_slang_use), drawn as SHARP where it can't be. */
enum pocket_shader { POCKET_SHADER_OFF, POCKET_SHADER_SHARP, POCKET_SHADER_XBRZ, POCKET_SHADER_PRESET, POCKET_SHADERS };
enum pocket_colors {
  POCKET_COLORS_ORIGINAL,
  POCKET_COLORS_HANDHELD,
  POCKET_COLORS_OLED,
  POCKET_COLORS_BACKLIT,
  POCKET_COLORS_VBA,
  POCKET_COLORS_COUNT
};
const char *pocket_shader_name(int shader);
const char *pocket_colors_name(int colors);
/* BRIGHTNESS (SETTINGS > SCREEN): a percent, 100 = the game's own colours. Above 100 the mid-tones are lifted (a gamma
 * curve: black stays black, white stays white, nothing clips), below they go down. */
#define POCKET_BRIGHTNESS_DEFAULT 110
#define POCKET_BRIGHTNESS_MIN 80
#define POCKET_BRIGHTNESS_MAX 150
#define POCKET_BRIGHTNESS_STEP 10
void pocket_shader_brightness(int percent);
/* FILTER's LCD PAPER: this many percent less saturation (0 = none). */
void pocket_shader_desaturate(int percent);

/* What to draw with; ds picks nds-color over gba-color for HANDHELD. */
void pocket_shader_set(int shader, int colors, bool ds);
/* True when the picture goes through here (anything but OFF + ORIGINAL at 100% brightness). */
bool pocket_shader_active(void);
/* Draws the w x h picture at px (pitch in pixels) into dst: XBGR words (mGBA's, SDL's BGR888), or XRGB ones
 * (melonDS's, SDL's RGB888 / ARGB8888) with xrgb. */
bool pocket_shader_draw(SDL_Renderer *r, const uint32_t *px, int pitch, int w, int h, bool xrgb, const SDL_Rect *dst);
/* SHARP's (and xBRZ's second step's) whole-pixel prescale for a w x h picture that needs `ratio` to cover its box:
 * ratio itself, as far as the GPU's largest texture (maxW x maxH, 0 = unknown: 8192) allows. No fixed cap, so a 4K
 * screen gets as crisp a picture as a 1080p one. */
int pocket_shader_prescale(int ratio, int w, int h, int maxW, int maxH);
/* xBRZ is on: the wings' Pokemon icons are drawn smoothed too (pocket_shader_sprite), not a block per pixel. */
bool pocket_shader_smooth_sprites(void);
/* A w x h sprite (0xRRGGBB, 0xFF000000 see-through: the companion canvas's icons) through xBRZ at 6x, as a new
 * blended texture with linear scaling, for the host to keep and draw at any size. NULL when it can't. */
SDL_Texture *pocket_shader_sprite(SDL_Renderer *r, const uint32_t *px, int w, int h);
/* The renderer is going away: its textures with it. */
void pocket_shader_free(void);

/* For the tests: one pixel through COLORS (XBGR in, XRGB out). */
uint32_t pocket_shader_color(uint32_t xbgr);
#ifdef __cplusplus
}
#endif
#endif
