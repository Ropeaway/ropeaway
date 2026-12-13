/* GPL-3.0, see ../NOTICE. DATA PACKS on the desktop host: the signed game-data file (datapacks/README.md) kept in
 * DATA/datapacks/, checked against the key the program was built with, read at start (pd_pack.h), and downloaded again
 * in the background every six hours while SETTINGS > APP > DATA PACKS is on. A new pack is used from the next start,
 * so a running game's data never changes under it. */
#ifndef POCKET_DATAPACK_H
#define POCKET_DATAPACK_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Where packs come from: POCKET_DATAPACK_URL (a folder URL ending in '/', for tests), else the datapacks branch. */
const char *datapack_url(void);

enum datapack_result {
  DATAPACK_KEPT,      /* a newer, signed pack replaced the kept one */
  DATAPACK_SAME,      /* the kept pack is already this one (or newer) */
  DATAPACK_UNSIGNED,  /* the signature didn't check out: dropped */
  DATAPACK_BAD,       /* not a pack this program reads */
  DATAPACK_IO,        /* couldn't write it */
};
/* Keeps text + sig as DATA/datapacks/pack.txt / pack.sig when sig is key's signature of text, it parses, and its serial
 * is above the kept one's (a replayed older pack never wins). key: 32 bytes, NULL = the built-in one. */
enum datapack_result datapack_keep(const char *data, const char *text, size_t len, const char *sig, size_t sigLen,
                                   const uint8_t *key);

/* Reads the kept pack (checked again) and makes it the companion's (pd_pack_active), or none when enabled is false
 * or nothing valid is kept. Once at start. */
void datapack_load(const char *data, bool enabled, const char *appVersion);

/* The pack in use: its serial (0: none) and how many games it adds. */
long long datapack_serial(void);
int datapack_games(void);

/* The background download (at most every six hours; now when force). */
void datapack_fetch_start(const char *data, bool enabled, bool force);
/* True once after a download kept a newer pack (it is used from the next start). */
bool datapack_fetch_landed(void);

/* The built-in public key (32 bytes); all zero while the build has none (packs are then never used). */
const uint8_t *datapack_key(void);
#endif
