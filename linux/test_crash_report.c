// SPDX-License-Identifier: GPL-3.0-or-later
// CRASH REPORTS (crash_report.h): the report's text (the crash, where, the game, the last steps), a crash file taken
// once and kept as the last one, and the handler writing it on a real crash (a child process, where fork exists).
#include "crash_report.h"
#include "pocket_os.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <sys/wait.h>
#include <unistd.h>
#endif

int main(void) {
  static struct bug_steps steps;
  bug_steps_clear(&steps, "/home/someone");
  bug_step(&steps, 1000, "Opened %s", "SETTINGS");
  bug_step(&steps, 2000, "Started /home/someone/roms/Game.gba");
  static char text[8192];
  crash_report_text(text, sizeof text, "Ropeaway 1.0 on Linux", "SIGSEGV, address 0x0", "  ropeaway+0x10\n", "Game.gba",
                    &steps);
  assert(strstr(text, "Crash: SIGSEGV, address 0x0\n") && strstr(text, "  ropeaway+0x10\n") &&
         strstr(text, "Game: Game.gba\n") && strstr(text, "Opened SETTINGS") && strstr(text, "~/roms/Game.gba"));
  assert(!strstr(text, "/home/someone"));
  crash_report_text(text, sizeof text, "h", "w", "", "", NULL);
  assert(strstr(text, "(not known)") && strstr(text, "Game: none"));

  const char *dir = "crash_report_test_data";
  pocket_mkdir(dir);
  char path[256];
  snprintf(path, sizeof path, "%s/crash.txt", dir);
  pocket_remove(path);
  assert(!crash_report_take(path, text, sizeof text));
  FILE *f = fopen(path, "wb");
  fputs("a crash", f);
  fclose(f);
  assert(crash_report_take(path, text, sizeof text) && !strcmp(text, "a crash"));
  assert(!pocket_exists(path) && !crash_report_take(path, text, sizeof text)); // offered once
  assert(crash_report_last(path, text, sizeof text) && !strcmp(text, "a crash"));

#ifndef _WIN32
  pid_t child = fork();
  if (child == 0) {
    crash_report_arm(true, path, "Ropeaway test", &steps);
    crash_report_game("Game.gba");
    crash_report_test_crash();
    _exit(0);
  }
  int status = 0;
  waitpid(child, &status, 0);
  assert(WIFSIGNALED(status)); // it still crashed, after writing
  assert(crash_report_take(path, text, sizeof text) && strstr(text, "SIGSEGV") && strstr(text, "Game: Game.gba"));
#endif
  puts("crash report ok");
  return 0;
}
