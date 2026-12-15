// SPDX-License-Identifier: GPL-3.0-or-later
// AUTOSAVE (autosave.c): which moments keep one and when (back on the field, the gaps), the game's own save clearing
// what waits, the summary file's round trip, when the start asks, and the setting in settings.ini.
#include "autosave.h"
#include "pd_settings.h"
#include "pd_ui.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct autosave_seen field_at(uint32_t now) {
  struct autosave_seen s = {.now = now, .valid = true, .field = true, .partyAlive = true, .badges = 2, .caught = 10,
                            .mapsec = 5, .place = "ROUTE 4", .newest = "GLIMMOTH"};
  return s;
}

// Runs the watch from FROM to TO in steps of a quarter second with S, returns the first kind kept (and when).
static enum autosave_kind run(struct autosave_watch *w, struct autosave_seen s, uint32_t from, uint32_t to,
                              uint32_t *at, char *arg) {
  for (uint32_t t = from; t <= to; t += 250) {
    s.now = t;
    enum autosave_kind k = autosave_check(w, &s, arg, 48);
    if (k != AUTOSAVE_NONE) {
      if (at)
        *at = t;
      autosave_kept(w, t);
      return k;
    }
  }
  return AUTOSAVE_NONE;
}

static void test_moments(void) {
  struct autosave_watch w;
  memset(&w, 0, sizeof w);
  char arg[48];
  uint32_t at = 0;
  // Nothing happens: nothing kept for minutes (until the ten minutes of play).
  struct autosave_seen s = field_at(1000);
  assert(run(&w, s, 1000, 300000, NULL, arg) == AUTOSAVE_NONE);
  // A badge (won in a gym leader's script: locked, then free on the field) keeps one once settled.
  s.badges = 3;
  s.field = false;
  assert(run(&w, s, 300250, 310000, NULL, arg) == AUTOSAVE_NONE);
  s.field = true;
  assert(run(&w, s, 310250, 320000, &at, arg) == AUTOSAVE_BADGE);
  assert(at >= 310250 + AUTOSAVE_SETTLE_MS);
  uint32_t badgeAt = at;
  // A trainer's battle won: kept after it, back on the field, past the gap since the last.
  struct autosave_seen b = s;
  b.battle = true, b.trainer = true, b.field = false;
  assert(run(&w, b, 320250, 330000, NULL, arg) == AUTOSAVE_NONE);
  assert(run(&w, s, 330250, 360000, &at, arg) == AUTOSAVE_TRAINER);
  assert(at >= badgeAt + AUTOSAVE_GAP_MS);
  // A wild battle (no trainer) or a lost one keeps none.
  b.trainer = false;
  run(&w, b, 400000, 401000, NULL, arg);
  assert(run(&w, s, 401250, 440000, NULL, arg) == AUTOSAVE_NONE);
  b.trainer = true;
  run(&w, b, 440250, 441000, NULL, arg);
  struct autosave_seen lost = s;
  lost.partyAlive = false;
  assert(run(&w, lost, 441250, 480000, NULL, arg) == AUTOSAVE_NONE);
  // A new Pokemon: its name in arg.
  s.caught = 11;
  assert(run(&w, s, 480250, 520000, &at, arg) == AUTOSAVE_CAUGHT && !strcmp(arg, "GLIMMOTH"));
  uint32_t caughtAt = at;
  // A new area: two minutes apart at most.
  s.mapsec = 6, s.place = "MOSSDEW TOWN";
  assert(run(&w, s, caughtAt + 250, caughtAt + 200000, &at, arg) == AUTOSAVE_AREA && !strcmp(arg, "MOSSDEW TOWN"));
  assert(at >= caughtAt + AUTOSAVE_AREA_GAP_MS);
  // A badge and an area together: the badge names it.
  s.mapsec = 7, s.place = "ROUTE 9", s.badges = 4;
  assert(run(&w, s, at + 250, at + 100000, &at, arg) == AUTOSAVE_BADGE);
  // The game saving by itself clears what waits.
  s.caught = 12;
  s.field = false; // caught in the battle's end, not yet free
  assert(run(&w, s, at + 250, at + 2000, NULL, arg) == AUTOSAVE_NONE);
  s.field = true;
  s.saves = 1; // ... then saved in the game's menu
  uint32_t savedAt = at + 2250;
  assert(run(&w, s, savedAt, savedAt + 100000, NULL, arg) == AUTOSAVE_NONE);
  // Ten minutes of play without a save or an autosave keeps one anyway.
  assert(run(&w, s, savedAt + 100250, savedAt + AUTOSAVE_PLAY_MS + 2000, &at, arg) == AUTOSAVE_PLAYED);
  // The Hall of Fame.
  s.champion = true;
  assert(run(&w, s, at + 250, at + 60000, NULL, arg) == AUTOSAVE_CHAMPION);
  // Not valid (the title screen): nothing primed, nothing kept.
  struct autosave_watch w2;
  memset(&w2, 0, sizeof w2);
  struct autosave_seen none = {.now = 1000};
  assert(run(&w2, none, 1000, 900000, NULL, arg) == AUTOSAVE_NONE && !w2.primed);
}

static void test_info_and_ask(void) {
  const char *path = "test_autosave.ini";
  struct autosave_info a, b;
  autosave_info_init(&a);
  a.sum.when = 2000000000;
  a.sum.hours = 12, a.sum.minutes = 4, a.sum.badges = 3, a.sum.party = 2, a.sum.topLevel = 31, a.sum.dex = 40;
  a.sum.champion = 0;
  snprintf(a.sum.place, sizeof a.sum.place, "%s", "MOSSDEW TOWN");
  snprintf(a.sum.trainer, sizeof a.sum.trainer, "%s", "AYA");
  a.partyCount = 2;
  snprintf(a.party[0], sizeof a.party[0], "%s", "GLIMMOTH\tLV 31");
  snprintf(a.party[1], sizeof a.party[1], "%s", "EGG\t");
  a.kind = AUTOSAVE_AREA;
  snprintf(a.arg, sizeof a.arg, "%s", "MOSS\nDEW");
  a.saveTime = 1999990000;
  assert(autosave_info_write(path, &a));
  assert(autosave_info_read(path, &b));
  assert(b.sum.when == a.sum.when && b.saveTime == a.saveTime && b.sum.hours == 12 && b.sum.minutes == 4);
  assert(b.sum.badges == 3 && b.sum.topLevel == 31 && b.sum.dex == 40 && b.sum.champion == 0);
  assert(!strcmp(b.sum.place, "MOSSDEW TOWN") && !strcmp(b.sum.trainer, "AYA") && b.kind == AUTOSAVE_AREA);
  assert(!strcmp(b.arg, "MOSS DEW")); // one line
  assert(b.partyCount == 2 && !strcmp(b.party[0], "GLIMMOTH\tLV 31") && !strcmp(b.party[1], "EGG\t"));
  assert(!b.declined);
  remove(path);
  struct autosave_info gone;
  assert(!autosave_info_read(path, &gone));

  struct autosave_info save;
  autosave_info_init(&save);
  save.sum.hours = 11, save.sum.minutes = 30;
  // Asked: newer than the save, a state there.
  assert(autosave_ask(&a, true, a.sum.when - 600, 0, &save));
  assert(!autosave_ask(&a, false, a.sum.when - 600, 0, &save));   // no state
  assert(!autosave_ask(&a, true, a.sum.when - 5, 0, &save));      // saved in the game since (within the slack)
  assert(!autosave_ask(&a, true, a.sum.when + 100, 0, &save));    // saved after it
  assert(!autosave_ask(&a, true, a.sum.when - 600, a.sum.when + 30, &save)); // left properly since: CONTINUE asks
  assert(autosave_ask(&a, true, a.sum.when - 600, a.sum.when - 300, &save)); // an older resume state
  assert(autosave_ask(&a, true, 0, 0, NULL));                     // no save at all yet
  save.sum.hours = 13;
  assert(!autosave_ask(&a, true, a.sum.when - 600, 0, &save));    // behind the save in play time
  save.sum.hours = -1;
  assert(autosave_ask(&a, true, a.sum.when - 600, 0, &save));     // the save's time not known
  a.declined = true;
  assert(!autosave_ask(&a, true, a.sum.when - 600, 0, &save));    // PLAY FROM SAVE picked over it

  // The card's facts and which is further on.
  char badges[16], time[24], party[32], place[48];
  autosave_side_text(&b, badges, sizeof badges, time, sizeof time, party, sizeof party, place, sizeof place);
  assert(!strcmp(badges, "3") && !strcmp(time, "12 H 04 M") && !strcmp(party, "2, TOP LV 31") &&
         !strcmp(place, "MOSSDEW TOWN"));
  struct autosave_info unknown;
  autosave_info_init(&unknown);
  autosave_side_text(&unknown, badges, sizeof badges, time, sizeof time, party, sizeof party, place, sizeof place);
  assert(!strcmp(badges, "?") && !strcmp(time, "?") && !strcmp(party, "?") && !strcmp(place, "?"));
  save.sum.badges = 2, save.sum.hours = 11;
  assert(autosave_further(&b, &save) == 1);
  save.sum.badges = 3;
  assert(autosave_further(&b, &save) == 1); // same badges, more play time
  save.sum.hours = 14;
  assert(autosave_further(&b, &save) == -1);
  assert(autosave_further(&unknown, &unknown) == 0);
  for (int k = AUTOSAVE_PLAYED; k < AUTOSAVE_KINDS; k++)
    assert((int)autosave_kind_of(autosave_kind_key((enum autosave_kind)k)) == k);
  assert(autosave_kind_of("NOPE") == AUTOSAVE_NONE);
  char sp[64], ip[64], vp[64];
  autosave_paths("DATA", "Game.gba", sp, sizeof sp, ip, sizeof ip, vp, sizeof vp);
  assert(!strcmp(sp, "DATA/states/Game.gba.autosave.ss") && !strcmp(ip, "DATA/states/Game.gba.autosave.ini") &&
         !strcmp(vp, "DATA/states/Game.gba.saved.ini"));
}

static void test_gate_and_setting(void) {
  assert(autosave_on(true, false, false));
  assert(!autosave_on(false, false, false));
  assert(!autosave_on(true, true, false));
  assert(!autosave_on(true, false, true));
  const char *ini = "test_autosave_settings.ini";
  struct pd_settings s;
  pd_settings_defaults(&s);
  assert(s.autosave);
  s.autosave = false;
  assert(pd_settings_save(&s, ini));
  struct pd_settings t;
  assert(pd_settings_load(&t, ini));
  assert(!t.autosave);
  remove(ini);
}

int main(void) {
  test_moments();
  test_info_and_ask();
  test_gate_and_setting();
  puts("autosave: ok");
  return 0;
}
