/* GPL-3.0, see ../NOTICE. WEEKLY CHALLENGES' file (pd_challenge.h): downloaded once a launch in the background (at
 * most every six hours), kept as DATA/challenges/weekly.txt, and read from there, so an offline launch still has
 * the week it last saw. Nothing is sent: a plain GET of a text file. */
#ifndef POCKET_CHALLENGES_H
#define POCKET_CHALLENGES_H
#include <stdbool.h>
#include <stddef.h>

/* Where the file comes from: POCKET_CHALLENGES_URL in the environment, else the build's (-DPOCKET_CHALLENGES_URL). */
const char *challenges_url(void);
/* Starts the download in the background when enabled and the kept copy is older than six hours (or missing). */
void challenges_fetch_start(const char *data, bool enabled);
/* True once after a download replaced the kept copy (the host reads the week again). */
bool challenges_fetch_landed(void);
/* Keeps body as the weekly file, if it is one (pd_challenge_file_ok), replacing the last copy whole. */
bool challenges_keep(const char *data, const char *body, size_t len);
/* The kept copy, malloc'd and NUL-ended, or NULL. */
char *challenges_read(const char *data);
/* Whether the kept copy is newer than maxAge seconds. */
bool challenges_fresh(const char *data, long long maxAge);
#endif
