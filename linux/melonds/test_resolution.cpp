// GPL-3.0. DS RESOLUTION (core_melonds.cpp): melonDS's OpenGL renderer at 4x against its software renderer, on the
// diagnostic cart's 3D test (make_diagnostic.py --3d: a red triangle over a blue clear colour on the top screen).
// The 1x picture every reader uses stays the software renderer's; the 4x one has 16 times the texels, the triangle's
// edges drawn finer; EXPAND keeps the scale (its margins come from the same renderer); states load at 4x. Needs a display with OpenGL 3.2
// (Xvfb with Mesa will do): without one it's a skip (77). PD_RESOLUTION_SHOT=<file.ppm> writes the 4x top screen.
#include "ds_core.h"

#include <SDL.h>

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <vector>

namespace {
bool red(uint32_t p) { return ((p >> 16) & 0xFF) > 0xC0 && (p & 0xFFFF) < 0x2020; }
bool blue(uint32_t p) { return (p & 0xFF) > 0xC0 && (p & 0xFFFF00) < 0x202000; }
size_t count_red(const uint32_t* px, size_t n) {
  size_t c = 0;
  for (size_t i = 0; i < n; i++) c += red(px[i]);
  return c;
}
}

int main(int argc, char** argv) {
  assert(argc >= 2);
  std::ifstream f(argv[1], std::ios::binary);
  std::vector<uint8_t> rom{std::istreambuf_iterator<char>(f), {}};
  assert(!rom.empty());
  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    std::printf("SKIP no display (%s)\n", SDL_GetError());
    return 77;
  }
  auto ds = ds_core_create();
  std::string err;
  assert(ds->boot(argv[1], rom, err) && ds->start(err));
  for (int i = 0; i < 30; i++) ds->runFrame();
  // The software renderer: the triangle and the clear colour, nothing at a scale.
  std::vector<uint32_t> soft(ds->framebuffer(0), ds->framebuffer(0) + 256 * 192);
  assert(red(soft[120 * 256 + 128]) && blue(soft[2 * 256 + 2]) && blue(soft[189 * 256 + 253]));
  assert(!ds->framebufferHi(0, nullptr, nullptr) && ds->resolutionSupported() == -1);
  const size_t softRed = count_red(soft.data(), soft.size());
  assert(softRed > 5000 && softRed < 40000);

  if (ds->setResolution(4) != 4) {
    assert(ds->resolutionSupported() == 0);
    std::printf("SKIP no OpenGL 3.2 here\n");
    return 77;
  }
  assert(ds->resolutionSupported() == 1);
  for (int i = 0; i < 10; i++) ds->runFrame();
  int w = 0, h = 0;
  const uint32_t* hi = ds->framebufferHi(0, &w, &h);
  assert(hi && w == 1024 && h == 768);
  // The 4x screen: the same picture the right way up, the triangle's area 16 times as many texels.
  assert(red(hi[480 * 1024 + 512]) && blue(hi[8 * 1024 + 8]) && blue(hi[760 * 1024 + 1016]));
  assert(blue(hi[700 * 1024 + 40]) && red(hi[560 * 1024 + 200]));  // low left corner beside the triangle's
  const double ratio = double(count_red(hi, size_t(w) * h)) / double(softRed);
  assert(ratio > 15.0 && ratio < 17.0);
  // The 1x picture from it: the software renderer's but at the triangle's edges.
  const uint32_t* low = ds->framebuffer(0);
  size_t differ = 0;
  for (int i = 0; i < 256 * 192; i++) differ += red(low[i]) != red(soft[i]) || blue(low[i]) != blue(soft[i]);
  assert(differ < 600);
  // The bottom screen comes out too, at the scale, the same as the 1x copy.
  const uint32_t* bottom = ds->framebufferHi(1, &w, &h);
  assert(bottom && ds->framebuffer(1)[96 * 256 + 128] == bottom[(96 * 4 + 2) * 1024 + 128 * 4 + 2]);
  if (const char* shot = std::getenv("PD_RESOLUTION_SHOT")) {
    std::ofstream out(shot, std::ios::binary);
    out << "P6\n1024 768\n255\n";
    for (int i = 0; i < 1024 * 768; i++) out.put(char(hi[i] >> 16)).put(char(hi[i] >> 8)).put(char(hi[i]));
  }

  // A state taken and loaded at 4x.
  std::vector<uint8_t> state;
  assert(ds->saveState(state, err) && ds->loadState(state, true, err));
  ds->runFrame();
  assert(red(ds->framebufferHi(0, nullptr, nullptr)[480 * 1024 + 512]));
  // 2x, then EXPAND: the scale stays, the screens still come out at it, and the wider window comes out at the scale
  // too, the game's screen in its middle.
  assert(ds->setResolution(2) == 2);
  ds->runFrame();
  assert(ds->framebufferHi(0, &w, &h) && w == 512 && h == 384);
  ds->wideEnable(true);
  assert(ds->setResolution(2) == 2);
  ds->wideState(true, false);
  for (int i = 0; i < 3; i++) {
    ds->wideWindow(-64, 0, 384, 192);
    ds->runFrame();
  }
  assert(ds->framebufferHi(0, &w, &h) && w == 512 && h == 384);
  assert(red(ds->framebufferHi(0, nullptr, nullptr)[240 * 512 + 256]) && red(ds->framebuffer(0)[120 * 256 + 128]));
  int wx, wy, ww, wh, ws;
  const uint32_t* win = ds->wideViewHi(&wx, &wy, &ww, &wh, &ws);
  std::printf("EXPAND window %d,%d %dx%d at %dx\n", wx, wy, ww, wh, ws);
  assert(win && wx == -64 && wy == 0 && ww == 384 && wh == 192 && ws == 2);
  assert(red(win[240 * 768 + (64 + 128) * 2]) && blue(win[4 * 768 + (64 + 2) * 2]));
  if (const char* shot = std::getenv("PD_RESOLUTION_WIDE_SHOT")) {
    std::ofstream out(shot, std::ios::binary);
    out << "P6\n768 384\n255\n";
    for (int i = 0; i < 768 * 384; i++) out.put(char(win[i] >> 16)).put(char(win[i] >> 8)).put(char(win[i]));
  }
  ds->wideEnable(false);
  ds->runFrame();
  assert(ds->framebufferHi(0, &w, &h) && w == 512);
  // ORIGINAL: the software renderer again, pixel for pixel.
  assert(ds->setResolution(1) == 1 && !ds->framebufferHi(0, nullptr, nullptr));
  for (int i = 0; i < 3; i++) ds->runFrame();
  assert(std::equal(soft.begin(), soft.end(), ds->framebuffer(0)));
  ds.reset();
  SDL_Quit();
  std::puts("PASS DS RESOLUTION: 4x and 2x on melonDS's OpenGL renderer, the 1x copy, states, EXPAND, back to ORIGINAL");
  return 0;
}
