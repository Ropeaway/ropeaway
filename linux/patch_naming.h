/* GPL-3.0, see ../NOTICE. PATCH A ROM's new game, made ready: its NAME ("Pokemon - <Title>", the library's naming),
 * the version the patch says it is, and DATA/patched.ini, which remembers where each patched game came from so the
 * list can say when GAME INFO knows a newer version of the hack (NEW VERSION). Offline only: nothing here downloads
 * anything or points anywhere. */
#ifndef POCKET_PATCH_NAMING_H
#define POCKET_PATCH_NAMING_H
#include <stdbool.h>
#include <stddef.h>

/* The NAME a patched game gets: "Pokemon - <Title>", plain ASCII, " - " between, no version, date or region tag.
 * Title is GAME INFO's (built in or a data pack's) for the first of PATCH (the patch's file name), META (a BPS
 * patch's metadata: its <title> or <name>, or a short line of text) and MAKES (an xdelta patch's target file name)
 * whose plain name it knows; else PATCH's file name cleaned as the game list cleans a ROM's. Any may be NULL. */
void patch_name_suggest(const char *patch, const char *meta, size_t metaLen, const char *makes, char *out,
                        size_t size);
/* NAME made safe as a file name: characters a file name can't hold dropped, spaces trimmed, plain ASCII ("é" as
 * "e"). False when nothing is left. */
bool patch_name_clean(const char *name, char *out, size_t size);

/* A version as the patch's name or metadata spells it ("v1.2", "1.2.0", "Version 2", "Beta 3", "v2.0 Beta 1"), the
 * way GAME INFO's `version` is compared. */
struct patch_version {
  int parts[4], count; // the numbers, most significant first; count 0: none
  int stage;           // PATCH_STAGE_*: a release unless a word says otherwise
  bool dotted;         // its number had a dot ("1.0") or a "v" ("v2"): a release number, not a beta's count
};
enum { PATCH_STAGE_ALPHA, PATCH_STAGE_BETA, PATCH_STAGE_RC, PATCH_STAGE_RELEASE };
/* The first version in S, and its text in TEXT ("v1.2", "Beta 3"). False when S has none. */
bool patch_version_find(const char *s, struct patch_version *v, char *text, size_t textSize);
/* 1: A is newer, -1: B is, 0: the same, -2: they can't be compared (then no NEW VERSION is shown). A beta's count
 * ("Beta 3") is older than any release number ("1.0"); numbers are compared part by part ("1.10" > "v1.2"). */
int patch_version_compare(const struct patch_version *a, const struct patch_version *b);

/* DATA/patched.ini: one [section] per patched game's file name. */
struct patched_entry {
  char file[256];       // the patched game's file name (the section)
  char patch[256];      // the patch's file name
  char patchSha1[41];   // the patch file's SHA-1
  char version[32];     // the version the patch's name or metadata gave ("" none)
  char baseSha1[41];    // the game it was applied to
  char date[16];        // YYYY-MM-DD
};
#define PATCHED_MAX 512
struct patched_list {
  struct patched_entry *e;
  int count;
};
/* PATH read (a missing file is an empty list). Free with patched_free. */
void patched_load(struct patched_list *l, const char *path);
void patched_free(struct patched_list *l);
/* The entry for FILE (a file name, no folder), or NULL. */
const struct patched_entry *patched_find(const struct patched_list *l, const char *file);
/* E added, or put in place of FILE's entry, and the list written to PATH safely (a temp file, then replaced). */
bool patched_put(const char *path, const struct patched_entry *e);

/* NEW VERSION: the version GAME INFO's entry for NAME (what the list calls the game) describes, in OUT, when it is
 * newer than RECORDED (patched.ini's). False when there is no entry, no version on either side, or they can't be
 * compared. */
bool patch_newer_version(const char *name, const char *recorded, char *out, size_t size);
/* The same for a game info entry already found (a build's, game_build_find); false when GI is NULL. */
struct game_info;
bool patch_newer_version_of(const struct game_info *gi, const char *recorded, char *out, size_t size);

#endif
