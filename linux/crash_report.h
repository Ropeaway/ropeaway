/* GPL-3.0, see ../NOTICE. CRASH REPORTS on the desktop (the Android app's CrashReports.kt, which hands crashes to its
 * crash service): off until the player turns it on (SETTINGS > APP). On, a crash leaves DATA/crash.txt: the version and
 * system, what went wrong and where (the code's addresses, as module + offset), the game running and the last steps in
 * the app (REPORT A BUG's, bug_report.h). Nothing is sent by itself: the next start offers to copy it and open a bug
 * page, and REPORT A BUG adds the last one to its report. Nothing private goes in (the home folder as ~, no game or save
 * data). */
#ifndef POCKET_CRASH_REPORT_H
#define POCKET_CRASH_REPORT_H
#include <stdbool.h>
#include <stddef.h>

#include "bug_report.h"

/* Catches crashes from now on, writing PATH (DATA/crash.txt) with HEAD ("Ropeaway 0.4.99 on Windows") and STEPS'
 * last steps. ON false: lets them go again (the system's own handling). Safe to call again. */
void crash_report_arm(bool on, const char *path, const char *head, const struct bug_steps *steps);
/* The game line the next crash names ("" none). */
void crash_report_game(const char *line);

/* A crash written last time: its text into OUT (cut at SIZE), and the file moved to PATH's crash-last.txt, so it's
 * offered once. False when there's none. */
bool crash_report_take(const char *path, char *out, size_t size);
/* The last crash's text kept in crash-last.txt beside PATH, for REPORT A BUG (false: none). */
bool crash_report_last(const char *path, char *out, size_t size);

/* The report's text as the handler writes it (tests): WHAT ("SIGSEGV, address 0x0"), the FRAMES lines, the game line,
 * the steps. */
size_t crash_report_text(char *out, size_t size, const char *head, const char *what, const char *frames,
                         const char *game, const struct bug_steps *steps);

/* Crashes the program on purpose (POCKET_CRASH_TEST=1, to check the handler headless). */
void crash_report_test_crash(void);
#endif
