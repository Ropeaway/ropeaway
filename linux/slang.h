/* GPL-3.0, see ../NOTICE. SHADER > PRESET on the desktop host: a RetroArch .slangp preset (libretro's slang-shaders,
 * or any other) drawn by librashader (linux/slang, MPL-2.0 or GPL-3.0) on an OpenGL 3.3 context of its own, a hidden
 * window's, so it works whatever SDL renderer draws the window (Direct3D, OpenGL, software): the game's picture goes
 * up to the GPU, through the preset at the size it's shown, and back into an SDL texture. Built with POCKET_SLANG;
 * without it, or where no OpenGL 3.3 context can be made, PRESET draws as SHARP. Presets live in DATA/shaders. */
#ifndef POCKET_SLANG_H
#define POCKET_SLANG_H
#include <SDL.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* Built with POCKET_SLANG. */
bool pocket_slang_built(void);
/* The preset to draw with from now on: a .slangp path, "" or NULL for none. Loaded (compiled) on the next draw;
 * the same path again changes nothing. */
void pocket_slang_use(const char *path);
/* Draws the w x h picture (XRGB words, pitch in pixels) through the preset into dst on r. KEY names the picture
 * (a DS or 3DS game's two screens pass two keys, such as their own pixels' address): each keeps its own chain, its
 * history and textures. False when there's no preset, it didn't load (pocket_slang_error says why, once) or there's
 * no OpenGL: the caller draws it another way. */
bool pocket_slang_draw(SDL_Renderer *r, const void *key, const uint32_t *px, int pitch, int w, int h,
                       const SDL_Rect *dst);
/* Why the last preset didn't load, once (then ""): for a notice. */
const char *pocket_slang_error(void);
/* A preset's name for a settings row: its file name without .slangp, upper case, at most size - 1 characters. */
void pocket_slang_name(const char *path, char *out, size_t size);
/* The renderer is going away: its texture with it (the GL side stays). */
void pocket_slang_free(void);
#ifdef __cplusplus
}
#endif
#endif
