/* REPORT A BUG (bug_report.h): the steps' ring, the settings' difference from the defaults, the report's text. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "bug_report.h"

int main(void) {
  static struct bug_steps s;
  static char text[16384];
  bug_steps_clear(&s, "/home/ash/");
  bug_step(&s, 1000, "Opened %s", "SETTINGS");
  bug_step(&s, 2000, "Opened %s", "SETTINGS"); // the same again: counted
  bug_step(&s, 3000, "\x01" "Picked\tSETUP DOCTOR\x03");
  bug_step(&s, 4000, "Started /home/ash/roms/Emerald.gba");
  bug_step(&s, 4100, "Folder /home/ashley/roms"); // another account that starts the same: left as is
  bug_step(&s, 3725000, "   ");                   // nothing left: no step
  assert(s.count == 4);
  bug_steps_text(&s, text, sizeof text);
  assert(strstr(text, "  00:02  Opened SETTINGS (x2)\n"));
  assert(strstr(text, "  00:03  Picked - SETUP DOCTOR\n"));
  assert(strstr(text, "Started ~/roms/Emerald.gba"));
  assert(strstr(text, "Folder /home/ashley/roms"));
  assert(!strchr(text, '\x01') && !strchr(text, '\x03'));

  // The ring keeps the last BUG_STEPS, oldest first; an hour on reads h:mm:ss.
  bug_steps_clear(&s, NULL);
  for (int i = 0; i < BUG_STEPS + 5; i++)
    bug_step(&s, 3725000u + (unsigned)i * 1000u, "Step %d", i);
  assert(s.count == BUG_STEPS);
  bug_steps_text(&s, text, sizeof text);
  assert(!strstr(text, "Step 4\n") && strstr(text, "  1:02:10  Step 5\n"));
  assert(strstr(text, "Step 5\n") < strstr(text, "Step 44\n"));

  // Settings: only what differs, a key the defaults lack counts, values with home as ~, CR LF read.
  const char *defaults = "screen=0\naspect=1\nfont=\nhotkeys=1,2,3\n";
  const char *now = "screen=0\r\naspect=0\r\nfont=/home/ash/fonts/a.ttf\r\nhotkeys=1,2,3\r\nnewkey=5\r\n";
  char diff[2048];
  int count = 0;
  bug_settings_diff(now, defaults, "/home/ash", diff, sizeof diff, &count);
  assert(count == 3);
  assert(!strcmp(diff, "  aspect=0\n  font=~/fonts/a.ttf\n  newkey=5\n"));
  bug_settings_diff(defaults, defaults, NULL, diff, sizeof diff, &count);
  assert(count == 0 && !diff[0]);

  // The report: the questions first, the facts in one code block, doctor's flagged rows only.
  static struct doctor d;
  doctor_clear(&d);
  doctor_add(&d, DOCTOR_GAMES, DOCTOR_OK, "Game folders", "1 folder, all found");
  doctor_add(&d, DOCTOR_CONTROLS, DOCTOR_WARN, "Controller", "Keyboard only");
  bug_steps_clear(&s, NULL);
  bug_step(&s, 5000, "Started Emerald.gba");
  bug_settings_diff(now, defaults, "/home/ash", diff, sizeof diff, &count);
  struct bug_info b = {"Ropeaway 0.4.96 on Linux, SDL 2.32.10, window 1280x800", "Emerald.gba (GBA), SHA-1 abc, in ~/roms",
                       true, diff, count, &s, &d};
  size_t n = bug_report(&b, text, sizeof text);
  assert(n == strlen(text));
  assert(!strncmp(text, "What happened:", 14));
  assert(strstr(text, "```\nRopeaway bug report\nRopeaway 0.4.96 on Linux"));
  assert(strstr(text, "Game (playing): Emerald.gba (GBA)"));
  assert(strstr(text, "  [!!] Controller: Keyboard only\n") && !strstr(text, "Game folders"));
  assert(strstr(text, "Settings changed from the defaults (3)\n  aspect=0\n"));
  assert(strstr(text, "  00:05  Started Emerald.gba\n"));
  assert(!strcmp(text + n - 4, "```\n"));
  b.game = "", b.settingsCount = 0, b.doctor = NULL;
  bug_report(&b, text, sizeof text);
  assert(strstr(text, "Game: none played") && strstr(text, "Settings: all at the defaults") && !strstr(text, "Setup:"));
  // Cut short, never past the buffer.
  char small[40];
  assert(bug_report(&b, small, sizeof small) < sizeof small && strlen(small) < sizeof small);

  char url[200];
  bug_url_encode("Bug: Emerald & co 0.4", url, sizeof url);
  assert(!strcmp(url, "Bug%3A%20Emerald%20%26%20co%200.4"));
  puts("bug report ok");
  return 0;
}
