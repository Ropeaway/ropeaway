/* SETUP DOCTOR (setup_doctor.h): the summary line, the report's text, the home folder hidden, the folder probe. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pocket_os.h"
#include "setup_doctor.h"

int main(void) {
  static struct doctor d;
  char s[256];
  doctor_clear(&d);
  doctor_add(&d, DOCTOR_GAMES, DOCTOR_OK, "Game folders", "%d folders, all found", 2);
  doctor_summary(&d, s, sizeof s);
  assert(!strncmp(s, "All clear", 9));

  struct doctor_check *c = doctor_add(&d, DOCTOR_GAMES, DOCTOR_BAD, "Games found", "None yet");
  c->fix = 7;
  snprintf(c->fixWord, sizeof c->fixWord, "Fix");
  doctor_add(&d, DOCTOR_CONTROLS, DOCTOR_WARN, "Controllers", "Keyboard only");
  doctor_add(&d, DOCTOR_APP, DOCTOR_INFO, "Version", "0.4.9");
  int w, b, f;
  doctor_counts(&d, &w, &b, &f);
  assert(w == 1 && b == 1 && f == 1);
  doctor_summary(&d, s, sizeof s);
  assert(!strcmp(s, "1 problem and 1 thing to look at. 1 can be fixed here: pick the row."));

  // The page holds DOCTOR_MAX rows; one more is refused.
  static struct doctor full;
  doctor_clear(&full);
  for (int i = 0; i < DOCTOR_MAX; i++)
    assert(doctor_add(&full, DOCTOR_APP, DOCTOR_OK, "Row", "%d", i));
  assert(!doctor_add(&full, DOCTOR_APP, DOCTOR_OK, "Row", "one more"));

  // The report: a code block, groups in order, each row's mark, the lists with SHA-1s.
  d.playOnlyCount = 1;
  snprintf(d.playOnly[0].file, sizeof d.playOnly[0].file, "Some Hack.gba");
  snprintf(d.playOnly[0].folder, sizeof d.playOnly[0].folder, "~/Games/gba");
  snprintf(d.playOnly[0].sha1, sizeof d.playOnly[0].sha1, "0123456789abcdef0123456789abcdef01234567");
  static char rep[8192];
  size_t n = doctor_report(&d, "Ropeaway 0.4.9 on Linux", rep, sizeof rep);
  assert(n == strlen(rep));
  assert(!strncmp(rep, "```\nRopeaway setup report\nRopeaway 0.4.9 on Linux\n1 problem", 58));
  assert(strstr(rep, "\nGames\n[ok] Game folders: 2 folders, all found\n[XX] Games found: None yet\n"));
  assert(strstr(rep, "\nControls\n[!!] Controllers: Keyboard only\n"));
  assert(strstr(rep, "\nApp\n[--] Version: 0.4.9\n"));
  assert(strstr(rep, "  Some Hack.gba  0123456789abcdef0123456789abcdef01234567  ~/Games/gba\n"));
  assert(!strstr(rep, "Encrypted 3DS"));
  assert(strstr(rep, "Games\n") < strstr(rep, "Controls\n") && strstr(rep, "Controls\n") < strstr(rep, "App\n"));
  assert(!strcmp(rep + n - 4, "```\n"));
  // Cut short, it stays a string.
  char small[40];
  n = doctor_report(&d, "", small, sizeof small);
  assert(n < sizeof small && strlen(small) == n);

  // The home folder as ~, only at the start and only as a whole folder name.
  doctor_tilde("/home/ana/Games/gba", "/home/ana", s, sizeof s);
  assert(!strcmp(s, "~/Games/gba"));
  doctor_tilde("/home/ana", "/home/ana/", s, sizeof s);
  assert(!strcmp(s, "~"));
  doctor_tilde("/home/anabel/Games", "/home/ana", s, sizeof s);
  assert(!strcmp(s, "/home/anabel/Games"));
  doctor_tilde("C:\\Users\\Ana\\ROMs", "c:\\users\\ana", s, sizeof s);
  assert(!strcmp(s, "~\\ROMs"));
  doctor_tilde("/srv/roms", NULL, s, sizeof s);
  assert(!strcmp(s, "/srv/roms"));

  // Folders: a scratch one is writable and left as it was; a missing one is missing.
  char tmpl[1024];
  snprintf(tmpl, sizeof tmpl, "%s/doctor-XXXXXX", pocket_temp_root());
  char *dir = pocket_mkdtemp(tmpl);
  assert(dir);
  assert(doctor_dir_state(dir) == DOCTOR_DIR_OK);
  char gone[1100];
  snprintf(gone, sizeof gone, "%s/not-here", dir);
  assert(doctor_dir_state(gone) == DOCTOR_DIR_MISSING);
  assert(doctor_free_mb(dir) >= 0);
  // The SHA-1 of a known file ("abc").
  char file[1100], sha[41];
  snprintf(file, sizeof file, "%s/abc.bin", dir);
  FILE *fp = fopen(file, "wb");
  assert(fp && fputs("abc", fp) >= 0 && !fclose(fp));
  assert(doctor_sha1_file(file, sha) && !strcmp(sha, "a9993e364706816aba3e25717850c26c9cd0d89d"));
  assert(!doctor_sha1_file(gone, sha));
  pocket_remove(file);
  assert(pocket_rmdir(dir)); // empty: the probe left nothing behind

  doctor_size_words(850, s, sizeof s);
  assert(!strcmp(s, "850 MB"));
  doctor_size_words(12698, s, sizeof s);
  assert(!strcmp(s, "12.4 GB"));
  assert(!strcmp(doctor_group_name(DOCTOR_SAVES), "Saves and folders") && !*doctor_group_name(99));
  puts("setup doctor ok");
  return 0;
}
