/* GPL-3.0, see ../NOTICE. RetroAchievements on the desktop host: rcheevos' rc_client over the running mGBA core,
 * softcore only, as the Android app (app/src/main/cpp/pokedaisy_ra.c). Every call is from the main thread; the
 * server's answers come back on threads of their own and wait for ra_pump. */
#ifndef POCKET_RA_H
#define POCKET_RA_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct mCore;

/* dataDir holds retroachievements.ini (the user name and the server's token, never the password). say: the host's
 * toast. A saved login is signed in again at once. */
void ra_init(const char *dataDir, const char *version, void (*say)(const char *));
void ra_shutdown(void);

enum ra_login { RA_LOGGED_OUT, RA_LOGGING_IN, RA_LOGGED_IN };
enum ra_login ra_login_state(void);
const char *ra_user(void); /* the signed-in name, "" when none */
/* Starts a password login; ra_login_state leaves RA_LOGGING_IN when the server has answered (ra_login_error then
 * says why it failed, "" when it didn't). The password is only sent, never kept. */
void ra_login(const char *user, const char *password);
const char *ra_login_error(void);
void ra_logout(void);

/* A GB / GBA game: rom is the ROM file's bytes (never the running ROM: mGBA writes into it). Nothing happens when
 * nobody is signed in. */
void ra_load_game(struct mCore *core, const uint8_t *rom, size_t size);
/* A DS game (melonDS): rom is the cart file's bytes, hashed as RetroAchievements hashes a DS cart. mem gives the
 * running console's main RAM and the ARM9's data TCM (NULL where the core can't), read while the game runs. */
struct ra_ds_memory {
  void *ctx;
  const uint8_t *(*ram)(void *ctx, size_t *size);
  const uint8_t *(*dtcm)(void *ctx); /* 16 KiB */
};
void ra_load_ds(const uint8_t *rom, size_t size, const struct ra_ds_memory *mem);
/* RetroAchievements' DS hash (rcheevos' rc_hash_nintendo_ds) as 32 hex digits; false when it isn't a DS cart. */
bool ra_ds_hash(const uint8_t *rom, size_t size, char out[33]);
/* RA's DS map: $0000000 main RAM (4 MiB), $0400000 the DSi's RAM (zeros on a DS), $1000000 the data TCM. Returns the
 * bytes read (it stops where nothing is mapped). */
uint32_t ra_ds_read(const uint8_t *ram, size_t ramSize, const uint8_t *dtcm, uint32_t address, uint8_t *buffer,
                    uint32_t num);
/* Where the host's lines go (the DS frontend draws its own); returns the one it replaced. */
typedef void (*ra_say_fn)(const char *);
ra_say_fn ra_set_say(ra_say_fn say);
void ra_unload_game(void);
bool ra_game_active(void); /* a game the server knows, with achievements */
/* Hardcore on (never here yet: softcore only); SAFETY NET keeps no states then. */
bool ra_hardcore(void);
void ra_frame(void);       /* after every emulated frame */
/* SHINY ODDS raised, or cheats on: achievements pause (WHY is said once, and again when a game's set loads), as on
 * Android. */
void ra_set_paused(bool paused, const char *why);
void ra_pump(void);        /* the server's answers, and rc_client's idle work: every turn of any loop */
void ra_reset(void);       /* the game was reset */

/* Progress beside a state file: written with it, read back after it's loaded (none: reset). */
void ra_progress_save(const char *statePath);
void ra_progress_load(const char *statePath);

/* The loaded game's achievements as menu rows: group titles (PD_MENU_GROUP) and "TITLE\tN PTS" / "TITLE\tDONE".
 * desc[i] is row i's description ("" for a title). Returns the row count. */
int ra_rows(char rows[][96], char desc[][160], int max);
/* "N OF M UNLOCKED, P OF Q POINTS", or "" when no game is loaded. */
void ra_summary(char *out, size_t size);

/* The companion's ACHIEVEMENTS tab: fills [a] (pd_achievements.h) from rc_client and takes what the tab asked for
 * (a leaderboard's entries, TRY AGAIN). Main thread, while the tab shows. */
struct pd_achievements;
void ra_sync(struct pd_achievements *a);
#endif
