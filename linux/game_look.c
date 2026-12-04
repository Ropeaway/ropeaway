/* GPL-3.0, see ../NOTICE. LOOK: THIS GAME's file (game_look.h). */
#include "game_look.h"
#include "pd_ui.h"
#include "pocket_os.h"
#include "shader.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void game_look_path(char *out, size_t size, const char *root, const char *name) {
  snprintf(out, size, "%s/game-looks/%s.ini", root, name);
}

static void take(const char *value, int lo, int hi, int *to) {
  char *end;
  long v = strtol(value, &end, 10);
  if (end != value && v >= lo && v <= hi)
    *to = (int)v;
}

bool game_look_load(const char *path, struct game_look *look) {
  FILE *f = fopen(path, "r");
  if (!f)
    return false;
  char line[320];
  while (fgets(line, sizeof line, f)) {
    char *eq = strchr(line, '=');
    if (!eq || line[0] == '#')
      continue;
    *eq = 0;
    const char *key = line, *value = eq + 1;
    if (!strcmp(key, "shader"))
      take(value, 0, PD_SHADERS - 1, &look->shader);
    else if (!strcmp(key, "colors"))
      take(value, 0, PD_COLORS - 1, &look->colors);
    else if (!strcmp(key, "filter"))
      take(value, 0, PD_FILTERS - 1, &look->filter);
    else if (!strcmp(key, "grid"))
      take(value, 0, PD_GRIDS - 1, &look->grid);
    else if (!strcmp(key, "brightness"))
      take(value, POCKET_BRIGHTNESS_MIN, POCKET_BRIGHTNESS_MAX, &look->brightness);
    else if (!strcmp(key, "preset")) {
      size_t n = strcspn(value, "\r\n");
      if (n < sizeof look->preset) {
        memcpy(look->preset, value, n);
        look->preset[n] = 0;
      }
    }
  }
  fclose(f);
  return true;
}

bool game_look_save(const char *path, const struct game_look *look) {
  char dir[1100];
  snprintf(dir, sizeof dir, "%s", path);
  char *slash = strrchr(dir, '/');
  if (slash) {
    *slash = 0;
    pocket_mkdir(dir);
  }
  char tmp[1100];
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  FILE *f = fopen(tmp, "w");
  if (!f)
    return false;
  int ok = fprintf(f, "# PokeDaisy: this game's look\nshader=%d\ncolors=%d\nfilter=%d\ngrid=%d\nbrightness=%d\npreset=%s\n",
                   look->shader, look->colors, look->filter, look->grid, look->brightness, look->preset) > 0;
  if (fclose(f) != 0 || !ok) {
    pocket_remove(tmp);
    return false;
  }
  return pocket_replace(tmp, path);
}

bool game_look_forget(const char *path) { return !pocket_exists(path) || pocket_remove(path); }
