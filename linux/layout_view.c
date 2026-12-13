/* LAYOUT's picker in the new looks, see layout_view.h. GPL-3.0, see ../NOTICE. */
#include "layout_view.h"

#include <stdio.h>
#include <string.h>

static uint32_t mix(uint32_t a, uint32_t b, float t) {
  int r = (int)((a >> 16 & 255) * (1 - t) + (b >> 16 & 255) * t), g = (int)((a >> 8 & 255) * (1 - t) + (b >> 8 & 255) * t),
      bl = (int)((a & 255) * (1 - t) + (b & 255) * t);
  return (uint32_t)(r << 16 | g << 8 | bl);
}

int layout_view_columns(float bodyW, float em) {
  int cols = (int)((bodyW + 0.9f * em) / (10.5f * em));
  if (cols < 2)
    cols = 2;
  if (cols > 5)
    cols = 5;
  return cols;
}

/* One box of a drawing, in the look's colours: the game the accent, the companion the card, panels muted. */
static void part(SDL_Renderer *r, const struct uk_look *l, const struct pd_layout_box *b, float x, float y, float w,
                 float h, float em) {
  float bx = x + w * b->x / 1000.0f, by = y + h * b->y / 1000.0f, bw = w * b->w / 1000.0f, bh = h * b->h / 1000.0f;
  float rad = 0.12f * em;
  switch (b->part) {
  case PD_PART_GAME: uk_rrect(r, bx, by, bw, bh, rad, l->accent, 255); break;
  case PD_PART_TOUCH: uk_rrect(r, bx, by, bw, bh, rad, mix(l->accent, l->card, 0.45f), 255); break;
  case PD_PART_COMPANION: uk_rrect(r, bx, by, bw, bh, rad, mix(l->card, l->ink, 0.12f), 255); break;
  case PD_PART_PANEL: uk_rrect(r, bx, by, bw, bh, rad, l->muted, 255); break;
  case PD_PART_DIM: uk_rrect(r, bx, by, bw, bh, rad, l->ink, 110); break;
  case PD_PART_GLASS: uk_rrect(r, bx, by, bw, bh, rad, l->card, 150); break;
  default: break;
  }
}

void layout_view_draw(struct ukit *u, const struct uk_look *l, int ow, int oh, SDL_FRect body, struct layout_view *v) {
  SDL_Renderer *r = uk_renderer(u);
  float em = uk_em(ow, oh), gap = 0.9f * em;
  memset(v->tiles, 0, sizeof v->tiles);
  // Columns: enough that two rows show when there are more than one row's worth (up to six a row).
  int cols = layout_view_columns(body.w, em), rows, shown;
  float tw, sh, npx = 0.82f * em, th;
  for (;;) {
    tw = (body.w - gap * (cols - 1)) / cols, sh = (tw - 1.0f * em) * 9 / 16; // the screen drawing, 16:9 like the views
    th = 0.5f * em + sh + 0.35f * em + npx * 1.3f * 2 + 0.5f * em;
    rows = (v->count + cols - 1) / cols, shown = (int)((body.h + gap) / (th + gap));
    if (shown >= 2 || rows <= 1 || cols >= 6)
      break;
    cols++;
  }
  v->cols = cols;
  if (shown < 1)
    shown = 1;
  int selRow = v->selected / cols;
  if (selRow < v->scroll)
    v->scroll = selRow;
  if (selRow >= v->scroll + shown)
    v->scroll = selRow - shown + 1;
  if (v->scroll > rows - shown)
    v->scroll = rows - shown > 0 ? rows - shown : 0;
  uint32_t screenFill = mix(l->panel ? l->panel : l->card, l->ink, 0.2f);
  for (int i = v->scroll * cols; i < v->count && i < (v->scroll + shown) * cols; i++) {
    int row = i / cols - v->scroll, col = i % cols;
    float x = body.x + col * (tw + gap), y = body.y + row * (th + gap);
    bool sel = i == v->selected, cur = i == v->current, press = i == v->pressed;
    if (sel) { // the cursor: a ring in the accent round the tile
      float g = 0.18f * em, t = 0.22f * em < 2 ? 2 : 0.22f * em;
      uk_rrect(r, x - g - t, y - g - t, tw + 2 * (g + t), th + 2 * (g + t), 0.7f * em + g + t, l->accent, 255);
      uk_rrect(r, x - g, y - g, tw + 2 * g, th + 2 * g, 0.7f * em + g, l->panel ? l->panel : l->card, 255);
    }
    uint32_t fill = press ? mix(l->card, l->accent, 0.18f) : (l->panel ? l->panel : l->card);
    uk_card(r, l, em, x, y, tw, th, 0.7f * em, fill, !l->panel);
    // The screen, then its boxes.
    float px = x + 0.5f * em, py = y + 0.5f * em, pw = tw - 1.0f * em, ph = pw * 9 / 16;
    uk_rrect(r, px, py, pw, ph, 0.25f * em, screenFill, 255);
    for (int b = 0; b < v->options[i].boxCount && b < PD_LAYOUT_BOXES; b++)
      part(r, l, &v->options[i].box[b], px, py, pw, ph, em);
    char name[96];
    snprintf(name, sizeof name, "%s", v->options[i].name ? v->options[i].name : "");
    if (v->cased)
      v->cased(name, false);
    float ny = py + ph + 0.35f * em, nw = tw - 1.0f * em;
    if (cur) { // in use: a small filled tag before the name
      const char *tag = "In use";
      float tpx = 0.62f * em, tagW = uk_text_width(u, l->face, true, tpx, tag) + 0.9f * em, tagH = tpx * 1.5f;
      uk_rrect(r, px, ny + (npx * 1.3f - tagH) / 2, tagW, tagH, tagH / 2, l->accent, 255);
      uk_text(u, l->face, true, tpx, px + 0.45f * em, ny + (npx * 1.3f - tpx * 1.15f) / 2, l->onAccent, tag, 0);
      ny += npx * 1.3f;
    }
    uk_text_wrap(u, l->face, true, npx, px, ny, nw, npx * 1.3f, cur ? 1 : 2, l->ink, name);
    v->tiles[i][0] = (int)x, v->tiles[i][1] = (int)y, v->tiles[i][2] = (int)tw, v->tiles[i][3] = (int)th;
  }
  if (rows > shown) { // a thin bar: where the rows are
    float bh = body.h * shown / rows, by = body.y + body.h * v->scroll / rows;
    uk_rrect(r, body.x + body.w + 0.25f * em, by, 0.22f * em, bh, 0.11f * em, l->muted, 140);
  }
}
