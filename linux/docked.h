/* DOCKED (SETTINGS > SCREEN) and the controller stylus. Pure arithmetic, no SDL, tested by test_docked.c, and used by
 * main.c, the DS frontend (dsperate/frontend.cpp) and any other two-screen frontend.
 * GPL-3.0, see ../NOTICE.
 *
 * DOCKED is playing on a TV or monitor with a controller, nothing touching the screen: DS games keep a layout of their
 * own for it (the top screen as large as it goes, the touch screen only when the game wants it), and the right stick
 * becomes a stylus. AUTO decides it from the screen the game is on and whether a controller is plugged in; ON and OFF
 * hold it; --docked / --handheld (or POCKET_DOCKED=1 / 0) on the command line hold it for that run, for a launcher
 * (Steam's Big Picture, Playnite, LaunchBox) that knows it's on the TV. */
#ifndef POCKET_DOCKED_H
#define POCKET_DOCKED_H
#include <stdbool.h>
#include <stdint.h>

/* settings.ini docked=N; append only. */
enum pocket_docked { POCKET_DOCKED_AUTO, POCKET_DOCKED_ON, POCKET_DOCKED_OFF, POCKET_DOCKED_SETTINGS };

/* What AUTO looks at. external: the game's window is on a screen that isn't built in (HDMI, DisplayPort, a dock), or
 * the machine has no built-in screen at all (a desktop PC). controller: a game controller is plugged in. */
struct pocket_dock_signals {
  bool external;
  bool controller;
};

/* forced: the command line's (-1 none, 0 --handheld, 1 --docked), which beats the setting for this run. */
static inline bool pocket_docked_resolve(int setting, int forced, struct pocket_dock_signals s) {
  if (forced == 0 || forced == 1)
    return forced == 1;
  if (setting == POCKET_DOCKED_ON)
    return true;
  if (setting == POCKET_DOCKED_OFF)
    return false;
  // AUTO: a TV or monitor with a controller. A desk monitor played with the mouse and keyboard stays as it was, and a
  // handheld's own screen stays a handheld's even with an Xbox pad plugged into it.
  return s.external && s.controller;
}

static inline const char *pocket_docked_name(int setting) {
  static const char *const names[POCKET_DOCKED_SETTINGS] = {"AUTO", "ON", "OFF"};
  return names[setting >= 0 && setting < POCKET_DOCKED_SETTINGS ? setting : 0];
}

/* The controller stylus: the right stick moves a pointer over a touch screen of w x h pixels (256 x 192 on a DS,
 * 320 x 240 on a 3DS); R3 presses it while the pointer shows. The pointer is in the touch screen's own pixels, so it
 * stays put whichever layout draws the screen, and a layout change mid-drag doesn't move it. */
struct pocket_stylus {
  float x, y;         // where it points, 0..w-1 / 0..h-1
  uint32_t movedAt;   // the time it last moved or pressed (ms); 0 = never
  bool down;          // R3 held on it
  bool everShown;     // it has shown in this run (the first push starts it in the middle)
};

/* A stick pushed less than this (of full) doesn't move the pointer: worn sticks rest off centre. */
#define POCKET_STYLUS_DEADZONE 0.18f
/* Full deflection crosses a 256-pixel screen in about a second; the curve (squared past the dead zone) gives a small
 * push fine control for a button a few pixels wide. */
#define POCKET_STYLUS_SPEED 260.0f
/* The pointer fades this long after it last moved, and R3 goes back to DS LAYOUT. */
#define POCKET_STYLUS_SHOW_MS 3000u

static inline float pocket_stylus_curve(float v) {
  float a = v < 0 ? -v : v;
  if (a <= POCKET_STYLUS_DEADZONE)
    return 0;
  if (a > 1)
    a = 1;
  a = (a - POCKET_STYLUS_DEADZONE) / (1 - POCKET_STYLUS_DEADZONE);
  return v < 0 ? -a * a : a * a;
}

/* The stick's push this frame (-1..1 each way, as SDL's axes / 32767), dtMs since the last frame. True: it moved. */
static inline bool pocket_stylus_move(struct pocket_stylus *s, float sx, float sy, uint32_t dtMs, int w, int h,
                                      uint32_t now) {
  float dx = pocket_stylus_curve(sx), dy = pocket_stylus_curve(sy);
  if (dx == 0 && dy == 0)
    return false;
  if (!s->everShown || !s->movedAt || now - s->movedAt > POCKET_STYLUS_SHOW_MS) {
    // Appearing: from the middle the first time, else where it was left.
    if (!s->everShown)
      s->x = (w - 1) / 2.0f, s->y = (h - 1) / 2.0f;
    s->everShown = true;
  }
  if (dtMs > 100)
    dtMs = 100; // a stall (a menu, a load) doesn't fling it across
  float step = POCKET_STYLUS_SPEED * (float)w / 256.0f * (float)dtMs / 1000.0f;
  s->x += dx * step;
  s->y += dy * step;
  if (s->x < 0)
    s->x = 0;
  if (s->y < 0)
    s->y = 0;
  if (s->x > w - 1)
    s->x = (float)(w - 1);
  if (s->y > h - 1)
    s->y = (float)(h - 1);
  s->movedAt = now ? now : 1;
  return true;
}

/* The pointer shows: moved in the last POCKET_STYLUS_SHOW_MS, or pressed. */
static inline bool pocket_stylus_shown(const struct pocket_stylus *s, uint32_t now) {
  return s->down || (s->movedAt && now - s->movedAt <= POCKET_STYLUS_SHOW_MS);
}

/* R3 pressed (down) or let go. Pressing only takes while the pointer shows (else R3 is the layout's); true: it took. */
static inline bool pocket_stylus_press(struct pocket_stylus *s, bool down, uint32_t now) {
  if (down) {
    if (!pocket_stylus_shown(s, now))
      return false;
    s->down = true;
    s->movedAt = now ? now : 1;
    return true;
  }
  bool was = s->down;
  if (was)
    s->movedAt = now ? now : 1; // the pointer stays a moment after a tap, for the next one
  s->down = false;
  return was;
}

/* The pointer hidden at once (the screen changed, the game was left): R3 is the layout's again. */
static inline void pocket_stylus_hide(struct pocket_stylus *s) {
  s->down = false;
  s->movedAt = 0;
}

#endif
