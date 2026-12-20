/* The game list's folders and SAVES BESIDE GAMES' save name; empty files only, no game data. */
#include "rom_list.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pocket_os.h"

static void touch(const char *dir, const char *name) {
  char path[1200];
  snprintf(path, sizeof path, "%s/%s", dir, name);
  FILE *f = fopen(path, "wb");
  assert(f);
  fputs("x", f);
  fclose(f);
}
static void folder(char *out, size_t size, const char *parent, const char *name) {
  snprintf(out, size, "%s/%s", parent, name);
  assert(pocket_mkdir(out));
}
static int find(const struct rom_list *l, const char *label) {
  for (int i = 0; i < l->count; i++)
    if (!strcmp(l->labels[i], label))
      return i;
  return -1;
}

int main(void) {
  char tmpl[1100];
  snprintf(tmpl, sizeof tmpl, "%s/pd-romlist-XXXXXX", pocket_temp_root());
  char *root = pocket_mkdtemp(tmpl);
  assert(root);
  char roms[1200], gbaSub[1200], extra[1200], gba[1200], nds[1200], deep[1200], deeper3[1200], deep4[1200],
      hidden[1200], other[1200];
  folder(roms, sizeof roms, root, "roms");
  touch(roms, "b game.gba");
  touch(roms, "notes.txt");
  folder(gbaSub, sizeof gbaSub, roms, "hacks");
  touch(gbaSub, "A hack.GBA");

  // No roms-folders.txt: DATA/roms and its subfolders.
  struct rom_list l = {0};
  rom_list_load(&l, root, false);
  assert(l.count == 2);
  assert(!strcmp(l.labels[0], "A hack.GBA") && !strcmp(l.labels[1], "b game.gba"));
  rom_list_free(&l);

  // Another tree like D:\Emulation\roms: gba/, nds/, folders two, three and four levels down and a hidden one.
  folder(extra, sizeof extra, root, "Emulation roms");
  folder(gba, sizeof gba, extra, "gba");
  touch(gba, "c red.gb");
  touch(gba, "c red.sav");
  folder(nds, sizeof nds, extra, "nds");
  touch(nds, "d ds game.nds");
  folder(deep, sizeof deep, gba, "deeper");
  touch(deep, "two down.gba");
  folder(deeper3, sizeof deeper3, deep, "more");
  touch(deeper3, "three down.gba");
  folder(deep4, sizeof deep4, deeper3, "most");
  touch(deep4, "too deep.gba");
  folder(hidden, sizeof hidden, extra, ".stversions");
  touch(hidden, "old copy.gba");
  folder(other, sizeof other, root, "single");
  touch(other, "e color.gbc");

  char list[1200];
  snprintf(list, sizeof list, "%s/%s", root, POCKET_ROM_FOLDERS_FILE);
  FILE *f = fopen(list, "wb");
  assert(f);
  // A UTF-8 mark, a comment, a blank line, quotes and a trailing separator, the same folder twice.
  fprintf(f, "\xEF\xBB\xBF# my games\r\n\r\n  \"%s\"  \r\n%s/\r\n%s\n", extra, extra, other);
  fclose(f);
  rom_list_load(&l, root, false);
  assert(l.count == 6);
  assert(find(&l, "c red.gb") >= 0 && find(&l, "e color.gbc") >= 0);
  assert(find(&l, "two down.gba") >= 0 && find(&l, "three down.gba") >= 0); // up to three levels down
  assert(find(&l, "d ds game.nds") < 0 && find(&l, "too deep.gba") < 0 && find(&l, "old copy.gba") < 0);
  int red = find(&l, "c red.gb");
  char want[1300];
  snprintf(want, sizeof want, "%s/c red.gb", gba);
  assert(!strcmp(l.paths[red], want));
  for (int i = 1; i < l.count; i++)
    assert(strcasecmp(l.labels[i - 1], l.labels[i]) <= 0);
  rom_list_free(&l);

  rom_list_load(&l, root, true);
  assert(l.count == 7 && find(&l, "d ds game.nds") >= 0);
  rom_list_free(&l);

  // SAVES BESIDE GAMES' name.
  char sav[1300];
  rom_save_beside(sav, sizeof sav, "/x/Pokemon - FireRed.gba");
  assert(!strcmp(sav, "/x/Pokemon - FireRed.sav"));
  rom_save_beside(sav, sizeof sav, "/x.y/game");
  assert(!strcmp(sav, "/x.y/game.sav"));
  rom_save_beside(sav, sizeof sav, "/x/.hidden");
  assert(!strcmp(sav, "/x/.hidden.sav"));
#ifdef _WIN32
  rom_save_beside(sav, sizeof sav, "D:\\a.b\\Game v1.2.gbc");
  assert(!strcmp(sav, "D:\\a.b\\Game v1.2.sav"));
#endif

  // The copy keeps the source and writes the whole file.
  char from[1300], to[1300];
  snprintf(from, sizeof from, "%s/c red.sav", gba);
  snprintf(to, sizeof to, "%s/copy.sav", other);
  assert(rom_copy_file(from, to));
  assert(pocket_exists(from) && pocket_exists(to));
  snprintf(from, sizeof from, "%s/missing.sav", gba);
  assert(!rom_copy_file(from, to));
  // Which games save beside themselves: those in an added folder (or below it), never DATA/roms'.
  char game[1300];
  snprintf(game, sizeof game, "%s/c red.gb", gba);
  assert(rom_in_added_folder(root, game));
  snprintf(game, sizeof game, "%s/e color.gbc", other);
  assert(rom_in_added_folder(root, game));
  snprintf(game, sizeof game, "%s/b game.gba", roms);
  assert(!rom_in_added_folder(root, game));
  snprintf(game, sizeof game, "%s-2/x.gba", other); // a folder whose name only starts the same
  assert(!rom_in_added_folder(root, game));

  // The list round-trips through the file.
  char folders[POCKET_FOLDERS_MAX][POCKET_FOLDER_MAX];
  int n = rom_folders_read(root, folders, POCKET_FOLDERS_MAX);
  assert(n == 3 && !strcmp(folders[0], extra) && !strcmp(folders[2], other));
  assert(rom_folders_write(root, folders + 2, 1));
  n = rom_folders_read(root, folders, POCKET_FOLDERS_MAX);
  assert(n == 1 && !strcmp(folders[0], other));
  snprintf(game, sizeof game, "%s/c red.gb", gba);
  assert(!rom_in_added_folder(root, game));
  // GAME FOLDERS' add / remove.
  assert(rom_folders_add(root, extra));
  assert(!rom_folders_add(root, extra)); // already there
  n = rom_folders_read(root, folders, POCKET_FOLDERS_MAX);
  assert(n == 2 && !strcmp(folders[1], extra));
  assert(rom_folders_remove(root, 0) && !rom_folders_remove(root, 5));
  n = rom_folders_read(root, folders, POCKET_FOLDERS_MAX);
  assert(n == 1 && !strcmp(folders[0], extra));

  // The browser: folders only, sorted, no hidden ones; the top lists roots.
  char **names;
  int count = rom_dir_entries(extra, &names);
  assert(count == 2 && !strcmp(names[0], "gba") && !strcmp(names[1], "nds"));
  rom_dir_entries_free(names, count);
  count = rom_dir_entries("", &names);
  assert(count >= 1);
  for (int i = 0; i < count; i++)
    assert(pocket_is_dir(names[i]));
  rom_dir_entries_free(names, count);
  char dir[1300];
  rom_dir_join(dir, sizeof dir, extra, "gba");
  assert(pocket_is_dir(dir));
  rom_dir_up(dir);
  assert(pocket_is_dir(dir) && !strcmp(dir + strlen(dir) - 14, "Emulation roms"));
  snprintf(dir, sizeof dir, "/home/x/");
  rom_dir_up(dir);
  assert(!strcmp(dir, "/home"));
  rom_dir_up(dir);
  assert(!strcmp(dir, "/"));
  rom_dir_up(dir);
  assert(!strcmp(dir, ""));
#ifdef _WIN32
  snprintf(dir, sizeof dir, "D:\\Emulation\\roms");
  rom_dir_up(dir);
  assert(!strcmp(dir, "D:\\Emulation"));
  rom_dir_up(dir);
  assert(!strcmp(dir, "D:\\"));
  rom_dir_up(dir);
  assert(!strcmp(dir, ""));
  rom_dir_join(dir, sizeof dir, "D:\\", "roms");
  assert(!strcmp(dir, "D:\\roms"));
#endif
  // LIBRARY CACHE: a second load gives the same list, the facts are kept in DATA/library-cache.txt, and a file that
  // changed (here: made a Pokemon header) is worked out again.
  {
    char cdir[1200], cfile[1300], cpath[1400];
    folder(cdir, sizeof cdir, root, "cachetest");
    folder(cpath, sizeof cpath, cdir, "roms");
    snprintf(cfile, sizeof cfile, "%s/library-cache.txt", cdir);
    snprintf(cpath, sizeof cpath, "%s/roms/Some Game.gba", cdir);
    FILE *g = fopen(cpath, "wb");
    assert(g);
    unsigned char head[0x200] = {0};
    fwrite(head, 1, sizeof head, g);
    fclose(g);
    struct rom_list a = {0}, b = {0}, c = {0};
    rom_list_load(&a, cdir, false);
    assert(a.count == 1 && pocket_exists(cfile));
    rom_list_load(&b, cdir, false);
    assert(b.count == 1 && !strcmp(a.names[0], b.names[0]));
    assert(strncmp(b.names[0], "Pokemon", 7) && strncmp(b.names[0], "Pok", 3));
    // The same size, but a header that says POKEMON and a new date: not served from the cache.
    g = fopen(cpath, "r+b");
    assert(g);
    fseek(g, 0xA0, SEEK_SET);
    fwrite("POKEMON TEST", 1, 12, g);
    fclose(g);
    char future[1500];
    snprintf(future, sizeof future, "touch -d '+2 hours' '%s'", cpath);
    if (!system(future)) {
      rom_list_load(&c, cdir, false);
      assert(c.count == 1 && strcmp(c.names[0], b.names[0]));
    }
    // A game removed or added shows at once.
    assert(pocket_remove(cpath));
    rom_list_free(&b);
    rom_list_load(&b, cdir, false);
    assert(b.count == 0);
    rom_list_free(&a);
    rom_list_free(&b);
    rom_list_free(&c);
  }
  puts("rom list ok");
  return 0;
}
