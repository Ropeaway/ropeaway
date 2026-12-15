/* The on-screen keyboard in the new looks, see keyboard_view.h. GPL-3.0, see ../NOTICE. */
#include "keyboard_view.h"

#include <stdio.h>
#include <string.h>

static uint32_t mix(uint32_t a, uint32_t b, float t) {
  int r = (int)((a >> 16 & 255) * (1 - t) + (b >> 16 & 255) * t), g = (int)((a >> 8 & 255) * (1 - t) + (b >> 8 & 255) * t),
      bl = (int)((a & 255) * (1 - t) + (b & 255) * t);
  return (uint32_t)(r << 16 | g << 8 | bl);
}

/* The next UTF-8 character's start after AT. */
static size_t next_char(const char *s, size_t at) {
  if (!s[at])
    return at;
  at++;
  while (((unsigned char)s[at] & 0xC0) == 0x80)
    at++;
  return at;
}

void keyboard_view_draw(struct ukit *u, const struct uk_look *l, int ow, int oh, SDL_FRect body,
                        struct keyboard_view *v) {
  SDL_Renderer *r = uk_renderer(u);
  float em = uk_em(ow, oh), gap = 0.45f * em;
  uint32_t fill = l->panel ? l->panel : l->card;
  memset(v->keys, 0, sizeof v->keys);
  // The field: a well a little darker than the card, the text and a caret in the accent.
  float fh = 2.4f * em, px = 1.0f * em;
  v->fieldBox = (SDL_FRect){body.x, body.y, body.w, fh};
  uk_rrect(r, body.x, body.y, body.w, fh, 0.5f * em, l->edge, 255);
  float in = l->edgeW * em > 1 ? l->edgeW * em : 1;
  uk_rrect(r, body.x + in, body.y + in, body.w - 2 * in, fh - 2 * in, 0.5f * em - in, mix(fill, l->ink, 0.06f), 255);
  const char *text = v->field ? v->field : "";
  char before[256];
  snprintf(before, sizeof before, "%.*s", (int)(v->cursor < sizeof before ? v->cursor : sizeof before - 1), text);
  float room = body.w - 2.0f * em, tx = body.x + 1.0f * em;
  // A long name scrolls so the cursor shows: the letters before the cursor that don't fit are left off the front (no
  // clip: SDL's software renderer drops the kit's textured shapes under one).
  size_t start = 0;
  while (start < v->cursor && uk_text_width(u, l->face, false, px, before + start) > room)
    start = next_char(before, start);
  float cw = uk_text_width(u, l->face, false, px, before + start);
  v->textX = tx, v->textPx = px;
  if (start) { // where the field's first letter would be, for taps
    char cut[256];
    snprintf(cut, sizeof cut, "%.*s", (int)start, before);
    v->textX = tx - uk_text_width(u, l->face, false, px, cut);
  }
  float ty = body.y + (fh - px * 1.2f) / 2;
  uk_text(u, l->face, false, px, tx, ty, l->ink, text + start, room);
  if (v->caret)
    uk_rrect(r, tx + cw + 1, body.y + 0.45f * em, 0.12f * em < 2 ? 2 : 0.12f * em, fh - 0.9f * em, 0, l->accent, 255);
  // The keys: KV_ROWS rows under the field, as tall as fits (up to 2.6em).
  float top = body.y + fh + 1.0f * em;
  float kh = (body.y + body.h - top - gap * (KV_ROWS - 1)) / KV_ROWS;
  if (kh > 2.6f * em)
    kh = 2.6f * em;
  float kw = (body.w - gap * (KV_COLS - 1)) / KV_COLS;
  float kpx = kh * 0.42f < 0.95f * em ? kh * 0.42f : 0.95f * em;
  for (int row = 0; row < KV_ROWS; row++) {
    int n = row == KV_ROWS - 1 ? 4 : KV_COLS;
    float w = row == KV_ROWS - 1 ? (body.w - gap * 3) / 4 : kw, y = top + row * (kh + gap);
    for (int c = 0; c < n; c++) {
      float x = body.x + c * (w + gap);
      bool on = row == v->row && c == v->col, press = row * KV_COLS + c == v->pressed;
      char label[16];
      if (row < KV_ROWS - 1) {
        label[0] = v->rows[row][c];
        label[1] = 0;
        if (v->lower && label[0] >= 'A' && label[0] <= 'Z')
          label[0] = (char)(label[0] - 'A' + 'a');
      } else {
        // The wide keys in sentence case: aA stays as it is.
        snprintf(label, sizeof label, "%s", v->wide[c]);
        for (char *p = label + 1; *p && strcmp(label, "aA"); p++)
          if (*p >= 'A' && *p <= 'Z')
            *p = (char)(*p - 'A' + 'a');
      }
      if (on) { // the cursor: a ring in the accent, as SETTINGS' picked row
        float g = 0.12f * em, t = 0.18f * em < 2 ? 2 : 0.18f * em;
        uk_rrect(r, x - g - t, y - g - t, w + 2 * (g + t), kh + 2 * (g + t), 0.45f * em + g + t, l->accent, 255);
      }
      uint32_t kf = on ? l->sel : press ? mix(fill, l->accent, 0.25f) : fill;
      uk_rrect(r, x, y, w, kh, 0.45f * em, l->edge, 255);
      uk_rrect(r, x + in, y + in, w - 2 * in, kh - 2 * in, 0.45f * em - in, kf, 255);
      uint32_t ink = on ? l->onSel : l->ink;
      float lw = uk_text_width(u, l->face, true, kpx, label);
      uk_text(u, l->face, true, kpx, x + (w - lw) / 2, y + (kh - kpx * 1.2f) / 2, ink, label, w - 0.4f * em);
      v->keys[row][c] = (SDL_FRect){x, y, w, kh};
    }
  }
}

int keyboard_view_hit(const struct keyboard_view *v, float x, float y) {
  for (int row = 0; row < KV_ROWS; row++)
    for (int c = 0; c < KV_COLS; c++) {
      const SDL_FRect *k = &v->keys[row][c];
      if (k->w > 0 && x >= k->x && x < k->x + k->w && y >= k->y && y < k->y + k->h)
        return row * KV_COLS + c;
    }
  return -1;
}

size_t keyboard_view_cursor_at(struct ukit *u, const struct uk_look *l, const struct keyboard_view *v,
                               const char *text, float x) {
  size_t best = 0;
  float bestD = 1e9f;
  for (size_t at = 0;; at = next_char(text, at)) {
    char part[256];
    snprintf(part, sizeof part, "%.*s", (int)(at < sizeof part ? at : sizeof part - 1), text);
    float d = v->textX + uk_text_width(u, l->face, false, v->textPx, part) - x;
    if (d < 0)
      d = -d;
    if (d < bestD)
      bestD = d, best = at;
    if (!text[at])
      break;
  }
  return best;
}
