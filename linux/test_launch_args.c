/* GPL-3.0, see ../NOTICE. launch_args: the command line launchers start PokeDaisy with, and a couch's full screen. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "launch_args.h"

static const char *const *env; // NAME=VALUE pairs, NULL-ended
static const char *fake_get(const char *name) {
  size_t n = strlen(name);
  for (const char *const *e = env; e && *e; e++)
    if (!strncmp(*e, name, n) && (*e)[n] == '=')
      return *e + n + 1;
  return NULL;
}

int main(void) {
  struct launch_args a;
  {
    char *argv[] = {"PokeDaisy", "--data", "D:\\PD", "--fullscreen", "D:\\Games\\My Game.gba"};
    launch_args_parse(5, argv, &a);
    assert(!strcmp(a.data, "D:\\PD") && !strcmp(a.rom, "D:\\Games\\My Game.gba"));
    assert(a.screen == LAUNCH_SCREEN_FULL && !a.help && !a.version && !a.unknown);
  }
  {
    // DOCKED for one run: neither flag leaves it to SETTINGS; the last one wins.
    assert(a.docked == -1);
    char *argv[] = {"PokeDaisy", "--handheld", "--docked", "game.nds"};
    launch_args_parse(4, argv, &a);
    assert(a.docked == 1 && !a.unknown && !strcmp(a.rom, "game.nds"));
    char *argv2[] = {"PokeDaisy", "--handheld"};
    launch_args_parse(2, argv2, &a);
    assert(a.docked == 0 && !a.rom);
    assert(strstr(launch_usage(), "--docked"));
  }
  {
    // Steam's launch options go before the ROM, a launcher may leave an empty argument, an unknown option is
    // ignored (never taken for a game) and the last of --fullscreen / --windowed wins.
    char *argv[] = {"PokeDaisy", "-f", "--steam-thing", "", "-w", "game.nds", "--frames", "5", "--shot", "x.png"};
    launch_args_parse(10, argv, &a);
    assert(a.screen == LAUNCH_SCREEN_WINDOW && !strcmp(a.rom, "game.nds"));
    assert(!strcmp(a.unknown, "--steam-thing") && a.frames == 5 && !strcmp(a.shot, "x.png"));
  }
  {
    char *argv[] = {"PokeDaisy", "--help"};
    launch_args_parse(2, argv, &a);
    assert(a.help && !a.rom);
    char *argv2[] = {"PokeDaisy", "--data"}; // a flag without its value isn't a game either
    launch_args_parse(2, argv2, &a);
    assert(!a.data && !a.rom && !strcmp(a.unknown, "--data"));
  }

  // The screen: nothing said keeps the saved choice.
  char *plain[] = {"PokeDaisy", "game.gba"};
  launch_args_parse(2, plain, &a);
  env = (const char *const[]){"HOME=/home/a", NULL};
  assert(launch_screen(&a, fake_get) == LAUNCH_SCREEN_SAVED && !launch_from_couch(fake_get));
  // Big Picture, its gamepad UI, a Deck, gamescope: full screen.
  const char *couches[] = {"SteamTenfoot=1", "SteamGamepadUI=1", "SteamDeck=1", "XDG_CURRENT_DESKTOP=gamescope",
                           "GAMESCOPE_WAYLAND_DISPLAY=gamescope-0"};
  for (int i = 0; i < 5; i++) {
    const char *one[] = {couches[i], NULL};
    env = one;
    assert(launch_from_couch(fake_get) && launch_screen(&a, fake_get) == LAUNCH_SCREEN_FULL);
  }
  // Steam's desktop client (SteamTenfoot=0) is no couch; KDE isn't gamescope.
  env = (const char *const[]){"SteamTenfoot=0", "SteamAppId=0", "XDG_CURRENT_DESKTOP=KDE", NULL};
  assert(!launch_from_couch(fake_get) && launch_screen(&a, fake_get) == LAUNCH_SCREEN_SAVED);
  // POCKET_FULLSCREEN still works; --windowed beats a couch.
  env = (const char *const[]){"POCKET_FULLSCREEN=1", NULL};
  assert(launch_screen(&a, fake_get) == LAUNCH_SCREEN_FULL);
  char *windowed[] = {"PokeDaisy", "--windowed", "game.gba"};
  launch_args_parse(3, windowed, &a);
  env = (const char *const[]){"SteamTenfoot=1", NULL};
  assert(launch_screen(&a, fake_get) == LAUNCH_SCREEN_WINDOW);
  // A headless look (--frames) never goes full screen by a couch's say-so.
  char *headless[] = {"PokeDaisy", "--frames", "10", "game.gba"};
  launch_args_parse(4, headless, &a);
  assert(launch_screen(&a, fake_get) == LAUNCH_SCREEN_SAVED);
  assert(strstr(launch_usage(), "--fullscreen"));
  puts("launch args tests passed");
  return 0;
}
