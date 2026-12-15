/* Linux host policies around upstream pk_savevf; no game-specific addresses. */
#ifndef POCKET_HOST_IO_H
#define POCKET_HOST_IO_H
#include <mgba-util/vfs.h>
#include <time.h>
struct pocket_save_status {
  bool failed, closed;
  unsigned syncs; // the game's saves written (the bezel bars' SAVED)
};
/* Takes inner on success or failure. status must outlive the returned VFile. */
struct VFile *pocket_save_wrap(struct VFile *inner,
                               struct pocket_save_status *status);
/* Copies a battery save into DIR/pokedaisy-backups/ before the game opens it,
 * as the Android app does (SaveBackups.kt): <name>.backup-<yyyymmdd-hhmmss>.<ext>,
 * only when it differs from the newest copy (mGBA's 16-byte RTC footer
 * ignored), keeping the newest POCKET_BACKUP_KEEP per save. False only when a
 * needed copy couldn't be written; no save, or an empty one, needs none. */
#define POCKET_BACKUP_DIR "pokedaisy-backups"
#define POCKET_BACKUP_KEEP 10
/* plorpOS: where the copies go instead of beside the save; NULL = beside it. */
extern const char *pocket_backup_dir;
/* SAVE BACKUPS: how many a save keeps (POCKET_BACKUP_KEEP to begin with; at least 1). */
extern int pocket_backup_keep;
bool pocket_save_backup(const char *savePath, time_t now);
/* SIZE bytes from elsewhere (SYNC FOLDER's copy a push replaces) kept as SAVEPATH's newest copy, as pocket_save_backup
 * keeps the save itself: nothing new when the newest copy already holds them. False only when it couldn't be written. */
bool pocket_backup_bytes(const char *savePath, const void *data, size_t size, time_t now);
/* SAVE BACKUPS' list: SAVEPATH's copies, newest first, at most MAX; how many. WHEN is the time in the name. */
struct pocket_backup {
  char path[1400];
  time_t when;
};
int pocket_backup_list(const char *savePath, struct pocket_backup *out, int max);
/* RESTORE: BACKUPPATH's bytes become the save, through a temporary file and a rename. The save as it was is backed
 * up first (pocket_save_backup at NOW), so a restore can be undone by restoring that copy. False and nothing
 * changed when the copy can't be read or the save can't be backed up or written. */
bool pocket_backup_restore(const char *savePath, const char *backupPath, time_t now);
#endif
