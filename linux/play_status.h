/* PLAY STATUS: where each game stands for the player: NEW, UP NEXT, PLAYING, ON HOLD, DONE or DROPPED. The player
 * sets it from a game's options (STATUS); two moves happen by themselves:
 *
 *   - NEW, UP NEXT or ON HOLD becomes PLAYING after an hour of real play since the status was set (minutes with a
 *     button pressed in the last two, so a game left idle on its menu stops counting; a PC fan game, which runs in a
 *     window of its own, counts the time it's open) and, where the companion
 *     reads the POKEDEX, at least 3 caught.
 *   - Anything but DROPPED becomes DONE when the Hall of Fame is entered while you play.
 *
 * DONE and DROPPED never move by themselves, and a status set by hand only moves forward. Setting one starts its
 * hour again.
 *
 * Where it's kept: ropeaway-status.txt in the folder that holds the game (a PC fan game: the folder that holds its
 * folder), one line a game by its file name, so a synced games folder (Syncthing) carries it to every device that
 * opens the game, the Android app included (PlayStatus.kt reads and writes the same file). DATA/play-status.txt keeps
 * a copy by the game's whole path, for a folder that can't be written. The newest line wins (its stamp), and a sync
 * tool's conflict copies (ropeaway-status.sync-conflict-*.txt) are merged in and then removed.
 *
 * GPL-3.0, see ../NOTICE. */
#ifndef POCKET_PLAY_STATUS_H
#define POCKET_PLAY_STATUS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum play_status { PLAY_NEW, PLAY_UP_NEXT, PLAY_PLAYING, PLAY_ON_HOLD, PLAY_DONE, PLAY_DROPPED, PLAY_STATUSES };

#define PLAY_STATUS_FILE "ropeaway-status.txt"
#define PLAY_STATUS_DATA "play-status.txt"
#define PLAY_AUTO_MINUTES 60 // real play before NEW / UP NEXT / ON HOLD becomes PLAYING
#define PLAY_AUTO_CAUGHT 3   // ... with this many caught, where the POKEDEX is read
#define PLAY_IDLE_MS 120000u // no button for this long: the clock stops

extern const char *const PLAY_STATUS_WORDS[PLAY_STATUSES]; // the file's: "new", "up-next", "playing"...
extern const char *const PLAY_STATUS_NAMES[PLAY_STATUSES]; // shown: "NEW", "UP NEXT", "PLAYING"...
extern const char *const PLAY_STATUS_HINTS[PLAY_STATUSES]; // under each in the picker
extern const char *const PLAY_STATUS_TITLES[PLAY_STATUSES]; // Home's groups and filter: "New", "Up next"...
int play_status_of(const char *word); // -1 when not one

struct play_record {
  char game[256];  // the file's (or a PC game's folder's) name; DATA's copy: the whole path
  int status;      // PLAY_*
  long long set;   // when the status was set (seconds), 0 = never (NEW by default)
  bool byHand;     // the player set it (else it moved by itself)
  int minutes;     // real play since it was set
  int caught;      // the POKEDEX's caught count when last seen, -1 = not known
  long long stamp; // the line's last change (seconds): the newest wins
};
void play_record_init(struct play_record *r, const char *game);

/* A file's lines. */
struct play_book {
  struct play_record *r;
  int n, cap;
};
/* TEXT's lines into BOOK, each over the one of its game already there only when newer (so reading a file and then its
 * conflict copies merges them). Lines it can't read are skipped. */
void play_book_parse(struct play_book *b, const char *text);
struct play_record *play_book_find(struct play_book *b, const char *game);
/* R put in (over an older one of its game; a newer one there stays). */
void play_book_merge(struct play_book *b, const struct play_record *r);
/* The file's whole text (malloc'd), a comment first, lines by game. */
char *play_book_text(const struct play_book *b);
void play_book_free(struct play_book *b);

/* The player picks STATUS: set now, its hour starts again. */
void play_status_set(struct play_record *r, int status, long long now, bool byHand);
/* After MINUTES more of real play, CAUGHT seen (-1 not known) and whether the Hall of Fame was just entered: the
 * status it moves to by itself (and R changed, stamped NOW), or -1 when it stays. MINUTES and CAUGHT are kept
 * either way. */
int play_status_auto(struct play_record *r, int minutes, int caught, bool hallOfFame, long long now);

/* Real play's clock, from the buttons alone: the time from each press to the next counts, PLAY_IDLE_MS at most, so a
 * game left on its menu or paused stops counting two minutes after the last press. NOW in ms. Whole minutes come out
 * of play_clock_minutes (the rest stays). */
struct play_clock {
  uint32_t lastInput, ms;
  bool started;
};
void play_clock_input(struct play_clock *c, uint32_t now);
void play_clock_end(struct play_clock *c, uint32_t now); // the run's end: the time since the last press, as above
int play_clock_minutes(struct play_clock *c);

/* Files. GAME_PATH is the game's file (a PC game: its folder); ROOT is DATA. */
/* Its record: the games folder's file (and its conflict copies) and DATA's copy, the newest; NEW when none. */
void play_status_read(const char *root, const char *gamePath, struct play_record *out);
/* R written to both (R's game is set from GAME_PATH). True when one of them took it. */
bool play_status_write(const char *root, const char *gamePath, const struct play_record *r);
/* The game's name in the folder's file, and the folder's file (NULL / false when PATH has no folder). */
const char *play_status_key(const char *gamePath);
bool play_status_folder_file(const char *gamePath, char *out, size_t size);

/* Many games at once (the game list): each folder's file read once. Call play_cache_get for each, then free. */
struct play_cache {
  struct {
    char folder[1400];
    struct play_book book;
  } *f;
  int n, cap;
  struct play_book data; // DATA's copy
  bool dataRead;
};
void play_cache_get(struct play_cache *c, const char *root, const char *gamePath, struct play_record *out);
void play_cache_free(struct play_cache *c);

#endif
