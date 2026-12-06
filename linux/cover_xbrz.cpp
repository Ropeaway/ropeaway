/* GPL-3.0, see ../NOTICE. xBRZ for C callers (cover_gen.c): pixel art scaled with its edges smoothed. */
#include "xbrz.h"

extern "C" void cover_xbrz(int factor, const uint32_t *in, uint32_t *out, int w, int h) {
  xbrz::scale(factor, in, out, w, h, xbrz::ColorFormat::ARGB, xbrz::ScalerCfg(), 0, h);
}
