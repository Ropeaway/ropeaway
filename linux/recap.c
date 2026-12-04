/* WHERE WAS I (recap.h). GPL-3.0, see ../NOTICE. */
#include "recap.h"

#include "library_view.h"
#include "pd_canvas.h"
#include "pd_card.h"
#include "pd_snapshot.h"
#include "pd_tables.h"
#include "pd_ui.h"
#include "quick_menu.h"
#include <stdio.h>
#include <string.h>

#define GLASS_FILL 0xB8121620u // the QUICK MENU's glass (quick_menu.c)
#define GLASS_EDGE 0x66FFFFFFu
#define FOCUS 0x00FF7331u
#define INK 0x00F8F8F8u
#define INK_SHADOW 0x00303840u
#define MUTED 0x00A8B0C0u
#define BAD 0x00FF8080u

bool recap_due(time_t last, time_t now) { return last > 0 && now - last >= RECAP_BREAK_SECONDS; }

static void copy(char *out, size_t size, const char *s) { snprintf(out, size, "%s", s ? s : ""); }

bool recap_build(struct recap *r, const struct pd_game *g, const struct pd_snapshot *s, const char *gameName,
                 time_t last, time_t now) {
  memset(r, 0, sizeof *r);
  r->hours = -1;
  r->badges = -1;
  if (!s || !s->valid || s->partyCount <= 0)
    return false;
  copy(r->game, sizeof r->game, gameName);
  library_ago(last, now, r->ago, sizeof r->ago);
  r->partyCount = s->partyCount < 6 ? s->partyCount : 6;
  for (int i = 0; i < r->partyCount; i++) {
    const struct pd_mon *m = &s->party[i];
    if (m->species == PD_SPECIES_EGG || m->egg) {
      copy(r->party[i], sizeof r->party[i], "EGG\t");
      continue;
    }
    char name[32], buf[40];
    if (m->nickname[0])
      copy(name, sizeof name, m->nickname);
    else
      copy(name, sizeof name, g ? pd_species_name(g, m->species, buf, sizeof buf) : "?");
    if (m->maxHp > 0 && m->hp == 0)
      snprintf(r->party[i], sizeof r->party[i], "%s\tFAINTED", name);
    else
      snprintf(r->party[i], sizeof r->party[i], "%s\tLV %d", name, m->level);
    if (m->level > r->topLevel)
      r->topLevel = m->level;
  }
  if (!g)
    return true;
  if (s->mapsec >= 0)
    copy(r->place, sizeof r->place, pd_mapsec_name(g, s->mapsec));
  struct pd_card_info card;
  if (pd_card_info(g, s, &card)) {
    r->hours = card.hours;
    r->minutes = card.minutes;
    r->badges = 0;
    r->badgeSlots = 8;
    for (int b = 0; b < 31; b++)
      if (card.badges >> b & 1) {
        r->badges++;
        if (b + 1 > r->badgeSlots)
          r->badgeSlots = b + 1;
      }
  }
  r->bossLevel = pd_ui_next_boss(g, s, r->boss, sizeof r->boss);
  if (!r->bossLevel)
    r->boss[0] = 0;
  if (!pd_ui_area_tip(g, s, r->todo, sizeof r->todo))
    r->todo[0] = 0;
  return true;
}

/* LABEL in the muted ink, VALUE after it at VX, cut to the card. */
static void row(struct pd_canvas *c, int x, int vx, int y, int right, const char *label, const char *value,
                uint32_t ink) {
  pd_text(c, x, y, label, MUTED, INK_SHADOW);
  pd_text_fit(c, vx, y, right - vx, value, ink, INK_SHADOW);
}

void recap_draw(struct pd_canvas *c, const struct recap *r, int secondsLeft) {
  for (int i = 0; i < c->w * c->h; i++)
    c->px[i] = QUICK_CLEAR;
  enum { LINE = 14, PAD = 8 };
  int w = c->w - 16 < 400 ? c->w - 16 : 400;
  bool twoCols = w >= 300;
  int infoRows = 3 + (r->boss[0] ? 2 : 0);
  int partyCols = twoCols ? 1 : 2, partyRows = 1 + (r->partyCount + partyCols - 1) / partyCols;
  int bodyRows = twoCols ? (infoRows > partyRows ? infoRows : partyRows) : infoRows + partyRows;
  int todoLines = r->todo[0] ? pd_text_wrap(NULL, 0, 0, w - 2 * PAD, LINE, 2, r->todo, 0, 0) : 0;
  int h = PAD + 2 * LINE + 4 + bodyRows * LINE + (todoLines ? 4 + (todoLines + 1) * LINE : 0) + 6 + LINE + PAD;
  if (h > c->h - 4)
    h = c->h - 4;
  int x = (c->w - w) / 2, y = (c->h - h) / 2, right = x + w - PAD;
  pd_round_rect(c, x, y, w, h, 4, GLASS_EDGE);
  pd_round_rect(c, x + 1, y + 1, w - 2, h - 2, 3, GLASS_FILL);

  int ty = y + PAD - 2;
  pd_text(c, x + PAD, ty, "WHERE WAS I?", FOCUS, INK_SHADOW);
  char sub[128];
  snprintf(sub, sizeof sub, "LAST PLAYED %s | %s", r->ago, r->game);
  pd_text_fit(c, x + PAD, ty + LINE, w - 2 * PAD, sub, MUTED, INK_SHADOW);
  int top = ty + 2 * LINE + 4;

  // Left (or first): where, how long, badges, the next boss.
  int lx = x + PAD, colW = twoCols ? (w - 3 * PAD) * 11 / 20 : w - 2 * PAD, lr = lx + colW;
  int vx = 0, ly = top;
  static const char *const LABELS[] = {"YOU ARE IN", "PLAY TIME", "BADGES", "NEXT BOSS", "TOP LEVEL"};
  for (int i = 0; i < 5; i++)
    if (pd_text_width(LABELS[i]) > vx)
      vx = pd_text_width(LABELS[i]);
  vx += lx + 8;
  char buf[64];
  row(c, lx, vx, ly, lr, "YOU ARE IN", r->place[0] ? r->place : "?", INK);
  ly += LINE;
  if (r->hours >= 0)
    snprintf(buf, sizeof buf, "%d H %02d M", r->hours, r->minutes);
  else
    copy(buf, sizeof buf, "?");
  row(c, lx, vx, ly, lr, "PLAY TIME", buf, INK);
  ly += LINE;
  if (r->badges >= 0)
    snprintf(buf, sizeof buf, "%d OF %d", r->badges, r->badgeSlots);
  else
    copy(buf, sizeof buf, "?");
  row(c, lx, vx, ly, lr, "BADGES", buf, INK);
  ly += LINE;
  if (r->boss[0]) {
    row(c, lx, vx, ly, lr, "NEXT BOSS", r->boss, FOCUS);
    ly += LINE;
    snprintf(buf, sizeof buf, "LV %d, YOURS %d", r->bossLevel, r->topLevel);
    row(c, lx, vx, ly, lr, "TOP LEVEL", buf, r->topLevel >= r->bossLevel ? INK : BAD);
    ly += LINE;
  }

  // Right (or below): the party.
  int px = twoCols ? lr + PAD : lx, py = twoCols ? top : ly, pr = twoCols ? right : lr;
  pd_text(c, px, py, "YOUR PARTY", MUTED, INK_SHADOW);
  py += LINE;
  int cellW = (pr - px - (partyCols - 1) * PAD) / partyCols, bottom = y + h - PAD - LINE - 2;
  for (int i = 0; i < r->partyCount; i++) {
    int cx = px + i % partyCols * (cellW + PAD), cy = py + i / partyCols * LINE, cr = cx + cellW;
    if (cy + LINE > bottom)
      break;
    char name[40];
    copy(name, sizeof name, r->party[i]);
    char *tab = strchr(name, '\t');
    const char *value = "";
    if (tab) {
      *tab = 0;
      value = tab + 1;
    }
    int vw = pd_text_width(value);
    pd_text_fit(c, cx, cy, cr - cx - vw - 6, name, INK, INK_SHADOW);
    pd_text_right(c, cr, cy, value, strcmp(value, "FAINTED") ? INK : BAD, INK_SHADOW);
  }
  py += (r->partyCount + partyCols - 1) / partyCols * LINE;
  int by = (ly > py ? ly : py) + 4;
  if (r->todo[0] && by + 2 * LINE <= bottom) {
    pd_text(c, lx, by, "LEFT TO DO HERE", MUTED, INK_SHADOW);
    pd_text_wrap(c, lx, by + LINE, w - 2 * PAD, LINE, 2, r->todo, INK, INK_SHADOW);
    by += (todoLines + 1) * LINE + 4;
  }
  snprintf(buf, sizeof buf, "ANY BUTTON: PLAY | CLOSES IN %d S", secondsLeft > 0 ? secondsLeft : 0);
  int hw = pd_text_width(buf) < w - 2 * PAD ? pd_text_width(buf) : w - 2 * PAD;
  pd_text_fit(c, x + (w - hw) / 2, y + h - PAD - LINE + 2, w - 2 * PAD, buf, MUTED, INK_SHADOW);
}
