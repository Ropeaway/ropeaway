/* GPL-3.0, see ../NOTICE. MY LOOK's own fonts (my_fonts.h): a font file is checked before it's kept (and a damaged
 * one turned away before stb_truetype reads it), kept one file a name, and drawn as the app's 1-bit letters with Pixel
 * Operator's capitals and baseline: Pixel Operator's own TTF comes out pixel for pixel as the built-in font. */
#include "my_fonts.h"
#include "pd_canvas.h"
#include "pd_settings.h"
#include "pd_ui.h"
#include "pocket_os.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static unsigned char *read_file(const char *path, size_t *n) {
  FILE *f = fopen(path, "rb");
  assert(f);
  fseek(f, 0, SEEK_END);
  long size = ftell(f);
  fseek(f, 0, SEEK_SET);
  unsigned char *b = malloc((size_t)size);
  assert(b && fread(b, 1, (size_t)size, f) == (size_t)size);
  fclose(f);
  *n = (size_t)size;
  return b;
}
static void write_bytes(const char *path, const void *b, size_t n) {
  FILE *f = fopen(path, "wb");
  assert(f && fwrite(b, 1, n, f) == n);
  fclose(f);
}

static unsigned u16(const unsigned char *b, size_t at) { return (unsigned)b[at] << 8 | b[at + 1]; }
static uint32_t u32(const unsigned char *b, size_t at) {
  return (uint32_t)b[at] << 24 | (uint32_t)b[at + 1] << 16 | (uint32_t)b[at + 2] << 8 | b[at + 3];
}
static void put16(unsigned char *b, size_t at, unsigned v) {
  b[at] = (unsigned char)(v >> 8);
  b[at + 1] = (unsigned char)v;
}
static size_t table(const unsigned char *b, const char *tag, size_t *len) {
  for (unsigned i = 0; i < u16(b, 4); i++)
    if (!memcmp(b + 12 + i * 16, tag, 4)) {
      *len = u32(b, 12 + i * 16 + 12);
      return u32(b, 12 + i * 16 + 8);
    }
  assert(!"no such table");
  return 0;
}
// Glyph G's place in glyf (a TTF with short or long loca).
static size_t glyph_at(const unsigned char *b, unsigned g, size_t *len) {
  size_t headLen, locaLen, glyfLen;
  size_t head = table(b, "head", &headLen), loca = table(b, "loca", &locaLen), glyf = table(b, "glyf", &glyfLen);
  bool longLoca = u16(b, head + 50) != 0;
  size_t a = longLoca ? u32(b, loca + g * 4) : (size_t)u16(b, loca + g * 2) * 2;
  size_t z = longLoca ? u32(b, loca + g * 4 + 4) : (size_t)u16(b, loca + g * 2 + 2) * 2;
  *len = z - a;
  return glyf + a;
}

static const struct pd_glyph *builtin(uint32_t cp) {
  for (int i = 0; i < pd_font_glyph_count; i++)
    if (pd_font_glyphs[i].codepoint == cp)
      return &pd_font_glyphs[i];
  return NULL;
}

static void test_glyphs(void) {
  size_t n;
  unsigned char *pixel = read_file(FONTS_DIR "/PixelOperator.ttf", &n);
  assert(!my_font_problem(pixel, n) && !strcmp(my_font_kind(pixel, n), ".ttf"));
  struct pd_glyph *g = malloc(sizeof *g * (size_t)pd_font_glyph_count);
  int count = my_font_glyphs(pixel, n, g);
  assert(count > 140);
  for (int i = 0; i < count; i++) { // pixel for pixel the built-in font
    const struct pd_glyph *b = builtin(g[i].codepoint);
    assert(b && b->advance == g[i].advance && !memcmp(b->rows, g[i].rows, sizeof b->rows));
  }

  // A smooth font: its capitals 9 pixels tall on the same baseline, its letters its own.
  size_t sn;
  unsigned char *smooth = read_file(FONTS_DIR "/AtkinsonHyperlegible-Bold.ttf", &sn);
  assert(!my_font_problem(smooth, sn));
  int sc = my_font_glyphs(smooth, sn, g);
  assert(sc > 140);
  const struct pd_glyph *h = NULL;
  for (int i = 0; i < sc; i++)
    if (g[i].codepoint == 'H')
      h = &g[i];
  assert(h);
  int top = -1, bottom = -1;
  for (int r = 0; r < PD_FONT_HEIGHT; r++)
    if (h->rows[r]) {
      if (top < 0)
        top = r;
      bottom = r;
    }
  assert(bottom == MY_FONT_BASELINE - 1 && bottom - top + 1 == MY_FONT_CAP);
  assert(memcmp(h->rows, builtin('H')->rows, sizeof h->rows)); // not Pixel Operator's

  // Worn: the app's text draws in it, and Pixel Operator's comes back.
  pd_font_app(g, sc);
  assert(pd_font_glyph('H') == h && pd_text_width("H") == h->advance);
  pd_font_app(NULL, 0);
  assert(pd_font_glyph('H') == builtin('H'));
  free(g);
  free(smooth);
  free(pixel);
}

static void test_damaged(void) {
  size_t n;
  unsigned char *good = read_file(FONTS_DIR "/PixelOperator.ttf", &n);
  unsigned char *b = malloc(n);
  struct pd_glyph *g = malloc(sizeof *g * (size_t)pd_font_glyph_count);

  assert(strstr(my_font_problem((const unsigned char *)"not a font at all", 17), "TTF or OTF only"));
  assert(strstr(my_font_problem((const unsigned char *)"wOFF0000000000000", 17), "TTF or OTF only"));
  assert(strstr(my_font_problem(good, 200), "damaged")); // cut short: its tables run past the end
  assert(my_font_glyphs(good, 200, g) == 0);

  // A table pointing past the end.
  memcpy(b, good, n);
  b[12 + 12] = 0x7F;
  assert(strstr(my_font_problem(b, n), "damaged"));

  // head's magic number wrong.
  memcpy(b, good, n);
  size_t len, head = table(b, "head", &len);
  b[head + 12] ^= 0xFF;
  assert(strstr(my_font_problem(b, n), "damaged"));

  // loca going backwards.
  memcpy(b, good, n);
  size_t locaLen, loca = table(b, "loca", &locaLen);
  bool longLoca = u16(b, head + 50) != 0;
  assert(!longLoca); // PixelOperator.ttf: short offsets
  put16(b, loca + 2 * 40, u16(b, loca + 2 * 39) - 1);
  assert(strstr(my_font_problem(b, n), "damaged"));

  // A glyph made of itself (a composite that loops) and one whose points run past its bytes: turned away, never drawn.
  unsigned target = 0;
  size_t at = 0, glen = 0;
  for (unsigned i = 1; i < 300 && !target; i++) {
    at = glyph_at(good, i, &glen);
    if (glen >= 20)
      target = i;
  }
  assert(target);
  memcpy(b, good, n);
  put16(b, at, 0xFFFF);      // numberOfContours -1: a composite
  put16(b, at + 10, 0x0000); // flags: byte args, no more parts
  put16(b, at + 12, target); // ... and the part is itself
  assert(strstr(my_font_problem(b, n), "damaged") && my_font_glyphs(b, n, g) == 0);
  memcpy(b, good, n);
  put16(b, at, 1);             // one contour...
  put16(b, at + 10, 0x7FFF);   // ... of 32768 points
  assert(strstr(my_font_problem(b, n), "damaged"));

  // No outlines at all.
  memcpy(b, good, n);
  size_t glyfLen;
  for (unsigned i = 0; i < u16(b, 4); i++)
    if (!memcmp(b + 12 + i * 16, "glyf", 4))
      memcpy(b + 12 + i * 16, "gly_", 4);
  (void)table(good, "glyf", &glyfLen);
  assert(strstr(my_font_problem(b, n), "no letters"));

  free(g);
  free(b);
  free(good);
}

static void test_names(void) {
  char out[MY_FONT_NAME + 1];
  my_font_name("my-font_2.ttf", out, sizeof out);
  assert(!strcmp(out, "MY FONT 2"));
  my_font_name("__x.otf", out, sizeof out);
  assert(!strcmp(out, "X"));
  my_font_name("abcdefghijklmnopqrstuvwxyz.ttf", out, sizeof out);
  assert(!strcmp(out, "ABCDEFGHIJKLMNOPQRSTUVWX"));
}

static void test_store(void) {
  char root[160];
  snprintf(root, sizeof root, "%s/pd-myfonts-XXXXXX", pocket_temp_root());
  assert(pocket_mkdtemp(root));
  char src[1100], bad[1100], path[1200], file[64], err[96] = "";
  assert(my_fonts_load(root) == 0 && !my_fonts_count());

  // Turned away with the reason, and nothing kept.
  snprintf(bad, sizeof bad, "%s/notes.ttf", root);
  write_bytes(bad, "not a font, only words", 22);
  assert(!my_fonts_add(root, bad, file, sizeof file, err, sizeof err) && strstr(err, "TTF or OTF only"));
  assert(!my_fonts_add(root, "/nonexistent/x.ttf", file, sizeof file, err, sizeof err));
  write_bytes(bad, "", 0);
  assert(!my_fonts_add(root, bad, file, sizeof file, err, sizeof err) && strstr(err, "empty"));
  assert(my_fonts_load(root) == 0);

  // Kept by its name, its kind by its bytes (an OTF name on a TrueType file).
  size_t n;
  unsigned char *b = read_file(FONTS_DIR "/AtkinsonHyperlegible-Bold.ttf", &n);
  snprintf(src, sizeof src, "%s/My Font!.otf", root);
  write_bytes(src, b, n);
  assert(my_fonts_add(root, src, file, sizeof file, err, sizeof err));
  assert(!strcmp(file, "My Font.ttf") && my_fonts_count() == 1 && !strcmp(my_fonts_at(0)->name, "MY FONT"));
  snprintf(path, sizeof path, "%s/look/fonts/My Font.ttf", root);
  assert(pocket_exists(path));

  // Worn: its letters are the app's; a font not kept, or a path, is not worn.
  assert(my_fonts_wear(root, "My Font.ttf") && !strcmp(my_fonts_worn(), "My Font.ttf"));
  const struct pd_glyph *h = pd_font_glyph('H');
  assert(h != builtin('H'));
  assert(my_fonts_wear(root, "My Font.ttf") && pd_font_glyph('H') == h); // not read again
  assert(!my_fonts_wear(root, "../My Font.ttf") && pd_font_glyph('H') == builtin('H') && !*my_fonts_worn());
  assert(!my_fonts_wear(root, "gone.ttf"));
  assert(my_fonts_wear(root, "My Font.ttf"));

  // The same name again replaces it, and the font worn is read again.
  free(b);
  b = read_file(FONTS_DIR "/PixelOperator.ttf", &n);
  write_bytes(src, b, n);
  assert(my_fonts_add(root, src, file, sizeof file, err, sizeof err) && my_fonts_count() == 1);
  assert(!strcmp(my_fonts_worn(), "My Font.ttf") && !memcmp(pd_font_glyph('H')->rows, builtin('H')->rows, 32));

  // At most MY_FONTS_MAX.
  for (int i = 2; my_fonts_count() < MY_FONTS_MAX; i++) {
    snprintf(src, sizeof src, "%s/font %d.ttf", root, i);
    write_bytes(src, b, n);
    assert(my_fonts_add(root, src, file, sizeof file, err, sizeof err));
  }
  snprintf(src, sizeof src, "%s/one more.ttf", root);
  write_bytes(src, b, n);
  assert(!my_fonts_add(root, src, file, sizeof file, err, sizeof err) && strstr(err, "remove one first"));
  remove(src);
  snprintf(src, sizeof src, "%s/font 2.ttf", root); // ... but one kept already can be replaced
  assert(my_fonts_add(root, src, file, sizeof file, err, sizeof err));

  // Removed: the file goes, and the font worn with it (Pixel Operator again).
  assert(my_fonts_remove(root, "My Font.ttf") && !*my_fonts_worn() && pd_font_glyph('H') == builtin('H'));
  assert(!my_fonts_remove(root, "My Font.ttf") && !my_fonts_remove(root, "../x.ttf"));
  assert(my_fonts_count() == MY_FONTS_MAX - 1);

  // FONT TYPE survives a save; a path is never read back as one.
  struct pd_settings st, back;
  pd_settings_defaults(&st);
  assert(!*st.font);
  snprintf(st.font, sizeof st.font, "font 2.ttf");
  snprintf(path, sizeof path, "%s/settings.ini", root);
  assert(pd_settings_save(&st, path) && pd_settings_load(&back, path) && !strcmp(back.font, "font 2.ttf"));
  write_bytes(path, "font=../../x.ttf\n", 17);
  assert(pd_settings_load(&back, path) && !*back.font);
  remove(path);

  // Cleaned up: nothing left behind (no .part).
  while (my_fonts_count())
    assert(my_fonts_remove(root, my_fonts_at(0)->file));
  for (int i = 2; i <= MY_FONTS_MAX; i++) {
    snprintf(src, sizeof src, "%s/font %d.ttf", root, i);
    remove(src);
  }
  snprintf(src, sizeof src, "%s/My Font!.otf", root);
  remove(src), remove(bad);
  snprintf(path, sizeof path, "%s/look/fonts", root);
  assert(rmdir(path) == 0);
  snprintf(path, sizeof path, "%s/look", root);
  assert(rmdir(path) == 0);
  assert(rmdir(root) == 0);
  free(b);
}

int main(void) {
  test_glyphs();
  test_damaged();
  test_names();
  test_store();
  puts("my fonts: ok");
  return 0;
}
