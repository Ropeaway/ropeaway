/* DOCKED's AUTO: is the game's screen built into the machine, or a TV / monitor plugged into it? (docked.h)
 * GPL-3.0, see ../NOTICE. */
#ifdef _WIN32
// QueryDisplayConfig is Windows 7's: the rest of the host builds for Vista's headers.
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#endif
#include "docked_screen.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __linux__
#include <dirent.h>
#endif

#ifdef _WIN32
// The display's output: the one active path whose source sits where SDL puts the display (per-monitor DPI aware, so
// both are in physical pixels). Built-in panels are INTERNAL or one of the EMBEDDED kinds.
static int screen_external_windows(int display) {
  SDL_Rect b;
  if (SDL_GetDisplayBounds(display, &b))
    return -1;
  UINT32 np = 0, nm = 0;
  if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &np, &nm) != ERROR_SUCCESS || !np || !nm)
    return -1;
  DISPLAYCONFIG_PATH_INFO *paths = calloc(np, sizeof *paths);
  DISPLAYCONFIG_MODE_INFO *modes = calloc(nm, sizeof *modes);
  int result = -1;
  if (paths && modes && QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &np, paths, &nm, modes, NULL) == ERROR_SUCCESS) {
    for (UINT32 i = 0; i < np && result < 0; i++) {
      UINT32 m = paths[i].sourceInfo.modeInfoIdx;
      if (m >= nm || modes[m].infoType != DISPLAYCONFIG_MODE_INFO_TYPE_SOURCE)
        continue;
      const DISPLAYCONFIG_SOURCE_MODE *src = &modes[m].sourceMode;
      if (src->position.x != b.x || src->position.y != b.y)
        continue;
      DISPLAYCONFIG_VIDEO_OUTPUT_TECHNOLOGY t = paths[i].targetInfo.outputTechnology;
      bool builtIn = t == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_INTERNAL ||
                     t == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_DISPLAYPORT_EMBEDDED ||
                     t == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_UDI_EMBEDDED;
      result = builtIn ? 0 : 1;
    }
  }
  free(paths);
  free(modes);
  return result;
}
#endif

#ifdef __linux__
// Linux doesn't say which connector shows which SDL display, so: external when a TV / monitor connector is on and
// no built-in panel is (a docked Steam Deck or a handheld whose own screen turned off, a desktop PC). Both on (a
// laptop with a monitor beside it) reads as not docked: DOCKED ON is there for that.
static bool read_word(const char *path, char *out, size_t size) {
  FILE *f = fopen(path, "r");
  if (!f)
    return false;
  bool ok = fgets(out, (int)size, f) != NULL;
  fclose(f);
  if (ok)
    out[strcspn(out, "\r\n")] = 0;
  return ok;
}
static int screen_external_linux(void) {
  DIR *d = opendir("/sys/class/drm");
  if (!d)
    return -1;
  bool internal = false, external = false;
  struct dirent *e;
  while ((e = readdir(d))) {
    // card0-eDP-1, card1-HDMI-A-1, ... (card0 alone and renderD128 have no connector part)
    const char *dash = strchr(e->d_name, '-');
    if (strncmp(e->d_name, "card", 4) || !dash)
      continue;
    char path[512], word[32];
    snprintf(path, sizeof path, "/sys/class/drm/%s/status", e->d_name);
    if (!read_word(path, word, sizeof word) || strcmp(word, "connected"))
      continue;
    snprintf(path, sizeof path, "/sys/class/drm/%s/enabled", e->d_name);
    if (read_word(path, word, sizeof word) && strcmp(word, "enabled"))
      continue;
    const char *kind = dash + 1;
    if (!strncmp(kind, "eDP", 3) || !strncmp(kind, "LVDS", 4) || !strncmp(kind, "DSI", 3))
      internal = true;
    else if (strncmp(kind, "Writeback", 9) && strncmp(kind, "Virtual", 7))
      external = true;
  }
  closedir(d);
  if (!internal && !external)
    return -1;
  return external && !internal ? 1 : 0;
}
#endif

int pocket_screen_external(int display) {
  const char *forced = getenv("POCKET_SCREEN_EXTERNAL"); // tests: 1 or 0
  if (forced && *forced)
    return forced[0] == '1';
#ifdef _WIN32
  return screen_external_windows(display < 0 ? 0 : display);
#elif defined(__linux__)
  (void)display;
  return screen_external_linux();
#else
  (void)display;
  return -1;
#endif
}
