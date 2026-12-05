/* GPL-3.0, see ../NOTICE. MY LOOK's own themes (my_themes.h) and the core's side of them (pd_my_themes.c): a theme
 * file is checked before it's kept, names are cleaned and kept free of each other's, at most PD_MY_THEMES are kept,
 * and the core works the look out from the colour and wears it by id. */
#include "my_themes.h"
#include "pd_settings.h"
#include "pd_style.h"
#include "pocket_os.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void write_text(const char *path, const char *text) {
  FILE *f = fopen(path, "wb");
  assert(f);
  fputs(text, f);
  fclose(f);
}

static bool parse(const char *text, struct my_theme *t, char *err) {
  t->spec.id = 1234;
  return my_theme_parse(text, t, err, 96);
}

static void test_parse(void) {
  struct my_theme t;
  char err[96] = "";
  // The README's own example, every field.
  assert(parse("\xEF\xBB\xBF{ \"name\": \"Midnight\", \"color\": \"#3D6FE0\", \"tint\": 0.3, \"darkPage\": true,"
               " \"darkColor\": \"#8FB0FF\", \"page\": \"#101830\", \"glows\": [\"#FF0000\", \"#00FF00\", \"#0000FF\"],"
               " \"gameTint\": \"#E0E8FF\", \"textColor\": \"#203040\", \"darkTextColor\": \"#D0D8E8\","
               " \"secondColor\": \"#E05A3D\", \"fontFile\": \"pixel.ttf\", \"somethingNew\": {\"a\": [1, 2]} }",
               &t, err));
  assert(t.spec.id == 1234 && !strcmp(t.spec.name, "MIDNIGHT") && t.spec.color == 0x3D6FE0 && t.spec.tint == 30);
  assert(t.darkPage && t.hasPage && t.page == 0x101830 && t.glowCount == 3 && t.glows[2] == 0x0000FF);
  assert(t.spec.hasDarkColor && t.spec.darkColor == 0x8FB0FF && t.spec.hasGameTint && t.spec.gameTint == 0xE0E8FF);
  assert(t.spec.hasText && t.spec.text == 0x203040 && t.spec.hasDarkText && t.spec.darkText == 0xD0D8E8);
  assert(t.spec.hasSecond && t.spec.second == 0xE05A3D && !strcmp(t.fontFile, "pixel.ttf"));

  // The least a theme needs; the rest as the app picks.
  assert(parse("{\"name\":\"a\",\"color\":\"3d6fe0\"}", &t, err));
  assert(!strcmp(t.spec.name, "A") && t.spec.color == 0x3D6FE0 && t.spec.tint == 50);
  assert(!t.spec.hasText && !t.spec.hasSecond && !t.spec.hasGameTint && !t.spec.noGameTint && !t.glowCount);
  assert(parse("{\"name\":\"a\",\"color\":\"#FF3D6FE0\",\"gameTint\":null,\"tint\":7}", &t, err));
  assert(t.spec.color == 0x3D6FE0 && t.spec.noGameTint && t.spec.tint == 100); // #AARRGGBB; tint kept to 0-1

  // Turned away, with the reason.
  struct {
    const char *text, *why;
  } bad[] = {{"not json", "isn't JSON"},
             {"{\"name\":\"A\",\"color\":\"#3D6FE0\"", "isn't JSON"},
             {"{\"name\":\"A\",\"color\":\"#3D6FE0\"} more", "isn't JSON"},
             {"{\"color\":\"#3D6FE0\"}", "no name"},
             {"{\"name\":\"|||\",\"color\":\"#3D6FE0\"}", "no name"},
             {"{\"name\":\"A\"}", "no color"},
             {"{\"name\":\"A\",\"color\":\"blue\"}", "\"color\" isn't a color"},
             {"{\"name\":\"A\",\"color\":\"#3D6FE0\",\"secondColor\":\"#12\"}", "\"secondColor\" isn't a color"}};
  for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) {
    t.spec.color = 0xABCDEF;
    assert(!parse(bad[i].text, &t, err));
    assert(strstr(err, bad[i].why));
    assert(t.spec.color == 0xABCDEF); // left as it was
  }
  char *big = malloc(MY_THEME_FILE_BYTES + 64);
  memset(big, ' ', MY_THEME_FILE_BYTES + 32);
  big[MY_THEME_FILE_BYTES + 32] = 0;
  assert(!parse(big, &t, err) && strstr(err, "too big"));
  free(big);

  // Written and read back the same.
  assert(parse("{\"name\":\"Round \\\"trip\\\"\",\"color\":\"#3D6FE0\",\"tint\":0.25,\"darkPage\":true,\"page\":\"#101830\","
               "\"glows\":[\"#FF0000\",\"#00FF00\"],\"gameTint\":null,\"textColor\":\"#203040\","
               "\"secondColor\":\"#E05A3D\",\"fontFile\":\"pixel.ttf\"}",
               &t, err));
  char json[2048];
  my_theme_json(&t, json, sizeof json);
  struct my_theme back;
  assert(parse(json, &back, err));
  assert(!strcmp(back.spec.name, "ROUND \"TRIP\"") && back.spec.tint == 25 && back.darkPage && back.page == 0x101830);
  assert(back.glowCount == 2 && back.spec.noGameTint && back.spec.text == 0x203040 && back.spec.second == 0xE05A3D);
  assert(!strcmp(back.fontFile, "pixel.ttf") && !back.spec.hasDarkColor);
}

static void test_names(void) {
  char out[PD_MY_THEME_NAME + 1];
  assert(my_theme_clean_name("  night|sky\n ", out, sizeof out) && !strcmp(out, "NIGHTSKY"));
  assert(my_theme_clean_name("abcdefghijklmnopqrstuvwxyz", out, sizeof out) && !strcmp(out, "ABCDEFGHIJKLMNOPQRST"));
  assert(!my_theme_clean_name(" | ", out, sizeof out));
  uint32_t c;
  assert(my_theme_color(" #3d6fe0 ", &c) && c == 0x3D6FE0);
  assert(!my_theme_color("#3D6FE", &c) && !my_theme_color("#3D6FEG", &c) && !my_theme_color("", &c));
}

static void test_store(void) {
  char root[160];
  snprintf(root, sizeof root, "%s/pd-mythemes-XXXXXX", pocket_temp_root());
  assert(pocket_mkdtemp(root));
  char err[96] = "", file[1100], path[1200];
  assert(my_themes_load(root) == 0 && pd_my_theme_count() == 0);
  assert(pd_theme_total() == pd_theme_count);

  // CREATE A THEME: "MY THEME", then numbered; kept as theme-<id>.json and handed to the core.
  int a = my_themes_create(root, 0x2E9E4F, err, sizeof err);
  int b = my_themes_create(root, 0xE57A1F, err, sizeof err);
  assert(a == PD_FIRST_MY_THEME && b == a + 1);
  assert(!strcmp(my_themes_find(a)->spec.name, "MY THEME") && !strcmp(my_themes_find(b)->spec.name, "MY THEME 2"));
  snprintf(path, sizeof path, "%s/look/themes/theme-%d.json", root, a);
  assert(pocket_exists(path));
  assert(pd_theme_total() == pd_theme_count + 2 && pd_theme_find(b) && !strcmp(pd_theme_find(b)->label, "MY THEME 2"));

  // ADD A THEME: a name already taken (one of the app's own too) gets a number; a bad file is turned away.
  snprintf(file, sizeof file, "%s/in.json", root);
  write_text(file, "{\"name\":\"my theme\",\"color\":\"#7A4FD9\"}");
  int c = my_themes_add_file(root, file, err, sizeof err);
  assert(c == b + 1 && !strcmp(my_themes_find(c)->spec.name, "MY THEME 3"));
  char own[96];
  snprintf(own, sizeof own, "{\"name\":\"%s\",\"color\":\"#7A4FD9\"}", pd_themes[0].label);
  write_text(file, own);
  int d = my_themes_add_file(root, file, err, sizeof err);
  char want[64];
  snprintf(want, sizeof want, "%s 2", pd_themes[0].label);
  assert(d > c && !strcmp(my_themes_find(d)->spec.name, want));
  write_text(file, "{\"name\":\"x\"}");
  assert(my_themes_add_file(root, file, err, sizeof err) < 0 && strstr(err, "no color"));
  assert(my_themes_add_file(root, "/nonexistent/x.json", err, sizeof err) < 0);
  assert(my_themes_count() == 4);

  // Saved: the name kept free of the others'; read from the folder again the same.
  struct my_theme t = *my_themes_find(a);
  snprintf(t.spec.name, sizeof t.spec.name, "MY THEME 2");
  t.spec.tint = 80;
  t.spec.hasSecond = true, t.spec.second = 0xD9479A;
  assert(my_themes_save(root, &t));
  assert(!strcmp(my_themes_find(a)->spec.name, "MY THEME 4") && my_themes_find(a)->spec.tint == 80);
  assert(my_themes_load(root) == 4 && my_themes_find(a)->spec.second == 0xD9479A);
  assert(my_themes_at(0)->spec.id == a && my_themes_at(3)->spec.id == d); // in id order

  // EXPORT: <NAME>.json, never over a file that's there; it adds back as it was.
  char out[1300], out2[1300];
  assert(my_themes_export(my_themes_find(a), root, out, sizeof out));
  assert(strstr(out, "/MY_THEME_4.json") && pocket_exists(out));
  assert(my_themes_export(my_themes_find(a), root, out2, sizeof out2) && strcmp(out, out2));

  // At most PD_MY_THEMES.
  while (my_themes_count() < PD_MY_THEMES)
    assert(my_themes_create(root, 0x6B7280, err, sizeof err) > 0);
  assert(my_themes_create(root, 0x6B7280, err, sizeof err) < 0 && strstr(err, "remove one first"));
  assert(my_themes_add_file(root, out, err, sizeof err) < 0);
  assert(pd_my_theme_count() == PD_MY_THEMES);

  // DELETE THEME: the file goes, and the core no longer has it.
  assert(my_themes_delete(root, b));
  assert(!my_themes_find(b) && !pd_theme_find(b) && !my_themes_delete(root, b));
  int e = my_themes_add_file(root, out, err, sizeof err); // room again
  assert(e > 0 && my_themes_find(e)->spec.tint == 80 && my_themes_find(e)->spec.second == 0xD9479A);

  // Files that aren't a theme's, or a broken one, are passed over.
  snprintf(path, sizeof path, "%s/look/themes/theme-5000.json", root);
  write_text(path, "{ broken");
  snprintf(path, sizeof path, "%s/look/themes/notes.txt", root);
  write_text(path, "hello");
  assert(my_themes_load(root) == PD_MY_THEMES);

  // Cleaned up: nothing left behind (no .part).
  while (my_themes_count())
    assert(my_themes_delete(root, my_themes_at(0)->spec.id));
  snprintf(path, sizeof path, "%s/look/themes/theme-5000.json", root);
  remove(path);
  snprintf(path, sizeof path, "%s/look/themes/notes.txt", root);
  remove(path);
  remove(out), remove(out2), remove(file);
  snprintf(path, sizeof path, "%s/look/themes", root);
  assert(rmdir(path) == 0);
  snprintf(path, sizeof path, "%s/look", root);
  assert(rmdir(path) == 0);
  assert(rmdir(root) == 0);
}

/* The core: the look worked out from the colour, and worn by id (an id it doesn't know: the default). */
static void test_core(void) {
  struct pd_theme_spec spec;
  memset(&spec, 0, sizeof spec);
  spec.id = PD_FIRST_MY_THEME;
  snprintf(spec.name, sizeof spec.name, "FOREST");
  spec.color = 0x2E9E4F;
  spec.tint = 50;
  pd_my_themes_set(&spec, 1);
  const struct pd_theme *t = pd_theme_find(PD_FIRST_MY_THEME);
  assert(t && !strcmp(t->label, "FOREST") && t->id == PD_FIRST_MY_THEME);
  assert(t->look[0].value == 0x2E9E4F && t->look[0].groupTitleText == 0x2E9E4F);
  assert(t->look[1].value != 0x2E9E4F); // a lighter green at night
  float h = pd_hue_of(t->look[1].value);
  assert(h > 120 && h < 150);
  h = pd_hue_of(t->look[0].listFill); // the windows lean green
  assert(h > 100 && h < 170);
  assert(t->wash == pd_hsl(pd_hue_of(0x2E9E4F), 0.8f, 0.9f));

  // Its own text and second colour; no game tint.
  spec.hasText = true, spec.text = 0x203040;
  spec.hasSecond = true, spec.second = 0xD93A3A;
  spec.noGameTint = true;
  pd_my_themes_set(&spec, 1);
  t = pd_theme_find(PD_FIRST_MY_THEME);
  assert(t->look[0].label == 0x203040 && t->look[0].titleText == 0x203040 && t->wash == 0xFFFFFF);
  assert(t->look[1].label != 0x203040);
  h = pd_hue_of(t->look[0].titleFill); // the bands in the second colour's hue
  assert(h < 20 || h > 340);
  // No tint: the greys stay grey.
  spec.tint = 0;
  pd_my_themes_set(&spec, 1);
  assert(pd_theme_find(PD_FIRST_MY_THEME)->look[0].muted == pd_themes[0].look[0].muted);

  // Worn by id; the app's own still found; an id not kept: the default.
  struct pd_settings st;
  pd_settings_defaults(&st);
  st.theme = PD_FIRST_MY_THEME;
  pd_look_apply(NULL, &st);
  assert(pd_cur == &pd_theme_find(PD_FIRST_MY_THEME)->look[st.darkMode ? 1 : 0]);
  st.theme = PD_FIRST_MY_THEME + 50;
  pd_look_apply(NULL, &st);
  assert(pd_cur == &pd_themes[0].look[st.darkMode ? 1 : 0]);
  assert(pd_theme_find(pd_themes[1].id) == &pd_themes[1]);
  assert(pd_theme_at(pd_theme_count) == pd_theme_find(PD_FIRST_MY_THEME) && !pd_theme_at(pd_theme_total()));
  pd_my_themes_set(NULL, 0);
  assert(!pd_theme_find(PD_FIRST_MY_THEME));
}

int main(void) {
  test_parse();
  test_names();
  test_store();
  test_core();
  puts("my themes: ok");
  return 0;
}
