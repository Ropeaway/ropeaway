/* GPL-3.0, see ../NOTICE. The GAME menu's side sheet (game_sheet.h). */
#include "game_sheet.h"

#include <stdio.h>
#include <string.h>

#include "app_theme.h"

// The list under the tiles, top to bottom (Back to games last, away from the rest).
static const int LIST[] = {SHEET_SWITCH, SHEET_FAST, SHEET_FULLSCREEN, SHEET_ACHIEVEMENTS, SHEET_ABOUT, SHEET_QUIT};
#define LIST_N (int)(sizeof LIST / sizeof LIST[0])

static int list_at(int sel) {
  for (int i = 0; i < LIST_N; i++)
    if (LIST[i] == sel)
      return i;
  return -1;
}

int game_sheet_move(int sel, int dx, int dy) {
  if (sel < 4) { // the tiles: 0 1 / 2 3
    int col = sel % 2, row = sel / 2;
    if (dx)
      col = col + dx < 0 ? 0 : col + dx > 1 ? 1 : col + dx;
    if (dy < 0 && row == 1)
      row = 0;
    else if (dy > 0 && row == 0)
      row = 1;
    else if (dy > 0)
      return LIST[0];
    return row * 2 + col;
  }
  int i = list_at(sel);
  if (i < 0)
    return SHEET_RESUME;
  if (dy < 0)
    return i == 0 ? SHEET_SAVE : LIST[i - 1];
  if (dy > 0)
    return i + 1 < LIST_N ? LIST[i + 1] : sel;
  return sel;
}

int game_sheet_hit(const struct game_sheet *s, float x, float y, int *kind) {
  for (int i = s->hitCount - 1; i >= 0; i--) {
    const SDL_FRect *r = &s->hits[i].r;
    if (x >= r->x && y >= r->y && x < r->x + r->w && y < r->y + r->h) {
      *kind = s->hits[i].kind;
      return s->hits[i].a;
    }
  }
  return -1;
}

static void hit(struct game_sheet *s, float x, float y, float w, float h, int kind, int a) {
  if (s->hitCount < SHEET_HITS) {
    s->hits[s->hitCount].r = (SDL_FRect){x, y, w, h};
    s->hits[s->hitCount].kind = kind;
    s->hits[s->hitCount].a = a;
    s->hitCount++;
  }
}

/* The focus ring round a shape: the accent, then BG back inside it (drawn before the shape). */
static void ring(SDL_Renderer *r, const struct uk_look *l, float em, float x, float y, float w, float h, float rad,
                 uint32_t bg) {
  float g = 0.12f * em, t = 0.2f * em < 2 ? 2 : 0.2f * em;
  uk_rrect(r, x - g - t, y - g - t, w + 2 * (g + t), h + 2 * (g + t), rad + g + t, l->accent, 255);
  uk_rrect(r, x - g, y - g, w + 2 * g, h + 2 * g, rad + g, bg, 255);
}

/* The question card, centred on CY: the question (and a line under it), then the two answers side by side, the
 * second one (the accent) on the right. Answers default to Cancel and Yes. */
static void question_card(struct ukit *u, const struct uk_look *l, float em, struct game_sheet *s, float qx, float cy,
                          float qw) {
  SDL_Renderer *r = uk_renderer(u);
  float qpx = 1.0f * em, dpx = 0.85f * em;
  int qLines = uk_text_wrap(u, l->face, true, qpx, -10000, -10000, qw - 2 * em, 1.25f * qpx, 3, l->ink, s->ask);
  if (qLines < 1)
    qLines = 1;
  bool detail = s->detail && *s->detail;
  float bh = 1.9f * em, qh = 0.9f * em + qLines * 1.25f * qpx + (detail ? dpx * 1.3f * 2 + 0.2f * em : 0) + 0.8f * em +
                             bh + 0.9f * em;
  float qy = cy - qh / 2;
  uk_card(r, l, em, qx, qy, qw, qh, l->radius * em, l->card, true);
  float ty = qy + 0.9f * em;
  uk_text_wrap(u, l->face, true, qpx, qx + em, ty, qw - 2 * em, 1.25f * qpx, 3, l->ink, s->ask);
  ty += qLines * 1.25f * qpx;
  if (detail)
    uk_text_wrap(u, l->face, false, dpx, qx + em, ty + 0.2f * em, qw - 2 * em, 1.3f * dpx, 2, l->muted, s->detail);
  float by = qy + qh - bh - 0.9f * em, bx = qx + em;
  const char *ans[2] = {s->answer[0] ? s->answer[0] : "Cancel", s->answer[1] ? s->answer[1] : "Yes"};
  for (int i = 0; i < 2; i++) {
    float bw = uk_button(u, l, em, 0, 0, bh, ans[i], 0, 0, false, false);
    if (i == 1)
      bx = qx + qw - em - bw;
    if (s->askSelected == i)
      ring(r, l, em, bx, by, bw, bh, l->theme == APP_THEME_HANDHELD ? 0.3f * em : bh / 2, l->card);
    uint32_t fill = i == 1 ? l->accent : l->card, text = i == 1 ? l->onAccent : l->ink;
    uk_button(u, l, em, bx, by, bh, ans[i], fill, text, true, true);
    hit(s, bx, by, bw, bh, 1, i);
  }
}

void game_sheet_question(struct ukit *u, const struct uk_look *l, int ow, int oh, struct game_sheet *s,
                         const char *hint) {
  SDL_Renderer *r = uk_renderer(u);
  float em = uk_em(ow, oh);
  s->hitCount = 0;
  SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
  uk_rrect(r, 0, 0, (float)ow, (float)oh, 0, 0x000000, l->theme == APP_THEME_NIGHT ? 150 : 110);
  float qw = 26 * em;
  if (qw > ow - 2 * em)
    qw = ow - 2 * em;
  question_card(u, l, em, s, (ow - qw) / 2, oh / 2.0f, qw);
  if (hint)
    uk_text_alpha(u, l->face, false, 0.75f * em, (ow - qw) / 2 + em, oh - 1.6f * em, 0xFFFFFF, 200, hint, 0);
}

void game_sheet_choice(struct ukit *u, const struct uk_look *l, int ow, int oh, struct game_sheet *s, const char *title,
                       const char *body, const char *const *answer, int n, bool busy, unsigned ticks) {
  SDL_Renderer *r = uk_renderer(u);
  float em = uk_em(ow, oh);
  s->hitCount = 0;
  if (n > 3)
    n = 3;
  SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
  uk_rrect(r, 0, 0, (float)ow, (float)oh, 0, 0x000000, l->theme == APP_THEME_NIGHT ? 150 : 110);
  float qw = 28 * em;
  if (qw > ow - 2 * em)
    qw = ow - 2 * em;
  float tpx = 1.25f * em, bpx = 0.9f * em, bh = 1.9f * em, pad = 1.2f * em, iw = qw - 2 * pad;
  int lines = body && *body ? uk_text_wrap(u, l->face, false, bpx, -10000, -10000, iw, 1.35f * bpx, 4, l->ink, body) : 0;
  float foot = n ? bh : busy ? 0.7f * em : 0;
  float qh = pad + tpx * 1.2f + (lines ? 0.4f * em + lines * 1.35f * bpx : 0) + (foot ? 1.0f * em + foot : 0) + pad;
  float qx = (ow - qw) / 2, qy = (oh - qh) / 2;
  if (l->panel) { // HANDHELD: the shell round an LCD panel
    uk_card(r, l, em, qx, qy, qw, qh, 0.5f * em, l->page, true);
    float in = 0.4f * em;
    uk_card(r, l, em, qx + in, qy + in, qw - 2 * in, qh - 2 * in, 0.35f * em, l->panel, false);
  } else
    uk_card(r, l, em, qx, qy, qw, qh, l->radius * em, l->card, true);
  uint32_t back = l->panel ? l->panel : l->card;
  float ty = qy + pad;
  uk_text(u, l->face, true, tpx, qx + pad, ty, l->ink, title, iw);
  ty += tpx * 1.2f;
  if (lines)
    uk_text_wrap(u, l->face, false, bpx, qx + pad, ty + 0.4f * em, iw, 1.35f * bpx, 4, l->ink, body);
  float by = qy + qh - pad - foot;
  if (!n && busy) // the rope paying out along its track, again and again (the download says no size as it goes)
    uk_rope(r, l, qx + pad, by, iw, foot, (float)(ticks % 1800u) / 1800.0f);
  float bx = qx + qw - pad;
  for (int i = 0; i < n; i++) {
    float bw = uk_button(u, l, em, 0, 0, bh, answer[i], 0, 0, false, false);
    bx -= bw;
    if (bx < qx + pad)
      bx = qx + pad;
    if (s->askSelected == i)
      ring(r, l, em, bx, by, bw, bh, l->theme == APP_THEME_HANDHELD ? 0.3f * em : bh / 2, back);
    uint32_t fill = i == 0 ? l->accent : l->card, text = i == 0 ? l->onAccent : l->ink;
    uk_button(u, l, em, bx, by, bh, answer[i], fill, text, true, true);
    hit(s, bx, by, bw, bh, 1, i);
    bx -= 0.6f * em;
  }
}

void game_sheet_draw(struct ukit *u, const struct uk_look *l, int ow, int oh, struct game_sheet *s) {
  SDL_Renderer *r = uk_renderer(u);
  float em = uk_em(ow, oh);
  s->hitCount = 0;
  SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
  // The game dimmed a little behind the sheet (NIGHT TRAIL more: it's a dark room).
  uk_rrect(r, 0, 0, (float)ow, (float)oh, 0, 0x000000, l->theme == APP_THEME_NIGHT ? 120 : 70);
  // The sheet: down the right side, about two fifths of a 16:9 screen (a half of a narrow one), never under 19 em.
  float m = 0.8f * em, w = ow * 0.4f;
  if (w < 19 * em)
    w = 19 * em;
  if (w > ow - 2 * m)
    w = ow - 2 * m;
  float x = ow - m - w, y = m, h = oh - 2 * m, pad = 1.1f * em;
  uint32_t back = l->panel ? l->panel : l->card;
  if (l->panel) { // HANDHELD: the purple shell round an LCD panel
    uk_card(r, l, em, x, y, w, h, 0.5f * em, l->page, true);
    float in = 0.5f * em;
    uk_card(r, l, em, x + in, y + in, w - 2 * in, h - 2 * in, 0.35f * em, l->panel, false);
  } else
    uk_card(r, l, em, x, y, w, h, l->radius * em, l->card, true);
  float cx = x + pad, cw = w - 2 * pad, cy = y + pad;
  uk_text(u, l->face, true, 1.4f * em, cx, cy, l->ink, "Paused", cw);
  cy += 1.4f * em * 1.2f;
  char sub[240];
  snprintf(sub, sizeof sub, "%s%s%s", s->title, *s->where ? " · " : "", s->where);
  uk_text(u, l->face, false, 0.85f * em, cx, cy, l->muted, sub, cw);
  cy += 0.85f * em * 1.35f + 0.7f * em;
  // The four tiles.
  static const char *const TILE[4] = {"Resume", "Party", "Save state", "Load state"};
  const char *tileSub[4] = {"Back to the game", "Your team and bag", s->saveSub, s->loadSub};
  float gap = 0.6f * em, tw = (cw - gap) / 2, th = 3.3f * em, rad = l->radius * em * 0.8f;
  for (int i = 0; i < 4; i++) {
    float tx = cx + (i % 2) * (tw + gap), ty = cy + (i / 2) * (th + gap);
    bool on = s->selected == i && !s->ask;
    if (on)
      ring(r, l, em, tx, ty, tw, th, rad, back);
    bool first = i == SHEET_RESUME;
    uint32_t fill = first ? l->sel : l->card, ink = first ? l->onSel : l->ink;
    uk_card(r, l, em, tx, ty, tw, th, rad, fill, false);
    uk_text(u, l->face, true, 1.05f * em, tx + 0.7f * em, ty + 0.55f * em, ink, TILE[i], tw - 1.4f * em);
    uk_text_alpha(u, l->face, false, 0.75f * em, tx + 0.7f * em, ty + 0.55f * em + 1.45f * em, ink, 200, tileSub[i],
                  tw - 1.4f * em);
    hit(s, tx, ty, tw, th, 0, i);
  }
  cy += 2 * th + gap + 0.9f * em;
  // The list.
  float rowH = 2.1f * em, px = 0.95f * em;
  for (int k = 0; k < LIST_N; k++) {
    int id = LIST[k];
    if (k == LIST_N - 1) // Back to games: a little apart
      cy += 0.4f * em;
    if (cy + rowH > y + h - pad - 1.3f * em) // room for the hint
      break;
    bool on = s->selected == id && !s->ask;
    float rr = l->theme == APP_THEME_HANDHELD ? 0.25f * em : rowH / 2;
    if (on) {
      uint32_t fill = l->theme == APP_THEME_NIGHT ? l->accent : l->sel;
      uk_rrect(r, cx - 0.35f * em, cy, cw + 0.7f * em, rowH, rr, fill, 255);
    }
    uint32_t ink = on ? (l->theme == APP_THEME_NIGHT ? l->onAccent : l->onSel) : l->ink;
    const char *label = id == SHEET_SWITCH         ? "Switch game"
                        : id == SHEET_FAST         ? "Fast-forward"
                        : id == SHEET_FULLSCREEN   ? "Full screen"
                        : id == SHEET_ACHIEVEMENTS ? "Achievements"
                        : id == SHEET_ABOUT        ? "About Ropeaway"
                                                   : "Back to games";
    if (id == SHEET_QUIT && !on)
      ink = l->theme == APP_THEME_HANDHELD ? 0xB02A22 : l->accent;
    uk_text(u, l->face, true, px, cx + 0.3f * em, cy + (rowH - px * 1.15f) / 2, ink, label, cw * 0.7f);
    const char *value = id == SHEET_FAST ? (s->fast ? "On" : "Off") : id == SHEET_FULLSCREEN ? (s->fullscreen ? "On" : "Off") : NULL;
    if (value) {
      float vw = uk_text_width(u, l->face, false, 0.85f * em, value);
      uk_text_alpha(u, l->face, false, 0.85f * em, cx + cw - vw - 0.3f * em, cy + (rowH - 0.85f * em * 1.15f) / 2, ink,
                    210, value, 0);
    }
    hit(s, cx - 0.35f * em, cy, cw + 0.7f * em, rowH, 0, id);
    cy += rowH + 0.15f * em;
  }
  // A question: a card in the middle of the sheet, Cancel and the answer side by side.
  if (s->ask) {
    uk_rrect(r, x, y, w, h, l->radius * em, 0x000000, 90);
    question_card(u, l, em, s, x + em, y + h / 2, w - 2 * em);
  }
  // The buttons' hint along the sheet's foot.
  const char *hint = s->ask ? "A Choose · B Cancel" : "A Choose · B Back to the game";
  uk_text_alpha(u, l->face, false, 0.75f * em, cx, y + h - pad - 0.75f * em * 0.4f, l->muted, 220, hint, cw);
}

void game_sheet_about(struct ukit *u, const struct uk_look *l, int ow, int oh, SDL_Texture *logo, const char *name,
                      const char *credit, const char *url, const char *foot) {
  SDL_Renderer *r = uk_renderer(u);
  float em = uk_em(ow, oh);
  SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
  uk_rrect(r, 0, 0, (float)ow, (float)oh, 0, 0x000000, l->theme == APP_THEME_NIGHT ? 150 : 110);
  float cw = 26 * em, lg = 5.5f * em;
  if (cw > ow - 2 * em)
    cw = ow - 2 * em;
  // The 7(b) credit, word for word in capitals, then where it's from, then FOOT's lines (one per '\n': what's
  // Ropeaway's own, the copyright, the license and its NO WARRANTY, the parts it uses, the source, the way back).
  enum { MAX_LINES = 12 };
  char buf[1024];
  snprintf(buf, sizeof buf, "%s", foot ? foot : "");
  const char *line[MAX_LINES] = {credit, url};
  int count = 2;
  for (char *s = buf, *nl; s && count < MAX_LINES; s = nl ? nl + 1 : NULL) {
    nl = strchr(s, '\n');
    if (nl)
      *nl = 0;
    line[count++] = s;
  }
  float namePx = 1.8f * em, px = 0.8f * em, lh = px * 1.35f, wrapW = cw - 2 * em;
  int rows[MAX_LINES] = {0};
  float body = 0;
  for (int i = 0; i < count; i++) {
    if (!line[i] || !*line[i])
      continue;
    rows[i] = uk_text_wrap(u, l->face, i == 0, px, -10000, -10000, wrapW, lh, 3, l->ink, line[i]);
    if (rows[i] < 1)
      rows[i] = 1;
    body += rows[i] * lh + (i == 0 || i == 1 ? 0.2f * em : 0);
  }
  float ch = 1.2f * em + lg + 0.6f * em + namePx * 1.3f + body + 1.4f * em;
  if (ch > oh - em)
    ch = oh - em;
  float cx = (ow - cw) / 2, cy = (oh - ch) / 2, y = cy + 1.2f * em;
  uk_card(r, l, em, cx, cy, cw, ch, l->radius * em, l->card, true);
  if (logo)
    uk_image(r, logo, cx + (cw - lg) / 2, y, lg, lg, 0, 255, 0);
  y += lg + 0.6f * em;
  float tw = uk_text_width(u, l->face, true, namePx, name);
  uk_text(u, l->face, true, namePx, cx + (cw - tw) / 2, y, l->ink, name, 0);
  y += namePx * 1.3f;
  for (int i = 0; i < count; i++) {
    if (!rows[i])
      continue;
    float lw = rows[i] > 1 ? wrapW : uk_text_width(u, l->face, i == 0, px, line[i]);
    uk_text_wrap(u, l->face, i == 0, px, cx + (cw - lw) / 2, y, wrapW, lh, 3, i == 0 ? l->ink : l->muted, line[i]);
    y += rows[i] * lh + (i == 0 || i == 1 ? 0.2f * em : 0);
  }
}
