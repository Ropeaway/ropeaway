/* GPL-3.0. LOOK: THIS GAME's file: what's saved comes back, a missing file is no look, a missing or out-of-range
 * value keeps the usual one, and forgetting it removes the file. */
#include "game_look.h"
#include "pd_ui.h"
#include "pocket_os.h"
#include "shader.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  // A scratch folder in the test's working folder (the build folder under ctest): there's no /tmp on Windows.
  char root[256];
  snprintf(root, sizeof root, "game-look-test-%d", (int)(size_t)&root % 100000);
  assert(pocket_mkdir(root));
  char path[1100];
  game_look_path(path, sizeof path, root, "Emerald (U).gba");
  assert(strstr(path, "/game-looks/Emerald (U).gba.ini"));
  game_look_forget(path);

  struct game_look usual = {POCKET_SHADER_SHARP, POCKET_COLORS_ORIGINAL, PD_FILTER_OFF, 1, 110, ""}, l = usual;
  assert(!game_look_load(path, &l));
  assert(!memcmp(&l, &usual, sizeof l)); // no file: nothing changes

  struct game_look own = {POCKET_SHADER_PRESET, POCKET_COLORS_VBA, PD_FILTER_LCD, 2, 130, "handheld/lcd-grid-v2.slangp"};
  assert(game_look_save(path, &own)); // makes game-looks/ first
  l = usual;
  assert(game_look_load(path, &l));
  assert(!memcmp(&l, &own, sizeof l));

  // A file with only some keys (or values out of range) keeps the usual ones for the rest.
  FILE *f = fopen(path, "w");
  assert(f);
  fputs("# hand-edited\ncolors=4\nshader=9\nbrightness=500\nfilter=-1\n", f);
  fclose(f);
  l = usual;
  assert(game_look_load(path, &l));
  assert(l.colors == POCKET_COLORS_VBA && l.shader == usual.shader && !l.preset[0] && l.brightness == usual.brightness &&
         l.filter == usual.filter && l.grid == usual.grid);

  assert(game_look_forget(path));
  assert(!pocket_exists(path));
  assert(game_look_forget(path)); // nothing to forget is fine
  char dir[1100];
  snprintf(dir, sizeof dir, "%s/game-looks", root);
  pocket_rmdir(dir);
  pocket_rmdir(root);
  puts("PASS game look");
  return 0;
}
