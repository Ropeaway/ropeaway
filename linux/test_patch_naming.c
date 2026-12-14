/* PATCH A ROM's new game (patch_naming.h): its NAME, the version it says it is, DATA/patched.ini and NEW VERSION. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "patch_naming.h"
#include "pocket_os.h"

static int cmp(const char *a, const char *b) {
  struct patch_version x, y;
  assert(patch_version_find(a, &x, NULL, 0));
  assert(patch_version_find(b, &y, NULL, 0));
  return patch_version_compare(&x, &y);
}

static void version_text(const char *s, const char *want) {
  struct patch_version v;
  char t[32];
  bool got = patch_version_find(s, &v, t, sizeof t);
  if (!want) {
    if (got)
      fprintf(stderr, "%s: found %s\n", s, t);
    assert(!got);
    return;
  }
  if (!got || strcmp(t, want))
    fprintf(stderr, "%s: %s, want %s\n", s, got ? t : "(none)", want);
  assert(got && !strcmp(t, want));
}

int main(void) {
  char n[300];
  // NAME from GAME INFO: the patch's file name matched by its plain name; the entry's own title, no version.
  patch_name_suggest("/x/Pokemon Radical Red v4.1.bps", NULL, 0, NULL, n, sizeof n);
  assert(!strcmp(n, "Pokemon - Radical Red"));
  patch_name_suggest("ash_gray_4.5.3.ips", NULL, 0, NULL, n, sizeof n);
  assert(!strcmp(n, "Pokemon - Ash Gray"));
  // From a BPS patch's metadata when the file name says nothing.
  static const char META[] = "<?xml version=\"1.0\"?><patch><title>Pokemon Unbound</title></patch>";
  patch_name_suggest("patch.bps", META, sizeof META - 1, NULL, n, sizeof n);
  assert(!strcmp(n, "Pokemon - Unbound"));
  patch_name_suggest("patch.bps", "Gaia", 4, NULL, n, sizeof n);
  assert(!strcmp(n, "Pokemon - Gaia"));
  // From an xdelta patch's target file name.
  patch_name_suggest("delta.xdelta", NULL, 0, "Pokemon Gaia v3.2.gba", n, sizeof n);
  assert(!strcmp(n, "Pokemon - Gaia"));
  // No entry: the file name cleaned as the list cleans a ROM's ("é" and odd characters gone, tags and versions too).
  patch_name_suggest("1234 - pokémon_daisy:quest (v1.0) [beta].bps", NULL, 0, NULL, n, sizeof n);
  assert(!strncmp(n, "Pokemon - ", 10) && !strchr(n, ':') && !strstr(n, "1.0") && !strchr(n, '(') && !strstr(n, "\xC3"));
  assert(!strcmp(n, "Pokemon - Daisy Quest"));
  patch_name_suggest("", NULL, 0, NULL, n, sizeof n);
  assert(!strcmp(n, "Pokemon - Patched"));
  char c[64];
  assert(patch_name_clean("  Pokémon - A:B?  ", c, sizeof c) && !strcmp(c, "Pokemon - A B"));
  assert(!patch_name_clean(" :?* ", c, sizeof c));

  // Versions as the patch's name or metadata spell them.
  version_text("Pokemon Gaia v3.2.bps", "v3.2");
  version_text("Unbound 2.1.1.1.ups", "2.1.1.1");
  version_text("Daisy Quest Beta 3.ips", "Beta 3");
  version_text("Daisy Quest v2.0 Beta 1.bps", "v2.0 Beta");
  version_text("Daisy Version 2.bps", "Version 2");
  version_text("Pokemon Ruby 2.bps", NULL); // a title's number, not a version
  version_text("Daisy Quest.bps", NULL);
  assert(cmp("1.10", "v1.2") == 1);
  assert(cmp("v1.2", "1.10") == -1);
  assert(cmp("1.2", "1.2.0") == 0);
  assert(cmp("1.0", "Beta 3") == 1);
  assert(cmp("Beta 3", "1.0") == -1);
  assert(cmp("Beta 4", "Beta 3") == 1);
  assert(cmp("v2.0 Beta 1", "1.5") == 1);
  assert(cmp("v2.0", "v2.0 Beta 1") == 1);
  struct patch_version a, b;
  assert(patch_version_find("Beta", &a, NULL, 0) && patch_version_find("1.0", &b, NULL, 0));
  assert(patch_version_compare(&a, &b) == -2); // a bare stage word can't be put against a number

  // DATA/patched.ini round trip, replacing an entry in place.
  const char *ini = "test-patched.ini"; // in the test's own folder (the build's)
  pocket_remove(ini);
  struct patched_entry e = {0};
  snprintf(e.file, sizeof e.file, "Pokemon - Gaia.gba");
  snprintf(e.patch, sizeof e.patch, "Pokemon Gaia v3.1.bps");
  snprintf(e.patchSha1, sizeof e.patchSha1, "%040d", 1);
  snprintf(e.version, sizeof e.version, "v3.1");
  snprintf(e.baseSha1, sizeof e.baseSha1, "%040d", 2);
  snprintf(e.date, sizeof e.date, "2026-12-14");
  assert(patched_put(ini, &e));
  struct patched_entry e2 = e;
  snprintf(e2.file, sizeof e2.file, "Pokemon - Daisy Quest.nds");
  e2.version[0] = 0;
  assert(patched_put(ini, &e2));
  snprintf(e.version, sizeof e.version, "v3.0");
  assert(patched_put(ini, &e));
  struct patched_list l;
  patched_load(&l, ini);
  assert(l.count == 2);
  const struct patched_entry *g = patched_find(&l, "Pokemon - Gaia.gba");
  assert(g && !strcmp(g->version, "v3.0") && !strcmp(g->patch, "Pokemon Gaia v3.1.bps") && !strcmp(g->date, "2026-12-14"));
  assert(patched_find(&l, "Pokemon - Daisy Quest.nds") && !patched_find(&l, "nope.gba"));
  patched_free(&l);
  struct patched_entry bad = e;
  snprintf(bad.file, sizeof bad.file, "a]\n[b");
  assert(!patched_put(ini, &bad));
  pocket_remove(ini);

  // NEW VERSION: GAME INFO's version against the recorded one (Gaia's entry is 3.2).
  char v[32];
  assert(patch_newer_version("Pokemon - Gaia", "v3.0", v, sizeof v) && !strcmp(v, "3.2"));
  assert(!patch_newer_version("Pokemon - Gaia", "v3.2", v, sizeof v));
  assert(!patch_newer_version("Pokemon - Gaia", "v4.0", v, sizeof v));
  assert(!patch_newer_version("Pokemon - Gaia", "", v, sizeof v));
  assert(!patch_newer_version("Pokemon - Daisy Quest", "v1.0", v, sizeof v));
  printf("patch naming ok\n");
  return 0;
}
