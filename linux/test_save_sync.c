// SPDX-License-Identifier: GPL-3.0-or-later
// SYNC FOLDER (save_sync.c): every case a start can find (the folder's copy newer, older, the same, a conflict, no
// copy, no save here, a copy that can't be read or doesn't match its note), USE SYNCED SAVE / KEEP THIS ONE / LATER,
// and what a close sends, between two "devices" (two data folders) and one shared folder. Synthetic saves only.
#include "host_io.h"
#include "pocket_os.h"
#include "save_sync.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <utime.h>

#define SAVE_SIZE (128 * 1024)
static char shared[1100], deviceA[1100], deviceB[1100];
static char saveA[1200], saveB[1200], recordsA[1200], recordsB[1200];
static const char *GAME = "Pokemon Emerald";
static const time_t NOW = 1765700000; // 2025-12-14

static void write_save(const char *path, int fill, long long when) {
  static unsigned char buf[SAVE_SIZE];
  memset(buf, fill, sizeof buf);
  buf[0] = (unsigned char)fill ^ 0x5a;
  FILE *f = fopen(path, "wb");
  assert(f && fwrite(buf, 1, sizeof buf, f) == sizeof buf);
  fclose(f);
  struct utimbuf t = {(time_t)when, (time_t)when};
  assert(!utime(path, &t));
}
/* Which save a file holds: its fill (byte 0 is fill ^ 0x5a, so no two fills share a SHA-1 with a blank chip's). */
static int fill_of(const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return -1;
  fgetc(f);
  fgetc(f);
  int d = fgetc(f);
  fclose(f);
  return d;
}
static void write_text(const char *path, const char *text) {
  FILE *f = fopen(path, "wb");
  assert(f);
  fputs(text, f);
  fclose(f);
}
static int backups_of(const char *save) {
  struct pocket_backup list[64];
  return pocket_backup_list(save, list, 64);
}
/* Each case's temporary root, removed at the end. */
static char roots[16][900];
static int rootCount;
static void remove_each(const char *name, void *user) {
  char path[1400];
  snprintf(path, sizeof path, "%s/%s", (const char *)user, name);
  if (pocket_is_dir(path)) {
    pocket_list_dir(path, remove_each, path);
    pocket_rmdir(path);
  } else
    pocket_remove(path);
}
/* New folders for each case: two devices' data folders and the shared one, under a new temporary root. */
static void fresh(void) {
  assert(rootCount < 16);
  char *root = roots[rootCount++];
  snprintf(root, sizeof roots[0], "%s/ss-test-XXXXXX", pocket_temp_root());
  assert(pocket_mkdtemp(root));
  snprintf(shared, sizeof shared, "%s/shared", root);
  snprintf(deviceA, sizeof deviceA, "%s/deviceA", root);
  snprintf(deviceB, sizeof deviceB, "%s/deviceB", root);
  assert(pocket_mkdir(shared) && pocket_mkdir(deviceA) && pocket_mkdir(deviceB));
  snprintf(saveA, sizeof saveA, "%s/%s.sav", deviceA, GAME);
  snprintf(saveB, sizeof saveB, "%s/%s.sav", deviceB, GAME);
  snprintf(recordsA, sizeof recordsA, "%s/save-sync", deviceA);
  snprintf(recordsB, sizeof recordsB, "%s/save-sync", deviceB);
}

static void test_decide(void) {
  const char *L = "1111111111111111111111111111111111111111", *R = "2222222222222222222222222222222222222222",
             *B = "3333333333333333333333333333333333333333";
  struct ss_meta r = {.time = 200};
  snprintf(r.sha1, sizeof r.sha1, "%s", R);
  // Missing: no copy in the folder.
  assert(ss_decide(L, 100, NULL, false, "") == SS_NO_COPY);
  assert(ss_decide("", 0, NULL, false, "") == SS_NO_COPY);
  // Unreadable: never asked about, never replaced.
  assert(ss_decide(L, 100, &r, false, "") == SS_UNREADABLE);
  // No save here: the folder's copy is offered.
  assert(ss_decide("", 0, &r, true, "") == SS_THEIRS_NEWER);
  // Same.
  assert(ss_decide(R, 100, &r, true, "") == SS_SAME);
  assert(ss_decide(R, 900, &r, true, B) == SS_SAME);
  // Before a first sync the times decide: newer asks, older (and a tie) keeps this one.
  assert(ss_decide(L, 100, &r, true, "") == SS_THEIRS_NEWER);
  assert(ss_decide(L, 300, &r, true, "") == SS_MINE_NEWER);
  assert(ss_decide(L, 200, &r, true, "") == SS_MINE_NEWER);
  // After one the record decides, whatever the clocks say.
  assert(ss_decide(L, 900, &r, true, L) == SS_THEIRS_NEWER); // only the folder's changed
  assert(ss_decide(L, 100, &r, true, R) == SS_MINE_NEWER);   // only this one changed
  assert(ss_decide(L, 100, &r, true, B) == SS_CONFLICT);     // both changed
  assert(ss_decide(L, 900, &r, true, B) == SS_CONFLICT);
}

static void test_meta(void) {
  struct ss_meta m = {.time = 1765700000, .size = 131088}, back;
  snprintf(m.sha1, sizeof m.sha1, "0123456789abcdef0123456789abcdef01234567");
  snprintf(m.device, sizeof m.device, "Ayn \"Thor\"\\");
  snprintf(m.app, sizeof m.app, "Ropeaway 0.4.39");
  char text[512];
  ss_meta_format(&m, text, sizeof text);
  assert(ss_meta_parse(text, &back));
  assert(!strcmp(back.sha1, m.sha1) && back.time == m.time && back.size == m.size);
  assert(!strcmp(back.device, "Ayn Thor") && !strcmp(back.app, "Ropeaway 0.4.39"));
  // Another writer's spacing and upper-case digits read the same.
  assert(ss_meta_parse("{\"time\":5,\"sha1\" : \"0123456789ABCDEF0123456789ABCDEF01234567\"}", &back));
  assert(!strcmp(back.sha1, m.sha1) && back.time == 5);
  // No SHA-1, a short one or one with other letters: not a note.
  assert(!ss_meta_parse("{\"time\": 5}", &back));
  assert(!ss_meta_parse("{\"sha1\": \"0123\"}", &back));
  assert(!ss_meta_parse("{\"sha1\": \"0123456789abcdef0123456789abcdef0123456z\"}", &back));
  assert(!ss_meta_parse("garbage", &back));
}

static void test_when(void) {
  char s[64];
  ss_when(0, NOW, s, sizeof s);
  assert(!strcmp(s, "an unknown time"));
  ss_when(NOW, NOW, s, sizeof s);
  assert(strstr(s, "Dec") && strstr(s, "M") && !strstr(s, "2025"));
  ss_when(NOW - 400LL * 86400, NOW, s, sizeof s);
  assert(strstr(s, "2024"));
}

/* A's first close puts its save in the folder; B, with no save, is asked and takes it. */
static void test_missing_then_new_device(void) {
  fresh();
  struct ss_check c;
  write_save(saveA, 0x11, NOW - 600);
  // Missing: the folder has no copy yet.
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_NO_COPY);
  assert(c.local && !*c.last);
  assert(ss_push(shared, recordsA, GAME, saveA, "PC", "Ropeaway test", NOW) == SS_PUSHED);
  char sav[1200], json[1200];
  ss_paths(shared, GAME, sav, json, sizeof sav);
  assert(fill_of(sav) == 0x11 && pocket_exists(json));
  // A again: the same save.
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_SAME);
  assert(ss_push(shared, recordsA, GAME, saveA, "PC", "Ropeaway test", NOW) == SS_PUSH_SAME);
  // B has no save: offered.
  assert(ss_check(shared, recordsB, GAME, saveB, &c) == SS_THEIRS_NEWER);
  assert(!c.local && !strcmp(c.remote.device, "PC") && c.remote.time == NOW - 600);
  char err[160];
  assert(ss_use_synced(&c, shared, recordsB, GAME, saveB, NOW, err, sizeof err));
  assert(fill_of(saveB) == 0x11);
  assert(ss_check(shared, recordsB, GAME, saveB, &c) == SS_SAME);
  // No save at all to send.
  char none[1200];
  snprintf(none, sizeof none, "%s/none.sav", deviceB);
  assert(ss_push(shared, recordsB, "none", none, "B", "t", NOW) == SS_PUSH_NONE);
}

/* Newer: B played after syncing; A's next start is asked, backs its own up and takes B's. LATER leaves both alone. */
static void test_newer(void) {
  fresh();
  struct ss_check c;
  char err[160];
  write_save(saveA, 0x11, NOW - 3600);
  assert(ss_push(shared, recordsA, GAME, saveA, "A", "t", NOW - 3500) == SS_PUSHED);
  assert(ss_check(shared, recordsB, GAME, saveB, &c) == SS_THEIRS_NEWER);
  assert(ss_use_synced(&c, shared, recordsB, GAME, saveB, NOW - 3400, err, sizeof err));
  write_save(saveB, 0x22, NOW - 1000); // B plays on
  assert(ss_push(shared, recordsB, GAME, saveB, "B", "t", NOW - 900) == SS_PUSHED);
  // A: asked. LATER changes nothing, and A's close doesn't send its old save over B's.
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_THEIRS_NEWER);
  assert(!strcmp(c.remote.device, "B"));
  assert(ss_push(shared, recordsA, GAME, saveA, "A", "t", NOW - 800) == SS_PUSH_HELD);
  char sav[1200];
  ss_paths(shared, GAME, sav, NULL, sizeof sav);
  assert(fill_of(sav) == 0x22 && fill_of(saveA) == 0x11);
  // Asked again: USE SYNCED SAVE. A's own is backed up first.
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_THEIRS_NEWER);
  int before = backups_of(saveA);
  assert(ss_use_synced(&c, shared, recordsA, GAME, saveA, NOW, err, sizeof err));
  assert(fill_of(saveA) == 0x22);
  assert(backups_of(saveA) == before + 1);
  struct pocket_backup list[8];
  assert(pocket_backup_list(saveA, list, 8) >= 1 && fill_of(list[0].path) == 0x11);
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_SAME);
}

/* Older: the folder's copy is behind this save; nothing is asked, and the close sends this one (the old copy kept in
 * this save's backups). */
static void test_older(void) {
  fresh();
  struct ss_check c;
  write_save(saveB, 0x33, NOW - 7200);
  assert(ss_push(shared, recordsB, GAME, saveB, "B", "t", NOW - 7000) == SS_PUSHED);
  // A never synced; its save is newer than the folder's.
  write_save(saveA, 0x44, NOW - 60);
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_MINE_NEWER);
  assert(ss_push(shared, recordsA, GAME, saveA, "A", "t", NOW) == SS_PUSHED);
  char sav[1200];
  ss_paths(shared, GAME, sav, NULL, sizeof sav);
  assert(fill_of(sav) == 0x44);
  struct pocket_backup list[8];
  assert(pocket_backup_list(saveA, list, 8) == 1 && fill_of(list[0].path) == 0x33);
  // After a sync, the record decides: A plays on (its clock behind B's, even), the folder unchanged: MINE NEWER.
  write_save(saveA, 0x45, NOW - 99999);
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_MINE_NEWER);
  assert(ss_push(shared, recordsA, GAME, saveA, "A", "t", NOW + 10) == SS_PUSHED);
  assert(fill_of(sav) == 0x45);
}

/* Conflict: both played since the last sync. KEEP THIS ONE sends this one at the close (the other kept in backups);
 * USE SYNCED SAVE takes the other (this one kept in backups). */
static void test_conflict(void) {
  fresh();
  struct ss_check c;
  char err[160], sav[1200];
  ss_paths(shared, GAME, sav, NULL, sizeof sav);
  write_save(saveA, 0x10, NOW - 9000);
  assert(ss_push(shared, recordsA, GAME, saveA, "A", "t", NOW - 9000) == SS_PUSHED);
  assert(ss_check(shared, recordsB, GAME, saveB, &c) == SS_THEIRS_NEWER);
  assert(ss_use_synced(&c, shared, recordsB, GAME, saveB, NOW - 8900, err, sizeof err));
  write_save(saveB, 0x20, NOW - 5000);
  assert(ss_push(shared, recordsB, GAME, saveB, "B", "t", NOW - 5000) == SS_PUSHED);
  write_save(saveA, 0x30, NOW - 100); // A played too, offline
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_CONFLICT);
  assert(c.localTime == NOW - 100 && c.remote.time == NOW - 5000);
  // An older folder copy in a conflict still asks (the clocks don't decide it).
  write_save(saveA, 0x31, NOW + 50000);
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_CONFLICT);
  // LATER: the close leaves the folder alone.
  assert(ss_push(shared, recordsA, GAME, saveA, "A", "t", NOW) == SS_PUSH_HELD);
  assert(fill_of(sav) == 0x20);
  // KEEP THIS ONE: the close sends A's, B's copy kept in A's backups.
  assert(ss_keep_mine(&c, recordsA, GAME));
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_MINE_NEWER);
  assert(ss_push(shared, recordsA, GAME, saveA, "A", "t", NOW + 60) == SS_PUSHED);
  assert(fill_of(sav) == 0x31);
  struct pocket_backup list[8];
  assert(pocket_backup_list(saveA, list, 8) >= 1 && fill_of(list[0].path) == 0x20);
  // B, which played again meanwhile: a conflict for it too; it takes A's.
  write_save(saveB, 0x21, NOW + 70);
  assert(ss_check(shared, recordsB, GAME, saveB, &c) == SS_CONFLICT);
  assert(ss_use_synced(&c, shared, recordsB, GAME, saveB, NOW + 80, err, sizeof err));
  assert(fill_of(saveB) == 0x31);
  assert(pocket_backup_list(saveB, list, 8) >= 1 && fill_of(list[0].path) == 0x21);
}

/* Unreadable: a note without its save, a save without its note, a note that's not one, a save that doesn't match its
 * note (half synced): never asked about, never written over. */
static void test_unreadable(void) {
  fresh();
  struct ss_check c;
  char sav[1200], json[1200];
  ss_paths(shared, GAME, sav, json, sizeof sav);
  write_save(saveA, 0x50, NOW - 100);
  write_text(json, "{\"sha1\": \"0123456789abcdef0123456789abcdef01234567\", \"time\": 1}");
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_UNREADABLE); // a note, no save
  write_save(sav, 0x60, NOW - 50);
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_UNREADABLE); // a save that isn't the note's
  assert(ss_push(shared, recordsA, GAME, saveA, "A", "t", NOW) == SS_PUSH_HELD);
  assert(fill_of(sav) == 0x60);
  write_text(json, "not a note");
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_UNREADABLE);
  pocket_remove(json);
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_UNREADABLE); // a save, no note
  assert(ss_push(shared, recordsA, GAME, saveA, "A", "t", NOW) == SS_PUSH_HELD);
  assert(fill_of(sav) == 0x60 && fill_of(saveA) == 0x50);
  // An empty save in the folder is no copy to take.
  write_text(sav, "");
  write_text(json, "{\"sha1\": \"da39a3ee5e6b4b0d3255bfef95601890afd80709\"}");
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_UNREADABLE);
  // The folder itself gone (a drive unplugged).
  char gone[1200];
  snprintf(gone, sizeof gone, "%s/not-there", shared);
  assert(ss_check(gone, recordsA, GAME, saveA, &c) == SS_NO_FOLDER);
  assert(ss_push(gone, recordsA, GAME, saveA, "A", "t", NOW) == SS_PUSH_FAILED);
  assert(ss_check("", recordsA, GAME, saveA, &c) == SS_NO_FOLDER);
}

/* USE SYNCED SAVE refuses when either side changed after the question: nothing written. */
static void test_changed_underneath(void) {
  fresh();
  struct ss_check c;
  char err[160];
  write_save(saveB, 0x70, NOW - 50);
  assert(ss_push(shared, recordsB, GAME, saveB, "B", "t", NOW) == SS_PUSHED);
  write_save(saveA, 0x71, NOW - 5000);
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_THEIRS_NEWER);
  // The save here changed after the question (another program wrote it).
  write_save(saveA, 0x72, NOW - 4000);
  assert(!ss_use_synced(&c, shared, recordsA, GAME, saveA, NOW, err, sizeof err) && *err);
  assert(fill_of(saveA) == 0x72);
  // The folder's copy changed after the question (B sent another).
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_THEIRS_NEWER);
  write_save(saveB, 0x73, NOW + 10);
  assert(ss_push(shared, recordsB, GAME, saveB, "B", "t", NOW + 10) == SS_PUSHED);
  assert(!ss_use_synced(&c, shared, recordsA, GAME, saveA, NOW + 20, err, sizeof err));
  assert(fill_of(saveA) == 0x72);
  // A copy that changed while the game ran is held at the close, not written over.
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_THEIRS_NEWER);
  assert(ss_use_synced(&c, shared, recordsA, GAME, saveA, NOW + 30, err, sizeof err));
  write_save(saveB, 0x74, NOW + 40);
  assert(ss_push(shared, recordsB, GAME, saveB, "B", "t", NOW + 40) == SS_PUSHED); // B, while A plays
  write_save(saveA, 0x75, NOW + 50);                                             // A saves in game
  assert(ss_push(shared, recordsA, GAME, saveA, "A", "t", NOW + 60) == SS_PUSH_HELD);
  char sav[1200];
  ss_paths(shared, GAME, sav, NULL, sizeof sav);
  assert(fill_of(sav) == 0x74);
  assert(ss_check(shared, recordsA, GAME, saveA, &c) == SS_CONFLICT);
}

static void test_folder_setting(void) {
  fresh();
  char ini[1200], folder[1200];
  snprintf(ini, sizeof ini, "%s/save-sync.ini", deviceA);
  ss_folder_load(ini, folder, sizeof folder);
  assert(!*folder); // off until one is picked
  assert(ss_folder_store(ini, "D:/Sync/Saves"));
  ss_folder_load(ini, folder, sizeof folder);
  assert(!strcmp(folder, "D:/Sync/Saves"));
  assert(ss_folder_store(ini, ""));
  ss_folder_load(ini, folder, sizeof folder);
  assert(!*folder);
}

/* A blank chip (all 0xFF, as an emulator makes for a game with no save, plus mGBA's 16-byte clock footer) is no save:
 * the folder's copy is still offered, LATER is still held at the close, and it's never sent. */
static void test_blank(void) {
  fresh();
  struct ss_check c;
  char err[160], sav[1200];
  ss_paths(shared, GAME, sav, NULL, sizeof sav);
  write_save(saveA, 0x11, NOW - 600);
  assert(ss_push(shared, recordsA, GAME, saveA, "A", "t", NOW) == SS_PUSHED);
  static unsigned char chip[SAVE_SIZE + 16];
  memset(chip, 0xFF, SAVE_SIZE);
  memset(chip + SAVE_SIZE, 0x07, 16);
  FILE *f = fopen(saveB, "wb");
  assert(f && fwrite(chip, 1, sizeof chip, f) == sizeof chip);
  fclose(f);
  assert(ss_check(shared, recordsB, GAME, saveB, &c) == SS_THEIRS_NEWER && !c.local);
  assert(ss_push(shared, recordsB, GAME, saveB, "B", "t", NOW + 60) == SS_PUSH_NONE);
  assert(fill_of(sav) == 0x11);
  assert(ss_check(shared, recordsB, GAME, saveB, &c) == SS_THEIRS_NEWER);
  assert(ss_use_synced(&c, shared, recordsB, GAME, saveB, NOW + 70, err, sizeof err));
  assert(fill_of(saveB) == 0x11);
}

int main(void) {
  test_blank();
  test_folder_setting();
  test_decide();
  test_meta();
  test_when();
  test_missing_then_new_device();
  test_newer();
  test_older();
  test_conflict();
  test_unreadable();
  test_changed_underneath();
  for (int i = 0; i < rootCount; i++) {
    pocket_list_dir(roots[i], remove_each, roots[i]);
    pocket_rmdir(roots[i]);
  }
  puts("save sync: ok");
  return 0;
}
