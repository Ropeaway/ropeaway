/* GPL-3.0, see ../NOTICE. MY LOOK's pictures (my_look.h). */
#include "my_look.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pocket_os.h"

// stb_image's implementation is boxart.c's (PNG, JPEG, GIF, BMP).
#define STBI_NO_STDIO_FAILURE_STRINGS
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "../third_party/stb/stb_image.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

static const char *const BASES[PD_LOOK_SLOTS] = {"app-background", "companion-background", "bar-left", "bar-right"};
static const char *const LABELS[PD_LOOK_SLOTS] = {"APP BACKGROUND", "COMPANION BACKGROUND", "LEFT BAR", "RIGHT BAR"};
// The kinds a picture is kept as, by its first bytes.
enum { KIND_NONE = -1, KIND_PNG, KIND_JPEG, KIND_GIF, KIND_BMP, KINDS };
static const char *const EXTENSIONS[KINDS] = {".png", ".jpg", ".gif", ".bmp"};

static struct {
  char root[1024];
  bool listed;
  unsigned pictures;
  int kind[PD_LOOK_SLOTS];
  struct pd_picture pic[PD_LOOK_SLOTS];
  uint32_t *px[PD_LOOK_SLOTS];
  bool tried[PD_LOOK_SLOTS]; // decoded already (or failed): not read again until it changes
  unsigned gen;
} look;

const char *my_look_base(int slot) { return slot >= 0 && slot < PD_LOOK_SLOTS ? BASES[slot] : ""; }
const char *my_look_label(int slot) { return slot >= 0 && slot < PD_LOOK_SLOTS ? LABELS[slot] : ""; }

static int kind_of(const unsigned char *b, size_t n) {
  if (n < 12)
    return KIND_NONE;
  if (!memcmp(b, "\x89PNG\r\n\x1a\n", 8))
    return KIND_PNG;
  if (b[0] == 0xFF && b[1] == 0xD8 && b[2] == 0xFF)
    return KIND_JPEG;
  if (!memcmp(b, "GIF8", 4))
    return KIND_GIF;
  if (b[0] == 'B' && b[1] == 'M')
    return KIND_BMP;
  return KIND_NONE;
}

static void drop_slot(int slot) {
  free(look.px[slot]);
  look.px[slot] = NULL;
  memset(&look.pic[slot], 0, sizeof look.pic[slot]);
  look.tried[slot] = false;
}

void my_look_forget(void) {
  for (int i = 0; i < PD_LOOK_SLOTS; i++)
    drop_slot(i);
  look.listed = false;
  look.root[0] = 0;
}

static void folder(const char *root, char *out, size_t size) { snprintf(out, size, "%s/look", root); }

static void file_for(const char *root, int slot, int kind, char *out, size_t size) {
  snprintf(out, size, "%s/look/%s%s", root, BASES[slot], EXTENSIONS[kind]);
}

// The folder as it stands: which slots have a picture, and of which kind.
static void list(const char *root) {
  if (look.listed && !strcmp(look.root, root))
    return;
  my_look_forget();
  snprintf(look.root, sizeof look.root, "%s", root);
  look.listed = true;
  look.pictures = 0;
  for (int s = 0; s < PD_LOOK_SLOTS; s++) {
    look.kind[s] = KIND_NONE;
    for (int k = 0; k < KINDS; k++) {
      char path[1200];
      file_for(root, s, k, path, sizeof path);
      if (pocket_exists(path)) {
        look.kind[s] = k;
        look.pictures |= 1u << s;
        break;
      }
    }
  }
}

unsigned my_look_pictures(const char *root) {
  list(root);
  return look.pictures;
}

static void reason(char *err, size_t n, const char *text) {
  if (err && n)
    snprintf(err, n, "%s", text);
}

bool my_look_add(const char *root, int slot, const char *source, char *err, size_t errSize) {
  if (slot < 0 || slot >= PD_LOOK_SLOTS || !source || !*source) {
    reason(err, errSize, "Nothing to use");
    return false;
  }
  list(root);
  long long size = pocket_file_size(source);
  if (size < 0) {
    reason(err, errSize, "Couldn't read that file");
    return false;
  }
  if (size == 0) {
    reason(err, errSize, "That file is empty");
    return false;
  }
  if (size > MY_LOOK_PICTURE_BYTES) {
    reason(err, errSize, "That picture is too big (40 MB at most)");
    return false;
  }
  FILE *f = fopen(source, "rb");
  if (!f) {
    reason(err, errSize, "Couldn't read that file");
    return false;
  }
  unsigned char *bytes = malloc((size_t)size);
  size_t got = bytes ? fread(bytes, 1, (size_t)size, f) : 0;
  fclose(f);
  if (!bytes || got != (size_t)size) {
    free(bytes);
    reason(err, errSize, "Couldn't read that file");
    return false;
  }
  // The kind by its bytes, never its name; then its sides, before a pixel is decoded.
  int kind = kind_of(bytes, got);
  int w = 0, h = 0, comp = 0;
  if (kind == KIND_NONE || !stbi_info_from_memory(bytes, (int)got, &w, &h, &comp)) {
    free(bytes);
    reason(err, errSize, "Not a picture: PNG, JPEG, GIF or BMP");
    return false;
  }
  if (w < MY_LOOK_MIN_SIDE || h < MY_LOOK_MIN_SIDE) {
    free(bytes);
    reason(err, errSize, "That picture is too small (16 pixels at least)");
    return false;
  }
  if (w > MY_LOOK_MAX_SIDE || h > MY_LOOK_MAX_SIDE || (long)w * h > MY_LOOK_MAX_PIXELS) {
    free(bytes);
    reason(err, errSize, "That picture is too large (8192 pixels a side at most)");
    return false;
  }
  // It has to decode, too: a cut-off file is turned away here, not on screen.
  unsigned char *px = stbi_load_from_memory(bytes, (int)got, &w, &h, &comp, 3);
  if (!px) {
    free(bytes);
    reason(err, errSize, "Not a picture: PNG, JPEG, GIF or BMP");
    return false;
  }
  stbi_image_free(px);
  char dir[1100], path[1200], tmp[1210];
  folder(root, dir, sizeof dir);
  if (!pocket_mkdir(root) || !pocket_mkdir(dir)) {
    free(bytes);
    reason(err, errSize, "Couldn't make the look folder");
    return false;
  }
  file_for(root, slot, kind, path, sizeof path);
  snprintf(tmp, sizeof tmp, "%s.part", path);
  FILE *o = fopen(tmp, "wb");
  bool ok = o && fwrite(bytes, 1, got, o) == got;
  if (o && fclose(o) != 0)
    ok = false;
  free(bytes);
  if (!ok || !pocket_replace(tmp, path)) {
    pocket_remove(tmp);
    reason(err, errSize, "Couldn't keep that picture");
    return false;
  }
  // One file a slot: the kind kept before goes.
  for (int k = 0; k < KINDS; k++) {
    if (k == kind)
      continue;
    char old[1200];
    file_for(root, slot, k, old, sizeof old);
    if (pocket_exists(old))
      pocket_remove(old);
  }
  drop_slot(slot);
  look.kind[slot] = kind;
  look.pictures |= 1u << slot;
  return true;
}

bool my_look_remove(const char *root, int slot) {
  if (slot < 0 || slot >= PD_LOOK_SLOTS)
    return false;
  list(root);
  bool had = false;
  for (int k = 0; k < KINDS; k++) {
    char path[1200];
    file_for(root, slot, k, path, sizeof path);
    if (pocket_exists(path))
      had = pocket_remove(path) || had;
  }
  drop_slot(slot);
  look.kind[slot] = KIND_NONE;
  look.pictures &= ~(1u << slot);
  return had;
}

const struct pd_picture *my_look_get(const char *root, int slot) {
  if (slot < 0 || slot >= PD_LOOK_SLOTS)
    return NULL;
  list(root);
  if (look.kind[slot] == KIND_NONE)
    return NULL;
  if (look.px[slot])
    return &look.pic[slot];
  if (look.tried[slot])
    return NULL;
  look.tried[slot] = true;
  char path[1200];
  file_for(root, slot, look.kind[slot], path, sizeof path);
  long long size = pocket_file_size(path);
  if (size <= 0 || size > MY_LOOK_PICTURE_BYTES)
    return NULL;
  int w = 0, h = 0, comp = 0;
  if (!stbi_info(path, &w, &h, &comp) || w < MY_LOOK_MIN_SIDE || h < MY_LOOK_MIN_SIDE || w > MY_LOOK_MAX_SIDE ||
      h > MY_LOOK_MAX_SIDE || (long)w * h > MY_LOOK_MAX_PIXELS)
    return NULL;
  unsigned char *rgb = stbi_load(path, &w, &h, &comp, 3);
  if (!rgb)
    return NULL;
  // Kept at most MY_LOOK_KEPT_SIDE a side (each kept pixel the mean of the ones it stands for).
  int big = w > h ? w : h;
  int step = (big + MY_LOOK_KEPT_SIDE - 1) / MY_LOOK_KEPT_SIDE;
  if (step < 1)
    step = 1;
  int kw = w / step, kh = h / step;
  if (kw < 1)
    kw = 1;
  if (kh < 1)
    kh = 1;
  uint32_t *px = malloc((size_t)kw * (size_t)kh * sizeof *px);
  if (!px) {
    stbi_image_free(rgb);
    return NULL;
  }
  for (int y = 0; y < kh; y++)
    for (int x = 0; x < kw; x++) {
      unsigned r = 0, g = 0, b = 0, n = 0;
      for (int yy = y * step; yy < (y + 1) * step && yy < h; yy++)
        for (int xx = x * step; xx < (x + 1) * step && xx < w; xx++) {
          const unsigned char *p = &rgb[((size_t)yy * (size_t)w + (size_t)xx) * 3];
          r += p[0], g += p[1], b += p[2], n++;
        }
      if (!n)
        n = 1;
      px[(size_t)y * (size_t)kw + (size_t)x] = (r / n) << 16 | (g / n) << 8 | (b / n);
    }
  stbi_image_free(rgb);
  look.px[slot] = px;
  look.pic[slot] = (struct pd_picture){kw, kh, px, ++look.gen};
  return &look.pic[slot];
}

const struct pd_picture *my_look_app(const char *root, const struct pd_settings *st) {
  return st->appBackground == PD_LOOK_BG_PICTURE ? my_look_get(root, PD_LOOK_SLOT_APP) : NULL;
}

const struct pd_picture *my_look_companion(const char *root, const struct pd_settings *st) {
  if (st->companionBackground == PD_LOOK_BG_PICTURE)
    return my_look_get(root, PD_LOOK_SLOT_COMPANION);
  if (st->companionBackground == PD_LOOK_BG_SAME_AS_APP)
    return my_look_get(root, PD_LOOK_SLOT_APP);
  return NULL;
}

const struct pd_picture *my_look_bar(const char *root, const struct pd_settings *st, bool right) {
  if (st->sideBars != PD_SIDE_BARS_PICTURES)
    return NULL;
  return my_look_get(root, right ? PD_LOOK_SLOT_RIGHT_BAR : PD_LOOK_SLOT_LEFT_BAR);
}
