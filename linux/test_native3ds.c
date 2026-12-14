/* PLAYER: NATIVE 3DS (native3ds.h): which games it plays, where their pieces go, 3dsrecomp's progress lines, a real
 * program's output read line by line and its exit code, the build folder's removal, and the save hand-off both ways
 * (copied, the same, a new game, both changed, a blank save refused). The bridge's loader: a library that isn't there
 * or isn't one, and its pictures' byte order. */
#include "native3ds.h"
#include "native3ds_bridge.h"
#include "pocket_os.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifndef _WIN32
#include <sys/stat.h>
#endif

static char root[1100];
static void put(const char *path, const void *data, size_t n) {
  FILE *f = fopen(path, "wb");
  assert(f);
  assert(fwrite(data, 1, n, f) == n);
  fclose(f);
}
static const char *at(const char *name) {
  static char p[4][1200];
  static int k;
  char *o = p[k++ & 3];
  snprintf(o, sizeof p[0], "%s/%s", root, name);
  return o;
}
/* A 3DS cart image: NCSD with its title id. */
static void cart(const char *path, unsigned long long id) {
  static unsigned char b[0x400];
  memset(b, 0, sizeof b);
  memcpy(b + 0x100, "NCSD", 4);
  for (int i = 0; i < 8; i++)
    b[0x108 + i] = (unsigned char)(id >> (8 * i));
  put(path, b, sizeof b);
}
/* A save of SIZE bytes, its bytes from SEED (0x10000 and up passes the size check). */
static void save(const char *path, int seed, size_t size) {
  unsigned char *b = malloc(size);
  assert(b);
  for (size_t i = 0; i < size; i++)
    b[i] = (unsigned char)(seed + i * 7);
  put(path, b, size);
  free(b);
}
static int first(const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return -1;
  int c = fgetc(f);
  fclose(f);
  return c;
}
static void handoff(struct native3ds_handoff *h, const char *ours, const char *theirs) {
  memset(h, 0, sizeof *h);
  snprintf(h->ours, sizeof h->ours, "%s", ours);
  snprintf(h->theirs, sizeof h->theirs, "%s", theirs);
  snprintf(h->backups, sizeof h->backups, "%s", at("backups"));
  snprintf(h->tag, sizeof h->tag, "game");
}
static int backups;
static void count(const char *name, void *user) {
  (void)user;
  if (strstr(name, ".sav"))
    backups++;
}
static int backup_count(void) {
  backups = 0;
  pocket_list_dir(at("backups"), count, NULL);
  return backups;
}

int main(int argc, char **argv) {
  // Run as the stand-in program: two lines of output, the second without its newline, then exit code 3.
  if (argc > 1 && !strcmp(argv[1], "--child")) {
    printf("compiled 29 of 574\n");
    fflush(stdout);
    fprintf(stderr, "last words");
    return 3;
  }
  char tmpl[1100];
  snprintf(tmpl, sizeof tmpl, "%s/native3ds-XXXXXX", pocket_temp_root());
  assert(pocket_mkdtemp(tmpl));
  snprintf(root, sizeof root, "%s", tmpl);

  // Which games.
  unsigned long long id = 0;
  cart(at("as.3ds"), 0x000400000011C500ull);
  cart(at("um.cci"), 0x00040000001B5100ull);
  cart(at("other.3ds"), 0x0004000000030800ull);
  assert(native3ds_game(at("as.3ds"), &id) && id == 0x000400000011C500ull);
  assert(native3ds_game(at("um.cci"), NULL));
  assert(!native3ds_game(at("other.3ds"), &id) && id == 0x0004000000030800ull);
  assert(native3ds_title(0x0004000000055D00ull) && native3ds_title(0x0004000000175E00ull));
  assert(!native3ds_title(0));

  // Where things go.
  char p[1200];
  native3ds_library("D", 0x00040000001B5100ull, p, sizeof p);
#ifdef _WIN32
  assert(!strcmp(p, "D/native3ds/recompiled/00040000001B5100.dll"));
#else
  assert(!strcmp(p, "D/native3ds/recompiled/00040000001B5100.so"));
#endif
  native3ds_save_path("Z", 0x00040000001B5100ull, p, sizeof p);
  assert(!strcmp(p, "Z/user/savedata/00040000001B5100/main"));

  // Progress.
  int done = 0, total = 0;
  assert(native3ds_progress("compiled 287 of 574", &done, &total) && done == 287 && total == 574);
  assert(!native3ds_progress("wrote 708 files, 757 MiB of C, 0 overrides", &done, &total));
  assert(!native3ds_progress("compiled 1 of 0", &done, &total));

  // A program's output and its exit code (this test run again as the stand-in).
  {
#ifdef _WIN32
    const char *child[] = {argv[0], "--child", NULL};
#else
    // A shell script, not this test run again: the TrimUI build's test runs under an emulator that can't exec it.
    char script[1100];
    snprintf(script, sizeof script, "%s", at("child.sh"));
    FILE *f = fopen(script, "w");
    assert(f);
    fputs("#!/bin/sh\necho 'compiled 29 of 574'\nprintf 'last words' >&2\nexit 3\n", f);
    fclose(f);
    chmod(script, 0755);
    const char *child[] = {script, NULL};
#endif
    struct native3ds_proc *proc = native3ds_start(child, NULL, true);
    assert(proc);
    char line[200], lines[4][200];
    int n = 0, code = -2, st = -1;
    // Until it ends or 30 s pass: a count of spins ran out first on a slow (sanitizer) CI runner.
    for (time_t until = time(NULL) + 30; time(NULL) < until;) {
      st = native3ds_poll(proc, line, sizeof line, &code);
      if (st == NATIVE3DS_LINE && n < 4)
        snprintf(lines[n++], sizeof lines[0], "%s", line);
      if (st == NATIVE3DS_EXITED)
        break;
    }
    native3ds_free(proc);
    assert(st == NATIVE3DS_EXITED && code == 3);
    assert(n == 2 && !strcmp(lines[0], "compiled 29 of 574") && !strcmp(lines[1], "last words"));
  }
  {
    const char *none[] = {at("no-such-program"), NULL};
    struct native3ds_proc *proc = native3ds_start(none, NULL, true);
#ifdef _WIN32
    assert(!proc);
#else
    int code = 0;
    char line[64];
    for (time_t until = time(NULL) + 30; proc && time(NULL) < until;)
      if (native3ds_poll(proc, line, sizeof line, &code) == NATIVE3DS_EXITED)
        break;
    assert(code == -1); // exec failed in the child
    native3ds_free(proc);
#endif
  }

  // The build folder goes, all of it.
  pocket_mkdir(at("work"));
  pocket_mkdir(at("work/sub"));
  put(at("work/code000.c"), "x", 1);
  put(at("work/sub/a.o"), "y", 1);
  assert(native3ds_remove_tree(at("work")) && !pocket_exists(at("work")));
  assert(native3ds_remove_tree(at("work"))); // already gone

  // Hand-off: ours goes in (both backed up), the game writes, it comes back (ours backed up).
  pocket_mkdir(at("z"));
  struct native3ds_handoff h;
  save(at("ours"), 1, 0x10000);
  save(at("z/main"), 2, 0x10000);
  handoff(&h, at("ours"), at("z/main"));
  assert(native3ds_save_in(&h) == NATIVE3DS_IN_COPIED && first(at("z/main")) == 1);
  assert(backup_count() == 2);
  assert(native3ds_save_out(&h) == NATIVE3DS_OUT_NONE); // nothing played
  save(at("z/main"), 5, 0x10000);
  assert(native3ds_save_out(&h) == NATIVE3DS_OUT_COPIED && first(at("ours")) == 5);
  assert(backup_count() == 2); // ours went out backed up already: the same bytes aren't kept twice

  // The same save both sides: nothing copied, nothing backed up.
  handoff(&h, at("ours"), at("z/main"));
  assert(native3ds_save_in(&h) == NATIVE3DS_IN_SAME && backup_count() == 2);

  // Ours changed while the game ran: neither replaced, the game's kept in the backups.
  save(at("ours"), 9, 0x10000);
  handoff(&h, at("ours"), at("z/main"));
  assert(native3ds_save_in(&h) == NATIVE3DS_IN_COPIED);
  save(at("z/main"), 10, 0x10000);
  save(at("ours"), 11, 0x10000);
  int before = backup_count();
  assert(native3ds_save_out(&h) == NATIVE3DS_OUT_BOTH_CHANGED && first(at("ours")) == 11);
  assert(backup_count() == before + 1);

  // A blank or short save never comes back.
  handoff(&h, at("ours"), at("z/main"));
  assert(native3ds_save_in(&h) == NATIVE3DS_IN_COPIED);
  {
    unsigned char *ff = malloc(0x10000);
    assert(ff);
    memset(ff, 0xFF, 0x10000);
    put(at("z/main"), ff, 0x10000);
    free(ff);
  }
  assert(native3ds_save_out(&h) == NATIVE3DS_OUT_TOO_SMALL && first(at("ours")) == 11);
  handoff(&h, at("ours"), at("z/main"));
  assert(native3ds_save_in(&h) == NATIVE3DS_IN_COPIED);
  save(at("z/main"), 12, 0x800);
  assert(native3ds_save_out(&h) == NATIVE3DS_OUT_TOO_SMALL && first(at("ours")) == 11);

  // No save of ours yet (a new game): Zakuro's is left alone going in; nothing to write back to without Azahar's.
  pocket_remove(at("ours"));
  handoff(&h, at("ours"), at("z/main"));
  assert(native3ds_save_in(&h) == NATIVE3DS_IN_NONE);
  save(at("z/main"), 20, 0x10000);
  assert(native3ds_save_out(&h) == NATIVE3DS_OUT_COPIED && first(at("ours")) == 20);
  handoff(&h, "", at("z/main"));
  assert(native3ds_save_in(&h) == NATIVE3DS_IN_NONE && native3ds_save_out(&h) == NATIVE3DS_OUT_NONE);

  // The save archive's format goes in beside Zakuro's save (<id>.format): Azahar's own (<folder>.metadata) when there
  // is one, else the one these games make; a good one of Zakuro's is kept, a missing or empty one made again.
  {
    unsigned char got[16], azahar[16] = {0x00, 0x00, 0x08, 0x00, 2, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0};
    const unsigned char usual[16] = {0x00, 0x00, 0x04, 0x00, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};
    pocket_mkdir(at("az"));
    pocket_mkdir(at("az/00000001"));
    pocket_mkdir(at("sd"));
    pocket_mkdir(at("sd/0004000000055D00"));
    save(at("az/00000001/main"), 30, 0x10000);
    handoff(&h, at("az/00000001/main"), at("sd/0004000000055D00/main"));
    assert(native3ds_save_in(&h) == NATIVE3DS_IN_COPIED); // no Azahar format: the usual one
    FILE *f = fopen(at("sd/0004000000055D00.format"), "rb");
    assert(f && fread(got, 1, 16, f) == 16 && !memcmp(got, usual, 16));
    fclose(f);
    put(at("az/00000001.metadata"), azahar, 16);
    put(at("sd/0004000000055D00.format"), "", 0); // empty: as good as none
    handoff(&h, at("az/00000001/main"), at("sd/0004000000055D00/main"));
    assert(native3ds_save_in(&h) == NATIVE3DS_IN_SAME); // handed in before: only the format made again
    f = fopen(at("sd/0004000000055D00.format"), "rb");
    assert(f && fread(got, 1, 16, f) == 16 && !memcmp(got, azahar, 16));
    fclose(f);
    put(at("az/00000001.metadata"), usual, 16); // Zakuro's good one stays
    save(at("az/00000001/main"), 31, 0x10000);
    handoff(&h, at("az/00000001/main"), at("sd/0004000000055D00/main"));
    assert(native3ds_save_in(&h) == NATIVE3DS_IN_COPIED);
    f = fopen(at("sd/0004000000055D00.format"), "rb");
    assert(f && fread(got, 1, 16, f) == 16 && !memcmp(got, azahar, 16));
    fclose(f);

    // A player's first NATIVE 3DS run with an Azahar save (its folder and .metadata as Azahar keeps them, nothing of
    // Zakuro's yet), read back as Zakuro reads it (host_archive.rs: FormatInfo::decode, the save in the archive): the
    // save byte for byte, and a format of the save's size with its one file, not the empty one the game called
    // corrupted.
    const unsigned char oras[16] = {0x00, 0x00, 0x08, 0x00, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};
    pocket_mkdir(at("first"));
    pocket_mkdir(at("first/00000001"));
    pocket_mkdir(at("first-z"));
    pocket_mkdir(at("first-z/savedata"));
    save(at("first/00000001/main"), 40, 0x76000);
    put(at("first/00000001.metadata"), oras, 16);
    handoff(&h, at("first/00000001/main"), at("first-z/savedata/000400000011C500/main"));
    assert(native3ds_save_in(&h) == NATIVE3DS_IN_COPIED);
    assert(pocket_file_size(at("first-z/savedata/000400000011C500/main")) == 0x76000 &&
           first(at("first-z/savedata/000400000011C500/main")) == 40 && h.theirsHash == h.oursHash);
    f = fopen(at("first-z/savedata/000400000011C500.format"), "rb");
    assert(f && fread(got, 1, 16, f) == 16);
    fclose(f);
    const unsigned total = got[0] | got[1] << 8 | got[2] << 16 | (unsigned)got[3] << 24,
                   dirs = got[4] | got[5] << 8, files = got[8] | got[9] << 8;
    assert(total == 0x80000 && dirs == 1 && files == 1 && got[12] == 1 && !memcmp(got, oras, 16));
  }

  // Inside the window so far: X, Alpha Sapphire and Ultra Moon (the others keep Zakuro's window until each is checked).
  assert(native3ds_inside_title(0x0004000000055D00ull) && native3ds_inside_title(0x000400000011C500ull) &&
         native3ds_inside_title(0x00040000001B5100ull) &&
         !native3ds_inside_title(0x0004000000055E00ull) && !native3ds_inside_title(0x000400000011C400ull) &&
         !native3ds_inside_title(0x00040000001B5000ull) && !native3ds_inside_title(0));

  // The bridge: where it is, a missing one or a file that isn't one refused with a reason, its RGBA made ARGB.
  {
    char path[1200], why[300];
    struct native3ds_bridge b;
    native3ds_bridge_path("dir", path, sizeof path);
    assert(!strcmp(path, "dir/" NATIVE3DS_BRIDGE_FILE));
    assert(!native3ds_bridge_load(&b, at("no-bridge"), why, sizeof why) && strstr(why, "didn't load") && !b.lib);
    put(at("not-a-bridge"), "MZ not really", 13);
    assert(!native3ds_bridge_load(&b, at("not-a-bridge"), why, sizeof why) && why[0] && !b.create);
    native3ds_bridge_unload(&b);
    const unsigned char rgba[8] = {0x11, 0x22, 0x33, 0x44, 0xFF, 0x00, 0x80, 0xFF};
    uint32_t argb[2];
    native3ds_rgba_to_argb(rgba, argb, 2);
    assert(argb[0] == 0x44112233u && argb[1] == 0xFFFF0080u);
  }

  native3ds_remove_tree(root);
  printf("native3ds ok\n");
  return 0;
}
