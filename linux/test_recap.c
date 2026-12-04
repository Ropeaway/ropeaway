/* WHERE WAS I (recap.h): when the card is due, what it says from a snapshot, and that it draws in any canvas. */
#include "pd_canvas.h"
#include "pd_snapshot.h"
#include "quick_menu.h"
#include "recap.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint32_t px[480 * 272];

int main(void) {
  // Due after an hour away; never on a game never played.
  assert(!recap_due(0, 100000));
  assert(!recap_due(100000, 100000 + RECAP_BREAK_SECONDS - 1));
  assert(recap_due(100000, 100000 + RECAP_BREAK_SECONDS));

  static struct pd_snapshot s;
  struct recap r;
  // Nothing to tell without a party.
  assert(!recap_build(&r, NULL, &s, "Game", 1, 7200));
  s.valid = true;
  assert(!recap_build(&r, NULL, &s, "Game", 1, 7200));

  s.partyCount = 3;
  snprintf(s.party[0].nickname, sizeof s.party[0].nickname, "EMBERPUP");
  s.party[0].level = 31, s.party[0].hp = 40, s.party[0].maxHp = 90;
  snprintf(s.party[1].nickname, sizeof s.party[1].nickname, "PEBBLON");
  s.party[1].level = 34, s.party[1].hp = 0, s.party[1].maxHp = 70;
  s.party[2].species = PD_SPECIES_EGG;
  s.mapsec = -1;
  time_t now = 1000000;
  assert(recap_build(&r, NULL, &s, "Mossleaf Quest", now - 3 * 86400, now));
  assert(!strcmp(r.game, "Mossleaf Quest"));
  assert(!strcmp(r.ago, "3 DAYS AGO"));
  assert(r.partyCount == 3);
  assert(!strcmp(r.party[0], "EMBERPUP\tLV 31"));
  assert(!strcmp(r.party[1], "PEBBLON\tFAINTED"));
  assert(!strcmp(r.party[2], "EGG\t"));
  assert(r.topLevel == 34);
  // No game: no card, place, boss or guide.
  assert(r.hours == -1 && r.badges == -1 && !r.place[0] && !r.boss[0] && !r.todo[0]);

  // Draws centred, inside the canvas, in a wide (two columns) and a narrow one; the corners stay clear.
  int sizes[][2] = {{426, 240}, {480, 272}, {256, 192}};
  snprintf(r.boss, sizeof r.boss, "5TH LEADER");
  r.bossLevel = 36;
  snprintf(r.todo, sizeof r.todo, "Talk to the keeper by the lighthouse, then cross the bridge east.");
  for (int k = 0; k < 3; k++) {
    struct pd_canvas c;
    pd_canvas_init(&c, sizes[k][0], sizes[k][1], px);
    recap_draw(&c, &r, 8);
    assert(c.px[0] == QUICK_CLEAR && c.px[c.w * c.h - 1] == QUICK_CLEAR);
    assert(c.px[(c.h / 2) * c.w + c.w / 2] != QUICK_CLEAR);
  }
  puts("recap ok");
  return 0;
}
