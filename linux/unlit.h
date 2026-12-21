/* GPL-3.0, see ../NOTICE. UNLIT SCREEN on the desktop host (SETTINGS > DISPLAY OPTIONS, and the companion's DISPLAY):
 * the Android app's SHADERS > UNLIT SCREEN (ScreenShaders.kt's UNLIT) as a mask multiplied over the game's picture
 * (SDL_BLENDMODE_MOD), like FILTER's (screen_filter.h). The GBA's own screen had no light of its own: room light went
 * in through each LCD cell, off a grey-green backing and out again, so white is that backing and dark pixels drop a
 * soft shadow (up-left of them, where the light came in) onto the light ones beside them. In linear light a pixel is
 * the backing times its colour times mix(1, t, 0.6), t the light the cell it came in through let pass; in sRGB that is
 * the colour times backing times mix(1, t, 0.6)^(1/2.2), which is this mask. */
#ifndef POCKET_UNLIT_H
#define POCKET_UNLIT_H
#include <stdbool.h>
#include <stdint.h>

/* The mask for a GW x GH game picture PX (mGBA's XBGR, STRIDE pixels a row), K mask pixels per game pixel (1..8):
 * OUT gets (GW*K) x (GH*K) pixels, 0xFFRRGGBB. False when it can't (a size out of range, no memory). */
bool unlit_mask(const uint32_t *px, int stride, int gw, int gh, int k, uint32_t *out);
/* How many mask pixels per game pixel for a picture drawn DW wide from GW: the scale it's drawn at, 1 to 3. */
int unlit_scale(int dw, int gw);
#endif
