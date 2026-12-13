/* PLAYER: FULLDEX (fulldex.h): what it plays, the 3DS dump check, save names, the hand-off both ways (copied, the same,
 * FullDex's newer, both changed, a learned name, a blank save refused) and, on POSIX, a stand-in FullDex run. */
#include "fulldex.h"
#include "pocket_os.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <sys/stat.h>
#include <unistd.h>
#endif

static char root[1100];
static void put(const char *path, const void *data, size_t n) {
  FILE *f = fopen(path, "wb");
  assert(f);
  assert(fwrite(data, 1, n, f) == n);
  fclose(f);
}
static void puts_(const char *path, const char *text) { put(path, text, strlen(text)); }
static const char *get(const char *path) {
  static char buf[256];
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  size_t n = fread(buf, 1, sizeof buf - 1, f);
  buf[n] = 0;
  fclose(f);
  return buf;
}
static const char *at(const char *name) {
  static char p[4][1200];
  static int k;
  char *o = p[k++ & 3];
  snprintf(o, sizeof p[0], "%s/%s", root, name);
  return o;
}
/* A made-up 3DS cart image: NCSD with title ID, first partition at 0x4000, its NCCH flags and exheader program id. */
static void cart(const char *path, unsigned long long id, int flag, bool plain) {
  static unsigned char b[0x4000 + 0x200 + 0x208];
  memset(b, 0, sizeof b);
  memcpy(b + 0x100, "NCSD", 4);
  for (int i = 0; i < 8; i++)
    b[0x108 + i] = (unsigned char)(id >> (8 * i));
  b[0x120] = 0x20; // 0x20 * 0x200 = 0x4000
  unsigned char *n = b + 0x4000;
  memcpy(n + 0x100, "NCCH", 4);
  for (int i = 0; i < 8; i++)
    n[0x118 + i] = (unsigned char)(id >> (8 * i));
  n[0x18F] = (unsigned char)flag;
  if (plain)
    memcpy(n + 0x200 + 0x200, n + 0x118, 8);
  else
    memset(n + 0x200 + 0x200, 0xAB, 8);
  put(path, b, sizeof b);
}
static void nds(const char *path, const char *code) {
  unsigned char b[0x200] = {0};
  memcpy(b + 0x0C, code, 4);
  put(path, b, sizeof b);
}
static void handoff(struct fulldex_handoff *h, const char *ours, const char *theirs) {
  memset(h, 0, sizeof *h);
  snprintf(h->ours, sizeof h->ours, "%s", ours);
  snprintf(h->theirs, sizeof h->theirs, "%s", theirs);
  snprintf(h->savesDir, sizeof h->savesDir, "%s", at("fd/saves"));
  snprintf(h->backups, sizeof h->backups, "%s", at("backups"));
  snprintf(h->tag, sizeof h->tag, "game");
}

int main(void) {
  char tmpl[1100];
  snprintf(tmpl, sizeof tmpl, "%s/fulldex-XXXXXX", pocket_temp_root());
  assert(pocket_mkdtemp(tmpl));
  snprintf(root, sizeof root, "%s", tmpl);
  pocket_mkdir(at("fd"));
  pocket_mkdir(at("fd/saves"));
  pocket_mkdir(at("roms"));

  // What FullDex plays.
  nds(at("roms/hg.nds"), "IPKE");
  nds(at("roms/other.nds"), "ABCD");
  puts_(at("roms/em.gba"), "gba");
  cart(at("roms/um.3ds"), 0x00040000001B5100ULL, 4, true);
  cart(at("roms/zelda.3ds"), 0x0004000000033500ULL, 4, true);
  assert(fulldex_kind(at("roms/hg.nds")) == FULLDEX_DS);
  assert(fulldex_kind(at("roms/other.nds")) == FULLDEX_NONE);
  assert(fulldex_kind(at("roms/em.gba")) == FULLDEX_GBA);
  assert(fulldex_kind(at("roms/um.3ds")) == FULLDEX_3DS);
  assert(fulldex_kind(at("roms/zelda.3ds")) == FULLDEX_NONE);
  char name[160];
  assert(fulldex_save_name(at("roms/hg.nds"), name, sizeof name) && !strcmp(name, "heartgold.sav"));
  assert(fulldex_save_name(at("roms/um.3ds"), name, sizeof name) && !strcmp(name, "ultramoon.sav"));
  // GBA: the retail games by name, anything else by its file name (both as seen in FullDex 1.9.1's saves folder).
  assert(fulldex_save_name(at("roms/em.gba"), name, sizeof name) && !strcmp(name, "em.sav"));
  assert(fulldex_save_name("D:/x/Pokemon - Emerald.gba", name, sizeof name) && !strcmp(name, "emerald.sav"));
  assert(fulldex_save_name("D:/x/Pokemon - FireRed Version (USA).gba", name, sizeof name) &&
         !strcmp(name, "firered.sav"));
  assert(fulldex_save_name("D:/x/Pokemon - Radical Red.gba", name, sizeof name) &&
         !strcmp(name, "pokemon---radical-red.sav"));

  // The dump check: marked, plaintext but unmarked (FullDex would write a byte), encrypted, no dump.
  assert(fulldex_dump_check(at("roms/um.3ds")) == FULLDEX_DUMP_OK);
  cart(at("roms/unmarked.3ds"), 0x00040000001B5100ULL, 0, true);
  assert(fulldex_dump_check(at("roms/unmarked.3ds")) == FULLDEX_DUMP_UNMARKED);
  cart(at("roms/enc.3ds"), 0x00040000001B5100ULL, 0, false);
  assert(fulldex_dump_check(at("roms/enc.3ds")) == FULLDEX_DUMP_ENCRYPTED);
  assert(fulldex_dump_check(at("roms/em.gba")) == FULLDEX_DUMP_BAD);

  // The learned names.
  assert(!fulldex_map_get(root, at("roms/em.gba"), name, sizeof name));
  assert(fulldex_map_set(root, at("roms/em.gba"), "emerald.sav"));
  assert(fulldex_map_set(root, at("roms/hack.gba"), "hack-x.sav"));
  assert(fulldex_map_set(root, at("roms/em.gba"), "emerald2.sav"));
  assert(fulldex_map_get(root, "D:/elsewhere/em.gba", name, sizeof name) && !strcmp(name, "emerald2.sav"));
  assert(fulldex_map_get(root, at("roms/hack.gba"), name, sizeof name) && !strcmp(name, "hack-x.sav"));

  struct fulldex_handoff h;
  char took[160];
  // 1. Ours goes over (FullDex has none), FullDex plays and writes it, it comes back; both directions backed up.
  puts_(at("roms/hg.sav"), "OURS-1");
  handoff(&h, at("roms/hg.sav"), at("fd/saves/heartgold.sav"));
  assert(fulldex_save_in(&h) == FULLDEX_IN_COPIED);
  assert(!strcmp(get(at("fd/saves/heartgold.sav")), "OURS-1"));
  puts_(at("fd/saves/heartgold.sav"), "PLAYED-IN-FULLDEX");
  assert(fulldex_save_out(&h, took, sizeof took) == FULLDEX_OUT_COPIED && !strcmp(took, "heartgold.sav"));
  assert(!strcmp(get(at("roms/hg.sav")), "PLAYED-IN-FULLDEX"));
  // 2. The same on both sides: nothing copied; FullDex quits without saving: nothing comes back.
  handoff(&h, at("roms/hg.sav"), at("fd/saves/heartgold.sav"));
  assert(fulldex_save_in(&h) == FULLDEX_IN_SAME);
  assert(fulldex_save_out(&h, took, sizeof took) == FULLDEX_OUT_NONE);
  // 3. Ours changed while FullDex ran: nothing written over it, FullDex's kept in the backups.
  handoff(&h, at("roms/hg.sav"), at("fd/saves/heartgold.sav"));
  fulldex_save_in(&h);
  puts_(at("fd/saves/heartgold.sav"), "FULLDEX-2");
  puts_(at("roms/hg.sav"), "OURS-MEANWHILE");
  assert(fulldex_save_out(&h, took, sizeof took) == FULLDEX_OUT_BOTH_CHANGED);
  assert(!strcmp(get(at("roms/hg.sav")), "OURS-MEANWHILE"));
  // 4. A blank save coming back is refused.
  handoff(&h, at("roms/hg.sav"), at("fd/saves/heartgold.sav"));
  h.minSize = 8;
  fulldex_save_in(&h);
  puts_(at("fd/saves/heartgold.sav"), "x");
  assert(fulldex_save_out(&h, took, sizeof took) == FULLDEX_OUT_TOO_SMALL);
  assert(!strcmp(get(at("roms/hg.sav")), "OURS-MEANWHILE"));
  // 5. FullDex starts a save of its own under a name ours wasn't handed in as: it never comes back over ours (the
  // 135-hour Emerald save wiped on Ayon's PC), it's kept in the backups and its name can be learned.
  puts_(at("roms/em.sav"), "EMERALD-OURS");
  handoff(&h, at("roms/em.sav"), "");
  assert(fulldex_save_in(&h) == FULLDEX_IN_NONE);
  puts_(at("fd/saves/emerald.sav"), "EMERALD-FULLDEX");
  assert(fulldex_save_out(&h, took, sizeof took) == FULLDEX_OUT_NEW_SAVE && !strcmp(took, "emerald.sav"));
  assert(!strcmp(get(at("roms/em.sav")), "EMERALD-OURS"));
  handoff(&h, at("roms/em.sav"), at("fd/saves/em.sav"));
  assert(fulldex_save_in(&h) == FULLDEX_IN_COPIED);
  puts_(at("fd/saves/other.sav"), "WRONG-GUESS");
  assert(fulldex_save_out(&h, took, sizeof took) == FULLDEX_OUT_NEW_SAVE);
  assert(!strcmp(get(at("roms/em.sav")), "EMERALD-OURS"));
  // 5b. With no save of ours yet, the one FullDex starts comes back.
  handoff(&h, at("roms/new.sav"), "");
  assert(fulldex_save_in(&h) == FULLDEX_IN_NONE);
  puts_(at("fd/saves/newgame.sav"), "NEW-GAME");
  assert(fulldex_save_out(&h, took, sizeof took) == FULLDEX_OUT_COPIED && !strcmp(get(at("roms/new.sav")), "NEW-GAME"));
  // 5c. A save of all 0xFF never comes back.
  handoff(&h, at("roms/em.sav"), at("fd/saves/em.sav"));
  fulldex_save_in(&h);
  puts_(at("fd/saves/em.sav"), "\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff");
  assert(fulldex_save_out(&h, took, sizeof took) == FULLDEX_OUT_TOO_SMALL);
  assert(!strcmp(get(at("roms/em.sav")), "EMERALD-OURS"));
  puts_(at("fd/saves/emerald.sav"), "EMERALD-FULLDEX");
  // 6. FullDex's copy newer than ours (played in FullDex on its own): left as it is, and it comes back after.
  puts_(at("roms/em.sav"), "EMERALD-OLD");
  handoff(&h, at("roms/em.sav"), at("fd/saves/emerald.sav"));
#ifndef _WIN32
  // ours a minute older
  char touch[1400];
  snprintf(touch, sizeof touch, "touch -d '-1 minute' '%s'", at("roms/em.sav"));
  assert(system(touch) == 0);
  assert(fulldex_save_in(&h) == FULLDEX_IN_THEIRS_NEWER);
  assert(!strcmp(get(at("fd/saves/emerald.sav")), "EMERALD-FULLDEX"));
#endif
  // Backups: kept, named by tag, the newest the same is not made twice.
  assert(pocket_is_dir(at("backups")));
  assert(fulldex_backup(at("roms/hg.sav"), at("backups"), "solo"));
  assert(fulldex_backup(at("roms/hg.sav"), at("backups"), "solo"));

#ifndef _WIN32
  // A stand-in FullDex: started with --rom in its own folder, writes the save, exits 0.
  char exe[1200];
  snprintf(exe, sizeof exe, "%s/fd/pokemon-ds-wide", root);
  char script[2000];
  snprintf(script, sizeof script,
           "#!/bin/sh\n[ \"$1\" = --rom ] || exit 9\n[ -f \"$2\" ] || exit 8\n[ -d saves ] || exit 7\n"
           "printf RUN-SAVE > saves/heartgold.sav\nexit 0\n");
  puts_(exe, script);
  chmod(exe, 0755);
  char found[1200];
  assert(fulldex_exe(at("fd"), found, sizeof found) && !strcmp(found, exe));
  char saves[1200];
  fulldex_saves_dir(at("fd"), found, saves, sizeof saves);
  assert(!strcmp(saves, at("fd/saves")));
  assert(!fulldex_has_3ds(at("fd")));
  handoff(&h, at("roms/hg.sav"), at("fd/saves/heartgold.sav"));
  fulldex_save_in(&h);
  int pumps = 0;
  assert(fulldex_run(exe, at("roms/hg.nds"), NULL, &pumps) == 0);
  assert(fulldex_save_out(&h, took, sizeof took) == FULLDEX_OUT_COPIED);
  assert(!strcmp(get(at("roms/hg.sav")), "RUN-SAVE"));
  assert(fulldex_run(at("fd/missing"), at("roms/hg.nds"), NULL, NULL) == -1);
#endif
  printf("fulldex: ok\n");
  return 0;
}
