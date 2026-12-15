/* AUTOSAVE's question at the start: the save and the autosave side by side (autosave_card.h). GPL-3.0, see ../NOTICE. */
#include "autosave_card.h"

#include "library_view.h"
#include "pd_canvas.h"
#include "pd_tr.h"
#include "pd_ui.h"
#include "quick_menu.h"
#include <stdio.h>
#include <string.h>

#define GLASS_FILL 0xB8121620u // the QUICK MENU's glass (quick_menu.c), as WHERE WAS I's card
#define GLASS_EDGE 0x66FFFFFFu
#define FOCUS 0x00FF7331u
#define INK 0x00F8F8F8u
#define INK_SHADOW 0x00303840u
#define MUTED 0x00A8B0C0u
#define GOOD 0x0080E0A0u
#define BUTTON 0x00303A48u

void autosave_event_text(const struct autosave_info *a, char *out, size_t n) {
  switch ((enum autosave_kind)a->kind) {
  case AUTOSAVE_BADGE: snprintf(out, n, "%s", pd_tr("AFTER A NEW BADGE")); break;
  case AUTOSAVE_CHAMPION: snprintf(out, n, "%s", pd_tr("AFTER THE HALL OF FAME")); break;
  case AUTOSAVE_TRAINER: snprintf(out, n, "%s", pd_tr("AFTER A TRAINER BATTLE")); break;
  case AUTOSAVE_CAUGHT:
    if (a->arg[0])
      pd_trf(out, n, "AFTER NEW POKEMON {0}", a->arg, NULL, NULL, NULL);
    else
      snprintf(out, n, "%s", pd_tr("AFTER A NEW POKEMON"));
    break;
  case AUTOSAVE_AREA:
    if (a->arg[0])
      pd_trf(out, n, "AFTER REACHING {0}", a->arg, NULL, NULL, NULL);
    else
      snprintf(out, n, "%s", pd_tr("AFTER A NEW AREA"));
    break;
  case AUTOSAVE_PLAYED: snprintf(out, n, "%s", pd_tr("AFTER 10 MINUTES OF PLAY")); break;
  default: out[0] = 0; break;
  }
}

static void thumb(struct pd_canvas *c, const uint32_t *px, int x, int y, int w, int h) {
  for (int yy = 0; yy < h; yy++)
    for (int xx = 0; xx < w; xx++)
      pd_fill(c, x + xx, y + yy, 1, 1, px[(yy * PD_STATE_THUMB_H / h) * PD_STATE_THUMB_W + xx * PD_STATE_THUMB_W / w]);
}

void autosave_card_draw(struct pd_canvas *c, const struct autosave_card *k) {
  for (int i = 0; i < c->w * c->h; i++)
    c->px[i] = QUICK_CLEAR;
  enum { LINE = 14, PAD = 8 };
  int w = c->w - 16 < 440 ? c->w - 16 : 440;
  bool pic = k->thumb && w >= 380; // the autosave's picture beside the title, where there's room
  int picH = pic ? 54 : 0, picW = picH * PD_STATE_THUMB_W / PD_STATE_THUMB_H;
  int headH = 2 * LINE > picH ? 2 * LINE : picH;
  int h = PAD + headH + 6 + 6 * LINE + 2 + 8 + 22 + 6 + 2 * LINE + PAD;
  if (h > c->h - 4)
    h = c->h - 4;
  int x = (c->w - w) / 2, y = (c->h - h) / 2, right = x + w - PAD;
  pd_round_rect(c, x, y, w, h, 4, GLASS_EDGE);
  pd_round_rect(c, x + 1, y + 1, w - 2, h - 2, 3, GLASS_FILL);

  int ty = y + PAD - 2, tx = x + PAD;
  if (pic) {
    pd_fill(c, right - picW - 2, ty, picW + 2, picH + 2, GLASS_EDGE);
    thumb(c, k->thumb, right - picW - 1, ty + 1, picW, picH);
  }
  int textR = pic ? right - picW - 8 : right;
  pd_text_fit(c, tx, ty, textR - tx, pd_tr("YOUR SAVE IS BEHIND"), FOCUS, INK_SHADOW);
  char sub[224], ev[96];
  autosave_event_text(k->autosave, ev, sizeof ev);
  snprintf(sub, sizeof sub, "%s%s%s", k->game, ev[0] ? " | " : "", ev);
  pd_text_fit(c, tx, ty + LINE, textR - tx, sub, MUTED, INK_SHADOW);
  if (k->game[0] && headH > 2 * LINE + 4)
    pd_text_fit(c, tx, ty + 2 * LINE, textR - tx, pd_tr("AN AUTOSAVE IS FURTHER ON THAN YOUR SAVE."), MUTED,
                INK_SHADOW);

  // Three columns: the row's name, YOUR SAVE, AUTOSAVE; the further one's facts in green.
  static const char *const ROWS[] = {"SAVED", "PLAY TIME", "BADGES", "PLACE", "PARTY"};
  int lx = tx, labelW = 0;
  for (int i = 0; i < 5; i++)
    if (pd_text_width(pd_tr(ROWS[i])) > labelW)
      labelW = pd_text_width(pd_tr(ROWS[i]));
  int colW = (right - lx - labelW - 2 * PAD) / 2, sx = lx + labelW + PAD, ax = sx + colW + PAD;
  int ry = y + PAD + headH + 6;
  pd_text_fit(c, sx, ry, colW, pd_tr("YOUR SAVE"), INK, INK_SHADOW);
  pd_text_fit(c, ax, ry, colW, pd_tr("AUTOSAVE"), FOCUS, INK_SHADOW);
  pd_fill(c, lx, ry + LINE + 1, right - lx, 1, GLASS_EDGE);
  ry += LINE + 4;
  const struct autosave_info *sides[2] = {k->save, k->autosave};
  char v[2][5][64];
  for (int s = 0; s < 2; s++) {
    library_ago((time_t)sides[s]->sum.when, k->now, v[s][0], sizeof v[s][0]);
    if (!sides[s]->sum.when)
      snprintf(v[s][0], sizeof v[s][0], "?");
    autosave_side_text(sides[s], v[s][2], sizeof v[s][2], v[s][1], sizeof v[s][1], v[s][4], sizeof v[s][4], v[s][3],
                       sizeof v[s][3]);
  }
  int further = autosave_further(k->autosave, k->save);
  for (int r = 0; r < 5; r++, ry += LINE) {
    pd_text(c, lx, ry, pd_tr(ROWS[r]), MUTED, INK_SHADOW);
    bool differ = strcmp(v[0][r], v[1][r]) != 0;
    pd_text_fit(c, sx, ry, colW, v[0][r], differ && further < 0 && r ? GOOD : INK, INK_SHADOW);
    pd_text_fit(c, ax, ry, colW, v[1][r], differ && further > 0 && r ? GOOD : INK, INK_SHADOW);
  }

  // The two answers, the picked one lit.
  int by = ry + 8, bw = (w - 3 * PAD) / 2;
  const char *answers[2] = {pd_tr("RESTORE AUTOSAVE"), pd_tr("PLAY FROM SAVE")};
  for (int i = 0; i < 2; i++) {
    int bx = x + PAD + i * (bw + PAD);
    bool on = k->selected == i;
    pd_round_rect(c, bx, by, bw, 22, 3, on ? FOCUS : GLASS_EDGE);
    pd_round_rect(c, bx + 1, by + 1, bw - 2, 20, 2, on ? FOCUS : BUTTON);
    int tw = pd_text_width(answers[i]);
    if (tw > bw - 8)
      tw = bw - 8;
    pd_text_fit(c, bx + (bw - tw) / 2, by + 5, bw - 8, answers[i], INK, INK_SHADOW);
  }
  int hy = by + 22 + 6;
  pd_text_fit(c, x + PAD, hy, w - 2 * PAD,
              pd_tr(k->replaces ? "RESTORING REPLACES YOUR SAVE. A BACKUP OF IT IS KEPT."
                                : "YOUR SAVE FILE ISN'T CHANGED. SAVE IN THE GAME TO KEEP IT."),
              MUTED, INK_SHADOW);
  char hint[96];
  snprintf(hint, sizeof hint, "%s | %s", pd_tr("A CHOOSE"), pd_tr("B PLAY FROM SAVE"));
  int hw = pd_text_width(hint) < w - 2 * PAD ? pd_text_width(hint) : w - 2 * PAD;
  pd_text_fit(c, x + (w - hw) / 2, hy + LINE, w - 2 * PAD, hint, MUTED, INK_SHADOW);
}
