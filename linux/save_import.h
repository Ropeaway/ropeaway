/* IMPORT SAVES: saves from other emulators brought into a game. GPL-3.0, see ../NOTICE.
 *
 * Another emulator's save is the same battery memory as ours in a different wrapper: RetroArch writes Game.srm (and,
 * with SaveRAM Compression on, packs it in its RZIP container), DeSmuME and DraStic add a 122-byte footer to a .dsv,
 * NO$GBA puts a header (and maybe its own packing) in front, an Action Replay .duc has a 164-byte header, some keep a
 * real-time clock's bytes after the save, and a few write a save shorter or longer than the chip it came from. This
 * unwraps the bytes and gives them the size the game's chip has, so mGBA and melonDS read them as their own.
 *
 * It also finds such saves: the folders other emulators keep them in (RetroArch, EmuDeck, Azahar and Citra) and the
 * game folders (Game.srm beside Game.gba), and says which game a save file belongs to by its name. */
#ifndef POCKET_SAVE_IMPORT_H
#define POCKET_SAVE_IMPORT_H
#include <stdbool.h>
#include <stddef.h>

#define SI_PATH 1100

enum { SI_NONE, SI_GBA, SI_GB, SI_NDS, SI_N3DS };
/* A game file's system by its extension (.gba, .gb / .gbc / .sgb, .nds; .3ds / .cci / .cxi / .app as SI_N3DS). */
int si_system_of(const char *file);
/* A file another emulator may have saved a game into: .sav .srm .dsv .duc .sa1 .fla .eep .sra (any case). */
bool si_is_save_file(const char *file);

enum { SI_OK, SI_EMPTY, SI_TOO_SMALL, SI_TOO_BIG, SI_WRONG_SIZE, SI_UNREADABLE };
/* IN's N bytes, another emulator's save of a SYSTEM game, as the game's own save: OUT (malloc'd, the caller frees it)
 * and OUT_N. WANT: the size of the save the game has now (0 when it has none), which a DS save must match. FIXED gets
 * what was changed on the way, in words for the player ("" when the file was used as it is). */
int si_convert(int system, const unsigned char *in, size_t n, size_t want, unsigned char **out, size_t *outN,
               char *fixed, size_t fixedSize);
/* The save a DS game's cart has (in melonDS, the DS games' emulator) when its game code says it differs from what
 * other emulators give it, from the first 16 bytes of its file (HEAD, N bytes); 0 when nothing is known. Boundless
 * Black 2 (IMWE): 1 MB, where another emulator may have cut its save to Black 2's 512 KB. */
size_t si_nds_cart_save_size(const unsigned char *head, size_t n);
/* si_convert for a DS game whose cart's save size is known (CART, from si_nds_cart_save_size): made that size whatever
 * size the game's save has now, and said so ("filled out to 1 MB"). */
int si_convert_cart(const unsigned char *in, size_t n, size_t cart, unsigned char **out, size_t *outN, char *fixed,
                    size_t fixedSize);
/* A result's reason, said to the player ("" for SI_OK). */
const char *si_result_text(int result);

/* A file name as a matching key: no folder, no extension, nothing in brackets, lower case letters and digits only, the
 * word "version" and version numbers ("v1.2") left out. "Pokemon - Emerald Version (USA, Europe).srm" and
 * "pokemon emerald.sav" both give "pokemonemerald". */
void si_name_key(const char *file, char *out, size_t n);
/* How well a save file's name says it's ROM's: 3 the same name (but the extension), 2 the same key, 0 not. */
int si_name_score(const char *saveFile, const char *romFile);
/* A and B name the same file. On Windows / and \ are one separator and case doesn't count (C:\Games\Game.sav is
 * c:/games/game.sav); elsewhere only a run of / counts as one. */
bool si_same_path(const char *a, const char *b);
/* PATH, a save IMPORT SAVES found, is one of a game's own and not another emulator's: DEST (the save the game reads)
 * or OLD (DATA/saves/<rom file name>, with or without .sav). */
bool si_is_own(const char *path, const char *dest, const char *old);

/* Where other emulators keep saves on this machine. HOME: the home folder; APP_DATA and LOCAL_APP_DATA: Windows'
 * %APPDATA% and %LOCALAPPDATA% (NULL elsewhere). Only folders that exist are listed. */
struct si_place {
  char dir[SI_PATH];
  char label[32]; /* "RETROARCH", "AZAHAR", ... */
  int depth;      /* how many folders down to look */
  bool n3ds;      /* a 3DS emulator's user folder: its sdmc tree is looked in */
};
int si_places(struct si_place *out, int max, const char *home, const char *appData, const char *localAppData);

/* A save found. For a 3DS game's: PATH is the save's folder (.../title/<high>/<low>/data/00000001) and TITLE_ID says
 * whose it is. */
struct si_found {
  char path[SI_PATH];
  char label[32];
  int system;     /* SI_NDS when the file says so (.dsv, .duc, or too big for a GBA save), SI_N3DS, else SI_NONE */
  long long when; /* last changed, seconds since 1970 */
  long long size;
  unsigned long long titleId;
};
/* Save files in DIR and the folders in it, DEPTH levels down, added to OUT[COUNT ...] (at most MAX in all); the new
 * count. LABEL is each one's source; a file's own name or folder may say better (a .dsv is DESMUME's). Folders named
 * pokedaisy-backups, ropeaway-backups and save-slots are skipped: they are copies of this app's own. */
int si_scan(const char *dir, const char *label, int depth, struct si_found *out, int max, int count);
/* 3DS saves under DIR: an emulator's user folder, its sdmc folder or a folder holding one, DEPTH levels down. */
int si_scan_n3ds(const char *dir, const char *label, int depth, struct si_found *out, int max, int count);
/* A 3DS save folder's title from its path (.../title/00040000/0011c400/data/00000001); false when it isn't one. */
bool si_n3ds_title(const char *path, unsigned long long *titleId);
#endif
