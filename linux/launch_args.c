/* The command line, and whether a launcher wants full screen. GPL-3.0, see ../NOTICE. */
#include "launch_args.h"
#include "product.h"
#include <stdlib.h>
#include <string.h>

void launch_args_parse(int argc, char **argv, struct launch_args *a) {
  memset(a, 0, sizeof *a);
  a->docked = -1;
  for (int i = 1; i < argc; i++) {
    const char *s = argv[i];
    if (!strcmp(s, "--version"))
      a->version = true;
    else if (!strcmp(s, "--help") || !strcmp(s, "-h") || !strcmp(s, "/?"))
      a->help = true;
    else if (!strcmp(s, "--fullscreen") || !strcmp(s, "-f"))
      a->screen = LAUNCH_SCREEN_FULL;
    else if (!strcmp(s, "--windowed") || !strcmp(s, "-w"))
      a->screen = LAUNCH_SCREEN_WINDOW;
    else if (!strcmp(s, "--docked") || !strcmp(s, "--handheld"))
      a->docked = s[2] == 'd';
    else if (!strcmp(s, "--data") && i + 1 < argc)
      a->data = argv[++i];
    else if (!strcmp(s, "--save") && i + 1 < argc)
      a->save = argv[++i];
    else if (!strcmp(s, "--frames") && i + 1 < argc)
      a->frames = atoi(argv[++i]);
    else if (!strcmp(s, "--shot") && i + 1 < argc)
      a->shot = argv[++i];
    else if (s[0] == '-' && s[1] == '-') {
      if (!a->unknown)
        a->unknown = s;
    } else if (*s)
      a->rom = s; // an empty argument (a launcher's unset placeholder) is no game
  }
}

static bool is_one(const char *(*get)(const char *), const char *name) {
  const char *v = get(name);
  return v && !strcmp(v, "1");
}

bool launch_from_couch(const char *(*get)(const char *name)) {
  // Steam sets SteamTenfoot=1 for a game started from Big Picture, SteamGamepadUI=1 from its gamepad UI (Big Picture
  // since 2023, a Deck's Game Mode) and SteamDeck=1 on a Deck. Game Mode's compositor is gamescope.
  if (is_one(get, "SteamTenfoot") || is_one(get, "SteamGamepadUI") || is_one(get, "SteamDeck"))
    return true;
  const char *desk = get("XDG_CURRENT_DESKTOP");
  return (desk && strstr(desk, "gamescope")) || get("GAMESCOPE_WAYLAND_DISPLAY");
}

int launch_screen(const struct launch_args *a, const char *(*get)(const char *name)) {
  if (a->screen != LAUNCH_SCREEN_SAVED)
    return a->screen;
  if (get("POCKET_FULLSCREEN"))
    return LAUNCH_SCREEN_FULL;
  if (!a->frames && launch_from_couch(get))
    return LAUNCH_SCREEN_FULL;
  return LAUNCH_SCREEN_SAVED;
}

const char *launch_usage(void) {
  return "Usage: " PRODUCT_NAME " [options] [game]\n"
         "\n"
         "  game              a ROM (.gba .gbc .gb .nds, zipped too) or a PC fan game's folder:\n"
         "                    it starts straight away, and closing it closes " PRODUCT_NAME " (back to your launcher)\n"
         "  --fullscreen, -f  start full screen (your FULLSCREEN choice is left as it is)\n"
         "  --windowed, -w    start in a window\n"
         "  --docked          play this run DOCKED (on a TV with a controller), whatever SETTINGS says\n"
         "  --handheld        play this run as a handheld, whatever SETTINGS says\n"
         "  --data FOLDER     use another data folder than the one beside the program\n"
         "  --version         print the version\n"
         "  --help, -h        this text\n"
         "\n"
         "Started from Steam Big Picture or a Steam Deck's Game Mode, " PRODUCT_NAME " goes full screen by itself.\n";
}
