/* GPL-3.0, see ../NOTICE. SETUP DOCTOR: one page that checks what a new setup trips on (game folders, where saves
 * go, free space, controllers, the graphics, games the companion doesn't know, box art, updates) and says, row by
 * row, all right / worth a look / a problem, with a fix where the app can make one. COPY REPORT puts the lot on the
 * clipboard as text to paste in a help channel: file names, SHA-1s and folders only (the home folder as ~), never a
 * ROM's or a save's contents.
 *
 * This file is the model (the checks' list, the summary line, the report's text and the folder probes) so it can be
 * tested; main.c gathers the facts and draws the rows on the SETTINGS kit. The Android app's SetupDoctor.kt words its
 * rows and report the same way. */
#ifndef POCKET_SETUP_DOCTOR_H
#define POCKET_SETUP_DOCTOR_H
#include <stdbool.h>
#include <stddef.h>

enum { DOCTOR_OK, DOCTOR_WARN, DOCTOR_BAD, DOCTOR_INFO };
enum { DOCTOR_GAMES, DOCTOR_SAVES, DOCTOR_CONTROLS, DOCTOR_SCREEN, DOCTOR_SYSTEMS, DOCTOR_APP, DOCTOR_GROUPS };
#define DOCTOR_MAX 40
#define DOCTOR_LIST_MAX 64

struct doctor_check {
  int group, status; // DOCTOR_GAMES..., DOCTOR_OK...
  int fix;           // what picking the row does, the host's own number (0: nothing)
  char label[48];    // "Game folders"
  char value[96];    // "2 found, 1 missing"
  char fixWord[16];  // the button's word after the value: "Fix", "Fetch", "Look up" ("" none)
  char detail[400];  // what it means and what to do, a sentence or two (the page's hint while the row is picked)
};

/* A game in one of the report's lists (games with no companion, encrypted 3DS carts): its file, folder and SHA-1
 * ("" when it wasn't worked out: a 3DS cart is gigabytes). */
struct doctor_game {
  char file[160], folder[512], sha1[41];
};

struct doctor {
  struct doctor_check c[DOCTOR_MAX];
  int n;
  struct doctor_game playOnly[DOCTOR_LIST_MAX], encrypted[DOCTOR_LIST_MAX];
  int playOnlyCount, encryptedCount; // how many there are (the lists hold the first DOCTOR_LIST_MAX)
};

void doctor_clear(struct doctor *d);
/* Adds a row (printf VALUE); NULL when the page is full. */
struct doctor_check *doctor_add(struct doctor *d, int group, int status, const char *label, const char *fmt, ...)
#if defined(__GNUC__)
    __attribute__((format(printf, 5, 6)))
#endif
    ;
/* "Games", "Saves and folders", "Controls", "Screen", "Consoles", "App". */
const char *doctor_group_name(int group);
/* How many rows are worth a look, are problems, and have a fix in the app. */
void doctor_counts(const struct doctor *d, int *warn, int *bad, int *fixable);
/* The page's top line: "All clear", or "1 problem and 2 things to look at; 2 can be fixed here". */
void doctor_summary(const struct doctor *d, char *out, size_t size);
/* The report as text for a help channel, inside a ``` block. HEAD: the first lines (version, system, window). How
 * many bytes it took (cut short at SIZE). */
size_t doctor_report(const struct doctor *d, const char *head, char *out, size_t size);
/* PATH with HOME at its start written as "~" (a report never names the user's account). HOME NULL or "": as is. */
void doctor_tilde(const char *path, const char *home, char *out, size_t size);
/* A folder: missing, there but read only (a file can't be made in it), or there and writable. Probes by making
 * and deleting a small file. */
enum { DOCTOR_DIR_MISSING, DOCTOR_DIR_READ_ONLY, DOCTOR_DIR_OK };
int doctor_dir_state(const char *dir);
/* Free space on the drive DIR is on, in MB; -1 when it can't be read. */
long long doctor_free_mb(const char *dir);
/* The SHA-1 of a file (40 hex digits); false when it can't be read. */
bool doctor_sha1_file(const char *path, char out[41]);
/* A size in MB as the rows say it: "850 MB", "12.4 GB". */
void doctor_size_words(long long mb, char *out, size_t size);
#endif
