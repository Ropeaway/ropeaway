/* DOCKED's AUTO and the controller stylus (docked.h). */
#include "docked.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
  struct pocket_dock_signals tv = {true, true}, deskMouse = {true, false}, handheldPad = {false, true},
                             handheld = {false, false};
  // AUTO: a TV or monitor with a controller only.
  assert(pocket_docked_resolve(POCKET_DOCKED_AUTO, -1, tv));
  assert(!pocket_docked_resolve(POCKET_DOCKED_AUTO, -1, deskMouse));
  assert(!pocket_docked_resolve(POCKET_DOCKED_AUTO, -1, handheldPad));
  assert(!pocket_docked_resolve(POCKET_DOCKED_AUTO, -1, handheld));
  // ON and OFF hold it; the command line beats both.
  assert(pocket_docked_resolve(POCKET_DOCKED_ON, -1, handheld));
  assert(!pocket_docked_resolve(POCKET_DOCKED_OFF, -1, tv));
  assert(pocket_docked_resolve(POCKET_DOCKED_OFF, 1, handheld));
  assert(!pocket_docked_resolve(POCKET_DOCKED_ON, 0, tv));
  // A setting from a newer version reads as AUTO's name.
  assert(pocket_docked_name(7)[0] == 'A');

  struct pocket_stylus s = {0};
  uint32_t now = 1000;
  // Hidden at first: R3 stays the layout's.
  assert(!pocket_stylus_shown(&s, now));
  assert(!pocket_stylus_press(&s, true, now));
  // A stick at rest (inside the dead zone) doesn't wake it.
  assert(!pocket_stylus_move(&s, 0.1f, -0.15f, 16, 256, 192, now));
  assert(!pocket_stylus_shown(&s, now));
  // The first push starts it in the middle and moves it the push's way.
  assert(pocket_stylus_move(&s, 1, 0, 16, 256, 192, now));
  assert(s.x > 127.5f && s.x < 140 && s.y == 95.5f);
  assert(pocket_stylus_shown(&s, now));
  // Full right for a second crosses the screen and stops on its edge.
  for (int i = 0; i < 70; i++)
    pocket_stylus_move(&s, 1, 0, 16, 256, 192, now += 16);
  assert(s.x == 255);
  // A small push moves it far slower than a full one (the curve).
  float x0 = s.x;
  pocket_stylus_move(&s, -0.35f, 0, 16, 256, 192, now += 16);
  float small = x0 - s.x;
  x0 = s.x;
  pocket_stylus_move(&s, -1, 0, 16, 256, 192, now += 16);
  assert(small > 0 && small * 8 < x0 - s.x);
  // A stall doesn't fling it.
  x0 = s.x;
  pocket_stylus_move(&s, -1, 0, 5000, 256, 192, now += 5000);
  assert(x0 - s.x < 30);
  // R3 presses while it shows, and keeps it showing while held, however long.
  assert(pocket_stylus_press(&s, true, now));
  assert(pocket_stylus_shown(&s, now + 60000));
  assert(pocket_stylus_press(&s, false, now += 60000));
  assert(pocket_stylus_shown(&s, now + POCKET_STYLUS_SHOW_MS));
  // It fades after a while, and R3 is the layout's again; the next push picks up where it was left.
  assert(!pocket_stylus_shown(&s, now + POCKET_STYLUS_SHOW_MS + 1));
  float lx = s.x, ly = s.y;
  now += POCKET_STYLUS_SHOW_MS + 500;
  assert(!pocket_stylus_press(&s, true, now));
  pocket_stylus_move(&s, 0, 0.5f, 16, 256, 192, now);
  assert(s.x == lx && s.y > ly && s.y < ly + 3);
  // A 3DS touch screen: the same push crosses it in the same time (scaled to its width).
  struct pocket_stylus t = {0};
  for (int i = 0; i < 70; i++)
    pocket_stylus_move(&t, 1, 1, 16, 320, 240, 2000 + 16u * i);
  assert(t.x == 319 && t.y == 239);
  // Hidden at once.
  pocket_stylus_hide(&t);
  assert(!pocket_stylus_shown(&t, 3200) && !t.down);
  puts("docked ok");
  return 0;
}
