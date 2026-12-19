/* PLAY STATUS (play_status.h): the rules, the file, merging and the conflict copies. The Android app's
 * PlayStatusTest checks the same cases. */
#include "play_status.h"
#include "pocket_os.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void write_file(const char *path, const char *text) {
  FILE *f = fopen(path, "wb");
  assert(f);
  fputs(text, f);
  fclose(f);
}

int main(void) {
  struct play_record r;
  play_record_init(&r, "Pokemon - Emerald.gba");
  assert(r.status == PLAY_NEW && r.caught == -1);

  // An hour of play with 2 caught: still NEW. A third catch: PLAYING, by itself.
  assert(play_status_auto(&r, 59, 1, false, 100) == -1);
  assert(play_status_auto(&r, 5, 2, false, 200) == -1 && r.minutes == 64);
  assert(play_status_auto(&r, 0, 3, false, 300) == PLAY_PLAYING);
  assert(r.status == PLAY_PLAYING && !r.byHand && r.minutes == 0 && r.caught == 3 && r.set == 300);
  // Where the POKEDEX can't be read, the hour alone.
  play_record_init(&r, "Reborn");
  assert(play_status_auto(&r, 60, -1, false, 10) == PLAY_PLAYING);
  // ON HOLD by hand comes back to PLAYING after an hour; UP NEXT too.
  play_status_set(&r, PLAY_ON_HOLD, 20, true);
  assert(r.byHand && r.minutes == 0);
  assert(play_status_auto(&r, 30, -1, false, 30) == -1);
  assert(play_status_auto(&r, 30, -1, false, 40) == PLAY_PLAYING);
  // The Hall of Fame: DONE from anything but DROPPED; DONE and DROPPED never move.
  assert(play_status_auto(&r, 0, -1, true, 50) == PLAY_DONE);
  assert(play_status_auto(&r, 600, 400, true, 60) == -1 && r.status == PLAY_DONE);
  play_status_set(&r, PLAY_DROPPED, 70, true);
  assert(play_status_auto(&r, 600, 400, true, 80) == -1 && r.status == PLAY_DROPPED);
  play_status_set(&r, PLAY_UP_NEXT, 90, true);
  assert(play_status_auto(&r, 0, -1, true, 95) == PLAY_DONE);

  // The clock: each press to the next counts, two minutes at most; the run's end counts as a press.
  struct play_clock c = {0};
  play_clock_end(&c, 5000);
  assert(c.ms == 0 && !c.started); // no button yet
  play_clock_input(&c, 1000);
  for (uint32_t t = 2000; t <= 61000; t += 1000)
    play_clock_input(&c, t);
  assert(c.ms == 60000);
  play_clock_input(&c, 600000); // idle on a menu for nine minutes: two count
  assert(c.ms == 60000 + PLAY_IDLE_MS);
  play_clock_end(&c, 630000);
  assert(c.ms == 60000 + PLAY_IDLE_MS + 30000);
  assert(play_clock_minutes(&c) == 3 && c.ms == 30000);

  // The file: lines by game; the newest stamp wins; bad lines skipped.
  struct play_book b = {0};
  play_book_parse(&b, "# head\nA.gba\tplaying\t5\thand\t3\t7\t50\r\nB.gba\tnope\t1\thand\t0\t0\t1\n"
                      "A.gba\tdone\t4\tauto\t0\t0\t40\nC\tdropped\t9\tauto\t2\t-1\t60\nshort\tnew\n");
  assert(b.n == 2);
  struct play_record *a = play_book_find(&b, "A.gba");
  assert(a && a->status == PLAY_PLAYING && a->byHand && a->minutes == 3 && a->caught == 7 && a->stamp == 50);
  play_book_parse(&b, "A.gba\ton-hold\t70\thand\t0\t7\t70\n");
  a = play_book_find(&b, "A.gba");
  assert(a->status == PLAY_ON_HOLD);
  char *text = play_book_text(&b);
  struct play_book back = {0};
  play_book_parse(&back, text);
  assert(back.n == 2 && play_book_find(&back, "C")->status == PLAY_DROPPED &&
         play_book_find(&back, "C")->caught == -1 && !play_book_find(&back, "C")->byHand);
  free(text);
  play_book_free(&back);
  play_book_free(&b);

  // Keys and the folder's file.
  assert(!strcmp(play_status_key("D:\\roms\\gba\\Emerald.gba"), "Emerald.gba"));
  assert(!strcmp(play_status_key("/roms/rpg/Reborn/"), "Reborn/"));
  char file[512];
  assert(play_status_folder_file("/x/rpg/Reborn", file, sizeof file) && !strcmp(file, "/x/rpg/" PLAY_STATUS_FILE));
  assert(!play_status_folder_file("Emerald.gba", file, sizeof file));

  // Files: a folder and DATA; the newest of the two; Syncthing's conflict copy merged in, then gone.
  char tmpl[512];
  snprintf(tmpl, sizeof tmpl, "%s/play-status-XXXXXX", pocket_temp_root());
  char *dir = pocket_mkdtemp(tmpl);
  assert(dir);
  char data[600], games[600], game[700], game2[700], conflict[800], path[800];
  snprintf(data, sizeof data, "%s/DATA", dir);
  snprintf(games, sizeof games, "%s/gba", dir);
  assert(pocket_mkdir(data) && pocket_mkdir(games));
  snprintf(game, sizeof game, "%s/Emerald.gba", games);
  snprintf(game2, sizeof game2, "%s/Unbound.gba", games);
  play_status_read(data, game, &r);
  assert(r.status == PLAY_NEW && !strcmp(r.game, "Emerald.gba"));
  play_status_set(&r, PLAY_PLAYING, 1000, true);
  assert(play_status_write(data, game, &r));
  struct play_record got;
  play_status_read(data, game, &got);
  assert(got.status == PLAY_PLAYING && got.byHand && got.set == 1000);
  // The other device's newer line, in a conflict copy: it wins, and the copy is merged away on the next write.
  snprintf(conflict, sizeof conflict, "%s/ropeaway-status.sync-conflict-20261219-101010-ABCDEFG.txt", games);
  write_file(conflict, "Emerald.gba\tdone\t2000\thand\t0\t8\t2000\nUnbound.gba\tup-next\t1500\thand\t0\t-1\t1500\n");
  play_status_read(data, game, &got);
  assert(got.status == PLAY_DONE);
  struct play_cache cache = {0};
  play_cache_get(&cache, data, game2, &got);
  assert(got.status == PLAY_UP_NEXT && !strcmp(got.game, "Unbound.gba"));
  play_cache_get(&cache, data, game, &got);
  assert(got.status == PLAY_DONE && cache.n == 1);
  play_cache_free(&cache);
  play_status_read(data, game2, &got);
  play_status_set(&got, PLAY_PLAYING, 3000, true);
  assert(play_status_write(data, game2, &got));
  assert(!pocket_exists(conflict));
  play_status_read(data, game, &got);
  assert(got.status == PLAY_DONE); // the copy's line kept in the file
  // A folder that can't be written: DATA's copy alone still keeps it (here: the folder's file is a folder).
  snprintf(path, sizeof path, "%s/%s", games, PLAY_STATUS_FILE);
  assert(pocket_remove(path) && pocket_mkdir(path));
  play_status_set(&got, PLAY_ON_HOLD, 4000, true);
  assert(play_status_write(data, game, &got));
  play_status_read(data, game, &got);
  assert(got.status == PLAY_ON_HOLD);
  puts("play status: ok");
  return 0;
}
