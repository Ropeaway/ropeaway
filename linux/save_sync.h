/* SYNC FOLDER (SETTINGS > SAVES): a game's save kept in a folder another tool syncs (Syncthing, a cloud drive), so two
 * devices play the same save. GPL-3.0, see ../NOTICE.
 *
 * When a game closes, its save is copied there as <game>.sav with <game>.json beside it (the save's SHA-1, when the
 * save was last written, the device and the app's version). When a game starts and the folder's copy is different and
 * newer, the player is asked: USE SYNCED SAVE (the save here backed up first), KEEP THIS ONE, or LATER. Nothing is
 * merged, nothing is written while the game runs, and every save replaced is backed up first.
 *
 * Which side changed is told by the copy this device last synced (DATA/save-sync/<game>.json, its SHA-1): the
 * folder's copy is new to us when it differs from that one, the save here is new when it does. Both new is a CONFLICT,
 * which always asks and shows both times. Before a first sync on this device the times decide. The Android app keeps
 * the same files and makes the same calls (SaveSync.kt). */
#ifndef POCKET_SAVE_SYNC_H
#define POCKET_SAVE_SYNC_H
#include <stdbool.h>
#include <stddef.h>
#include <time.h>

#define SS_PATH 1100

/* A synced copy's note (<game>.json), and the record of the last sync on this device. */
struct ss_meta {
  char sha1[41];   /* the save's SHA-1, 40 lower-case hex digits */
  long long time;  /* when the save was last written, seconds since 1970 */
  char device[64]; /* the device that wrote it ("" in a record) */
  char app[32];    /* the app and its version */
  long long size;  /* the save's size in bytes */
};

enum {
  SS_NO_COPY,      /* the folder has no copy of this game's save: nothing to ask; the save goes there on close */
  SS_SAME,         /* the folder's copy is this save */
  SS_MINE_NEWER,   /* the save here changed since the last sync (or, before a first one, is newer): it goes on close */
  SS_THEIRS_NEWER, /* the folder's copy changed since the last sync (or is newer, or there's no save here): ask */
  SS_CONFLICT,     /* both changed since the last sync: ask, with both times */
  SS_UNREADABLE,   /* the folder's copy can't be read or doesn't match its note (still syncing?): left alone */
  SS_NO_FOLDER,    /* the sync folder can't be reached */
};

/* The decision alone. LOCAL_SHA: the save here ("" when there's none, or it's empty or blank); LOCAL_TIME: when it was last
 * written. REMOTE: the folder's note (NULL when the folder has no copy); REMOTE_OK: its save reads and matches the note.
 * LAST: the SHA-1 this device last synced ("" before a first sync). */
int ss_decide(const char *localSha, long long localTime, const struct ss_meta *remote, bool remoteOk, const char *last);

/* <game>.json's text: one line per field. */
void ss_meta_format(const struct ss_meta *m, char *out, size_t size);
/* Reads a note written by ss_meta_format (or any JSON object with those keys); false without a 40-digit sha1. */
bool ss_meta_parse(const char *text, struct ss_meta *m);

/* What a game's start found. */
struct ss_check {
  int state;           /* SS_* */
  bool local;          /* a save is here (not empty, not a blank chip: all 0xFF or 0x00) */
  char localSha[41];   /* its SHA-1 */
  long long localTime; /* when it was last written */
  struct ss_meta remote; /* the folder's note (state SS_SAME, SS_MINE_NEWER, SS_THEIRS_NEWER, SS_CONFLICT) */
  char last[41];       /* the SHA-1 this device last synced, "" none */
};

/* The folder's files for GAME (the ROM's file name without its extension). */
void ss_paths(const char *folder, const char *game, char *sav, char *json, size_t size);
/* GAME's record of its last sync: RECORDS/<game>.json. */
void ss_record_path(const char *records, const char *game, char *out, size_t size);

/* A game's start: compares SAVE with FOLDER's copy of GAME's save. RECORDS: this device's records
 * (DATA/save-sync). */
int ss_check(const char *folder, const char *records, const char *game, const char *save, struct ss_check *out);

/* USE SYNCED SAVE: the folder's copy (as CHECK found it) becomes SAVE. SAVE is backed up first (pocket_save_backup at
 * NOW), must still be what CHECK read (else nothing is written: it changed underneath), and the copy must still match
 * its note; written through a temporary file and a rename, then read back. The record then says the copy was synced.
 * False with why in ERR, and SAVE unchanged. */
bool ss_use_synced(const struct ss_check *check, const char *folder, const char *records, const char *game,
                   const char *save, time_t now, char *err, size_t errSize);
/* KEEP THIS ONE: the folder's copy (as CHECK found it) is recorded as seen, so the save here goes there when the game
 * closes (the folder's copy backed up first). */
bool ss_keep_mine(const struct ss_check *check, const char *records, const char *game);

enum {
  SS_PUSHED,     /* the save is in the folder now */
  SS_PUSH_SAME,  /* the folder already had it */
  SS_PUSH_NONE,  /* there's no save to send (or it's empty, or blank) */
  SS_PUSH_HELD,  /* the folder has a copy this device hasn't seen (or can't read): left alone, the next start asks */
  SS_PUSH_FAILED /* couldn't write the folder's copy (or back the old one up): it's as it was */
};
/* A game's close: SAVE goes to FOLDER as GAME's copy with its note (DEVICE, APP; the save's own time), when the folder
 * has no copy or has the one this device last synced (or picked over with KEEP THIS ONE). The copy it replaces is put
 * in SAVE's backups first (at NOW; nothing new when the newest backup already holds it). Written through temporary
 * files and renames, then read back; the record then says SAVE was synced. */
int ss_push(const char *folder, const char *records, const char *game, const char *save, const char *device,
            const char *app, time_t now);

/* SETTINGS > SAVES > SYNC FOLDER, kept in INI (DATA/save-sync.ini, "folder=<path>"): "" when it's off. */
void ss_folder_load(const char *ini, char *out, size_t size);
bool ss_folder_store(const char *ini, const char *folder);

/* A time for the player, as "Dec 14, 9:41 PM" (and the year when it isn't NOW's). */
void ss_when(long long when, time_t now, char *out, size_t size);
#endif
