/* ADD TO STEAM: games as non-Steam shortcuts in the player's Steam library (userdata/<id>/config/shortcuts.vdf), each
 * starting PokeDaisy straight into its game, with its art in Steam's grid folder. GPL-3.0, see ../NOTICE. */
#ifndef POCKET_STEAM_H
#define POCKET_STEAM_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ---- Steam's binary KeyValues (shortcuts.vdf), kept whole: what PokeDaisy doesn't know is written back as read. */
enum { VDF_MAP = 0, VDF_STRING = 1, VDF_INT32 = 2, VDF_FLOAT32 = 3, VDF_UINT64 = 7, VDF_END = 8, VDF_INT64 = 10 };
struct vdf_node {
  int type;
  char *key;
  char *str;         // VDF_STRING
  uint64_t num;      // the number types (their bytes, little-endian, as read)
  struct vdf_node *kids; // VDF_MAP
  int count, cap;
};
/* The file's bytes as a root map; false (and *out empty) when they aren't binary KeyValues. */
bool vdf_parse(const unsigned char *data, size_t len, struct vdf_node *out);
/* The root map as bytes (malloc'd). */
unsigned char *vdf_write(const struct vdf_node *root, size_t *len);
void vdf_free(struct vdf_node *n);
/* A child by key, any case; NULL when there's none. */
struct vdf_node *vdf_get(const struct vdf_node *map, const char *key);
struct vdf_node *vdf_add(struct vdf_node *map, int type, const char *key);
void vdf_set_string(struct vdf_node *map, const char *key, const char *value);
void vdf_set_int(struct vdf_node *map, const char *key, int32_t value);

/* ---- Shortcuts */
/* Steam's id for a shortcut: CRC-32 of its Exe (as stored, quotes included) and its name, top bit set. The grid art
 * is named by it ("<id>p.png"), and steam://rungameid/ takes it shifted up 32 with 0x02000000 below. */
uint32_t steam_shortcut_id(const char *exe, const char *name);

struct steam_game {
  const char *name; // what Steam calls it
  const char *rom;  // the game's file (or a PC fan game's folder)
  const char *art;  // its tall box art file ("" or NULL: none)
  const unsigned char *icon; // ICON_SIZE x ICON_SIZE RGBA, or NULL
  uint32_t id;      // filled in: its shortcut id
  int result;       // filled in: STEAM_ADDED or STEAM_THERE
};
enum { STEAM_ICON_SIZE = 256 };
enum { STEAM_ADDED, STEAM_THERE };

/* Adds the games to the shortcuts in CONFIG (a userdata/<id>/config folder) as EXE --data DATA "rom", tagged
 * "PokeDaisy". A game already there (same id) is left as it is. The file is copied to shortcuts.vdf.pokedaisy-backup
 * first and replaced in one step; its art goes into CONFIG/grid unless that game has its own there. Returns how many
 * were added, -1 when the file couldn't be read or written (nothing changed). */
int steam_add_games(const char *config, const char *exe, const char *data, struct steam_game *games, int count);

/* Steam's own folder and the signed-in player's config folder (userdata/<id>/config: the most recent sign-in, else
 * the folder used last); false when Steam isn't installed or nobody signed in. */
bool steam_config_folder(char *out, size_t size);
/* LOGINUSERS (loginusers.vdf's text) names its most recent account: its userdata folder's name (the account id). */
bool steam_recent_account(const char *loginusers, char *out, size_t size);
/* Steam is running (it rewrites shortcuts.vdf on its way out, so nothing is added while it runs). */
bool steam_running(void);
/* This program, as a shortcut runs it (Windows: the .exe; Linux: the AppImage when it is one). */
bool steam_program(char *out, size_t size);
#endif
