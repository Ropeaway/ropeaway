/* The command line, and whether a launcher wants full screen: what Steam, Playnite, LaunchBox, the Xbox app and the
 * like start PokeDaisy with. GPL-3.0, see ../NOTICE. */
#ifndef POCKET_LAUNCH_ARGS_H
#define POCKET_LAUNCH_ARGS_H
#include <stdbool.h>

enum { LAUNCH_SCREEN_SAVED, LAUNCH_SCREEN_FULL, LAUNCH_SCREEN_WINDOW };

struct launch_args {
  const char *rom;  // the game to start straight away (NULL: the game list)
  const char *data; // --data FOLDER (NULL: the default)
  const char *save; // --save FILE
  const char *shot; // --shot FILE.png (a headless look)
  int frames;       // --frames N (a headless look)
  int screen;       // --fullscreen / --windowed: LAUNCH_SCREEN_*
  int docked;       // --docked 1 / --handheld 0 (DOCKED for this run, docked.h), -1 neither
  bool help, version;
  const char *unknown; // the first option it doesn't know ("--x"), ignored but told about
};

/* Reads ARGV. A word that isn't an option is the game; the last one wins. */
void launch_args_parse(int argc, char **argv, struct launch_args *a);

/* Was this start a couch's (Steam Big Picture, a Steam Deck's Game Mode, gamescope)? GET is getenv, or a stand-in
 * for the test. Such a start goes full screen without changing the saved FULLSCREEN choice. */
bool launch_from_couch(const char *(*get)(const char *name));

/* The screen to start on: the flags first, then POCKET_FULLSCREEN, then a couch's launch; LAUNCH_SCREEN_SAVED leaves
 * it to settings.ini's FULLSCREEN. */
int launch_screen(const struct launch_args *a, const char *(*get)(const char *name));

/* --help's text. */
const char *launch_usage(void);
#endif
