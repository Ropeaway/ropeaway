/* EDIT SAVE's MOVES page on the UI kit, see moves_view.h. GPL-3.0, see ../NOTICE. */
#include "moves_view.h"

#include <stdio.h>
#include <string.h>

static uint32_t mix(uint32_t a, uint32_t b, float t) {
  int r = (int)((a >> 16 & 255) * (1 - t) + (b >> 16 & 255) * t), g = (int)((a >> 8 & 255) * (1 - t) + (b >> 8 & 255) * t),
      bl = (int)((a & 255) * (1 - t) + (b & 255) * t);
  return (uint32_t)(r << 16 | g << 8 | bl);
}
static uint32_t ground(const struct uk_look *l) { return l->panel ? l->panel : l->card; }
/* The small print: the ink let down a little, readable on the card in every look. */
static uint32_t quiet(const struct uk_look *l) { return mix(l->ink, ground(l), 0.3f); }

/* TEXT in the look's case. */
static const char *shown(void (*cased)(char *, bool), const char *text, char *buf, size_t n) {
  snprintf(buf, n, "%s", text ? text : "");
  if (cased)
    cased(buf, false);
  return buf;
}

/* A box to pick: its fill (the picked one's the look's own), and the cursor's ring round it. Returns its text colour. */
static uint32_t box(SDL_Renderer *r, const struct uk_look *l, float em, SDL_FRect b, bool on, bool cursor, bool press) {
  float rad = 0.45f * em, in = l->edgeW * em > 1 ? l->edgeW * em : 1;
  uint32_t bg = ground(l);
  if (cursor) {
    float g = 0.1f * em, t = 0.18f * em < 2 ? 2 : 0.18f * em;
    uk_rrect(r, b.x - g - t, b.y - g - t, b.w + 2 * (g + t), b.h + 2 * (g + t), rad + g + t, l->accent, 255);
    uk_rrect(r, b.x - g, b.y - g, b.w + 2 * g, b.h + 2 * g, rad + g, bg, 255);
  }
  uk_rrect(r, b.x, b.y, b.w, b.h, rad, on ? l->accent : l->edge, 255);
  uk_rrect(r, b.x + in, b.y + in, b.w - 2 * in, b.h - 2 * in, rad - in, on ? l->sel : press ? mix(bg, l->accent, 0.25f) : bg, 255);
  return on ? l->onSel : l->ink;
}

/* A centred label in a box. */
static void label_in(struct ukit *u, const struct uk_look *l, SDL_FRect b, float px, uint32_t rgb, const char *s) {
  float w = uk_text_width(u, l->face, true, px, s), room = b.w - px;
  if (w > room)
    w = room;
  uk_text(u, l->face, true, px, b.x + (b.w - w) / 2, b.y + (b.h - px * 1.2f) / 2, rgb, s, room);
}

static void draw_row(struct ukit *u, const struct uk_look *l, float em, SDL_FRect b, const struct mv_row *row,
                     bool cursor, bool press, void (*cased)(char *, bool)) {
  SDL_Renderer *r = uk_renderer(u);
  char buf[96];
  float px = 0.95f * em, small = 0.76f * em;
  if (row->kind == MV_HEAD) {
    uk_text(u, l->face, true, 0.8f * em, b.x + 0.5f * em, b.y + b.h - 1.15f * em, quiet(l),
            shown(cased, row->name, buf, sizeof buf), b.w - em);
    return;
  }
  uint32_t ink = l->ink, sub = quiet(l);
  uint8_t alpha = row->kind == MV_KNOWN || row->kind == MV_LOCKED ? 190 : 255;
  if (cursor) {
    ink = sub = box(r, l, em, b, true, false, false);
    alpha = 255;
  } else {
    if (press)
      uk_rrect(r, b.x, b.y, b.w, b.h, 0.45f * em, mix(ground(l), l->accent, 0.18f), 255);
    uk_rrect(r, b.x + 0.5f * em, b.y + b.h - 1, b.w - em, 1, 0, mix(ground(l), l->ink, 0.16f), 255);
  }
  float right = b.x + b.w - 0.7f * em, hw = 0;
  if (row->how[0]) {
    hw = uk_text_width(u, l->face, true, 0.82f * em, shown(NULL, row->how, buf, sizeof buf));
    uk_text_alpha(u, l->face, true, 0.82f * em, right - hw, b.y + (b.h - 0.82f * em * 1.2f) / 2, ink, alpha, buf, 0);
  }
  float room = right - hw - b.x - 1.4f * em;
  float ty = row->info[0] ? b.y + (b.h - px * 1.2f - small * 1.2f) / 2 : b.y + (b.h - px * 1.2f) / 2;
  uk_text_alpha(u, l->face, true, px, b.x + 0.7f * em, ty, ink, alpha, shown(cased, row->name, buf, sizeof buf), room);
  if (row->info[0])
    uk_text_alpha(u, l->face, false, small, b.x + 0.7f * em, ty + px * 1.2f, sub, alpha, row->info, room);
}

void moves_view_draw(struct ukit *u, const struct uk_look *l, int ow, int oh, SDL_FRect body, struct moves_view *v) {
  SDL_Renderer *r = uk_renderer(u);
  float em = uk_em(ow, oh), gap = 0.55f * em;
  char buf[96];
  memset(v->slotBox, 0, sizeof v->slotBox);
  memset(v->tabBox, 0, sizeof v->tabBox);
  memset(v->rowBox, 0, sizeof v->rowBox);
  v->stacked = body.w < 30 * em;
  // The four moves: two fifths of the card, or two by two over the list.
  SDL_FRect list = body;
  float sh = 3.1f * em, bh = 2.1f * em, sw = v->stacked ? (body.w - gap) / 2 : body.w * 0.38f;
  int slots = v->boosts ? 5 : 4;
  for (int i = 0; i < slots; i++) {
    SDL_FRect b = {body.x, body.y + (float)i * (sh + gap), sw, i == 4 ? bh : sh};
    if (v->stacked)
      b = (SDL_FRect){body.x + (i < 4 ? (float)(i % 2) * (sw + gap) : 0), body.y + (float)(i / 2) * (sh + gap),
                      i == 4 ? body.w : sw, i == 4 ? bh : sh};
    v->slotBox[i] = b;
    bool on = i == v->slotAt && i < 4, cursor = i == v->slotAt && v->focus == MV_SLOTS;
    uint32_t ink = box(r, l, em, b, on, cursor, v->pressed == i);
    if (i == 4) {
      label_in(u, l, b, 0.88f * em, ink, shown(v->cased, "PP BOOSTS", buf, sizeof buf));
      continue;
    }
    const struct mv_slot *s = &v->slot[i];
    float x = b.x + 0.7f * em, room = b.w - 1.4f * em, px = 0.95f * em, small = 0.74f * em;
    float y = b.y + (b.h - px * 1.2f - small * 1.2f) / 2;
    uk_text_alpha(u, l->face, true, px, x, y, ink, s->name[0] ? 255 : 165,
                  shown(v->cased, s->name[0] ? s->name : "EMPTY", buf, sizeof buf), room);
    char info[96];
    if (s->info[0])
      snprintf(info, sizeof info, "%s", s->info);
    else
      snprintf(info, sizeof info, "Move %d", i + 1);
    uk_text_alpha(u, l->face, false, small, x, y + px * 1.2f, on ? ink : quiet(l), 255, info, room);
  }
  if (v->stacked) {
    float used = 2 * (sh + gap) + (v->boosts ? bh + gap : 0) + 0.3f * em;
    list.y += used, list.h -= used;
  } else
    list.x += sw + 1.1f * em, list.w -= sw + 1.1f * em;
  // The list's line: whose moves these are, and NOW / LATER at its right.
  float y = list.y, th = 1.9f * em, tpx = 0.85f * em, right = list.x + list.w;
  for (int t = 1; t >= 0 && v->tab >= 0; t--) {
    char name[32];
    snprintf(name, sizeof name, "%s %d", t ? "LATER" : "NOW", t ? v->laterCount : v->nowCount);
    shown(v->cased, name, buf, sizeof buf);
    float w = uk_text_width(u, l->face, true, tpx, buf) + 1.5f * em;
    right -= w;
    SDL_FRect b = {right, y, w, th};
    v->tabBox[t] = b;
    label_in(u, l, b, tpx, box(r, l, em, b, v->tab == t, false, v->pressed == 10 + t), buf);
    right -= 0.4f * em;
  }
  float hw = right - list.x;
  uk_text(u, l->face, true, 0.95f * em, list.x + 0.2f * em, y + (th - 0.95f * em * 1.2f) / 2, l->ink,
          shown(v->cased, v->head, buf, sizeof buf), hw);
  y += th + 0.35f * em;
  if (v->note[0]) {
    float npx = 0.76f * em;
    int lines = uk_text_wrap(u, l->face, false, npx, list.x + 0.2f * em, y, list.w - 0.4f * em, npx * 1.3f, 3, quiet(l), v->note);
    y += (float)lines * npx * 1.3f + 0.25f * em;
  }
  // The rows that fit, the cursor's always among them (with its group's title when it's the first under it).
  float rowH = 2.65f * em, bottom = list.y + list.h;
  int fits = (int)((bottom - y) / rowH);
  if (fits < 1)
    fits = 1;
  if (fits > MV_SHOWN)
    fits = MV_SHOWN;
  v->fits = fits;
  int top = v->selected > 0 && v->rows && v->rows[v->selected - 1].kind == MV_HEAD ? v->selected - 1 : v->selected;
  if (v->scroll > top)
    v->scroll = top;
  if (v->scroll < v->selected - fits + 1)
    v->scroll = v->selected - fits + 1;
  if (v->scroll > v->count - fits)
    v->scroll = v->count - fits;
  if (v->scroll < 0)
    v->scroll = 0;
  bool more = v->count > fits;
  for (int i = v->scroll; i < v->count && i < v->scroll + fits; i++) {
    SDL_FRect b = {list.x, y + (float)(i - v->scroll) * rowH, list.w - (more ? 0.6f * em : 0), rowH - 0.12f * em};
    draw_row(u, l, em, b, &v->rows[i], v->focus == MV_LIST && i == v->selected, v->pressed == 100 + i, v->cased);
    v->rowBox[i - v->scroll] = b;
  }
  if (more) { // a thin bar: where the rows are
    float h = (float)fits * rowH;
    uk_rrect(r, list.x + list.w - 0.22f * em, y + h * (float)v->scroll / (float)v->count, 0.22f * em,
             h * (float)fits / (float)v->count, 0.11f * em, quiet(l), 140);
  }
}

static bool in_box(const SDL_FRect *b, float x, float y) {
  return b->w > 0 && x >= b->x && x < b->x + b->w && y >= b->y && y < b->y + b->h;
}
int moves_view_hit(const struct moves_view *v, float x, float y) {
  for (int i = 0; i < 5; i++)
    if (in_box(&v->slotBox[i], x, y))
      return i;
  for (int i = 0; i < 2; i++)
    if (in_box(&v->tabBox[i], x, y))
      return 10 + i;
  for (int i = 0; i < MV_SHOWN; i++)
    if (in_box(&v->rowBox[i], x, y) && v->scroll + i < v->count && v->rows[v->scroll + i].kind != MV_HEAD)
      return 100 + v->scroll + i;
  return -1;
}
int moves_view_step(const struct moves_view *v, int at, int delta) {
  for (int i = at + delta; i >= 0 && i < v->count; i += delta)
    if (v->rows[i].kind != MV_HEAD)
      return i;
  return at;
}

void moves_problems_draw(struct ukit *u, const struct uk_look *l, int ow, int oh, SDL_FRect body,
                         struct moves_problems *v) {
  SDL_Renderer *r = uk_renderer(u);
  float em = uk_em(ow, oh), bh = 2.5f * em, gap = 0.8f * em, px = 1.05f * em, small = 0.85f * em;
  char buf[160];
  float need = 0;
  for (int i = 0; i < v->count; i++)
    need += v->lines[i].head ? (i ? 0.6f * em : 0) + small * 1.5f : px * 1.5f;
  float room = body.h - bh - gap, k = need > room ? room / need : 1; // a long one closes up rather than lose a name
  float y = body.y;
  for (int i = 0; i < v->count; i++) {
    const struct mv_line *line = &v->lines[i];
    if (line->head) {
      y += i ? 0.6f * em * k : 0;
      uk_text(u, l->face, true, small * (k < 0.8f ? 0.8f : k), body.x, y, quiet(l), shown(v->cased, line->text, buf, sizeof buf), body.w);
      y += small * 1.5f * k;
      continue;
    }
    float lp = px * (k < 0.7f ? 0.7f : k);
    float w = uk_text(u, l->face, true, lp, body.x + 0.6f * em, y, l->ink, shown(v->cased, line->text, buf, sizeof buf),
                      line->detail[0] ? body.w * 0.5f : body.w - 0.6f * em);
    if (line->detail[0])
      uk_text(u, l->face, false, lp * 0.85f, body.x + 1.4f * em + w, y + lp * 0.1f, quiet(l), line->detail,
              body.w - w - 1.4f * em);
    y += px * 1.5f * k;
  }
  float w = (body.w - gap) / 2;
  if (w > 16 * em)
    w = 16 * em;
  for (int i = 0; i < 2; i++) {
    v->box[i] = (SDL_FRect){body.x + (float)i * (w + gap), body.y + body.h - bh, w, bh};
    uint32_t ink = box(r, l, em, v->box[i], i == v->selected, i == v->selected, i == v->pressed);
    label_in(u, l, v->box[i], 0.95f * em, ink, shown(v->cased, v->answer[i], buf, sizeof buf));
  }
}
int moves_problems_hit(const struct moves_problems *v, float x, float y) {
  for (int i = 0; i < 2; i++)
    if (in_box(&v->box[i], x, y))
      return i;
  return -1;
}
