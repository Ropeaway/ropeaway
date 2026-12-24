// GPL-3.0. ONE SCREEN's swap for Ultra Sun and Ultra Moon's touch-screen pages: the party, the bag, the Pokedex, the
// summary, Poke Ride, the save question and the rest of the X menu's pages live on the touch screen alone (the top
// screen shows a backdrop), so while one is up ONE SCREEN shows the touch screen instead of the top one, as large as it
// fits, and goes back to the game once the page closes.
//
// A page is told by what every one of them has (measured on the English Ultra Moon, the touch-screen catalogue's
// 40 screens): the back button at the bottom left (FullDex's PT_BACK points, n3ds_usum.h), lit, or darkened to 75/255
// under a question ("What would you like to do with..."), or the dark message box across the top that the save
// question, the item and party questions, Quick Link, the QR scanner and Battle Video show. The field's Rotom Dex map,
// Rotom's tips and the battle's own screens have none of them (a battle's moves have the back button, but the battle
// reader knows those first). The X menu itself has the back button too but isn't a page: it is told by its background
// (Ultra Sun's yellow, Ultra Moon's blue, at the corners and in the gaps between its options) and left alone, as the
// player opens its pages from the top screen. Pure (no SDL), so test_usum.cpp checks it.
#pragma once
#include "n3ds_usum.h"

#include <cstdlib>

namespace n3ds {
namespace usum {

enum PageKind { PG_NONE, PG_PAGE, PG_QUESTION, PG_MESSAGE };

// The X menu: its background at nine of ten points round its edges and two of the three gaps between its columns (the
// Pokedex's region list shares the edges' blue, not the middle).
// Sun and Moon's: a frame of indigo round the edges, teal between the options (measured on the English Sun).
inline bool sm_frame(int r, int g, int b) { return b >= 140 && b - r >= 95 && b - g >= 85; }
inline bool sm_teal(int r, int g, int b) {
  return b >= 120 && b - r >= 60 && g - r >= 50 && r <= 145 && std::abs(g - b) <= 90;
}
inline bool x_menu_up(const Frame& f, bool sm = false) {
  static constexpr short EDGE[10][2] = {{60, 12}, {100, 12}, {220, 12}, {250, 12}, {100, 22},
                                        {250, 22}, {80, 225}, {150, 225}, {60, 232}, {120, 212}};
  static constexpr short GAP[3][2] = {{160, 50}, {160, 110}, {160, 170}};
  auto bg = [&](int x, int y, bool middle) {
    int r, g, b;
    f.at(x, y, r, g, b);
    if (sm) return middle ? sm_teal(r, g, b) : sm_frame(r, g, b);
    return (r >= 200 && g >= 160 && r - b >= 25) || (b >= 200 && g >= 150 && b - r >= 60);
  };
  int edge = 0, gap = 0;
  for (auto& p : EDGE) edge += bg(p[0], p[1], false);
  for (auto& p : GAP) gap += bg(p[0], p[1], true);
  return edge >= 9 && gap >= 2;
}

inline int read_page(const Frame& f, bool sm = false) {
  if (!f.ok() || x_menu_up(f, sm)) return PG_NONE;
  if (pts_frac(f, PT_BACK, 8, 0, 0, 36) >= 0.85f) return PG_PAGE;
  // darkened: each point at 75/255 of itself
  int dim = 0;
  for (const Pt& p : PT_BACK) {
    int r, g, b;
    f.at(p.x, p.y, r, g, b);
    dim += std::abs(r - p.r * 75 / 255) <= 12 && std::abs(g - p.g * 75 / 255) <= 12 && std::abs(b - p.b * 75 / 255) <= 12;
  }
  if (dim >= 7) return PG_QUESTION;
  return message_box(f) ? PG_MESSAGE : PG_NONE;
}

}  // namespace usum
}  // namespace n3ds
