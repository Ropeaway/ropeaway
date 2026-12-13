// GPL-3.0. ONE SCREEN's battle strip for 3DS games, as DS ONE SCREEN has it (dsperate/touch_pieces.h,
// ds_pieces_strip): while the touch screen waits on a battle menu, its buttons are cut out of it and laid along the
// foot of the top screen, so the menu never covers the foe. Pure (no SDL), so test_strip.cpp checks it on every
// window shape.
//
// A screen is recognised by a few touch-screen pixels (colour dots measured on the owner's own frames), never by
// game memory. Each piece is a button's rectangle on the 320 x 240 touch screen: its art is cut from there, and a
// tap on it presses the button's middle.
#pragma once
#include "n3ds_layout.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace n3ds {

struct StripPiece {
  short x, y, w, h;  // on the touch screen (art and tap target)
  signed char row;   // rows in the strip, top down
  short tapX = -1, tapY = -1;  // where a tap goes when not the middle (FIGHT's burst)
  bool opensTouch = false;     // the game's answer is a touch-screen page (BAG, POKEMON): it floats in
};
struct StripDot {
  short x, y;
  uint32_t rgb;
};
struct StripScreen {
  const char* name;
  const StripPiece* pieces;
  int count;
  const StripDot* dots;
  int dotCount;
};
struct StripGame {
  const StripScreen* screens;
  int count;
};

// ---- Omega Ruby / Alpha Sapphire (measured on Alpha Sapphire, 2026-12-13) ----
namespace strip_oras {
// The command menu: FIGHT's red burst, BAG, RUN and POKEMON, in one row.
inline constexpr StripPiece COMMAND[] = {
    {56, 28, 208, 150, 0, 160, 100},
    {0, 184, 90, 56, 0, -1, -1, true},
    {116, 202, 88, 38, 0},
    {234, 180, 86, 60, 0, -1, -1, true},
};
inline constexpr StripDot COMMAND_DOTS[] = {{146, 30, 0xFFFFFF}, {314, 210, 0x81D483}, {24, 212, 0xEEC460},
                                           {306, 44, 0xFFFFFF},  {206, 144, 0xF03500}, {4, 60, 0xFDFDFD},
                                           {90, 116, 0xED0000},  {138, 216, 0x59B5E6}};
// Picking a move: two moves and MEGA EVOLUTION above, two moves and the back arrow below (Mega on or off).
inline constexpr StripPiece MOVES[] = {
    {0, 44, 155, 54, 0},   {165, 44, 155, 54, 0},  {105, 162, 110, 78, 0},
    {0, 104, 155, 54, 1},  {165, 104, 155, 54, 1}, {260, 198, 60, 42, 1},
};
inline constexpr StripDot MOVES_DOTS[] = {{156, 26, 0x9D9494}, {12, 228, 0xBBA652}, {310, 192, 0x3AB65B},
                                         {208, 104, 0xE90A02}, {238, 234, 0x54A976}, {156, 142, 0xF8600D},
                                         {80, 212, 0xA98754},  {92, 44, 0xBEB3B3}};
inline constexpr StripDot MEGA_DOTS[] = {{46, 22, 0x676767},  {314, 194, 0x286C3A}, {4, 234, 0x8F8530},
                                        {266, 22, 0x6A6A6A}, {156, 124, 0x900D09}, {64, 164, 0x636863},
                                        {4, 100, 0x8E8E8E},  {240, 232, 0x2C7242}};
inline constexpr StripScreen SCREENS[] = {
    {"COMMAND", COMMAND, 4, COMMAND_DOTS, 8},
    {"MOVES", MOVES, 6, MOVES_DOTS, 8},
    {"MOVES", MOVES, 6, MEGA_DOTS, 8},
};
inline constexpr StripGame GAME = {SCREENS, 3};
}  // namespace strip_oras

// ---- X / Y (measured on X, 2026-12-13) ----
namespace strip_xy {
// The command menu: FIGHT's red oval, BAG, RUN and POKEMON, in one row.
inline constexpr StripPiece COMMAND[] = {
    {48, 30, 224, 140, 0, 160, 100},
    {0, 178, 88, 62, 0, 42, 212, true},
    {112, 190, 96, 50, 0, 160, 218},
    {232, 178, 88, 62, 0, 278, 212, true},
};
inline constexpr StripDot COMMAND_DOTS[] = {{46, 28, 0xE9E9E9},  {234, 232, 0x2DAC28}, {212, 58, 0xF54645},
                                           {112, 150, 0xFA3F2E}, {264, 118, 0xC33025}, {84, 234, 0xF2A605},
                                           {160, 204, 0x1FCCEF}, {118, 54, 0xF84A49}};
// Picking a move: two moves above, two moves and the back arrow below. (No MEGA EVOLUTION yet: not measured.)
inline constexpr StripPiece MOVES[] = {
    {0, 42, 157, 56, 0},  {162, 42, 158, 56, 0},
    {0, 102, 157, 56, 1}, {162, 102, 158, 56, 1}, {258, 196, 62, 44, 1, 290, 218},
};
inline constexpr StripDot MOVES_DOTS[] = {{160, 78, 0xBF7070},  {4, 234, 0xC09960},  {314, 188, 0x769676},
                                         {182, 232, 0x698EB2}, {92, 160, 0x877777}, {216, 164, 0x847575},
                                         {256, 218, 0x79AB7D}, {100, 234, 0x67716E}};
inline constexpr StripScreen SCREENS[] = {
    {"COMMAND", COMMAND, 4, COMMAND_DOTS, 8},
    {"MOVES", MOVES, 5, MOVES_DOTS, 8},
};
inline constexpr StripGame GAME = {SCREENS, 2};
}  // namespace strip_xy

// The strip's game by the cart's title id (low 32 bits); nullptr where none is mapped yet.
inline const StripGame* strip_game(uint64_t titleId) {
  switch (uint32_t(titleId)) {
    case 0x0011C400:  // Omega Ruby
    case 0x0011C500:  // Alpha Sapphire
      return &strip_oras::GAME;
    case 0x00055D00:  // X
    case 0x00055E00:  // Y
      return &strip_xy::GAME;
    default: return nullptr;
  }
}

constexpr int STRIP_TOLERANCE = 24;  // per channel
// The touch screen (ARGB, w x h, the screen's own 320 x 240 or a whole multiple) against each screen's dots: the
// first screen whose every dot matches, or -1.
inline int strip_detect(const StripGame* game, const uint32_t* px, int w, int h) {
  if (!game || !px || w < LAYOUT_TOUCH_W || h < LAYOUT_TOUCH_H) return -1;
  const int sx = w / LAYOUT_TOUCH_W, sy = h / LAYOUT_TOUCH_H;
  for (int s = 0; s < game->count; s++) {
    const StripScreen& sc = game->screens[s];
    bool all = sc.dotCount > 0;
    for (int i = 0; all && i < sc.dotCount; i++) {
      const StripDot& d = sc.dots[i];
      const uint32_t p = px[size_t(d.y * sy) * w + size_t(d.x * sx)];
      for (int c = 0; c < 24 && all; c += 8)
        if (std::abs(int(p >> c & 255) - int(d.rgb >> c & 255)) > STRIP_TOLERANCE) all = false;
    }
    if (all) return s;
  }
  return -1;
}

// The band's share of the top screen's height at most, its margins and the gap between pieces (top-screen pixels),
// and the share of the top screen's width on its left that the strip keeps clear: the player's HP box.
constexpr int STRIP_MAX_H = 64, STRIP_MARGIN = 4, STRIP_GAP = 4;
constexpr float STRIP_CLEAR_LEFT = 0.34f;

struct StripLayout {
  int screen = -1;
  DsBox band;                     // the strip's area (empty: no strip)
  std::vector<DsBox> placed;      // by piece, in window pixels
  bool shown() const { return screen >= 0 && band.shown(); }
};

// The strip for screen s of game over a top screen at top in an ow wide window: every piece the same height (its
// shape kept), each row centred in the room between the player's HP box and the top screen's right edge, rows
// stacked up from the top screen's foot.
inline StripLayout strip_place(const StripGame* game, int s, const DsBox& top, int ow) {
  StripLayout out;
  if (!game || s < 0 || s >= game->count || !top.shown() || ow <= 0) return out;
  const StripScreen& sc = game->screens[s];
  const double u = double(top.h) / LAYOUT_TOP_H;
  auto px = [&](int n) { return std::max(1, int(std::lround(n * u))); };
  const int margin = px(STRIP_MARGIN), gap = px(STRIP_GAP), maxH = px(STRIP_MAX_H);
  const int left = top.x + int(top.w * STRIP_CLEAR_LEFT), right = std::min(ow, top.x + top.w);
  const int room = right - left - 2 * margin;
  int rows = 0;
  for (int i = 0; i < sc.count; i++) rows = std::max(rows, sc.pieces[i].row + 1);
  if (rows <= 0 || room <= 0) return out;
  // The height every row can take: the widest row fits the room, and all rows fit maxH.
  double h = double(maxH - 2 * margin - (rows - 1) * gap) / rows;
  for (int r = 0; r < rows; r++) {
    double perH = 0;
    int n = 0;
    for (int i = 0; i < sc.count; i++)
      if (sc.pieces[i].row == r) perH += double(sc.pieces[i].w) / sc.pieces[i].h, n++;
    if (n > 0) h = std::min(h, double(room - (n - 1) * gap) / perH);
  }
  const int ih = int(h);
  if (ih < 12) return out;
  const int bandH = rows * ih + (rows - 1) * gap + 2 * margin;
  const int foot = top.y + top.h;
  out.band = {left, foot - bandH, right - left, bandH};
  out.screen = s;
  out.placed.resize(size_t(sc.count));
  for (int r = 0; r < rows; r++) {
    int total = 0, n = 0;
    for (int i = 0; i < sc.count; i++)
      if (sc.pieces[i].row == r) total += int(std::lround(double(sc.pieces[i].w) / sc.pieces[i].h * ih)), n++;
    total += std::max(0, n - 1) * gap;
    int x = left + margin + (room - total) / 2;
    const int y = out.band.y + margin + r * (ih + gap);
    for (int i = 0; i < sc.count; i++) {
      if (sc.pieces[i].row != r) continue;
      const int w = int(std::lround(double(sc.pieces[i].w) / sc.pieces[i].h * ih));
      out.placed[size_t(i)] = {x, y, w, ih};
      x += w + gap;
    }
  }
  return out;
}

// A window point on the strip: the touch-screen point to press (the piece's middle, or its own tap point).
// opens: the piece's answer is a touch-screen page (strip_tap's caller floats the touch screen in).
inline bool strip_tap(const StripGame* game, const StripLayout& l, int px, int py, int& tx, int& ty,
                      bool* opens = nullptr) {
  if (!game || !l.shown()) return false;
  const StripScreen& sc = game->screens[l.screen];
  for (int i = 0; i < sc.count && size_t(i) < l.placed.size(); i++) {
    if (!l.placed[size_t(i)].contains(px, py)) continue;
    const StripPiece& p = sc.pieces[i];
    tx = p.tapX >= 0 ? p.tapX : p.x + p.w / 2;
    ty = p.tapY >= 0 ? p.tapY : p.y + p.h / 2;
    if (opens) *opens = p.opensTouch;
    return true;
  }
  return false;
}

}  // namespace n3ds
