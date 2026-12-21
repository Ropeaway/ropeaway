/* GPL-3.0, see ../NOTICE. OVERLAY on the desktop: the Android app's overlay/Overlays.kt in C. See overlay.h. */
#include "overlay.h"

#include "pocket_os.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* A + "/" + B (B alone when A is NULL) into DST; false when it doesn't fit. */
static bool join(char *dst, size_t size, const char *a, const char *b) {
  size_t la = a ? strlen(a) : 0, lb = strlen(b), need = la + (a ? 1 : 0) + lb;
  if (need + 1 > size)
    return false;
  if (a) {
    memcpy(dst, a, la);
    dst[la] = '/';
    memcpy(dst + la + 1, b, lb + 1);
  } else
    memcpy(dst, b, lb + 1);
  return true;
}

bool overlay_vp_parse(const char *s, struct overlay_vp *out) {
  float v[4];
  if (!s)
    return false;
  for (int i = 0; i < 4; i++) {
    char *end;
    while (*s == ' ' || *s == '\t')
      s++;
    v[i] = strtof(s, &end);
    if (end == s)
      return false;
    s = end;
    while (*s == ' ' || *s == '\t')
      s++;
    if (i < 3) {
      if (*s != ',')
        return false;
      s++;
    }
  }
  if (*s)
    return false;
  if (v[0] < 0 || v[1] < 0 || v[2] <= 0 || v[3] <= 0 || v[0] + v[2] > 1.001f || v[1] + v[3] > 1.001f)
    return false;
  *out = (struct overlay_vp){v[0], v[1], v[2], v[3]};
  return true;
}

/* KEY's value in a .cfg TEXT (quotes taken off, a trailing # comment dropped), into OUT. */
static bool cfg_value(const char *text, const char *key, char *out, size_t size) {
  size_t kl = strlen(key);
  bool found = false;
  for (const char *p = text; p && *p;) {
    const char *end = strchr(p, '\n');
    size_t len = end ? (size_t)(end - p) : strlen(p);
    char line[600];
    snprintf(line, sizeof line, "%.*s", (int)(len < sizeof line - 1 ? len : sizeof line - 1), p);
    char *l = line;
    if (!strncmp(l, "\xEF\xBB\xBF", 3))
      l += 3;
    while (isspace((unsigned char)*l))
      l++;
    char *eq = strchr(l, '=');
    if (*l && *l != '#' && eq && eq > l) {
      char *ke = eq;
      while (ke > l && isspace((unsigned char)ke[-1]))
        ke--;
      if ((size_t)(ke - l) == kl && !strncmp(l, key, kl)) {
        char *v = eq + 1;
        while (isspace((unsigned char)*v))
          v++;
        if (*v == '"') {
          v++;
          char *q = strchr(v, '"');
          if (q)
            *q = 0;
        } else {
          char *c = strstr(v, " #");
          if (!c)
            c = strstr(v, "\t#");
          if (c)
            *c = 0;
          size_t n = strlen(v);
          while (n && isspace((unsigned char)v[n - 1]))
            v[--n] = 0;
        }
        snprintf(out, size, "%s", v);
        found = true; // the last one wins, as a map would keep it
      }
    }
    p = end ? end + 1 : NULL;
  }
  return found;
}

int overlay_cfg_parse(const char *text, struct overlay_layer *out, int max) {
  char v[300], key[48];
  int count;
  if (cfg_value(text, "overlays", v, sizeof v)) {
    count = atoi(v);
    if (count < 0)
      count = 0;
  } else {
    count = 0;
    for (int i = 0; i < OVERLAY_LAYERS; i++) {
      snprintf(key, sizeof key, "overlay%d_overlay", i);
      count += cfg_value(text, key, v, sizeof v);
    }
  }
  if (count > OVERLAY_LAYERS)
    count = OVERLAY_LAYERS;
  int n = 0;
  for (int i = 0; i < count && n < max; i++) {
    snprintf(key, sizeof key, "overlay%d_overlay", i);
    if (!cfg_value(text, key, v, sizeof v))
      continue;
    char *t = v;
    while (isspace((unsigned char)*t))
      t++;
    if (!*t)
      continue;
    struct overlay_layer *l = &out[n];
    memset(l, 0, sizeof *l);
    if (!join(l->image, sizeof l->image, NULL, t))
      continue;
    n++;
    for (char *c = l->image; *c; c++)
      if (*c == '\\')
        *c = '/';
    snprintf(key, sizeof key, "overlay%d_viewport", i);
    if (cfg_value(text, key, v, sizeof v))
      l->hasViewport = overlay_vp_parse(v, &l->viewport);
  }
  return n;
}

bool overlay_window_find(const uint32_t *argb, int w, int h, struct overlay_vp *out) {
  if (w <= 0 || h <= 0)
    return false;
#define CLEAR(i) ((argb[i] >> 24) < 128)
  int cx = w / 2, cy = h / 2, start = -1;
  if (CLEAR(cy * w + cx))
    start = cy * w + cx;
  int lim = (w < h ? w : h) / 4;
  for (int d = 1; start < 0 && d <= lim; d++) {
    int cand[4] = {cx - d >= 0 ? cy * w + cx - d : -1, cx + d < w ? cy * w + cx + d : -1,
                   cy - d >= 0 ? (cy - d) * w + cx : -1, cy + d < h ? (cy + d) * w + cx : -1};
    for (int k = 0; k < 4 && start < 0; k++)
      if (cand[k] >= 0 && CLEAR(cand[k]))
        start = cand[k];
  }
  if (start < 0)
    return false;
  size_t n = (size_t)w * (size_t)h;
  unsigned char *seen = calloc(n, 1);
  int *stack = malloc(n * sizeof *stack);
  if (!seen || !stack) {
    free(seen);
    free(stack);
    return false;
  }
  int top = 0;
  long count = 0;
  int minX = w, minY = h, maxX = -1, maxY = -1;
  stack[top++] = start;
  seen[start] = 1;
  while (top > 0) {
    int i = stack[--top];
    count++;
    int x = i % w, y = i / w;
    if (x < minX)
      minX = x;
    if (x > maxX)
      maxX = x;
    if (y < minY)
      minY = y;
    if (y > maxY)
      maxY = y;
    int nb[4] = {x > 0 ? i - 1 : -1, x < w - 1 ? i + 1 : -1, y > 0 ? i - w : -1, y < h - 1 ? i + w : -1};
    for (int k = 0; k < 4; k++)
      if (nb[k] >= 0 && !seen[nb[k]] && CLEAR(nb[k])) {
        seen[nb[k]] = 1;
        stack[top++] = nb[k];
      }
  }
#undef CLEAR
  free(seen);
  free(stack);
  int bw = maxX - minX + 1, bh = maxY - minY + 1;
  if (count < 0.04f * (float)w * (float)h || count < 0.6f * (float)bw * (float)bh)
    return false;
  *out = (struct overlay_vp){(float)minX / w, (float)minY / h, (float)bw / w, (float)bh / h};
  return true;
}

static struct overlay_box fit(float aspect, struct overlay_box a) {
  if (aspect <= 0 || a.w <= 0 || a.h <= 0)
    return a;
  if (a.w / a.h > aspect) {
    float w = a.h * aspect;
    return (struct overlay_box){a.x + (a.w - w) / 2, a.y, w, a.h};
  }
  float h = a.w / aspect;
  return (struct overlay_box){a.x, a.y + (a.h - h) / 2, a.w, h};
}
static struct overlay_box snap(struct overlay_box b) {
  float l = roundf(b.x), t = roundf(b.y), r = roundf(b.x + b.w), bt = roundf(b.y + b.h);
  return (struct overlay_box){l, t, r - l, bt - t};
}

bool overlay_layout(int viewW, int viewH, int imgW, int imgH, const struct overlay_vp *window, int gameW, int gameH,
                    bool stretch, int scale, struct overlay_box *overlay, struct overlay_box *game) {
  float vw = (float)viewW, vh = (float)viewH;
  struct overlay_box view = {0, 0, vw, vh};
  if (scale > 0)
    *overlay = (struct overlay_box){floorf((vw - (float)(imgW * scale)) / 2), floorf((vh - (float)(imgH * scale)) / 2),
                                    (float)(imgW * scale), (float)(imgH * scale)};
  else if (imgW <= 0 || imgH <= 0)
    *overlay = view;
  else if (fabsf((float)imgW / (float)imgH / (vw / vh) - 1) <= 0.04f)
    *overlay = view;
  else
    *overlay = fit((float)imgW / (float)imgH, view);
  float ga = (float)gameW / (float)gameH;
  if (!window) {
    *game = snap(stretch ? view : fit(ga, view));
    return false;
  }
  struct overlay_box win = {overlay->x + window->x * overlay->w, overlay->y + window->y * overlay->h,
                            window->w * overlay->w, window->h * overlay->h};
  bool near = fabsf(win.w / win.h / ga - 1) <= 0.04f;
  *game = snap(stretch || near ? win : fit(ga, win));
  return true;
}

/* --- the built-in frames --------------------------------------------------------------------------------------- */

#define STICKER_SAGE 0xFFD6E7CFu
#define STICKER_DOT 0xFFC4DABBu
#define STICKER_INK 0xFF2B3228u
#define STICKER_CREAM 0xFFF7F3E8u
#define BEZEL_BG 0xFF16181Cu
#define BEZEL_SURROUND 0xFF24272Du
#define BEZEL_SHINE 0xFF33373Fu
#define BEZEL_INNER 0xFF0A0B0Du

struct canvas {
  uint32_t *px;
  int w, h;
};
static void cset(struct canvas *c, int x, int y, uint32_t col) {
  if (x >= 0 && x < c->w && y >= 0 && y < c->h)
    c->px[y * c->w + x] = col;
}
static void cfill(struct canvas *c, int x, int y, int fw, int fh, uint32_t col) {
  for (int yy = y < 0 ? 0 : y; yy < c->h && yy < y + fh; yy++)
    for (int xx = x < 0 ? 0 : x; xx < c->w && xx < x + fw; xx++)
      c->px[yy * c->w + xx] = col;
}
/* A rectangle with pixel-stepped corners of radius R. */
static void cround(struct canvas *c, int x, int y, int rw, int rh, int r, uint32_t col) {
  int m = rw < rh ? rw : rh;
  int rr = r < m / 2 ? r : m / 2;
  for (int row = 0; row < rh; row++) {
    int fromEdge = row < rh - 1 - row ? row : rh - 1 - row;
    int inset = 0;
    if (fromEdge < rr) {
      float d = (float)rr - (float)fromEdge - 0.5f;
      inset = (int)floorf((float)rr - sqrtf((float)(rr * rr) - d * d) + 0.5f);
    }
    cfill(c, x + inset, y + row, rw - 2 * inset, 1, col);
  }
}

bool overlay_builtin(int style, int viewW, int viewH, int gameW, int gameH, struct overlay_frame *out) {
  memset(out, 0, sizeof *out);
  int s1 = viewW / (gameW + 16), s2 = viewH / (gameH + 8);
  int s = s1 < s2 ? s1 : s2;
  if (s < 1)
    s = 1;
  int w = (viewW + s - 1) / s, h = (viewH + s - 1) / s;
  if (w < gameW + 2)
    w = gameW + 2;
  if (h < gameH + 2)
    h = gameH + 2;
  int gx = (w - gameW) / 2, gy = (h - gameH) / 2;
  struct canvas c = {calloc((size_t)w * (size_t)h, sizeof(uint32_t)), w, h};
  if (!c.px)
    return false;
  int margin = gx < gy ? gx : gy;
  int b = margin - 1;
  b = b < 1 ? 1 : b > 5 ? 5 : b;
  if (style == OVERLAY_STICKER) {
    // STICKER's sage ground with a soft dot grid, a cream card round the screen, a thick ink outline and a hard
    // shadow down and right, as the look's own cards are.
    cfill(&c, 0, 0, w, h, STICKER_SAGE);
    for (int y = (gy % 6) - 3; y < h; y += 6)
      for (int x = (gx % 6) - 3; x < w; x += 6)
        cset(&c, x, y, STICKER_DOT);
    cround(&c, gx - b + 2, gy - b + 2, gameW + 2 * b, gameH + 2 * b, b + 2, STICKER_INK);
    cround(&c, gx - b, gy - b, gameW + 2 * b, gameH + 2 * b, b + 2, STICKER_INK);
    cround(&c, gx - b + 1, gy - b + 1, gameW + 2 * b - 2, gameH + 2 * b - 2, b + 1, STICKER_CREAM);
    if (b > 1)
      cfill(&c, gx - 1, gy - 1, gameW + 2, gameH + 2, STICKER_INK);
  } else {
    cfill(&c, 0, 0, w, h, BEZEL_BG);
    cround(&c, gx - b, gy - b, gameW + 2 * b, gameH + 2 * b, b + 2, BEZEL_SURROUND);
    cfill(&c, gx + 2, gy - b + 1, gameW - 4, 1, BEZEL_SHINE);
    if (b > 1)
      cfill(&c, gx - 1, gy - 1, gameW + 2, gameH + 2, BEZEL_INNER);
  }
  // The game's own rectangle is see-through: it shows from under the frame.
  cfill(&c, gx, gy, gameW, gameH, 0);
  *out = (struct overlay_frame){c.px, w, h, s, {(float)gx / w, (float)gy / h, (float)gameW / w, (float)gameH / h}};
  return true;
}

/* --- the store ------------------------------------------------------------------------------------------------- */

static bool png_size(const char *path, int *w, int *h) {
  FILE *f = fopen(path, "rb");
  unsigned char head[24];
  bool ok = f && fread(head, 1, 24, f) == 24 && !memcmp(head, "\x89PNG\r\n\x1a\n", 8) && !memcmp(head + 12, "IHDR", 4);
  if (f)
    fclose(f);
  if (!ok)
    return false;
  *w = head[16] << 24 | head[17] << 16 | head[18] << 8 | head[19];
  *h = head[20] << 24 | head[21] << 16 | head[22] << 8 | head[23];
  return *w > 0 && *h > 0;
}
static bool ends_with(const char *s, const char *tail) {
  size_t a = strlen(s), b = strlen(tail);
  if (a < b)
    return false;
  for (size_t i = 0; i < b; i++)
    if (tolower((unsigned char)s[a - b + i]) != tolower((unsigned char)tail[i]))
      return false;
  return true;
}
static char *read_text(const char *path, size_t limit) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  char *t = malloc(limit + 1);
  size_t n = t ? fread(t, 1, limit, f) : 0;
  fclose(f);
  if (t)
    t[n] = 0;
  return t;
}

struct names {
  char name[OVERLAY_MAX * 2][96];
  int n;
};
static void collect(const char *name, void *user) {
  struct names *ns = user;
  if (ns->n < OVERLAY_MAX * 2 && strlen(name) < sizeof ns->name[0] && name[0] != '.')
    snprintf(ns->name[ns->n++], sizeof ns->name[0], "%s", name);
}
static int cmp_name(const void *a, const void *b) {
  const char *x = a, *y = b;
  for (; *x && tolower((unsigned char)*x) == tolower((unsigned char)*y); x++, y++)
    ;
  return tolower((unsigned char)*x) - tolower((unsigned char)*y);
}

/* The .cfg a folder holds: overlay.cfg, else its first. */
static bool folder_cfg(const char *dir, char *out, size_t size) {
  snprintf(out, size, "%s/overlay.cfg", dir);
  if (pocket_exists(out))
    return true;
  struct names *ns = calloc(1, sizeof *ns);
  if (!ns)
    return false;
  pocket_list_dir(dir, collect, ns);
  qsort(ns->name, (size_t)ns->n, sizeof ns->name[0], cmp_name);
  bool found = false;
  for (int i = 0; i < ns->n && !found; i++)
    if (ends_with(ns->name[i], ".cfg")) {
      snprintf(out, size, "%s/%s", dir, ns->name[i]);
      found = true;
    }
  free(ns);
  return found;
}

bool overlay_get(const char *root, const char *id, struct overlay_entry *out) {
  memset(out, 0, sizeof *out);
  if (!id || !*id || strstr(id, "..") || strchr(id, '/') || strchr(id, '\\'))
    return false;
  char path[1400];
  snprintf(path, sizeof path, "%s/overlays/%s", root, id);
  snprintf(out->id, sizeof out->id, "%s", id);
  snprintf(out->name, sizeof out->name, "%s", id);
  if (ends_with(id, ".png") && !pocket_is_dir(path)) {
    struct overlay_layer *l = &out->layer[0];
    if (!join(l->image, sizeof l->image, NULL, path) || !png_size(path, &l->w, &l->h))
      return false;
    out->name[strlen(out->name) - 4] = 0;
    out->layers = 1;
    return true;
  }
  char cfg[1500];
  if (!pocket_is_dir(path) || !folder_cfg(path, cfg, sizeof cfg))
    return false;
  char *text = read_text(cfg, 64 * 1024);
  if (!text)
    return false;
  struct overlay_layer layers[OVERLAY_LAYERS];
  int n = overlay_cfg_parse(text, layers, OVERLAY_LAYERS);
  char name[96];
  if (cfg_value(text, "pokedaisy_name", name, sizeof name) && *name)
    snprintf(out->name, sizeof out->name, "%s", name);
  free(text);
  for (int i = 0; i < n; i++) {
    if (strstr(layers[i].image, "..") || layers[i].image[0] == '/')
      continue;
    struct overlay_layer *l = &out->layer[out->layers];
    *l = layers[i];
    if (join(l->image, sizeof l->image, path, layers[i].image) && png_size(l->image, &l->w, &l->h))
      out->layers++;
  }
  return out->layers > 0;
}

int overlay_list(const char *root, struct overlay_entry *out, int max) {
  char dir[1100];
  snprintf(dir, sizeof dir, "%s/overlays", root);
  struct names *ns = calloc(1, sizeof *ns);
  if (!ns)
    return 0;
  pocket_list_dir(dir, collect, ns);
  qsort(ns->name, (size_t)ns->n, sizeof ns->name[0], cmp_name);
  int n = 0;
  for (int i = 0; i < ns->n && n < max; i++)
    if (overlay_get(root, ns->name[i], &out[n]))
      n++;
  free(ns);
  return n;
}

static bool copy_file(const char *from, const char *to) {
  FILE *a = fopen(from, "rb");
  if (!a)
    return false;
  FILE *b = fopen(to, "wb");
  bool ok = b != NULL;
  char buf[65536];
  size_t n;
  while (ok && (n = fread(buf, 1, sizeof buf, a)) > 0)
    ok = fwrite(buf, 1, n, b) == n;
  fclose(a);
  if (b)
    ok = fclose(b) == 0 && ok;
  return ok;
}

/* A folder name from a file's: lower case letters, digits, dots and dashes; a number added while it's taken. */
static void new_id(const char *root, const char *file, char *id, size_t size) {
  const char *leaf = file;
  for (const char *c = file; *c; c++)
    if (*c == '/' || *c == '\\')
      leaf = c + 1;
  char base[64];
  size_t n = 0;
  bool dash = false;
  for (const char *c = leaf; *c && *c != '.' && n < 48; c++) {
    char ch = (char)tolower((unsigned char)*c);
    if (isalnum((unsigned char)ch) || ch == '-') {
      base[n++] = ch;
      dash = false;
    } else if (!dash && n) {
      base[n++] = '-';
      dash = true;
    }
  }
  while (n && base[n - 1] == '-')
    n--;
  base[n] = 0;
  if (!n)
    snprintf(base, sizeof base, "overlay");
  char path[1300];
  snprintf(id, size, "%s", base);
  for (int k = 2;; k++) {
    snprintf(path, sizeof path, "%s/overlays/%s", root, id);
    if (!pocket_exists(path))
      break;
    snprintf(id, size, "%s-%d", base, k);
  }
}

bool overlay_import(const char *root, const char *path, char *id, size_t idSize, char *why, size_t whySize) {
  char dir[1300], to[1500];
  bool cfg = ends_with(path, ".cfg"), png = ends_with(path, ".png");
  int w, h;
  if (png && !png_size(path, &w, &h))
    png = false;
  if (!cfg && !png) {
    snprintf(why, whySize, "That isn't an overlay: pick a RetroArch .cfg or a .png (unzip a pack first).");
    return false;
  }
  struct overlay_layer layers[OVERLAY_LAYERS];
  int n = 0;
  char from[OVERLAY_LAYERS][1400];
  if (cfg) {
    char *text = read_text(path, 64 * 1024);
    n = text ? overlay_cfg_parse(text, layers, OVERLAY_LAYERS) : 0;
    free(text);
    snprintf(dir, sizeof dir, "%s", path);
    char *slash = strrchr(dir, '/'), *back = strrchr(dir, '\\');
    if (back && (!slash || back > slash))
      slash = back;
    if (slash)
      *slash = 0;
    else
      snprintf(dir, sizeof dir, ".");
    int k = 0;
    for (int i = 0; i < n; i++) {
      if (join(from[k], sizeof from[k], dir, layers[i].image) && png_size(from[k], &w, &h))
        layers[k++] = layers[i];
    }
    if (!k) {
      snprintf(why, whySize, "The .cfg's pictures aren't beside it%s%.60s. Put them there and try again.",
               n ? ": " : "", n ? layers[0].image : "");
      return false;
    }
    n = k;
  } else {
    memset(&layers[0], 0, sizeof layers[0]);
    snprintf(from[0], sizeof from[0], "%s", path);
    n = 1;
  }
  new_id(root, path, id, idSize);
  snprintf(dir, sizeof dir, "%s/overlays", root);
  pocket_mkdir(dir);
  snprintf(dir, sizeof dir, "%s/overlays/%s", root, id);
  if (!pocket_mkdir(dir)) {
    snprintf(why, whySize, "Couldn't make its folder in the data folder.");
    return false;
  }
  // Our own copy: the images flat beside an overlay.cfg, as the app keeps them.
  char text[8192];
  const char *leaf = path;
  for (const char *c = path; *c; c++)
    if (*c == '/' || *c == '\\')
      leaf = c + 1;
  char name[96];
  snprintf(name, sizeof name, "%.*s", (int)(strrchr(leaf, '.') ? strrchr(leaf, '.') - leaf : (long)strlen(leaf)), leaf);
  for (char *c = name; *c; c++)
    if (*c == '"' || *c == '_')
      *c = *c == '_' ? ' ' : '\'';
  size_t at = (size_t)snprintf(text, sizeof text,
                               "# Imported by Ropeaway (RetroArch overlay format).\npokedaisy_name = \"%s\"\noverlays = %d\n",
                               name, n);
  for (int i = 0; i < n; i++) {
    snprintf(to, sizeof to, "%s/%d.png", dir, i);
    if (!copy_file(from[i], to)) {
      snprintf(why, whySize, "Couldn't copy its picture into the data folder.");
      overlay_remove(root, id);
      return false;
    }
    at += (size_t)snprintf(text + at, sizeof text - at, "overlay%d_overlay = \"%d.png\"\noverlay%d_full_screen = true\n"
                                                         "overlay%d_descs = 0\n",
                           i, i, i, i);
    if (layers[i].hasViewport && at < sizeof text)
      at += (size_t)snprintf(text + at, sizeof text - at, "overlay%d_viewport = \"%g,%g,%g,%g\"\n", i,
                             (double)layers[i].viewport.x, (double)layers[i].viewport.y, (double)layers[i].viewport.w,
                             (double)layers[i].viewport.h);
  }
  snprintf(to, sizeof to, "%s/overlay.cfg", dir);
  FILE *f = fopen(to, "wb");
  bool ok = f && fputs(text, f) >= 0;
  if (f)
    ok = fclose(f) == 0 && ok;
  if (!ok) {
    snprintf(why, whySize, "Couldn't write it into the data folder.");
    overlay_remove(root, id);
  }
  return ok;
}

static void remove_each(const char *name, void *user) {
  char path[1500];
  snprintf(path, sizeof path, "%s/%s", (const char *)user, name);
  pocket_remove(path);
}
bool overlay_remove(const char *root, const char *id) {
  if (!id || !*id || strstr(id, "..") || strchr(id, '/') || strchr(id, '\\'))
    return false;
  char path[1300];
  snprintf(path, sizeof path, "%s/overlays/%s", root, id);
  if (!pocket_is_dir(path))
    return pocket_remove(path);
  pocket_list_dir(path, remove_each, path);
  return pocket_rmdir(path);
}

const char *overlay_label(const char *root, const char *key, char *buf, size_t size) {
  if (!key || !*key)
    return "NONE";
  if (!strcmp(key, "STICKER") || !strcmp(key, "BEZEL"))
    return key;
  struct overlay_entry e;
  if (!strncmp(key, "user:", 5) && overlay_get(root, key + 5, &e)) {
    snprintf(buf, size, "%s", e.name);
    for (char *c = buf; *c; c++)
      *c = (char)toupper((unsigned char)*c);
    return buf;
  }
  return "NONE";
}
