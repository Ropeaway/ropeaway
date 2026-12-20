/* GPL-3.0, see ../NOTICE. REPORT A BUG: one page (SETTINGS > APP, and SETUP DOCTOR's Overview) that copies what a bug
 * report needs, ready to paste: the version and system, the game (file, SHA-1, folder), the settings changed from the
 * defaults, the last steps taken in the app, and SETUP DOCTOR's summary with every row that isn't all right. Built on
 * SETUP DOCTOR (setup_doctor.h): the same checks, the same rule that nothing private goes in (the home folder as ~,
 * never a ROM's or a save's contents).
 *
 * This file is the model: the steps' ring (filled as the app is used: pages opened, rows picked, games started and
 * closed, settings changed, messages shown), the settings' difference from the defaults and the report's text, so it
 * can be tested. main.c gathers the facts and draws the page. The idea of a "Report a problem" link comes from
 * PokeDaisy (docs/CREDITS.md). */
#ifndef POCKET_BUG_REPORT_H
#define POCKET_BUG_REPORT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "setup_doctor.h"

#define BUG_STEPS 40
#define BUG_STEP_LEN 120

struct bug_steps {
  char line[BUG_STEPS][BUG_STEP_LEN];
  uint32_t at[BUG_STEPS];  // ms since the app started
  unsigned short times[BUG_STEPS]; // the same line again straight after: counted, not kept twice
  int next, count;
  char home[260];          // written as ~ wherever it shows up in a step ("" none)
};

void bug_steps_clear(struct bug_steps *s, const char *home);
/* Adds a step (printf). Menu markers (bytes below 0x20) are dropped, a tab reads " - ", the home folder becomes ~. The
 * same text as the last step only counts it again. */
void bug_step(struct bug_steps *s, uint32_t ms, const char *fmt, ...)
#if defined(__GNUC__)
    __attribute__((format(printf, 3, 4)))
#endif
    ;
/* The steps oldest first, one a line: "  12:03  Opened SETTINGS (x2)". How many bytes it took. */
size_t bug_steps_text(const struct bug_steps *s, char *out, size_t size);

/* The key=value lines of NOW (a settings file's text) whose value isn't DEFAULTS' for that key, one a line indented two
 * spaces, values with HOME as ~ (a key DEFAULTS lacks counts as changed). *COUNT: how many. */
size_t bug_settings_diff(const char *now, const char *defaults, const char *home, char *out, size_t size, int *count);

struct bug_info {
  const char *head;     // "Ropeaway 0.4.96 on Windows, SDL 2.32.10, window 1920x1200"
  const char *game;     // "Emerald.gba (GBA), SHA-1 ..., in ~/roms" or "" (none played since the app started)
  bool playing;         // the game is running now (else: the last one played)
  const char *settings; // bug_settings_diff's lines
  int settingsCount;
  const struct bug_steps *steps;
  const struct doctor *doctor; // NULL: left out
};
/* The report: two questions to answer, then a ``` block with the facts. How many bytes it took (cut short at SIZE). */
size_t bug_report(const struct bug_info *b, char *out, size_t size);

/* S with every byte a URL's query can't carry as %XX. */
void bug_url_encode(const char *s, char *out, size_t size);
#endif
