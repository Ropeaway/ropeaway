/* DOCKED's AUTO: which kind of screen the game is on (docked_screen.c). GPL-3.0, see ../NOTICE. */
#ifndef POCKET_DOCKED_SCREEN_H
#define POCKET_DOCKED_SCREEN_H
#include <stdbool.h>

/* 1: SDL's display `display` is a TV or monitor plugged in (or the machine has no screen of its own), 0: it's built
 * in (a handheld's or a laptop's panel), -1: unknown. POCKET_SCREEN_EXTERNAL=1 / 0 answers for tests. */
int pocket_screen_external(int display);

#endif
