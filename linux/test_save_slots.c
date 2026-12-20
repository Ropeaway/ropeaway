/* SAVE SLOTS (save_slots.h): a made-up game's save, states and a 3DS-style save folder through three slots. */
#include "pocket_os.h"
#include "save_slots.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void put(const char *path, const char *text) {
  FILE *f = fopen(path, "wb");
  assert(f);
  fputs(text, f);
  fclose(f);
}
static char *get(const char *path) {
  static char buf[256];
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  size_t n = fread(buf, 1, sizeof buf - 1, f);
  buf[n] = 0;
  fclose(f);
  return buf;
}

int main(void) {
  char tmpl[1100];
  snprintf(tmpl, sizeof tmpl, "%s/save-slots-XXXXXX", pocket_temp_root());
  char *root = pocket_mkdtemp(tmpl);
  assert(root);
  char saves[1200], states[1200], sav[1300], ss[1300], resume[1300], other[1300], edit[1300], cube[1300], cubeMain[1400];
  snprintf(saves, sizeof saves, "%s/saves", root);
  snprintf(states, sizeof states, "%s/states", root);
  pocket_mkdir(saves);
  pocket_mkdir(states);
  snprintf(sav, sizeof sav, "%s/Emerald.gba.sav", saves);
  snprintf(ss, sizeof ss, "%s/Emerald.gba.ss", states);
  snprintf(resume, sizeof resume, "%s/Emerald.gba.resume.ss", states);
  snprintf(other, sizeof other, "%s/Emerald.gba2.ss", states); // another game's
  snprintf(edit, sizeof edit, "%s/Emerald.gba.resume.ss.before-edit-20261207-010101", states);
  snprintf(cube, sizeof cube, "%s/title", root);
  snprintf(cubeMain, sizeof cubeMain, "%s/main", cube);

  // The group rules.
  assert(slots_group_match(SLOT_GROUP_STATES, "Emerald.gba", "Emerald.gba.ss"));
  assert(slots_group_match(SLOT_GROUP_STATES, "Emerald.gba", "Emerald.gba.3.ss"));
  assert(!slots_group_match(SLOT_GROUP_STATES, "Emerald.gba", "Emerald.gba2.ss"));
  assert(!slots_group_match(SLOT_GROUP_STATES, "Emerald.gba", "Emerald.gba.ss.before-edit-1"));
  assert(slots_group_match(SLOT_GROUP_PC, "Game", "Game.rxdata"));
  assert(slots_group_match(SLOT_GROUP_PC, "Game", "Game_2.rxdata"));
  assert(slots_group_match(SLOT_GROUP_PC, "Game", "Game_autosave.rxdata"));
  assert(slots_group_match(SLOT_GROUP_PC, "Game", "Game.rxdata.bak"));
  assert(slots_group_match(SLOT_GROUP_PC, "Game", "Game.rxdata.autosave")); // AUTOSAVE goes with its save
  assert(slots_group_match(SLOT_GROUP_PC, "Game", "Game.rxdata.autosave.ini"));
  assert(slots_group_match(SLOT_GROUP_PC, "Game", "Game.rxdata.saved.ini"));
  assert(!slots_group_match(SLOT_GROUP_PC, "Game", "Game.rxdata.autosave.tmp"));
  assert(!slots_group_match(SLOT_GROUP_PC, "Game", "Game.ini"));
  assert(!slots_group_match(SLOT_GROUP_PC, "Game", "Game.exe"));
  assert(!slots_group_match(SLOT_GROUP_PC, "Game", "Game.rgssad"));

  put(sav, "slot one save");
  put(ss, "slot one state");
  put(resume, "slot one resume");
  put(other, "another game");
  put(edit, "an edit's copy");
  pocket_mkdir(cube);
  put(cubeMain, "slot one 3ds");

  struct slot_live live;
  slots_live_init(&live);
  slots_live_file(&live, sav);
  slots_live_file(&live, sav); // once
  slots_live_file(&live, cube);
  slots_live_group(&live, SLOT_GROUP_STATES, states, "Emerald.gba");
  assert(live.fileCount == 2 && live.groupCount == 1);
  assert(slots_live_any(&live));
  assert(slots_live_time(&live) > 0);

  struct save_slots s;
  slots_load(&s, root, "Emerald.gba");
  assert(s.active == 0 && slots_used(&s, &live) == 1);
  s.sum[0].badges = 8;
  s.sum[0].party = 6;
  s.sum[0].hours = 41;
  s.sum[0].minutes = 7;
  s.sum[0].champion = 1;
  snprintf(s.sum[0].place, sizeof s.sum[0].place, "EVER GRANDE CITY");
  snprintf(s.name[0], sizeof s.name[0], "FINISHED RUN");
  assert(slots_store(&s));

  char err[200];
  // A new game in slot 2: slot 1 kept whole, the usual places empty but for the other game's and the edit's files.
  assert(slots_switch(&s, &live, 1, 1000, err, sizeof err));
  assert(s.active == 1 && s.stored[0]);
  assert(!pocket_exists(sav) && !pocket_exists(ss) && !pocket_exists(resume) && !pocket_exists(cube));
  assert(!strcmp(get(other), "another game") && !strcmp(get(edit), "an edit's copy"));
  assert(!slots_live_any(&live));
  char kept[1300];
  assert(slots_kept_file(&s, &live, 0, 0, kept, sizeof kept) && !strcmp(get(kept), "slot one save"));
  assert(!slots_kept_file(&s, &live, 2, 0, kept, sizeof kept));

  // Slot 2 plays a while.
  put(sav, "slot two save");
  put(resume, "slot two resume");
  pocket_mkdir(cube);
  put(cubeMain, "slot two 3ds");
  struct save_slots again;
  slots_load(&again, root, "Emerald.gba");
  assert(again.active == 1 && again.stored[0] && !again.stored[1] && !again.stored[2]);
  assert(again.sum[0].badges == 8 && again.sum[0].champion == 1 && !strcmp(again.sum[0].place, "EVER GRANDE CITY"));
  assert(!strcmp(again.name[0], "FINISHED RUN"));
  assert(slots_used(&again, &live) == 2);

  // Back to slot 1: everything as it was, slot 2's kept.
  assert(slots_switch(&again, &live, 0, 2000, err, sizeof err));
  assert(!strcmp(get(sav), "slot one save") && !strcmp(get(ss), "slot one state") &&
         !strcmp(get(resume), "slot one resume") && !strcmp(get(cubeMain), "slot one 3ds"));
  assert(again.stored[1] && slots_used(&again, &live) == 2);
  // And to slot 2 again: its save and resume state, and no state of slot 1's.
  assert(slots_switch(&again, &live, 1, 3000, err, sizeof err));
  assert(!strcmp(get(sav), "slot two save") && !strcmp(get(resume), "slot two resume") && !pocket_exists(ss));
  // Slot 1's copy was put back as it was: the same again.
  assert(slots_kept_file(&again, &live, 0, 0, kept, sizeof kept) && !strcmp(get(kept), "slot one save"));

  // ERASE: never the slot in play; a kept one set aside, not deleted.
  assert(!slots_erase(&again, 1, 4000));
  assert(slots_erase(&again, 0, 4000));
  assert(!again.stored[0] && again.sum[0].badges == -1 && slots_used(&again, &live) == 1);
  char aside[1400];
  snprintf(aside, sizeof aside, "%s/erased-4000-slot1/f0", again.dir);
  assert(!strcmp(get(aside), "slot one save"));

  // REARRANGE: the slot in play trades places with an empty one; the save in play is untouched.
  snprintf(again.name[1], sizeof again.name[1], "MAIN RUN");
  assert(slots_swap(&again, 1, 0) && again.active == 0 && !strcmp(again.name[0], "MAIN RUN") && !again.name[1][0]);
  assert(!strcmp(get(sav), "slot two save"));
  struct save_slots reread;
  slots_load(&reread, root, "Emerald.gba");
  assert(reread.active == 0 && !strcmp(reread.name[0], "MAIN RUN"));
  // A new game in slot 3 puts the save away in slot 1; then the two trade places.
  assert(slots_switch(&again, &live, 2, 5000, err, sizeof err));
  assert(again.stored[0] && !pocket_exists(sav));
  assert(slots_swap(&again, 0, 2) && again.active == 0 && again.stored[2] && !again.stored[0]);
  assert(!strcmp(again.name[2], "MAIN RUN"));
  assert(slots_kept_file(&again, &live, 2, 0, kept, sizeof kept) && !strcmp(get(kept), "slot two save"));
  assert(!slots_swap(&again, 0, 3) && slots_swap(&again, 1, 1));

  // The summary's words.
  char value[120], line[200];
  struct slot_summary m = again.sum[0];
  m.badges = 3, m.party = 6, m.hours = 12, m.minutes = 4, m.champion = 0, m.dex = 41;
  snprintf(m.place, sizeof m.place, "ROUTE 110");
  snprintf(m.boss, sizeof m.boss, "WATTSON");
  slots_summary_text(&m, "YESTERDAY 9:41 PM", value, sizeof value, line, sizeof line);
  assert(!strcmp(value, "3 BADGES, 6 POKEMON, 12:04"));
  assert(!strcmp(line, "ROUTE 110. NEXT: WATTSON. 41 CAUGHT. YESTERDAY 9:41 PM"));

  // A game name Windows can't keep as a folder is made safe.
  struct save_slots odd;
  slots_load(&odd, root, "What?: A \"Game\".gba.");
  assert(!strchr(odd.dir + strlen(root) + 12, '?') && !strchr(odd.dir + strlen(root) + 12, '"'));
  assert(odd.dir[strlen(odd.dir) - 1] != '.');

  slots_remove_tree(root);
  assert(!pocket_exists(root));
  puts("save slots ok");
  return 0;
}
