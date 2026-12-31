/* SAVE EDITOR's Gen 3 part and the file handling every game shares (save_edit.h). The save format is the Android
 * app's Gen3SaveFile.kt / Gen3BoxMon.kt (pokeruby / pokeemerald / pokefirered's save.c and global.h); the tables are
 * the companion's (3ds/core), read for the ROM the save belongs to. */
#include "save_edit.h"
#include "contest.h"
#include "gba_learn.h"
#include "move_picks.h"
#include "save_dex.h"
#include <ctype.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "pd_boxes.h"
#include "pd_dex.h"
#include "pd_dex_details.h"
#include "pd_experience.h"
#include "pd_game.h"
#include "pd_snapshot.h"
#include "pd_dex_details.h"
#include "pd_tables.h"
#include "pocket_os.h"
#include "save_tables_gen.h"

#ifdef _WIN32
#include <windows.h>
#endif

/* ---- shared ---- */

static void say(char *err, size_t n, const char *why) {
  if (err && n)
    snprintf(err, n, "%s", why);
}

const char *se_nature_name(int nature) {
  return nature >= 0 && nature < pd_nature_names_count ? pd_nature_names[nature] : "?";
}

/* The games' ball numbers (pokeemerald's ITEM_MASTER_BALL.. order, then Gen 4's and HeartGold / SoulSilver's, then Gen
 * 5's): what se_mon.ball holds in every generation the editor opens. */
static const char *const BALL_NAMES[] = {"?",          "MASTER BALL", "ULTRA BALL",  "GREAT BALL", "POKé BALL",
                                         "SAFARI BALL", "NET BALL",   "DIVE BALL",   "NEST BALL",  "REPEAT BALL",
                                         "TIMER BALL",  "LUXURY BALL", "PREMIER BALL", "DUSK BALL", "HEAL BALL",
                                         "QUICK BALL",  "CHERISH BALL", "FAST BALL",  "LEVEL BALL", "LURE BALL",
                                         "HEAVY BALL",  "LOVE BALL",  "FRIEND BALL", "MOON BALL",  "SPORT BALL",
                                         "DREAM BALL"};

const char *se_ball_name(int ball) {
  return ball > 0 && ball < (int)(sizeof BALL_NAMES / sizeof *BALL_NAMES) ? BALL_NAMES[ball] : "?";
}

int se_balls(struct save_edit *e, int *out, int cap) {
  return e && e->ops && e->ops->balls ? e->ops->balls(e, out, cap) : 0;
}

static uint8_t *read_file(const char *path, size_t *size, size_t max) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  uint8_t *data = NULL;
  if (!fseek(f, 0, SEEK_END)) {
    long n = ftell(f);
    if (n > 0 && (size_t)n <= max && !fseek(f, 0, SEEK_SET) && (data = malloc((size_t)n))) {
      if (fread(data, 1, (size_t)n, f) != (size_t)n) {
        free(data);
        data = NULL;
      } else
        *size = (size_t)n;
    }
  }
  fclose(f);
  return data;
}

static bool write_file(const char *path, const uint8_t *data, size_t size) {
  FILE *f = fopen(path, "wb");
  if (!f)
    return false;
  bool ok = fwrite(data, 1, size, f) == size;
  ok = fflush(f) == 0 && ok;
  return fclose(f) == 0 && ok;
}

static bool replace_file(const char *tmp, const char *path) {
#ifdef _WIN32
  wchar_t wt[1100], wp[1100];
  if (!MultiByteToWideChar(CP_UTF8, 0, tmp, -1, wt, 1100) || !MultiByteToWideChar(CP_UTF8, 0, path, -1, wp, 1100))
    return false;
  return MoveFileExW(wt, wp, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
  return rename(tmp, path) == 0;
#endif
}

static bool ends_with(const char *s, const char *suffix) {
  size_t a = strlen(s), b = strlen(suffix);
  if (b > a)
    return false;
  for (size_t i = 0; i < b; i++) {
    char x = s[a - b + i], y = suffix[i];
    if (x >= 'A' && x <= 'Z')
      x = (char)(x - 'A' + 'a');
    if (x != y)
      return false;
  }
  return true;
}

struct save_edit *se_open(const char *save, const char *rom, char *err, size_t errSize) {
  size_t saveSize = 0, romSize = 0;
  uint8_t *bytes = read_file(save, &saveSize, 2 * 1024 * 1024);
  if (!bytes) {
    say(err, errSize, "There's no save for this game yet: play it and save once first");
    return NULL;
  }
  if (ends_with(rom, ".3ds") || ends_with(rom, ".cci") || ends_with(rom, ".3DS") || ends_with(rom, ".CCI")) {
    /* A 3DS cart is gigabytes: the opener reads the tables it needs from the file itself. */
    struct save_edit *e = se_n3ds_opener ? se_n3ds_opener(bytes, saveSize, rom, err, errSize) : NULL;
    if (!se_n3ds_opener)
      say(err, errSize, "This build has no 3DS games");
    free(bytes);
    if (e)
      snprintf(e->path, sizeof e->path, "%s", save);
    return e;
  }
  const bool ds = ends_with(rom, ".nds");
  uint8_t *romBytes = read_file(rom, &romSize, (ds ? 512u : 64u) * 1024 * 1024);
  if (!romBytes) {
    free(bytes);
    say(err, errSize, "Couldn't read the game file");
    return NULL;
  }
  struct save_edit *e = NULL;
  if (!ds)
    e = se_open_gen3(bytes, saveSize, romBytes, romSize, err, errSize);
  else if (se_gen4_opener)
    e = se_gen4_opener(bytes, saveSize, romBytes, romSize, err, errSize);
  else
    say(err, errSize, "This build has no DS games");
  free(bytes);
  if (!e) {
    free(romBytes);
    return NULL;
  }
  snprintf(e->path, sizeof e->path, "%s", save);
  return e;
}

void se_close(struct save_edit *e) {
  if (e && e->ops)
    e->ops->free(e);
}

struct resume_scan {
  const char *prefix;
  char names[16][512];
  int count;
};
static void resume_each(const char *name, void *user) {
  struct resume_scan *s = user;
  size_t n = strlen(name), p = strlen(s->prefix), tail = strlen(".resume.ss");
  if (s->count < 16 && n >= p + tail && n < sizeof s->names[0] && !strncmp(name, s->prefix, p) &&
      !strcmp(name + n - tail, ".resume.ss"))
    snprintf(s->names[s->count++], sizeof s->names[0], "%s", name);
}
int se_set_resume_aside(const char *statesDir, const char *romFile, time_t now) {
  struct resume_scan s = {romFile, {{0}}, 0};
  if (!pocket_list_dir(statesDir, resume_each, &s))
    return 0; /* no states folder: nothing to set aside */
  struct tm tm;
  pocket_localtime(&now, &tm);
  char stamp[32];
  strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &tm);
  int moved = 0;
  for (int i = 0; i < s.count; i++) {
    char from[1100], to[1200];
    snprintf(from, sizeof from, "%s/%s", statesDir, s.names[i]);
    snprintf(to, sizeof to, "%s.before-edit-%s", from, stamp);
    if (!pocket_replace(from, to))
      return -1;
    moved++;
  }
  return moved;
}

bool se_save(struct save_edit *e, char *backup, size_t backupSize, char *err, size_t errSize) {
  uint8_t *out = NULL;
  size_t size = 0;
  if (!e->ops->build(e, &out, &size, err, errSize))
    return false;
  size_t oldSize = 0;
  uint8_t *old = read_file(e->path, &oldSize, 2 * 1024 * 1024);
  if (!old) {
    free(out);
    say(err, errSize, "Couldn't read the save again; nothing written");
    return false;
  }
  char stamp[32], bak[1100], tmp[1100];
  time_t now = time(NULL);
  struct tm tm;
#ifdef _WIN32
  localtime_s(&tm, &now);
#else
  localtime_r(&now, &tm);
#endif
  strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &tm);
  snprintf(bak, sizeof bak, "%s.before-edit-%s.sav", e->path, stamp);
  size_t pathLen = strlen(e->path);
  if (pathLen > 5 && !strcmp(e->path + pathLen - 5, "/main")) {
    /* A 3DS cart's "main": the backup goes beside its save folder, not in it (the folder is copied whole by SAVE SLOTS
     * and the 3DS backups, and the game's archive holds only its own files). */
    snprintf(bak, sizeof bak, "%.*s.before-edit-%s.main", (int)(pathLen - 5), e->path, stamp);
  }
  size_t backSize = 0;
  uint8_t *back = NULL;
  bool backed = write_file(bak, old, oldSize) && (back = read_file(bak, &backSize, 2 * 1024 * 1024)) &&
                backSize == oldSize && !memcmp(back, old, oldSize);
  free(back);
  free(old);
  if (!backed) {
    free(out);
    say(err, errSize, "Couldn't back the save up; nothing written");
    return false;
  }
  snprintf(tmp, sizeof tmp, "%s.tmp", e->path);
  bool ok = write_file(tmp, out, size) && replace_file(tmp, e->path);
  free(out);
  if (!ok) {
    remove(tmp);
    say(err, errSize, "Couldn't write the save; the old one is untouched");
    return false;
  }
  size_t againSize = 0;
  uint8_t *again = read_file(e->path, &againSize, 2 * 1024 * 1024);
  ok = again && e->ops->verify(e, again, againSize, err, errSize);
  free(again);
  if (!ok) {
    if (!err || !*err)
      say(err, errSize, "The written save didn't read back");
    /* Put the backup back: a write that can't be proven isn't kept. */
    size_t bs = 0;
    uint8_t *b = read_file(bak, &bs, 2 * 1024 * 1024);
    if (b) {
      write_file(tmp, b, bs);
      replace_file(tmp, e->path);
      free(b);
    }
    return false;
  }
  e->dirty = false;
  if (backup && backupSize)
    snprintf(backup, backupSize, "%s", bak);
  return true;
}

/* ---- Gen 3 ---- */

#define SECTOR 0x1000
#define DATA 0xF80
#define SECTORS 14
#define ID_OFF 0xFF4
#define SUM_OFF 0xFF6
#define SIG_OFF 0xFF8
#define COUNT_OFF 0xFFC
#define SIGNATURE 0x08012025u
#define PLAY_TIME_OFF 0x0E /* SaveBlock2.playTimeHours (u16), then minutes, seconds and frames (a byte each) */
#define STORAGE_SIZE 0x83D0
#define ST_SIZE(g) ((size_t)((g)->f->storageSize ? (g)->f->storageSize : STORAGE_SIZE))
#define BOXES 14
#define BOX_SLOTS 30
#define BOX_MON 80
#define PARTY_MON 100
#define FIRST_HM 339
#define SPECIES_UNOWN 201
#define SPECIES_SHEDINJA 303

/* MEDICINE: Heart and Soul's and R.O.W.E.'s; BATTLE ITEMS, TYPE ITEMS, MEGA STONES, POWER-UP: R.O.W.E.'s own */
enum { P_ITEMS, P_KEY, P_BALLS, P_TMHM, P_BERRIES, P_MEDICINE, P_BATTLE, P_TYPE, P_MEGA, P_POWERUP, P_COUNT };

struct g3_format {
  const char *label;
  int sb2Size, sb1Size, partyCountOff, partyOff, moneyOff, keyOff, coinsOff, pocketsOff;
  int slots[P_COUNT];
  int stackMax;
  int data;      /* a sector's share of a block (retail 0xF80; FireRed hacks fill 0xFF0 of it) */
  uint32_t sig;  /* the sectors' signature */
  bool kanto;    /* FireRed's numbering (its bag pockets, its flags) */
  int storageSize; /* PokemonStorage's size (0 = STORAGE_SIZE) */
};

static const struct g3_format G3_RS = {"RUBY / SAPPHIRE", 0x890, 0x3AC0, 0x234, 0x238, 0x490, -1, 0x494, 0x560,
                                       {20, 20, 16, 64, 46}, 99, DATA, SIGNATURE, false, 0};
static const struct g3_format G3_E = {"EMERALD", 0xF2C, 0x3D88, 0x234, 0x238, 0x490, 0xAC, 0x494, 0x560,
                                      {30, 30, 16, 64, 46}, 99, DATA, SIGNATURE, false, 0};
static const struct g3_format G3_FRLG = {"FIRERED / LEAFGREEN", 0xF24, 0x3D68, 0x34, 0x38, 0x290, 0xF20, 0x294, 0x310,
                                         {42, 30, 13, 58, 43}, 999, DATA, SIGNATURE, true, 0};
/* FireRed hacks that fill 0xFF0 bytes of each sector (Gaia, Odyssey, Radical Red; Unbound signs its own way). The
 * blocks keep FireRed's sizes; the bag and the extra boxes are elsewhere (struct g3_hack). */
static const struct g3_format G3_FF0 = {"FIRERED HACK", 0xF24, 0x3D68, 0x34, 0x38, 0x290, 0xF20, 0x294, 0x310,
                                        {42, 30, 13, 58, 43}, 999, 0xFF0, SIGNATURE, true, 0};
static const struct g3_format G3_UNBOUND = {"FIRERED HACK", 0xF24, 0x3D68, 0x34, 0x38, 0x290, 0xF20, 0x294, 0x310,
                                            {42, 30, 13, 58, 43}, 999, 0xFF0, 0x01121999u, true, 0};
/* pokeemerald-expansion builds that keep Emerald's places but blocks of their own sizes (the ROM's table of 14
 * {offset, size}: Wishes 0x08CED1B0, Petalburg 0x08D1CD3C). Their records are retail's, with fields packed into the
 * high bits (the config's masks). */
static const struct g3_format G3_WISHES = {"EMERALD HACK", 0xF44, 0x3CD4, 0x234, 0x238, 0x490, 0xAC, 0x494, 0x560,
                                           {30, 30, 16, 64, 46}, 99, DATA, SIGNATURE, false, 0x8560};
/* Wishes v1.3.2 (its table at 0x08D415A8): SaveBlock1 grew by 0xA8, past everything the editor touches. */
static const struct g3_format G3_WISHES_V1_3_2 = {"EMERALD HACK", 0xF44, 0x3D7C, 0x234, 0x238, 0x490, 0xAC, 0x494, 0x560,
                                                  {30, 30, 16, 64, 46}, 99, DATA, SIGNATURE, false, 0x8560};
/* Heart and Soul: its party 4 bytes on (the count at 0x238), money and coins too, and six pockets of its own. */
static const struct g3_format G3_HEART_AND_SOUL = {"EMERALD HACK", 0xF34, 0x3D90, 0x238, 0x23C, 0x494, 0xAC, 0x498, 0x564,
                                                   {0}, 99, DATA, SIGNATURE, false, 0x8560};
static const struct g3_format G3_PETALBURG = {"EMERALD HACK", 0xF2C, 0x3CD0, 0x234, 0x238, 0x490, 0xAC, 0x494, 0x560,
                                              {30, 30, 16, 64, 46}, 99, DATA, SIGNATURE, false, 0x8560};
/* R.O.W.E. 2.x: blocks of its own sizes filling 0xFF4 bytes a sector (the ROM's table at 0x090026B4), money at 0x400
 * under the key at SaveBlock2 + 0x40, no coins the editor knows, and 21 boxes of 52-byte records (struct g3_hack). */
static const struct g3_format G3_ROWE = {"EMERALD HACK", 0xCC0, 0x35F0, 0x234, 0x238, 0x400, 0x40, -1, 0,
                                         {0}, 999, 0xFF4, SIGNATURE, false, 0x80D0};
/* Modern Emerald 3.6: retail Emerald's records and places, but 0xFF4 bytes a sector (its sSaveSlotLayout at
 * 0x0891FAC8), a 90-slot Items pocket that moves the others on, the key at SaveBlock2 + 0xBC and 15 boxes. */
static const struct g3_format G3_MODERN_EMERALD = {"EMERALD HACK", 0xF8C, 0x3DAC, 0x234, 0x238, 0x490, 0xBC, 0x494,
                                                   0x560, {90, 30, 16, 64, 46}, 99, 0xFF4, SIGNATURE, false, 0x8D3C};

/* SaveBlock1's pocket (P_*) for each struct Item.pocket value (index 1 .. 5). The games number them differently:
 * pokeemerald / pokeruby's POCKET_ITEMS 1, POCKET_POKE_BALLS 2, POCKET_TM_HM 3, POCKET_BERRIES 4, POCKET_KEY_ITEMS 5;
 * pokefirered's POCKET_ITEMS 1, POCKET_KEY_ITEMS 2, POCKET_POKE_BALLS 3, POCKET_TM_CASE 4, POCKET_BERRY_POUCH 5 (its
 * bag's own order). Reading FireRed's numbers as Emerald's put Poke Balls under TMs and key items under Poke Balls. */
static const int POCKET_OF_HOENN[6] = {-1, P_ITEMS, P_BALLS, P_TMHM, P_BERRIES, P_KEY};
static const int POCKET_OF_KANTO[6] = {-1, P_ITEMS, P_KEY, P_BALLS, P_TMHM, P_BERRIES};
int se_gen3_pocket_of(bool kanto, int gamePocket) {
  return gamePocket >= 1 && gamePocket <= 5 ? (kanto ? POCKET_OF_KANTO : POCKET_OF_HOENN)[gamePocket] : -1;
}
/* The FireRed hacks EDIT SAVE knows, by the ROM's SHA-1 (where they keep things moves from build to build). Each keeps
 * FireRed's blocks with 0xFF0 bytes a sector and saves more past the storage block in sector 13 (RAM from tailBase on);
 * CFRU's (Unbound, Radical Red) also write flash sectors 30 and 31 whole, RAM 0x0203C038 on, right after that. Their
 * party is plain (substructs in Growth, Attacks, EVs, Misc order, no checksum); the PC is plain 80-byte records
 * (HB_PLAIN, 14 boxes) or CFRU's 58-byte ones (HB_CFRU: 19 boxes in the storage block, 6 more where the config's
 * cfruExtra says). The bag's pockets (P_* order) are RAM addresses, found by filling each from gBagPockets and saving. */
/* HB_RETAIL: retail's records where retail keeps them, in blocks of the format's own sizes. */
enum { HB_PLAIN, HB_CFRU, HB_EXPANSION, HB_ROWE, HB_RETAIL };
#define SB2_RAM 0x02024588u
#define SB1_RAM 0x0202552Cu
static const int EXPANSION_POCKETS[] = {P_ITEMS, P_BALLS, P_TMHM, P_BERRIES, P_KEY};
static const int HNS_POCKETS[] = {P_ITEMS, P_MEDICINE, P_BALLS, P_TMHM, P_BERRIES, P_KEY};
struct g3_hack {
  const char *sha1;
  const struct g3_format *f;
  int box, boxes;
  uint32_t tailBase;
  bool raw30;
  uint32_t pocket[P_COUNT]; /* 0: the format's own pockets */
  int slots[P_COUNT];
  uint32_t moves; /* gMovesInfo (expansion: moveStride bytes a move, PP 6 bits at byte 14), 0 = found as retail's */
  int moveStride;
  const int *pocketOf; /* expansion: the editor's pocket (P_*) for each of the game's (counted from 0) */
  int pocketCount;
  uint32_t items; /* expansion: gItems (itemStride bytes an item, its name's pointer at 20, its pocket byte 30's top 5 bits,
                   * counted from 0: items, balls, TMs, berries, key items) */
  int itemStride;
  int movePpOff; /* R.O.W.E.: the PP's byte in its moveStride-byte moves */
};
#define HACK_PLAIN_BAG {0x0203C930u, 0x0203C7D0u, 0x0203C8C0u, 0x0202583Cu, 0x02025A3Cu}
#define HACK_CFRU_BAG {0x0203BB20u, 0x0203C228u, 0x0203C354u, 0x0203C41Cu, 0x0203C61Cu}, {450, 75, 50, 128, 75}, 0, 0, NULL, 0, 0, 0
static const struct g3_hack HACKS[] = {
    /* Gaia v3.2: its items pocket holds 400 but only the first 357 are saved */
    {"d5b1e77975fcda831e0e9a7b527906bf3f40ecd0", &G3_FF0, HB_PLAIN, 14, 0x0203C324u, false, HACK_PLAIN_BAG,
     {357, 60, 28, 128, 67}, 0, 0, NULL, 0, 0, 0},
    {"8745ddbdbfadf6abaf66de4e9055923b62eb4668", &G3_FF0, HB_PLAIN, 14, 0x0203C424u, false, HACK_PLAIN_BAG,
     {400, 60, 28, 128, 67}, 0, 0, NULL, 0, 0, 0}, /* Odyssey */
    {"b4776b82a4c7915d0fadeaa27e013523f99dfd94", &G3_UNBOUND, HB_CFRU, 25, 0x0203B498u, true, HACK_CFRU_BAG},
    {"964f951a0fdaf209e4ea1344883ef0d557bb3a80", &G3_FF0, HB_CFRU, 25, 0x0203B498u, true, HACK_CFRU_BAG}, /* RR */
    /* The expansion ones: Emerald's records and boxes, so only the blocks' sizes and the move table are their own */
    {"60182b934d2e8eb3eef226a9bbc25e5df6becd4f", &G3_WISHES, HB_EXPANSION, 14, 0, false, {0}, {0}, 0x086D00FCu, 68,
     EXPANSION_POCKETS, 5, 0x086AF774u, 44},
    {"4a0eb6afb076aad32deadf8531da8dc8d2929cbf", &G3_WISHES_V1_3_2, HB_EXPANSION, 14, 0, false, {0}, {0}, 0x0870AAF4u, 68,
     EXPANSION_POCKETS, 5, 0x086E937Cu, 44}, /* v1.3.2 */
    {"648c88a4fd099e6bcb4fcca79b06878b7fb28d06", &G3_PETALBURG, HB_EXPANSION, 14, 0, false, {0}, {0}, 0x0872F8E4u,
     68, EXPANSION_POCKETS, 5, 0x086FDAC0u, 48},
    {"0870a6d8a1033d48ad5b78adc58ff691a93374e9", &G3_PETALBURG, HB_EXPANSION, 14, 0, false, {0}, {0}, 0x087501ECu,
     68, EXPANSION_POCKETS, 5, 0x0871E358u, 48}, /* v1.14.2: v1.12.2's blocks (0x08D3D8DC) */
    /* Heart and Soul: its pockets' places in SaveBlock1 (gBagPockets), as RAM with SaveBlock1 at SB1_RAM */
    {"79ee6df0869c1773c8c6a5f764afc1f8d833d8bb", &G3_HEART_AND_SOUL, HB_EXPANSION, 14, 0, false,
     {SB1_RAM + 0x564, SB1_RAM + 0x914, SB1_RAM + 0xA04, SB1_RAM + 0xAA0, SB1_RAM + 0xD20, SB1_RAM + 0xE28},
     {236, 60, 39, 160, 66, 92}, 0x087B5C68u, 68, HNS_POCKETS, 6, 0x0878EFC0u, 44, 0},
    /* R.O.W.E. v2.1.9.1: its ten pockets in SaveBlock1 (gBagPockets; its TM case is kept apart, outside the save
     * blocks), moves 56 bytes each with the PP at 5 */
    {"81bd0f4bfa1c04ab2c6faab1bddd10e8a390ea77", &G3_ROWE, HB_ROWE, 21, 0, false,
     {SB1_RAM + 0x4D0, SB1_RAM + 0x610, SB1_RAM + 0x6D8, 0, SB1_RAM + 0x770, SB1_RAM + 0x888, SB1_RAM + 0x928,
      SB1_RAM + 0xBD0, SB1_RAM + 0xD10, SB1_RAM + 0xAB8},
     {80, 50, 31, 0, 70, 40, 100, 80, 47, 70}, 0x08435298u, 56, NULL, 0, 0, 0, 5},
    /* Modern Emerald v3.6: gBattleMoves found as retail's, gSpeciesInfo 40 bytes a species (the config's) */
    {"ab3bc012598d73dce965450df79893aeff97c834", &G3_MODERN_EMERALD, HB_RETAIL, 15, 0, false, {0}, {0}, 0, 0, NULL, 0,
     0, 0, 0},
};

#define STORAGE_RAM 0x02029314u
#define RAW30_OFF 0x1E000
#define RAW30_SIZE 0x2000
#define CFRU_RECORD 58
#define CFRU_IN_STORAGE 19

static const char *const POCKET_NAME[P_COUNT] = {"ITEMS",        "KEY ITEMS",  "POKé BALLS",  "TMs & HMs",
                                                 "BERRIES",      "MEDICINE",   "BATTLE ITEMS", "TYPE ITEMS",
                                                 "MEGA STONES",  "POWER-UP"};

/* gSubstructOrders: where Growth (0), Attacks (1), EVs (2) and Misc (3) are stored, by personality % 24. */
static const char ORDERS[24][5] = {"ABCD", "ABDC", "ACBD", "ACDB", "ADBC", "ADCB", "BACD", "BADC",
                                   "BCAD", "BCDA", "BDAC", "BDCA", "CABD", "CADB", "CBAD", "CBDA",
                                   "CDAB", "CDBA", "DABC", "DACB", "DBAC", "DBCA", "DCAB", "DCBA"};

struct g3 {
  const struct g3_format *f;
  struct pd_game game;
  uint8_t *rom;
  size_t romSize;
  uint8_t *raw; /* the file as read */
  size_t rawSize;
  int slot;
  uint32_t counter;
  int rotation;
  uint8_t *sb2, *sb1, *storage; /* the loaded slot's blocks, changed in place */
  uint32_t baseStats;           /* gBaseStats (28 bytes a species), 0 = not found */
  char title[96];
  char nameBuf[64];
  char ability[2][24];
  int tables; /* ST_*: the retail game whose move lists hold (retail_tables), ST_NONE = the ROM's own only */
  struct gba_machines machines; /* a hack's TM / HM lists, found when first asked for (learnRead) */
  bool learnRead, evosHold;     /* evosHold: the evolutions the config names are the ones the game reads */
  uint32_t eggMoves; /* gEggMoves' offset in the ROM (mp_egg_table), 0 = not found */
  /* A FireRed hack (HACKS): NULL for the retail games. The editor works on retail's forms (encrypted 80 / 100-byte
   * records, the party in place in sb1, the boxes in BOXES); g3_build turns them back into the hack's own. */
  const struct g3_hack *hack;
  uint8_t *sec;              /* the loaded slot's 14 sectors by id, whole: what lies past each block is kept */
  uint8_t *ext;              /* sector 13 past the storage block, then (raw30) flash sectors 30 and 31 */
  int extSize, tailSize;
  uint8_t *boxes, *boxes0;   /* every box's records as retail's, now and as loaded */
  uint8_t party0[6 * PARTY_MON], partyGame[6 * PARTY_MON]; /* the party as loaded: retail's form, the game's own */
  uint32_t moves;            /* gBattleMoves (12 bytes a move), 0 = not found */
  uint8_t *party;            /* the party as retail's records: in SaveBlock1, or (R.O.W.E.) a buffer of its own */
};

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
static uint32_t rd32(const uint8_t *p) { return (uint32_t)rd16(p) | (uint32_t)rd16(p + 2) << 16; }
static void wr16(uint8_t *p, unsigned v) {
  p[0] = (uint8_t)v;
  p[1] = (uint8_t)(v >> 8);
}
static void wr32(uint8_t *p, uint32_t v) {
  wr16(p, v & 0xFFFF);
  wr16(p + 2, v >> 16);
}

static int chunk(const struct g3_format *f, int id) {
  int size, n;
  if (id == 0)
    return f->sb2Size;
  if (id <= 4)
    size = f->sb1Size, n = id - 1;
  else
    size = f->storageSize ? f->storageSize : STORAGE_SIZE, n = id - 5;
  int left = size - n * f->data;
  return left < 0 ? 0 : left > f->data ? f->data : left;
}

static uint16_t sector_sum(const uint8_t *p, int size) {
  uint32_t sum = 0;
  for (int i = 0; i + 4 <= size; i += 4)
    sum += rd32(p + i);
  return (uint16_t)((sum >> 16) + sum);
}

enum slot_status { SLOT_OK, SLOT_EMPTY, SLOT_CORRUPT };
struct slot_read {
  enum slot_status status;
  uint32_t counter;
  bool sameCounter;
  int base[SECTORS];
};

static struct slot_read read_slot(const struct g3_format *f, const uint8_t *b, int slot) {
  struct slot_read s = {SLOT_EMPTY, 0, true, {0}};
  bool any = false, first = true;
  unsigned valid = 0;
  for (int i = 0; i < SECTORS; i++)
    s.base[i] = -1;
  for (int i = 0; i < SECTORS; i++) {
    int off = (slot * SECTORS + i) * SECTOR;
    if (rd32(b + off + SIG_OFF) != f->sig)
      continue;
    any = true;
    int id = rd16(b + off + ID_OFF);
    if (id >= SECTORS || rd16(b + off + SUM_OFF) != sector_sum(b + off, chunk(f, id)))
      continue;
    if (s.base[id] >= 0) {
      s.status = SLOT_CORRUPT;
      return s;
    }
    s.base[id] = off;
    valid |= 1u << id;
    uint32_t c = rd32(b + off + COUNT_OFF);
    if (!first && c != s.counter)
      s.sameCounter = false;
    s.counter = c;
    first = false;
  }
  s.status = !any ? SLOT_EMPTY : valid == (1u << SECTORS) - 1 ? SLOT_OK : SLOT_CORRUPT;
  return s;
}

/* Parses B as F: which slot the game loads, its blocks copied into the editor (when G is given). */
static const char *g3_parse(const struct g3_format *f, const uint8_t *b, size_t size, struct g3 *g, int *slotOut,
                            uint32_t *counterOut, enum slot_status *otherOut) {
  if (size < 2 * SECTORS * SECTOR)
    return "This file is too small for a GBA Pokemon save";
  struct slot_read s[2] = {read_slot(f, b, 0), read_slot(f, b, 1)};
  int pick;
  if (s[0].status != SLOT_OK && s[1].status != SLOT_OK)
    return s[0].status == SLOT_EMPTY && s[1].status == SLOT_EMPTY
               ? "The save is empty: save once in the game first"
               : "This save isn't laid out like this game's own saves (a hack with its own save format?), so the "
                 "editor won't change it";
  if (s[0].status == SLOT_OK && s[1].status == SLOT_OK) {
    uint32_t c0 = s[0].counter, c1 = s[1].counter;
    bool wrap = (c0 == 0xFFFFFFFFu && c1 == 0) || (c0 == 0 && c1 == 0xFFFFFFFFu);
    pick = wrap ? (c0 == 0xFFFFFFFFu ? 1 : 0) : c0 < c1 ? 1 : 0;
  } else
    pick = s[0].status == SLOT_OK ? 0 : 1;
  if (!s[pick].sameCounter)
    return "The save's sectors disagree on its save counter";
  *slotOut = pick;
  *counterOut = s[pick].counter;
  *otherOut = s[1 - pick].status;
  if (g) {
    for (int id = 0; id < SECTORS; id++) {
      const uint8_t *src = b + s[pick].base[id];
      int n = chunk(f, id);
      if (id == 0)
        memcpy(g->sb2, src, (size_t)n);
      else if (id <= 4)
        memcpy(g->sb1 + (id - 1) * f->data, src, (size_t)n);
      else
        memcpy(g->storage + (id - 5) * f->data, src, (size_t)n);
      if (g->sec)
        memcpy(g->sec + id * SECTOR, src, SECTOR);
    }
    g->rotation = (s[pick].base[0] / SECTOR) % SECTORS;
  }
  return NULL;
}

/* SAVE BACKUPS' check (save_edit.h): the first of the retail layouts B reads as, with a whole slot; else how near any
 * came (a damaged save still has most of a slot's sectors signed and summed right, a hack's own layout few or none). */
int se_check_gen3(const uint8_t *b, size_t size, struct se_check *out) {
  static const struct g3_format *const FORMATS[] = {&G3_E,    &G3_FRLG,   &G3_RS,
                                                    &G3_FF0,  &G3_UNBOUND, &G3_WISHES, &G3_WISHES_V1_3_2, &G3_PETALBURG,
                                                    &G3_ROWE, &G3_MODERN_EMERALD};
  struct se_check none = {SE_CHECK_UNKNOWN, -1, -1, -1};
  if (out)
    *out = none;
  if (!b || size < 2 * SECTORS * SECTOR)
    return SE_CHECK_UNKNOWN;
  int best = 0;
  for (int k = 0; k < (int)(sizeof FORMATS / sizeof *FORMATS); k++) {
    const struct g3_format *f = FORMATS[k];
    int slot;
    uint32_t counter;
    enum slot_status other;
    if (!g3_parse(f, b, size, NULL, &slot, &counter, &other)) {
      struct slot_read r = read_slot(f, b, slot);
      const uint8_t *sb2 = b + r.base[0], *sb1 = b + r.base[1];
      if (out) {
        out->status = SE_CHECK_OK;
        out->hours = rd16(sb2 + PLAY_TIME_OFF);
        out->minutes = sb2[PLAY_TIME_OFF + 2];
        int party = sb1[f->partyCountOff];
        out->party = party >= 0 && party <= 6 ? party : -1;
      }
      return SE_CHECK_OK;
    }
    for (int sl = 0; sl < 2; sl++) {
      int whole = 0;
      for (int i = 0; i < SECTORS; i++) {
        int off = (sl * SECTORS + i) * SECTOR;
        int id = rd16(b + off + ID_OFF);
        if (rd32(b + off + SIG_OFF) == f->sig && id < SECTORS &&
            rd16(b + off + SUM_OFF) == sector_sum(b + off, chunk(f, id)))
          whole++;
      }
      if (whole > best)
        best = whole;
    }
  }
  // Half a slot or more summed right under a retail layout, yet no slot whole: damaged, not a layout of its own.
  int status = best >= SECTORS / 2 ? SE_CHECK_DAMAGED : SE_CHECK_UNKNOWN;
  if (out)
    out->status = status;
  return status;
}

static struct g3 *G(struct save_edit *e) { return (struct g3 *)e->impl; }

static uint32_t key32(struct g3 *g) { return g->f->keyOff >= 0 ? rd32(g->sb2 + g->f->keyOff) : 0; }

/* A hack's RAM address as a place in the editor's blocks (len bytes from it in one of them), NULL when it isn't saved. */
static uint8_t *ram(struct g3 *g, uint32_t addr, size_t len) {
  struct {
    uint32_t base;
    uint8_t *p;
    size_t n;
  } at[4] = {{SB2_RAM, g->sb2, (size_t)g->f->sb2Size},
             {SB1_RAM, g->sb1, (size_t)g->f->sb1Size},
             {STORAGE_RAM, g->storage, ST_SIZE(g)},
             {g->hack ? g->hack->tailBase : 0, g->ext, (size_t)g->extSize}};
  for (int i = 0; i < 4; i++)
    if (at[i].p && addr >= at[i].base && addr - at[i].base + len <= at[i].n)
      return at[i].p + (addr - at[i].base);
  return NULL;
}

static int pocket_slots(struct g3 *g, int p) {
  return p < 0 || p >= P_COUNT ? 0 : g->hack && g->hack->pocket[0] ? g->hack->slots[p] : g->f->slots[p];
}
static uint8_t *pocket_at(struct g3 *g, int p) {
  if (g->hack && g->hack->pocket[0])
    return ram(g, g->hack->pocket[p], (size_t)g->hack->slots[p] * 4);
  int off = g->f->pocketsOff;
  for (int i = 0; i < p; i++)
    off += g->f->slots[i] * 4;
  return g->sb1 + off;
}
static const char *g3_item_name(struct save_edit *e, int id);
/* An HM: retail's eight from FIRST_HM; an expansion build numbers its items its own way, so there by its name. */
static bool is_hm_of(struct save_edit *e, int item) {
  struct g3 *g = G(e);
  if (g->hack && g->hack->box == HB_EXPANSION) {
    const char *n = g3_item_name(e, item);
    return n && n[0] == 'H' && n[1] == 'M';
  }
  return item >= FIRST_HM && item <= FIRST_HM + 7;
}

/* -- tables -- */

static bool rom_at(struct g3 *g, uint32_t addr, void *out, size_t n) { return pd_rom_read(&g->game, addr, out, n); }

/* A hack's gBattleMoves (12 bytes a move, PP at +4): CFRU's from its config, else found by MOVE_NONE's record (no
 * power, no accuracy; Gaia gives it PP) with Pound's and Scratch's (both Normal, 40 power, 100 accuracy, 35 PP) at 1
 * and 10. 0 when it isn't there. */
static uint32_t find_moves(struct g3 *g) {
  if (g->hack && g->hack->moves)
    return g->hack->moves;
  const struct pd_pc_storage *pc = g->game.cfg->pcStorage;
  if (pc && pc->format == PD_BOX_CFRU && pc->cfruMoves)
    return pc->cfruMoves;
  static const uint8_t pound[5] = {0, 40, 0, 100, 35};
  for (size_t i = 0; i + 12 * 11 <= g->romSize; i += 4)
    if (!memcmp(g->rom + i + 12, pound, 5) && !memcmp(g->rom + i + 120, pound, 5) && !g->rom[i + 1] && !g->rom[i + 3])
      return 0x08000000u + (uint32_t)i;
  return 0;
}

/* A move's PP before PP Ups; -1 for one the editor can't give (CFRU's boxes keep 10 bits a move). */
static int move_pp(struct g3 *g, int mv) {
  if (mv <= 0)
    return -1;
  if (!g->hack) {
    /* The ROM's own move table: a hack on retail's save layout can have more moves than retail's. */
    int pp = pd_move_base_pp(&g->game, mv);
    return pp > 0 ? pp : mv < pd_move_pp_count ? pd_move_pp[mv] : -1;
  }
  uint8_t r[16];
  if (g->hack->box == HB_ROWE) {
    if (mv > 0x3FF || !g->moves ||
        !rom_at(g, g->moves + (uint32_t)(g->hack->moveStride * mv + g->hack->movePpOff), r, 1) || !r[0])
      return -1;
    return r[0];
  }
  if (g->hack->box == HB_EXPANSION) {
    int mask = g->game.cfg->moveMask ? g->game.cfg->moveMask : 0xFFFF;
    if (mv > mask || !rom_at(g, g->moves + (uint32_t)(g->hack->moveStride * mv) + 14, r, 1))
      return -1;
    return r[0] & 63;
  }
  if ((g->hack->box == HB_CFRU && mv > 0x3FF) || !g->moves || !rom_at(g, g->moves + 12u * (uint32_t)mv, r, 12))
    return -1;
  return r[4];
}

static const char *g3_species_name(struct save_edit *e, int id) {
  struct g3 *g = G(e);
  if (id <= 0 || id >= PD_SPECIES_EGG)
    return NULL;
  const struct pd_text *t = g->game.cfg->text;
  if (!(t && t->species) && (id >= 412 || (id >= 252 && id <= 276)))
    return NULL; /* retail's numbering: 252-276 are the unused slots, 412 the egg */
  if (t && t->species && id == (g->game.cfg->eggSpecies ? g->game.cfg->eggSpecies : 412))
    return NULL;
  const char *n = pd_species_name(&g->game, id, g->nameBuf, sizeof g->nameBuf);
  if (!n || !*n || *n == '#' || *n == '?' || *n == '-')
    return NULL;
  return n;
}
static int g3_species_max(struct save_edit *e) {
  const struct pd_text *t = G(e)->game.cfg->text;
  return t && t->species ? t->speciesCount - 1 : 411;
}
static const char *g3_move_name(struct save_edit *e, int id) {
  struct g3 *g = G(e);
  if (id <= 0)
    return NULL;
  const char *n = pd_move_name(&g->game, id, g->nameBuf, sizeof g->nameBuf);
  return n && *n && strncmp(n, "MOVE#", 5) && *n != '-' ? n : NULL;
}
static int g3_move_max(struct save_edit *e) {
  const struct pd_text *t = G(e)->game.cfg->text;
  return (t && t->moves ? t->movesCount : pd_moves_count) - 1;
}
static const char *g3_item_name(struct save_edit *e, int id) {
  struct g3 *g = G(e);
  if (id <= 0)
    return NULL;
  const char *n = pd_item_name(&g->game, id);
  return n && *n && *n != '?' ? n : NULL;
}
static int g3_item_max(struct save_edit *e) {
  const struct pd_text *t = G(e)->game.cfg->text;
  if (t && t->items)
    return t->itemsCount - 1;
  return (G(e)->game.kind == PD_GAME_EMERALD ? pd_item_names_emerald_count : pd_item_names_firered_count) - 1;
}

/* The pocket (P_*) an item goes in, from struct Item.pocket in the ROM's gItems; -1 when it can't be read. The record is
 * retail's from its itemId on (price, holdEffect, holdEffectParam, description, importance, registrability, pocket):
 * the pocket 12 bytes after the id, the description 6 after it (44-byte records with the id at 14, 40-byte ones with
 * it at 10); a record whose id isn't the item's own isn't trusted. The byte is read with the game's own numbering
 * (POCKET_OF_*). A game numbering its items as retail does and without such a table falls back to retail's ranges. */
static int item_pocket(struct g3 *g, int item) {
  const struct pd_item_descs *t = g->game.cfg->itemDescs;
  if (item <= 0)
    return -1;
  if (g->hack && g->hack->items) {
    uint8_t rec[32];
    uint32_t name;
    if (!rom_at(g, g->hack->items + (uint32_t)(g->hack->itemStride * item), rec, sizeof rec) ||
        (name = rd32(rec + 20)) < 0x08000000u || name >= 0x08000000u + g->romSize)
      return -1; /* past the table: no name of its own */
    int p = rec[30] >> 3;
    return p < g->hack->pocketCount ? g->hack->pocketOf[p] : -1;
  }
  if (t && !t->first && t->idOff >= 0 && t->descOff == t->idOff + 6 && t->stride >= t->idOff + 13 &&
      t->stride <= 64 && (!t->count || item < (int)t->count)) {
    uint8_t rec[64];
    if (rom_at(g, t->base + (uint32_t)t->stride * (uint32_t)item, rec, (size_t)t->stride) &&
        rd16(rec + t->idOff) == item) {
      int p = rec[t->idOff + 12];
      return se_gen3_pocket_of(g->f->kanto, p);
    }
    return -1;
  }
  const struct pd_text *names = g->game.cfg->text;
  if (names && names->items)
    return -1; /* its own numbering: retail's ranges would be wrong */
  if (item <= 12)
    return P_BALLS;
  if (item >= 133 && item <= 175)
    return P_BERRIES;
  if ((item >= 259 && item <= 288) || (item >= 349 && item <= 376))
    return P_KEY;
  if (item >= 289 && item <= 346)
    return P_TMHM;
  if (item < 259)
    return P_ITEMS;
  return -1;
}
/* The editor's pocket (P_*) for an item, -1 when it has none. */
static int g3_item_pocket(struct save_edit *e, int id) {
  if (!g3_item_name(e, id))
    return -1;
  return item_pocket(G(e), id);
}

/* gBaseStats' record as retail's 28 bytes. An expansion build's gSpeciesInfo (the config's stride) keeps the six
 * stats and types first, the gender ratio at its genderOff and the growth rate 3 bytes after it; its abilities are u16s
 * (species_abilities). */
/* R.O.W.E.'s gBaseStats: 64 bytes a species, the six stats as u16s, types at 12, the gender ratio at 24, the growth
 * rate at 27, its abilities u16s at 30 and 32 (the hidden one at 36). */
#define ROWE_STATS 64
static bool base_stats(struct g3 *g, int species, uint8_t out[28]) {
  const struct pd_dex_x *x = g->game.cfg->expansion;
  if (g->hack && g->hack->box == HB_ROWE) {
    uint8_t r[ROWE_STATS];
    if (!g->baseStats || species <= 0 || !rom_at(g, g->baseStats + (uint32_t)(species * ROWE_STATS), r, sizeof r))
      return false;
    memset(out, 0, 28);
    for (int i = 0; i < 6; i++)
      out[i] = (uint8_t)(rd16(r + 2 * i) > 255 ? 255 : rd16(r + 2 * i));
    out[6] = r[12], out[7] = r[13], out[8] = r[14];
    out[16] = r[24], out[19] = r[27];
    out[22] = r[30], out[23] = r[32];
    return rd16(r) != 0;
  }
  if (!x) {
    /* a stride of its own (Modern Emerald's 40) where the record starts as retail's 28 bytes */
    const struct pd_base_stats *bs = g->game.cfg->baseStats;
    uint32_t stride = bs && bs->stride > 28 && !bs->statsU16 && !bs->abilityU16 && bs->abilitiesOff == 0x16 &&
                              bs->genderOff == 0x10 ? (uint32_t)bs->stride : 28;
    return g->baseStats && rom_at(g, g->baseStats + (uint32_t)species * stride, out, 28);
  }
  uint8_t r[64];
  if (!g->baseStats || x->genderOff + 3 >= (int)sizeof r || x->abilitiesOff + 4 > (int)sizeof r ||
      !rom_at(g, g->baseStats + (uint32_t)(species * x->stride), r, sizeof r))
    return false;
  memset(out, 0, 28);
  memcpy(out, r, 9);
  out[16] = r[x->genderOff];
  out[19] = r[x->genderOff + 3];
  out[22] = r[x->abilitiesOff];
  out[23] = r[x->abilitiesOff + 2];
  return true;
}
/* The species' first and second ability ids (0 = none). */
static bool species_abilities(struct g3 *g, int species, int out[2]) {
  const struct pd_dex_x *x = g->game.cfg->expansion;
  uint8_t b[28], r[4];
  if (!base_stats(g, species, b))
    return false;
  out[0] = b[22], out[1] = b[23];
  if (g->hack && g->hack->box == HB_ROWE &&
      rom_at(g, g->baseStats + (uint32_t)(species * ROWE_STATS + 30), r, 4))
    out[0] = rd16(r), out[1] = rd16(r + 2);
  else if (x && rom_at(g, g->baseStats + (uint32_t)(species * x->stride + x->abilitiesOff), r, 4))
    out[0] = rd16(r), out[1] = rd16(r + 2);
  return true;
}

/* Fields an expansion build packs with others (the config's masks; retail's: whole). */
static unsigned mask_or(int m, unsigned all) { return m ? (unsigned)m : all; }
static int species_in(struct g3 *g, const uint8_t *data) {
  return (int)(rd16(data) & mask_or(g->game.cfg->speciesMask, 0xFFFF));
}
static int held_in(struct g3 *g, const uint8_t *data) {
  return (int)(rd16(data + 2) & mask_or(g->game.cfg->heldItemMask, 0xFFFF));
}
static int move_in(struct g3 *g, const uint8_t *data, int i) {
  return (int)(rd16(data + 12 + i * 2) & mask_or(g->game.cfg->moveMask, 0xFFFF));
}
static int pp_in(struct g3 *g, const uint8_t *data, int i) {
  return (int)(data[20 + i] & mask_or(g->game.cfg->ppMask, 0xFF));
}
static uint32_t exp_mask(struct g3 *g) { return g->hack && g->hack->box == HB_EXPANSION ? 0x1FFFFFu : 0xFFFFFFFFu; }
static uint32_t exp_in(struct g3 *g, const uint8_t *data) { return rd32(data + 4) & exp_mask(g); }
static void put16(uint8_t *p, unsigned mask, unsigned v) { wr16(p, (rd16(p) & ~mask) | (v & mask)); }
static void set_species(struct g3 *g, uint8_t *data, int v) {
  put16(data, mask_or(g->game.cfg->speciesMask, 0xFFFF), (unsigned)v);
}
static void set_held(struct g3 *g, uint8_t *data, int v) {
  put16(data + 2, mask_or(g->game.cfg->heldItemMask, 0xFFFF), (unsigned)v);
}
static void set_move(struct g3 *g, uint8_t *data, int i, int v) {
  put16(data + 12 + i * 2, mask_or(g->game.cfg->moveMask, 0xFFFF), (unsigned)v);
}
static void set_pp(struct g3 *g, uint8_t *data, int i, int v) {
  unsigned m = mask_or(g->game.cfg->ppMask, 0xFF);
  data[20 + i] = (uint8_t)((data[20 + i] & ~m) | ((unsigned)v & m));
}
static void set_exp(struct g3 *g, uint8_t *data, uint32_t v) {
  wr32(data + 4, (rd32(data + 4) & ~exp_mask(g)) | (v & exp_mask(g)));
}

static int growth_rate(struct g3 *g, int species) {
  uint8_t b[28];
  if (base_stats(g, species, b))
    return b[19] <= 5 ? b[19] : -1;
  if (!g->game.cfg->text && species > 0 && species < pd_growth_rates_count)
    return pd_growth_rates[species];
  return -1;
}

static int gender_ratio(struct g3 *g, int species) {
  uint8_t b[28];
  if (base_stats(g, species, b))
    return b[16];
  return pd_gender_ratio(&g->game, species);
}

static int level_for(int rate, uint32_t exp) {
  int level = 1;
  while (level < 100 && (long)exp >= pd_exp_at(rate, level + 1))
    level++;
  return level;
}

/* gBaseStats where the config doesn't say (FireRed rev 0 ...): BULBASAUR's and IVYSAUR's records, retail's numbering. */
static uint32_t find_base_stats(struct g3 *g) {
  if (g->game.cfg->speciesInfo && (!g->game.cfg->expansion || g->hack))
    return g->game.cfg->speciesInfo;
  if (g->game.cfg->expansion)
    return 0;
  static const uint8_t bulba[] = {45, 49, 49, 45, 65, 65, 12, 3}, ivy[] = {60, 62, 63, 60, 80, 80, 12, 3};
  for (size_t i = 28; i + 56 <= g->romSize; i += 4)
    if (!memcmp(g->rom + i, bulba, 8) && !memcmp(g->rom + i + 28, ivy, 8)) {
      bool zero = true;
      for (int k = 0; k < 28; k++)
        zero = zero && !g->rom[i - 28 + k];
      if (zero)
        return 0x08000000u + (uint32_t)(i - 28);
    }
  return 0;
}

static const char *g3_ability_name(struct g3 *g, int id, char *buf) {
  const struct pd_config *c = g->game.cfg;
  if (c->abilityNames && !c->abilityNamePtr && id > 0) {
    int len = c->abilityNameLength ? c->abilityNameLength : 13;
    int stride = c->abilityNameStride ? c->abilityNameStride : len;
    uint8_t raw[32];
    if (len < 32 && rom_at(g, c->abilityNames + (uint32_t)(id * stride), raw, (size_t)len)) {
      pd_gen3_text(raw, (size_t)len, buf, 24);
      if (*buf)
        return buf;
    }
  }
  snprintf(buf, 24, "ABILITY %d", id);
  return buf;
}

static bool g3_abilities(struct save_edit *e, int species, const char **first, const char **second) {
  struct g3 *g = G(e);
  int a[2];
  if (!species_abilities(g, species, a))
    return false;
  *first = g3_ability_name(g, a[0], g->ability[0]);
  *second = a[1] && a[1] != a[0] ? g3_ability_name(g, a[1], g->ability[1]) : NULL;
  return true;
}

/* The Western charset (pd_gen3_text's table) the other way round: a byte per character, 0 = none. */
static int encode_char(const char *s, int *used) {
  static char table[256][8];
  static bool built;
  if (!built) {
    for (int b = 0; b < 0xF7; b++) {
      uint8_t src[2] = {(uint8_t)b, 0xFF};
      pd_gen3_text(src, 2, table[b], sizeof table[b]);
    }
    built = true;
  }
  if (*s == ' ') {
    *used = 1;
    return 0x00;
  }
  int best = -1, bestLen = 0;
  for (int b = 1; b < 0xF7; b++) {
    int l = (int)strlen(table[b]);
    if (l > bestLen && !strncmp(s, table[b], (size_t)l))
      best = b, bestLen = l;
  }
  *used = bestLen;
  return best;
}

static bool encode_name(const char *s, uint8_t *out, int max) {
  memset(out, 0xFF, (size_t)max);
  int n = 0;
  while (*s) {
    int used = 0, b = encode_char(s, &used);
    if (b < 0 || n >= max)
      return false;
    out[n++] = (uint8_t)b;
    s += used;
  }
  return n > 0;
}

/* -- one record -- */

struct box_mon {
  uint8_t head[32];
  uint8_t data[48]; /* Growth, Attacks, EVs, Misc in logical order */
  bool ok;
};

static void decode_box(const uint8_t *r, struct box_mon *m) {
  memcpy(m->head, r, 32);
  uint32_t pid = rd32(r), key = pid ^ rd32(r + 4);
  const char *order = ORDERS[pid % 24];
  uint16_t sum = 0;
  for (int slot = 0; slot < 4; slot++) {
    int logical = order[slot] - 'A';
    for (int w = 0; w < 3; w++) {
      uint32_t word = rd32(r + 32 + slot * 12 + w * 4) ^ key;
      wr32(m->data + logical * 12 + w * 4, word);
      sum = (uint16_t)(sum + (word & 0xFFFF) + (word >> 16));
    }
  }
  m->ok = sum == rd16(r + 0x1C);
}

static void encode_box(const struct box_mon *m, uint8_t *r) {
  memcpy(r, m->head, 32);
  uint16_t sum = 0;
  for (int i = 0; i < 24; i++)
    sum = (uint16_t)(sum + rd16(m->data + i * 2));
  wr16(r + 0x1C, sum);
  uint32_t pid = rd32(r), key = pid ^ rd32(r + 4);
  const char *order = ORDERS[pid % 24];
  for (int slot = 0; slot < 4; slot++) {
    int logical = order[slot] - 'A';
    for (int w = 0; w < 3; w++)
      wr32(r + 32 + slot * 12 + w * 4, rd32(m->data + logical * 12 + w * 4) ^ key);
  }
}

/* -- a hack's own records, as retail's and back -- */

/* A plain record (the substructs in order, unencrypted, the checksum left 0) as retail's encrypted one. */
static void plain_to_retail(const uint8_t *p, uint8_t r[BOX_MON]) {
  struct box_mon m;
  memcpy(m.head, p, 32);
  memcpy(m.data, p + 32, 48);
  encode_box(&m, r);
}
static void retail_to_plain(const uint8_t *r, uint8_t p[BOX_MON]) {
  struct box_mon m;
  decode_box(r, &m);
  memcpy(p, m.head, 32);
  wr16(p + 0x1C, 0);
  memcpy(p + 32, m.data, 48);
}

/* CFRU's 58-byte box record (CompressedPokemon): retail's head to the markings, then species, item, EXP, PP Ups,
 * friendship, ball, four 10-bit moves in 5 bytes, EVs, Pokerus, met location, origins and the IV word. PP isn't kept
 * (the game fills it in), nor contest stats or ribbons. */
static void cfru_to_retail(struct g3 *g, const uint8_t *c, uint8_t r[BOX_MON]) {
  struct box_mon m;
  memset(&m, 0, sizeof m);
  bool empty = true;
  for (int i = 0; i < CFRU_RECORD && empty; i++)
    empty = !c[i];
  if (empty) {
    memset(r, 0, BOX_MON);
    return;
  }
  memcpy(m.head, c, 0x1C);
  memcpy(m.data, c + 0x1C, 8); /* species, held item, EXP */
  m.data[8] = c[0x24];
  m.data[9] = c[0x25];
  m.data[10] = c[0x26];
  uint64_t packed = 0;
  for (int i = 0; i < 5; i++)
    packed |= (uint64_t)c[0x27 + i] << (8 * i);
  for (int i = 0; i < 4; i++) {
    int mv = (int)(packed >> (10 * i) & 0x3FF), base = move_pp(g, mv);
    wr16(m.data + 12 + i * 2, (unsigned)mv);
    int ups = (c[0x24] >> (i * 2)) & 3;
    m.data[20 + i] = (uint8_t)(base > 0 ? base + base * ups / 5 : 0);
  }
  memcpy(m.data + 24, c + 0x2C, 6);
  m.data[36] = c[0x32];
  m.data[37] = c[0x33];
  memcpy(m.data + 38, c + 0x34, 6); /* origins, IV word */
  encode_box(&m, r);
}
static bool retail_to_cfru(const uint8_t *r, uint8_t c[CFRU_RECORD]) {
  struct box_mon m;
  decode_box(r, &m);
  memset(c, 0, CFRU_RECORD);
  if (!rd16(m.data) && !rd32(m.head))
    return true;
  memcpy(c, m.head, 0x1C);
  memcpy(c + 0x1C, m.data, 8);
  c[0x24] = m.data[8];
  c[0x25] = m.data[9];
  c[0x26] = m.data[10];
  uint64_t packed = 0;
  for (int i = 0; i < 4; i++) {
    unsigned mv = rd16(m.data + 12 + i * 2);
    if (mv > 0x3FF)
      return false;
    packed |= (uint64_t)mv << (10 * i);
  }
  for (int i = 0; i < 5; i++)
    c[0x27 + i] = (uint8_t)(packed >> (8 * i));
  memcpy(c + 0x2C, m.data + 24, 6);
  c[0x32] = m.data[36];
  c[0x33] = m.data[37];
  memcpy(c + 0x34, m.data + 38, 6);
  return true;
}


/* R.O.W.E. 2.x's own record (mapped with the game's own GetMonData / SetMonData): 52 bytes in a box, 76 in the party,
 * plain and bit-packed. Personality +0, OT ID +4, a 12-byte nickname +8; +0x14 move 1 (10 bits) and EXP (21); +0x18
 * moves 2 and 3, Pokerus (1 bit at 20), friendship (8 at 22); +0x1C species (12 bits), move 4 (10 at 17); EVs +0x20;
 * +0x26 held item (10 bits), nature (5 at 10), egg (bit 15); +0x28 met level (7), ball (5 at 7), shiny (bit 15); met
 * location +0x2A, OT name +0x2B; +0x32 markings (4), ability (2 at 4: the hidden one is 2), OT gender (bit 6). No IVs
 * (the game's stats are worked out with 0), no PP Ups, no PP in a box. The party adds the PP +0x34, status +0x38,
 * level +0x3C, HP +0x3E and the stats +0x40. As retail's record the nature and shininess come from a personality made
 * to match (gender kept); the bits retail has no place for ride along in its contest stats and unused bytes. */
#define ROWE_BOX 0x34
static bool is_shiny(uint32_t pid, uint32_t ot);
static bool new_personality(struct g3 *g, int species, uint32_t old, uint32_t ot, int nature, bool shiny,
                            uint32_t *out);
#define ROWE_PARTY 0x4C
static void rowe_to_retail(struct g3 *g, const uint8_t *w, bool party, uint8_t r[PARTY_MON]) {
  memset(r, 0, PARTY_MON);
  int species = (int)(rd32(w + 0x1C) & 0xFFF);
  if (!species && !rd32(w))
    return;
  struct box_mon m;
  memset(&m, 0, sizeof m);
  uint32_t pid = rd32(w), ot = rd32(w + 4), w14 = rd32(w + 0x14), w18 = rd32(w + 0x18), w1c = rd32(w + 0x1C);
  unsigned w26 = rd16(w + 0x26), w28 = rd16(w + 0x28);
  int nature = (int)(w26 >> 10 & 31) % 25;
  bool shiny = w28 >> 15 & 1, egg = w26 >> 15 & 1;
  if ((int)(pid % 25) != nature || is_shiny(pid, ot) != shiny) {
    uint32_t p = pid;
    if (new_personality(g, species, pid, ot, nature, shiny, &p))
      pid = p;
  }
  wr32(m.head, pid);
  wr32(m.head + 4, ot);
  memcpy(m.head + 8, w + 8, 10);
  m.head[0x12] = 2; /* English */
  m.head[0x13] = (uint8_t)(2 | (egg ? 4 : 0));
  memcpy(m.head + 0x14, w + 0x2B, 7);
  m.head[0x1B] = w[0x32] & 15;
  wr16(m.head + 0x1E, (unsigned)((w14 >> 31) | (w18 >> 21 & 1) << 1 | (w18 >> 30) << 2 | (unsigned)(w[0x32] >> 7) << 4 |
                                 (w28 >> 12 & 7) << 5));
  wr16(m.data, (unsigned)species);
  wr16(m.data + 2, w26 & 0x3FF);
  wr32(m.data + 4, w14 >> 10 & 0x1FFFFF);
  m.data[9] = (uint8_t)(w18 >> 22);
  m.data[10] = w[0x12], m.data[11] = w[0x13]; /* the nickname's last two letters */
  int moves[4] = {(int)(w14 & 0x3FF), (int)(w18 & 0x3FF), (int)(w18 >> 10 & 0x3FF), (int)(w1c >> 17 & 0x3FF)};
  for (int i = 0; i < 4; i++) {
    wr16(m.data + 12 + i * 2, (unsigned)moves[i]);
    int pp = move_pp(g, moves[i]);
    m.data[20 + i] = (uint8_t)(party ? w[0x34 + i] : pp > 0 ? pp : 0);
  }
  memcpy(m.data + 24, w + 0x20, 6);
  m.data[30] = w[0x33];
  m.data[31] = (uint8_t)(w1c >> 12 & 31);
  m.data[32] = (uint8_t)(w1c >> 27);
  m.data[33] = (uint8_t)(w[0x32] >> 4 & 3);
  unsigned ball = w28 >> 7 & 31;
  m.data[34] = (uint8_t)ball;
  m.data[36] = (uint8_t)(w18 >> 20 & 1);
  m.data[37] = w[0x2A];
  wr16(m.data + 38, (w28 & 0x7F) | 3u << 7 | (ball > 15 ? 15 : ball) << 11 | (unsigned)(w[0x32] >> 6 & 1) << 15);
  wr32(m.data + 40, (egg ? 1u << 30 : 0) | (uint32_t)(w[0x32] >> 4 & 1) << 31);
  encode_box(&m, r);
  if (party) {
    wr32(r + 0x50, rd32(w + 0x38));
    r[0x54] = w[0x3C];
    r[0x55] = w[0x3D];
    memcpy(r + 0x56, w + 0x3E, 14);
  }
}
static bool retail_to_rowe(const uint8_t *r, bool party, uint8_t *w) {
  struct box_mon m;
  decode_box(r, &m);
  memset(w, 0, party ? ROWE_PARTY : ROWE_BOX);
  unsigned species = rd16(m.data), held = rd16(m.data + 2);
  if (!species && !rd32(m.head))
    return true;
  uint32_t exp = rd32(m.data + 4), pid = rd32(m.head), ot = rd32(m.head + 4), iv = rd32(m.data + 40);
  unsigned moves[4];
  for (int i = 0; i < 4; i++)
    moves[i] = rd16(m.data + 12 + i * 2);
  if (species > 0xFFF || held > 0x3FF || exp > 0x1FFFFF || moves[0] > 0x3FF || moves[1] > 0x3FF ||
      moves[2] > 0x3FF || moves[3] > 0x3FF || (iv & 0x3FFFFFFF) || m.data[8])
    return false; /* past its fields, or IVs / PP Ups it has no place for */
  unsigned extra = rd16(m.head + 0x1E), origins = rd16(m.data + 38);
  wr32(w, pid);
  wr32(w + 4, ot);
  memcpy(w + 8, m.head + 8, 10);
  w[0x12] = m.data[10], w[0x13] = m.data[11];
  if (memchr(m.head + 8, 0xFF, 10)) /* a name that ends within ten letters ends there */
    w[0x12] = w[0x13] = 0xFF;
  wr32(w + 0x14, moves[0] | exp << 10 | (uint32_t)(extra & 1) << 31);
  wr32(w + 0x18, moves[1] | moves[2] << 10 | (uint32_t)(m.data[36] != 0) << 20 | (uint32_t)(extra >> 1 & 1) << 21 |
                     (uint32_t)m.data[9] << 22 | (uint32_t)(extra >> 2 & 3) << 30);
  wr32(w + 0x1C, species | (uint32_t)(m.data[31] & 31) << 12 | moves[3] << 17 | (uint32_t)(m.data[32] & 31) << 27);
  memcpy(w + 0x20, m.data + 24, 6);
  bool egg = iv >> 30 & 1;
  wr16(w + 0x26, held | (pid % 25) << 10 | (unsigned)egg << 15);
  unsigned ball = origins >> 11 & 15, kept = m.data[34] & 31;
  if (ball == (kept > 15 ? 15 : kept))
    ball = kept;
  wr16(w + 0x28, (origins & 0x7F) | ball << 7 | (extra >> 5 & 7) << 12 | (unsigned)is_shiny(pid, ot) << 15);
  w[0x2A] = m.data[37];
  memcpy(w + 0x2B, m.head + 0x14, 7);
  unsigned ability = iv >> 31;
  if (ability == (m.data[33] & 1u))
    ability = m.data[33] & 3; /* a hidden ability (2) stays unless the pick changed */
  w[0x32] = (uint8_t)((m.head[0x1B] & 15) | ability << 4 | (origins >> 15) << 6 | (extra >> 4 & 1) << 7);
  w[0x33] = m.data[30];
  if (party) {
    memcpy(w + 0x34, m.data + 20, 4);
    wr32(w + 0x38, rd32(r + 0x50));
    w[0x3C] = r[0x54];
    w[0x3D] = r[0x55];
    memcpy(w + 0x3E, r + 0x56, 14);
  }
  return true;
}

/* Where box B's slot S is in the hack's own blocks. */
static uint8_t *hack_box(struct g3 *g, int b, int s) {
  if (g->hack->box == HB_PLAIN)
    return g->storage + 4 + (b * BOX_SLOTS + s) * BOX_MON;
  if (g->hack->box == HB_ROWE)
    return g->storage + 4 + (b * BOX_SLOTS + s) * ROWE_BOX;
  if (b < CFRU_IN_STORAGE)
    return g->storage + 4 + (b * BOX_SLOTS + s) * CFRU_RECORD;
  return ram(g, g->game.cfg->pcStorage->cfruExtra[b - CFRU_IN_STORAGE] + (uint32_t)(s * CFRU_RECORD), CFRU_RECORD);
}

/* Loaded: the party (in place) and the boxes as retail's records. False when a box isn't where the table says. */
static bool hack_load(struct g3 *g) {
  int count = g->hack->boxes * BOX_SLOTS;
  g->boxes = malloc((size_t)count * BOX_MON);
  g->boxes0 = malloc((size_t)count * BOX_MON);
  if (!g->boxes || !g->boxes0)
    return false;
  uint8_t *party = g->party;
  if (g->hack->box == HB_ROWE) {
    memcpy(g->partyGame, g->sb1 + g->f->partyOff, 6 * ROWE_PARTY);
    for (int i = 0; i < 6; i++)
      rowe_to_retail(g, g->partyGame + i * ROWE_PARTY, true, party + i * PARTY_MON);
  } else {
    memcpy(g->partyGame, party, sizeof g->partyGame);
    for (int i = 0; i < 6; i++)
      plain_to_retail(g->partyGame + i * PARTY_MON, party + i * PARTY_MON);
  }
  memcpy(g->party0, party, sizeof g->party0);
  for (int b = 0; b < g->hack->boxes; b++)
    for (int s = 0; s < BOX_SLOTS; s++) {
      const uint8_t *at = hack_box(g, b, s);
      uint8_t *r = g->boxes + (b * BOX_SLOTS + s) * BOX_MON;
      if (!at)
        return false;
      if (g->hack->box == HB_PLAIN)
        plain_to_retail(at, r);
      else if (g->hack->box == HB_ROWE) {
        uint8_t full[PARTY_MON];
        rowe_to_retail(g, at, false, full);
        memcpy(r, full, BOX_MON);
      } else
        cfru_to_retail(g, at, r);
    }
  memcpy(g->boxes0, g->boxes, (size_t)count * BOX_MON);
  return true;
}

/* W (a copy of G with blocks of its own, copies of G's) as the hack keeps them: what the editor changed turned back
 * into the hack's records, the rest as it was read. */
static bool hack_store(struct g3 *g, struct g3 *w, char *err, size_t n) {
  const uint8_t *party = g->party;
  uint8_t *out = w->sb1 + g->f->partyOff;
  bool rowe = g->hack->box == HB_ROWE;
  for (int i = 0; i < 6 && rowe; i++) {
    const uint8_t *r = party + i * PARTY_MON;
    uint8_t *o = out + i * ROWE_PARTY;
    if (!memcmp(r, g->party0 + i * PARTY_MON, PARTY_MON))
      memcpy(o, g->partyGame + i * ROWE_PARTY, ROWE_PARTY);
    else if (!retail_to_rowe(r, true, o)) {
      say(err, n, "A Pokemon couldn't be put back the game's way");
      return false;
    }
  }
  for (int i = 0; i < 6 && !rowe; i++) {
    const uint8_t *r = party + i * PARTY_MON;
    uint8_t *o = out + i * PARTY_MON;
    if (!memcmp(r, g->party0 + i * PARTY_MON, PARTY_MON))
      memcpy(o, g->partyGame + i * PARTY_MON, PARTY_MON);
    else {
      retail_to_plain(r, o);
      memcpy(o + BOX_MON, r + BOX_MON, PARTY_MON - BOX_MON);
    }
  }
  for (int b = 0; b < g->hack->boxes; b++)
    for (int s = 0; s < BOX_SLOTS; s++) {
      size_t at = (size_t)(b * BOX_SLOTS + s) * BOX_MON;
      if (!memcmp(g->boxes + at, g->boxes0 + at, BOX_MON))
        continue;
      uint8_t *o = hack_box(w, b, s);
      if (!o || (g->hack->box == HB_PLAIN  ? (retail_to_plain(g->boxes + at, o), false)
                 : g->hack->box == HB_ROWE ? !retail_to_rowe(g->boxes + at, false, o)
                                           : !retail_to_cfru(g->boxes + at, o))) {
        say(err, n, "A Pokemon couldn't be put back the game's way");
        return false;
      }
    }
  return true;
}

static uint8_t *record(struct g3 *g, int box, int slot) {
  if (box == SE_PARTY) {
    if (slot < 0 || slot >= 6 || (uint32_t)slot >= rd32(g->sb1 + g->f->partyCountOff))
      return NULL;
    return g->party + slot * PARTY_MON;
  }
  if (box < 0 || box >= (g->hack ? g->hack->boxes : BOXES) || slot < 0 || slot >= BOX_SLOTS)
    return NULL;
  return (g->boxes ? g->boxes : g->storage + 4) + (box * BOX_SLOTS + slot) * BOX_MON;
}

static bool is_shiny(uint32_t pid, uint32_t ot) {
  return ((ot >> 16) ^ (ot & 0xFFFF) ^ (pid >> 16) ^ (pid & 0xFFFF)) < 8;
}
static int unown_letter(uint32_t p) {
  return (int)((((p >> 24) & 3) << 6 | ((p >> 16) & 3) << 4 | ((p >> 8) & 3) << 2 | (p & 3)) % 28);
}

/* The ball numbered as retail's (se_mon.ball): CFRU, R.O.W.E. and the expansion builds number theirs their own way. */
static bool retail_balls(const struct g3 *g) {
  return !g->hack || g->hack->box == HB_PLAIN || g->hack->box == HB_RETAIL;
}
/* Contest stats where retail keeps them. The other hacks' records keep none (CFRU's boxes), keep something else there
 * (R.O.W.E.) or haven't been checked. */
static bool keeps_contest(const struct g3 *g) { return !g->hack || g->hack->box == HB_RETAIL; }
#define CONTEST_AT 30 /* after the EVs (pokeemerald's struct PokemonSubstruct2) */
static bool g3_mon(struct save_edit *e, int box, int slot, struct se_mon *out) {
  struct g3 *g = G(e);
  const uint8_t *r = record(g, box, slot);
  if (!r)
    return false;
  struct box_mon m;
  decode_box(r, &m);
  int species = species_in(g, m.data);
  if (!m.ok || !species || (m.head[0x13] & 1))
    return false; /* empty, or a Bad Egg (never shown as editable) */
  memset(out, 0, sizeof *out);
  out->species = species;
  out->held = held_in(g, m.data);
  uint32_t exp = exp_in(g, m.data), iv = rd32(m.data + 36 + 4);
  int rate = growth_rate(g, species);
  out->level = box == SE_PARTY ? r[0x54] : rate >= 0 ? level_for(rate, exp) : 0;
  for (int i = 0; i < 4; i++)
    out->moves[i] = move_in(g, m.data, i);
  for (int i = 0; i < 6; i++) {
    out->evs[i] = m.data[24 + i];
    out->ivs[i] = (int)(iv >> (i * 5) & 31);
  }
  out->egg = (iv >> 30) & 1;
  out->ability = (int)(iv >> 31);
  out->extras = true;
  out->noIvs = g->hack && g->hack->box == HB_ROWE;
  out->friendship = m.data[9];
  out->exp = (long)exp;
  for (int i = 0; i < 4; i++)
    out->ppUps[i] = out->moves[i] ? (m.data[8] >> (i * 2)) & 3 : 0;
  uint32_t pid = rd32(m.head);
  out->nature = (int)(pid % 25);
  out->shiny = is_shiny(pid, rd32(m.head + 4));
  pd_gen3_text(m.head + 8, 10, out->nick, sizeof out->nick);
  out->origin = true;
  pd_gen3_text(m.head + 0x14, 7, out->ot, sizeof out->ot);
  out->tid = (long)(rd32(m.head + 4) & 0xFFFF);
  uint16_t origins = rd16(m.data + 38);
  out->metLevel = origins & 0x7F;
  out->metGame = (origins >> 7) & 0xF;
  out->ball = retail_balls(g) ? origins >> 11 & 15 : 0;
  out->contest = keeps_contest(g);
  for (int i = 0; out->contest && i < SE_CONTEST; i++)
    out->contestStats[i] = m.data[CONTEST_AT + i];
  if (box == SE_PARTY) {
    out->hp = rd16(r + 0x56);
    out->maxHp = rd16(r + 0x58);
  }
  return true;
}

/* A personality with NATURE and SHINY that keeps OLD's gender (and an Unown's letter). */
static bool new_personality(struct g3 *g, int species, uint32_t old, uint32_t ot, int nature, bool shiny,
                            uint32_t *out) {
  int ratio = gender_ratio(g, species);
  bool gendered = ratio > 0 && ratio < 254;
  static uint32_t calls; /* two asked for in one second (MAKE THE OTHER STARTERS) still differ */
  uint32_t seed = old ^ (uint32_t)time(NULL) ^ 0x9E3779B9u ^ (++calls * 0x85EBCA6Bu);
  for (long tries = 0; tries < 50000000L; tries++) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    uint32_t p = seed;
    if (shiny) {
      uint32_t lo = p & 0xFFFF, hi = ((ot >> 16) ^ (ot & 0xFFFF) ^ lo ^ ((p >> 16) & 7)) & 0xFFFF;
      p = hi << 16 | lo;
    } else if (is_shiny(p, ot))
      continue;
    if ((int)(p % 25) != nature)
      continue;
    if (gendered && (((p & 0xFF) < (uint32_t)ratio) != ((old & 0xFF) < (uint32_t)ratio)))
      continue;
    if ((species == SPECIES_UNOWN && unown_letter(p) != unown_letter(old)) || p == old || !p)
      continue;
    *out = p;
    return true;
  }
  return false;
}

static int nature_up(int n) { return n / 5 == n % 5 ? -1 : n / 5 + 1; }
static int nature_down(int n) { return n / 5 == n % 5 ? -1 : n % 5 + 1; }

static bool party_stats(struct g3 *g, int species, int level, int nature, const int ivs[6], const int evs[6],
                        int stats[6]) {
  uint8_t b[28];
  if (!base_stats(g, species, b))
    return false;
  for (int s = 0; s < 6; s++) {
    int n = (2 * b[s] + ivs[s] + evs[s] / 4) * level / 100;
    if (s == 0)
      stats[0] = species == SPECIES_SHEDINJA ? 1 : n + level + 10;
    else {
      int v = n + 5;
      if (s == nature_up(nature))
        v = v * 110 / 100;
      if (s == nature_down(nature))
        v = v * 90 / 100;
      stats[s] = v;
    }
  }
  return true;
}

/* What a retail Gen 3 Pokemon may learn (save_tables_gen.h, the decomps' tables, as the app's Gen3Legal). */
enum { ST_NONE, ST_RS, ST_E, ST_FRLG };
enum { SPECIES_SMEARGLE = 235, MOVE_STRUGGLE = 165, LAST_G3_MOVE = 354 };

static void st_level(int t, const uint16_t **lv, const uint16_t **start) {
  *lv = t == ST_RS ? ST_LEVEL_RS : t == ST_E ? ST_LEVEL_E : ST_LEVEL_FRLG;
  *start = t == ST_RS ? ST_LEVEL_START_RS : t == ST_E ? ST_LEVEL_START_E : ST_LEVEL_START_FRLG;
}

/* The tables stand for this game only when it's retail: no names of its own, not randomized, and (where the config
 * maps them) every species' level-up moves in the ROM as the tables have them. */
static int retail_tables(struct g3 *g) {
  const struct pd_config *c = g->game.cfg;
  int t = g->f == &G3_RS ? ST_RS : g->f == &G3_E ? ST_E : ST_FRLG;
  if (!c || c->text || g->game.randomized || (c->speciesCount && c->speciesCount != 412))
    return ST_NONE;
  if (!c->learnsets)
    return t;
  const uint16_t *lv, *start;
  st_level(t, &lv, &start);
  struct pd_level_move m[64];
  for (int s = 1; s < 412; s++) {
    int count = pd_level_moves(&g->game, s, m, 64);
    if (t == ST_FRLG && (s == 51 || s == 410))
      continue; /* Dugtrio and Deoxys: the tables hold FireRed's and LeafGreen's lines together, the ROM one */
    if (count != start[s + 1] - start[s])
      return ST_NONE;
    for (int k = 0; k < count; k++) {
      unsigned w = lv[start[s] + k];
      if (m[k].move != (int)(w & 0x1FF) || m[k].level != (int)(w >> 9))
        return ST_NONE;
    }
  }
  return t;
}

static int add_move(uint16_t *out, int count, int cap, int move) {
  if (move <= 0 || count >= cap)
    return count;
  for (int i = 0; i < count; i++)
    if (out[i] == move)
      return count;
  out[count] = (uint16_t)move;
  return count + 1;
}

/* Whether SPECIES' slot was given to another Pokemon than retail's (mp_replaced). LM: its COUNT level-up moves. */
static bool slot_replaced(struct g3 *g, int species, const struct pd_level_move *lm, int count) {
  if (species >= pd_species_names_count || !pd_species_names[species])
    return false;
  char buf[64];
  uint16_t own[128];
  const char *name = pd_species_name(&g->game, species, buf, sizeof buf);
  int n = 0;
  for (int i = 0; i < count && n < 128; i++)
    own[n++] = (uint16_t)lm[i].move;
  return mp_replaced(name ? name : "", pd_species_names[species], own, n, ST_LEVEL_E + ST_LEVEL_START_E[species],
                     ST_LEVEL_START_E[species + 1] - ST_LEVEL_START_E[species]);
}

/* gEggMoves' run for SPECIES, each added as an egg move. */
static int add_eggs(struct g3 *g, int species, struct se_learn *out, int count, int cap) {
  uint16_t egg[32];
  bool retail;
  int n = mp_egg_run(g->rom, g->romSize, g->eggMoves, species, egg, 32, &retail);
  for (int i = 0; i < n; i++)
    count = mp_add(out, count, cap, (struct se_learn){.move = egg[i], .how = SE_HOW_EGG});
  return count;
}

/* An expansion game keeps each species' egg moves by a pointer of its own, between its teachable moves and its
 * evolutions: how many, -1 when this one doesn't. */
static int expansion_eggs(struct g3 *g, int species, int lastMove, uint16_t *out, int cap) {
  const struct pd_config *c = g->game.cfg;
  const struct pd_dex_x *x = c->expansion;
  if (!x || x->teachableOff < 0 || x->evolutionsOff != x->teachableOff + 8)
    return -1;
  const uint8_t *p = pd_rom_at(&g->game, c->speciesInfo + (uint32_t)(species * x->stride + x->teachableOff + 4), 4);
  if (!p)
    return -1;
  uint32_t at = rd32(p);
  int n = 0;
  while (at) {
    const uint8_t *m = pd_rom_at(&g->game, at + 2u * (uint32_t)n, 2);
    if (!m || (rd16(m) != 0xFFFF && (!rd16(m) || rd16(m) > lastMove || n >= cap)))
      return -1; /* not a list of moves */
    if (rd16(m) == 0xFFFF)
      break;
    out[n++] = rd16(m);
  }
  return n;
}

/* What SPECIES can be taught by TM or HM in a hack: by the config's lists, else by those found in
 * the ROM. -1 = not known. */
static int hack_machines(struct g3 *g, int species, struct pd_machine_move *out, int cap) {
  int n = pd_machine_moves(&g->game, species, out, cap);
  const struct gba_machines *t = &g->machines;
  if (n >= 0 || !t->count)
    return n;
  n = 0;
  for (int i = 0; i < t->count && n < cap; i++)
    if (gba_machine_fits(g->rom, g->romSize, t, species, i))
      out[n++] = (struct pd_machine_move){gba_machine_move(g->rom, t, i), i < t->tms ? i + 1 : i - t->tms + 1, i >= t->tms};
  return n;
}

/* A hack: the ROM's own lists, its own and those of the Pokemon it evolved from, as a guide (nothing is refused). */
static int hack_learn_list(struct save_edit *e, int species, int level, struct se_learn *out, int cap,
                           unsigned *missing) {
  struct g3 *g = G(e);
  const struct pd_config *c = g->game.cfg;
  const int lastMove = g3_move_max(e);
  if (!g->learnRead) {
    g->learnRead = true;
    gba_find_machines(g->rom, g->romSize, lastMove, &g->machines);
    g->evosHold = pd_dex_has_details(&g->game) &&
                  (!c->dexEvolutions || gba_pointed_at(g->rom, g->romSize, c->dexEvolutions - 0x08000000u));
  }
  int line[4] = {species}, stages = 1, count = 0;
  *missing = SE_MISS_TUTOR | (g->evosHold ? 0 : SE_MISS_EARLIER);
  if (g->evosHold) {
    struct pd_evo evo[PD_EVO_MAX];
    int n = pd_dex_family(&g->game, species, evo, PD_EVO_MAX);
    for (int i = 0; i < n && stages < 4; i++)
      if (evo[i].to == line[stages - 1]) {
        bool there = false;
        for (int k = 0; k < stages; k++)
          there |= line[k] == evo[i].from;
        if (!there)
          line[stages++] = evo[i].from, i = -1;
      }
  }
  struct pd_level_move lm[4][128];
  struct pd_machine_move mm[400];
  int a[4] = {0}, known = 0;
  for (int s = 0; s < stages; s++) {
    a[s] = pd_dex_level_moves(&g->game, line[s], lm[s], 128);
    for (int k = 0; k < a[s]; k++)
      if (lm[s][k].level <= level)
        count = mp_add(out, count, cap,
                       (struct se_learn){.move = (uint16_t)lm[s][k].move, .how = SE_HOW_LEVEL, .level = (uint8_t)lm[s][k].level});
  }
  known = a[0] > 0;
  for (int s = 0; s < stages; s++) {
    int b = hack_machines(g, line[s], mm, 400);
    if (b < 0)
      *missing |= SE_MISS_TM;
    known |= b > 0;
    for (int k = 0; k < b; k++)
      count = mp_add(out, count, cap,
                     (struct se_learn){.move = (uint16_t)mm[k].move,
                                       .how = mm[k].hm ? SE_HOW_HM : SE_HOW_TM,
                                       .number = (uint8_t)mm[k].number});
  }
  if (!known)
    return -1;
  /* Egg moves: the first stage's, as it hatches with them. */
  bool eggs = false;
  for (int s = 0; s < stages; s++) {
    uint16_t egg[64];
    bool retail = false;
    int n = expansion_eggs(g, line[s], lastMove, egg, 64);
    if (n < 0)
      n = mp_egg_run(g->rom, g->romSize, g->eggMoves, line[s], egg, 64, &retail);
    if (n <= 0 || (retail && slot_replaced(g, line[s], lm[s], a[s])))
      continue;
    eggs = true;
    for (int k = 0; k < n; k++)
      count = mp_add(out, count, cap, (struct se_learn){.move = egg[k], .how = SE_HOW_EGG});
  }
  if (!eggs)
    *missing |= SE_MISS_EGG;
  for (int k = 0; k < a[0]; k++)
    if (lm[0][k].level > level)
      count = mp_add(out, count, cap,
                     (struct se_learn){.move = (uint16_t)lm[0][k].move, .how = SE_HOW_LEVEL, .level = (uint8_t)lm[0][k].level});
  return count;
}

static int g3_learn_list(struct save_edit *e, int species, int level, struct se_learn *out, int cap,
                         unsigned *missing) {
  struct g3 *g = G(e);
  int count = 0;
  *missing = 0;
  if (g->tables) {
    if (species <= 0 || species >= 412)
      return -1;
    if (species == SPECIES_SMEARGLE) { /* Sketch: any move but Struggle */
      for (int mv = 1; mv <= LAST_G3_MOVE; mv++)
        if (mv != MOVE_STRUGGLE)
          count = mp_add(out, count, cap, (struct se_learn){.move = (uint16_t)mv, .how = SE_HOW_SKETCH});
      return count;
    }
    const uint16_t *lv, *start;
    st_level(g->tables, &lv, &start);
    const uint64_t *tm = g->tables == ST_RS ? ST_TMHM_RS : g->tables == ST_E ? ST_TMHM_E : ST_TMHM_FRLG;
    const uint32_t *tu = g->tables == ST_RS ? ST_TUTOR_RS : g->tables == ST_E ? ST_TUTOR_E : ST_TUTOR_FRLG;
    const uint16_t *tuMoves = g->tables == ST_RS ? ST_TUTOR_MOVES_RS
                              : g->tables == ST_E ? ST_TUTOR_MOVES_E
                                                  : ST_TUTOR_MOVES_FRLG;
    int tuCount = g->tables == ST_RS ? ST_TUTOR_COUNT_RS : g->tables == ST_E ? ST_TUTOR_COUNT_E : ST_TUTOR_COUNT_FRLG;
    int line[4], stages = 0; /* itself, then what it evolved from */
    for (int s = species; s > 0 && s < 412 && stages < 4; s = ST_PRE_EVOLUTION[s])
      line[stages++] = s;
    for (int i = 0; i < stages; i++)
      for (int k = start[line[i]]; k < start[line[i] + 1]; k++)
        if ((lv[k] >> 9) <= level)
          count = mp_add(out, count, cap,
                         (struct se_learn){.move = lv[k] & 0x1FF, .how = SE_HOW_LEVEL, .level = (uint8_t)(lv[k] >> 9)});
    for (int i = 0; i < stages; i++)
      for (int b = 0; b < 58; b++)
        if (tm[line[i]] >> b & 1)
          count = mp_add(out, count, cap,
                         (struct se_learn){.move = ST_TMHM_MOVES[b],
                                           .how = b < 50 ? SE_HOW_TM : SE_HOW_HM,
                                           .number = (uint8_t)(b < 50 ? b + 1 : b - 49)});
    for (int i = 0; i < stages; i++) {
      int s = line[i];
      for (int b = 0; b < tuCount; b++)
        if (tu[s] >> b & 1)
          count = mp_add(out, count, cap, (struct se_learn){.move = tuMoves[b], .how = SE_HOW_TUTOR});
      if (g->tables == ST_FRLG && (s == 3 || s == 6 || s == 9)) /* Cape Brink's tutor, for the three starters */
        count = mp_add(out, count, cap,
                       (struct se_learn){.move = (uint16_t)(s == 3 ? 338 : s == 6 ? 307 : 308), .how = SE_HOW_TUTOR});
    }
    /* Egg moves: what the line's species hatch knowing (the game's own gEggMoves). */
    if (!g->eggMoves)
      *missing |= SE_MISS_EGG;
    for (int i = 0; i < stages; i++)
      count = add_eggs(g, line[i], out, count, cap);
    for (int k = start[species]; k < start[species + 1]; k++)
      if ((lv[k] >> 9) > level)
        count = mp_add(out, count, cap,
                       (struct se_learn){.move = lv[k] & 0x1FF, .how = SE_HOW_LEVEL, .level = (uint8_t)(lv[k] >> 9)});
    return count;
  }
  return hack_learn_list(e, species, level, out, cap, missing);
}
static bool g3_move_info(struct save_edit *e, int move, const char **type, int *power, int *pp) {
  struct g3 *g = G(e);
  if (move <= 0)
    return false;
  *type = pd_type_name(&g->game, pd_move_type(&g->game, move));
  *power = pd_move_power(&g->game, move);
  *pp = move_pp(g, move);
  return true;
}

/* BALL: retail's twelve. CFRU, R.O.W.E. and the pokeemerald-expansion builds keep more, numbered their own way, so
 * theirs isn't shown or changed. */
static int g3_balls(struct save_edit *e, int *out, int cap) {
  if (!retail_balls(G(e)))
    return 0;
  static const int order[] = {4, 3, 2, 1, 5, 6, 7, 8, 9, 10, 11, 12}; /* as the bag lists them */
  int k = 0;
  for (int i = 0; i < 12 && k < cap; i++)
    out[k++] = order[i];
  return k;
}
static bool ball_offered(struct save_edit *e, int ball) {
  int list[32], k = se_balls(e, list, 32);
  for (int i = 0; i < k; i++)
    if (list[i] == ball)
      return true;
  return false;
}

static bool g3_set_mon(struct save_edit *e, int box, int slot, const struct se_mon *want, char *err, size_t n) {
  struct g3 *g = G(e);
  uint8_t *r = record(g, box, slot);
  struct se_mon now;
  if (!r || !g3_mon(e, box, slot, &now)) {
    say(err, n, "There's no Pokemon there to change");
    return false;
  }
  if (now.egg) {
    say(err, n, "Eggs aren't changed: hatch it first");
    return false;
  }
  if (!g3_species_name(e, want->species)) {
    say(err, n, "That isn't a Pokemon this game has");
    return false;
  }
  if (want->level < 1 || want->level > 100) {
    say(err, n, "Levels go from 1 to 100");
    return false;
  }
  if (want->nature < 0 || want->nature > 24) {
    say(err, n, "That isn't a nature");
    return false;
  }
  if (want->ball && want->ball != now.ball && !ball_offered(e, want->ball)) {
    say(err, n, "That ball isn't one this game has");
    return false;
  }
  if (!ct_allowed(want, err, n))
    return false;
  int evTotal = 0;
  for (int i = 0; i < 6; i++) {
    if (want->ivs[i] < 0 || want->ivs[i] > 31) {
      say(err, n, "IVs go from 0 to 31");
      return false;
    }
    if (want->evs[i] < 0 || want->evs[i] > 255) {
      say(err, n, "An EV goes from 0 to 255");
      return false;
    }
    evTotal += want->evs[i];
  }
  if (evTotal > 510) {
    say(err, n, "EVs add up to 510 at most");
    return false;
  }
  int moveCount = 0;
  for (int i = 0; i < 4; i++) {
    int m = want->moves[i];
    if (!m)
      continue;
    for (int k = 0; k < i; k++)
      if (want->moves[k] == m) {
        say(err, n, "A Pokemon can't know one move twice");
        return false;
      }
    moveCount++;
  }
  if (!moveCount) {
    say(err, n, "A Pokemon needs at least one move");
    return false;
  }
  /* A new move must be one the game has and, where its lists are whole, one it could learn by now; the ones it knows
   * stay. */
  if (mp_refused(e, &now, want, err, n))
    return false;
  bool rowe = g->hack && g->hack->box == HB_ROWE;
  if (rowe) { /* no IVs, no PP Ups; its held item takes 10 bits */
    for (int i = 0; i < 6; i++)
      if (want->ivs[i]) {
        say(err, n, "R.O.W.E. keeps no IVs, so they stay 0");
        return false;
      }
    for (int i = 0; i < 4; i++)
      if (want->extras && want->ppUps[i]) {
        say(err, n, "R.O.W.E. keeps no PP Ups");
        return false;
      }
    if (want->held && want->held != now.held && (want->held > 0x3FF || !g3_item_name(e, want->held))) {
      say(err, n, "That isn't an item a Pokemon can hold");
      return false;
    }
  }
  if (!rowe && want->held && want->held != now.held) {
    int pocket = item_pocket(g, want->held);
    if (!g3_item_name(e, want->held) || pocket == P_KEY || (pocket == P_TMHM && is_hm_of(e, want->held)) || pocket < 0) {
      say(err, n, "That isn't an item a Pokemon can hold");
      return false;
    }
  }
  const char *a1 = NULL, *a2 = NULL;
  int ability = want->ability;
  bool expansion = g->hack && g->hack->box == HB_EXPANSION;
  if (expansion && ability != now.ability) {
    say(err, n, "This game keeps the ability its own way, so it isn't changed here");
    return false;
  }
  if (!expansion && ability && (!g3_abilities(e, want->species, &a1, &a2) || !a2)) {
    say(err, n, "This Pokemon has only one ability");
    return false;
  }
  int rate = growth_rate(g, want->species);
  if (rate < 0) {
    say(err, n, "This game's growth tables aren't known, so levels can't be set");
    return false;
  }
  /* Extras: friendship, PP Ups and the EXP within the level, as the game could have them. */
  long expLo = pd_exp_at(rate, want->level), expHi = want->level < 100 ? pd_exp_at(rate, want->level + 1) - 1 : expLo;
  long newExp = -1;
  if (want->extras) {
    if (want->friendship < 0 || want->friendship > 255) {
      say(err, n, "Friendship goes from 0 to 255");
      return false;
    }
    for (int i = 0; i < 4; i++)
      if (want->ppUps[i] < 0 || want->ppUps[i] > 3 || (want->ppUps[i] && !want->moves[i])) {
        say(err, n, "A move takes 0 to 3 PP Ups");
        return false;
      }
    if (want->exp >= expLo && want->exp <= expHi)
      newExp = want->exp;
    else if (want->level == now.level && want->species == now.species && want->exp != now.exp) {
      snprintf(err, n, "At level %d, EXP goes from %ld to %ld", want->level, expLo, expHi);
      return false;
    }
  }
  int stats[6] = {0};
  if (box == SE_PARTY && !party_stats(g, want->species, want->level, want->nature, want->ivs, want->evs, stats)) {
    say(err, n, "This game's base stats aren't known, so a party Pokemon can't be changed; try one in a box");
    return false;
  }
  uint8_t nick[10];
  memset(nick, 0xFF, sizeof nick);
  bool rename = false;
  char oldSpecies[64] = "";
  const char *os = g3_species_name(e, now.species);
  if (os)
    snprintf(oldSpecies, sizeof oldSpecies, "%s", os);
  if (strcmp(want->nick, now.nick)) {
    /* An expansion build keeps letters 11 and 12 elsewhere: a name of 9 at most ends before them. */
    if (g->game.language == 'J' || !encode_name(want->nick, nick, expansion ? 9 : 10)) {
      say(err, n, expansion ? "That name has letters the game can't show (9 at most)"
                            : "That name has letters the game can't show (10 at most)");
      return false;
    }
    rename = true;
  } else if (want->species != now.species && !strcmp(now.nick, oldSpecies)) {
    /* An unnamed Pokemon takes its new species' name, as an evolution renames it. */
    const char *ns = g3_species_name(e, want->species);
    rename = g->game.language != 'J' && ns && encode_name(ns, nick, expansion ? 9 : 10);
  }

  struct box_mon m;
  decode_box(r, &m);
  uint32_t pid = rd32(m.head), ot = rd32(m.head + 4);
  if (want->nature != now.nature || want->shiny != now.shiny || want->species != now.species) {
    uint32_t p = pid;
    if (want->nature != (int)(pid % 25) || want->shiny != is_shiny(pid, ot) ||
        (want->species == SPECIES_UNOWN) != (now.species == SPECIES_UNOWN)) {
      if (!new_personality(g, want->species, pid, ot, want->nature, want->shiny, &p)) {
        say(err, n, "Couldn't find a personality with that nature");
        return false;
      }
    }
    pid = p;
  }
  wr32(m.head, pid);
  if (rename) {
    memcpy(m.head + 8, nick, 10);
    if (rowe)
      m.data[10] = m.data[11] = 0xFF; /* R.O.W.E.'s letters 11 and 12: a new name has none */
  }
  m.head[0x13] |= 2; /* hasSpecies */
  set_species(g, m.data, want->species);
  set_held(g, m.data, want->held);
  uint32_t exp = exp_in(g, m.data);
  if (newExp >= 0)
    set_exp(g, m.data, (uint32_t)newExp);
  else if (want->level != now.level || want->species != now.species || level_for(rate, exp) != want->level)
    set_exp(g, m.data, (uint32_t)pd_exp_at(rate, want->level));
  if (want->extras)
    m.data[9] = (uint8_t)want->friendship;
  uint8_t ppUps = m.data[8];
  for (int i = 0; i < 4; i++) {
    int mv = want->moves[i];
    if (mv != now.moves[i] || move_in(g, m.data, i) != mv) {
      set_move(g, m.data, i, mv);
      set_pp(g, m.data, i, mv ? move_pp(g, mv) : 0);
      ppUps = (uint8_t)(ppUps & ~(3 << (i * 2)));
    }
  }
  if (want->extras)
    for (int i = 0; i < 4; i++) {
      int mv = want->moves[i], was = (ppUps >> (i * 2)) & 3, ups = want->ppUps[i];
      if (!mv || ups == was)
        continue;
      /* The most PP grows (or shrinks) by a fifth of the base a PP Up, and what's left with it, as using one does. */
      int base = move_pp(g, mv), fullWas = base + base * was / 5, full = base + base * ups / 5;
      int pp = pp_in(g, m.data, i) + full - fullWas;
      set_pp(g, m.data, i, pp < 0 ? 0 : pp > full ? full : pp);
      ppUps = (uint8_t)((ppUps & ~(3 << (i * 2))) | ups << (i * 2));
    }
  m.data[8] = ppUps;
  for (int i = 0; i < 6; i++)
    m.data[24 + i] = (uint8_t)want->evs[i];
  for (int i = 0; want->contest && now.contest && i < SE_CONTEST; i++)
    m.data[CONTEST_AT + i] = (uint8_t)want->contestStats[i];
  uint32_t iv = rd32(m.data + 40) & (1u << 30);
  for (int i = 0; i < 6; i++)
    iv |= (uint32_t)want->ivs[i] << (i * 5);
  iv |= expansion ? rd32(m.data + 40) & (1u << 31) : (uint32_t)(ability & 1) << 31;
  wr32(m.data + 40, iv);
  if (want->ball && want->ball != now.ball) /* origins' bits 11 to 14 (pokeemerald's struct PokemonSubstruct3) */
    wr16(m.data + 38, (rd16(m.data + 38) & ~(15u << 11)) | (unsigned)want->ball << 11);
  encode_box(&m, r);
  if (box == SE_PARTY) {
    int oldMax = rd16(r + 0x58), oldHp = rd16(r + 0x56);
    r[0x54] = (uint8_t)want->level;
    for (int s = 0; s < 6; s++)
      wr16(r + 0x58 + s * 2, (unsigned)stats[s]);
    int hp = oldMax ? (int)((long)oldHp * stats[0] / oldMax) : stats[0];
    if (oldHp && !hp)
      hp = 1;
    wr16(r + 0x56, (unsigned)(hp > stats[0] ? stats[0] : hp));
  }
  e->dirty = true;
  return true;
}

static int g3_heal(struct save_edit *e) {
  struct g3 *g = G(e);
  uint32_t count = rd32(g->sb1 + g->f->partyCountOff);
  int healed = 0;
  for (uint32_t i = 0; i < count && i < 6; i++) {
    uint8_t *r = g->party + i * PARTY_MON;
    struct box_mon m;
    decode_box(r, &m);
    if (!m.ok || !species_in(g, m.data) || ((rd32(m.data + 40) >> 30) & 1))
      continue;
    bool changed = rd32(r + 0x50) != 0 || rd16(r + 0x56) != rd16(r + 0x58);
    for (int k = 0; k < 4; k++) {
      int mv = move_in(g, m.data, k);
      int base = move_pp(g, mv);
      if (base < 0)
        continue;
      int ups = (m.data[8] >> (k * 2)) & 3;
      int full = base + base * ups / 5;
      if (pp_in(g, m.data, k) != full) {
        set_pp(g, m.data, k, full);
        changed = true;
      }
    }
    if (!changed)
      continue;
    encode_box(&m, r);
    wr32(r + 0x50, 0);
    wr16(r + 0x56, rd16(r + 0x58));
    healed++;
  }
  if (healed)
    e->dirty = true;
  return healed;
}

/* -- money, coins, bag -- */

static const char *g3_title(struct save_edit *e) { return G(e)->title; }
static long g3_money(struct save_edit *e) {
  struct g3 *g = G(e);
  return (long)(rd32(g->sb1 + g->f->moneyOff) ^ key32(g));
}
static long g3_money_max(struct save_edit *e) {
  uint32_t m = G(e)->game.cfg->maxMoney;
  return m ? (long)m : 999999;
}
static bool g3_set_money(struct save_edit *e, long v, char *err, size_t n) {
  struct g3 *g = G(e);
  if (v < 0 || v > g3_money_max(e)) {
    snprintf(err, n, "Money goes from 0 to %ld", g3_money_max(e));
    return false;
  }
  wr32(g->sb1 + g->f->moneyOff, (uint32_t)v ^ key32(g));
  e->dirty = true;
  return true;
}
static long g3_coins(struct save_edit *e) {
  struct g3 *g = G(e);
  if (g->f->coinsOff < 0)
    return -1;
  return rd16(g->sb1 + g->f->coinsOff) ^ (key32(g) & 0xFFFF);
}
static bool g3_set_coins(struct save_edit *e, long v, char *err, size_t n) {
  struct g3 *g = G(e);
  if (g->f->coinsOff < 0) {
    say(err, n, "Coins aren't covered for this game");
    return false;
  }
  if (v < 0 || v > 9999) {
    say(err, n, "Coins go from 0 to 9999");
    return false;
  }
  wr16(g->sb1 + g->f->coinsOff, ((unsigned)v ^ key32(g)) & 0xFFFF);
  e->dirty = true;
  return true;
}
static int g3_pockets(struct save_edit *e) {
  const struct g3_hack *h = G(e)->hack;
  return h && h->slots[P_BATTLE] ? P_COUNT : h && h->slots[P_MEDICINE] ? P_MEDICINE + 1 : P_MEDICINE;
}
static const char *g3_pocket_name(struct save_edit *e, int p) {
  (void)e;
  return p >= 0 && p < P_COUNT ? POCKET_NAME[p] : "";
}
static int g3_pocket_slots(struct save_edit *e, int p) { return pocket_slots(G(e), p); }
static bool g3_pocket_item(struct save_edit *e, int p, int i, struct se_item *out) {
  struct g3 *g = G(e);
  if (p < 0 || p >= P_COUNT || i < 0 || i >= pocket_slots(g, p))
    return false;
  const uint8_t *s = pocket_at(g, p) + i * 4;
  out->id = rd16(s);
  out->count = (rd16(s + 2) ^ (key32(g) & 0xFFFF)) & 0xFFFF;
  if (!out->id)
    out->count = 0;
  return true;
}
static const char *g3_pocket_locked(struct save_edit *e, int p) {
  if (p == P_KEY)
    return "Key items are the story's: the editor leaves them be";
  if (G(e)->hack && G(e)->hack->pocket[0] && !pocket_slots(G(e), p))
    return "This game keeps that pocket outside its save, so the editor leaves it be";
  return NULL;
}
static int g3_item_max_count(struct save_edit *e, int p, int id) {
  if (p == P_TMHM && is_hm_of(e, id))
    return 1;
  return p == P_BERRIES ? 999 : G(e)->f->stackMax;
}
static bool g3_set_item(struct save_edit *e, int p, int i, int id, int count, char *err, size_t n) {
  struct g3 *g = G(e);
  int slots = pocket_slots(g, p);
  if (p < 0 || p >= P_COUNT || i < 0 || i >= slots) {
    say(err, n, "There's no such bag slot");
    return false;
  }
  if (g3_pocket_locked(e, p)) {
    say(err, n, g3_pocket_locked(e, p));
    return false;
  }
  struct se_item old;
  g3_pocket_item(e, p, i, &old);
  if (old.id && p == P_TMHM && is_hm_of(e, old.id)) {
    say(err, n, "HMs are the story's: the editor leaves them be");
    return false;
  }
  uint8_t *base = pocket_at(g, p);
  if (!count || !id) {
    /* Taken out: the slots after it move up, as RemoveBagItem's compaction leaves them. */
    if (!old.id)
      return true;
    memmove(base + i * 4, base + (i + 1) * 4, (size_t)(slots - i - 1) * 4);
    wr16(base + (slots - 1) * 4, 0);
    wr16(base + (slots - 1) * 4 + 2, key32(g) & 0xFFFF);
    e->dirty = true;
    return true;
  }
  if (id != old.id && g->hack && g->hack->box == HB_ROWE) {
    say(err, n, "In R.O.W.E. the editor changes how many you have, or takes an item out; it doesn't add new ones");
    return false;
  }
  if (id != old.id && g3_item_pocket(e, id) != p) {
    snprintf(err, n, "That item doesn't go in %s", POCKET_NAME[p]);
    return false;
  }
  if (p == P_TMHM && is_hm_of(e, id)) {
    say(err, n, "HMs are the story's: the editor leaves them be");
    return false;
  }
  if (count < 1 || count > g3_item_max_count(e, p, id)) {
    snprintf(err, n, "One stack holds 1 to %d", g3_item_max_count(e, p, id));
    return false;
  }
  for (int k = 0; k < slots; k++) {
    struct se_item other;
    g3_pocket_item(e, p, k, &other);
    if (k != i && other.id == id) {
      say(err, n, "That item is in the bag already: change that stack");
      return false;
    }
  }
  if (!old.id) {
    /* A new item goes in the first empty slot, as AddBagItem puts it. */
    int k = 0;
    struct se_item s;
    while (k < slots && g3_pocket_item(e, p, k, &s) && s.id)
      k++;
    if (k >= slots) {
      say(err, n, "That pocket is full");
      return false;
    }
    i = k;
  }
  wr16(base + i * 4, (unsigned)id);
  wr16(base + i * 4 + 2, ((unsigned)count ^ key32(g)) & 0xFFFF);
  e->dirty = true;
  return true;
}

static int g3_boxes(struct save_edit *e) { return G(e)->hack ? G(e)->hack->boxes : BOXES; }
static int g3_box_slots(struct save_edit *e) {
  (void)e;
  return BOX_SLOTS;
}

/* -- writing -- */

/* W: G's blocks as they go in the file (a hack's: copies, with its own records put back). hack_drop frees them. */
static bool own_records(struct g3 *g) {
  return g->hack && g->hack->box != HB_EXPANSION && g->hack->box != HB_RETAIL;
}
static void hack_drop(struct g3 *g, struct g3 *w) {
  if (!own_records(g))
    return;
  free(w->sb2);
  free(w->sb1);
  free(w->storage);
  free(w->ext);
}
static bool file_blocks(struct g3 *g, struct g3 *w, char *err, size_t n) {
  *w = *g;
  if (!own_records(g))
    return true;
  w->sb2 = malloc((size_t)g->f->sb2Size);
  w->sb1 = malloc((size_t)g->f->sb1Size);
  w->storage = malloc(ST_SIZE(g));
  w->ext = malloc((size_t)g->extSize);
  if (!w->sb2 || !w->sb1 || !w->storage || !w->ext) {
    hack_drop(g, w);
    say(err, n, "Out of memory");
    return false;
  }
  memcpy(w->sb2, g->sb2, (size_t)g->f->sb2Size);
  memcpy(w->sb1, g->sb1, (size_t)g->f->sb1Size);
  memcpy(w->storage, g->storage, ST_SIZE(g));
  memcpy(w->ext, g->ext, (size_t)g->extSize);
  if (!hack_store(g, w, err, n)) {
    hack_drop(g, w);
    return false;
  }
  return true;
}

static bool g3_build(struct save_edit *e, uint8_t **outp, size_t *size, char *err, size_t n) {
  struct g3 *g = G(e), w;
  if (!file_blocks(g, &w, err, n))
    return false;
  uint8_t *out = malloc(g->rawSize);
  if (!out) {
    hack_drop(g, &w);
    say(err, n, "Out of memory");
    return false;
  }
  memcpy(out, g->raw, g->rawSize);
  int target = 1 - g->slot, rotation = (g->rotation + 1) % SECTORS, data = g->f->data;
  uint32_t counter = g->counter + 1;
  for (int id = 0; id < SECTORS; id++) {
    uint8_t *s = out + (target * SECTORS + (id + rotation) % SECTORS) * SECTOR;
    if (g->hack) /* what a hack keeps past the block stays (sector 13's tail: the editor's, from ext) */
      memcpy(s, g->sec + id * SECTOR, SECTOR);
    else
      memset(s, 0, SECTOR);
    int size1 = chunk(g->f, id);
    const uint8_t *src = id == 0 ? w.sb2 : id <= 4 ? w.sb1 + (id - 1) * data : w.storage + (id - 5) * data;
    memcpy(s, src, (size_t)size1);
    if (g->hack && id == SECTORS - 1)
      memcpy(s + size1, w.ext, (size_t)g->tailSize);
    wr16(s + ID_OFF, (unsigned)id);
    wr16(s + SUM_OFF, sector_sum(s, size1));
    wr32(s + SIG_OFF, g->f->sig);
    wr32(s + COUNT_OFF, counter);
  }
  if (g->hack && g->hack->raw30)
    memcpy(out + RAW30_OFF, w.ext + g->tailSize, RAW30_SIZE);
  hack_drop(g, &w);
  if (!e->ops->verify(e, out, g->rawSize, err, n)) {
    free(out);
    return false;
  }
  *outp = out;
  *size = g->rawSize;
  return true;
}

/* B is exactly the loaded save with the editor's blocks saved over it the game's way. */
static bool g3_verify(struct save_edit *e, const uint8_t *b, size_t size, char *err, size_t n) {
  struct g3 *g = G(e), w;
  if (size != g->rawSize) {
    say(err, n, "The save's size changed");
    return false;
  }
  if (!file_blocks(g, &w, err, n))
    return false;
  struct g3 again = *g;
  again.sec = NULL;
  uint8_t *sb2 = malloc((size_t)g->f->sb2Size), *sb1 = malloc((size_t)g->f->sb1Size), *st = malloc(ST_SIZE(g));
  bool ok = false;
  if (sb2 && sb1 && st) {
    again.sb2 = sb2, again.sb1 = sb1, again.storage = st;
    int slot;
    uint32_t counter;
    enum slot_status other;
    const char *why = g3_parse(g->f, b, size, &again, &slot, &counter, &other);
    if (why)
      say(err, n, why);
    else if (slot == g->slot || counter != g->counter + 1 || other != SLOT_OK)
      say(err, n, "The game wouldn't load the new save over the old one");
    else if (memcmp(sb2, w.sb2, (size_t)g->f->sb2Size) || memcmp(sb1, w.sb1, (size_t)g->f->sb1Size) ||
             memcmp(st, w.storage, ST_SIZE(g)))
      say(err, n, "The save read back differently");
    else if (g->hack && (memcmp(b + read_slot(g->f, b, slot).base[SECTORS - 1] + chunk(g->f, SECTORS - 1), w.ext,
                                (size_t)g->tailSize) ||
                         (g->hack->raw30 && memcmp(b + RAW30_OFF, w.ext + g->tailSize, RAW30_SIZE))))
      say(err, n, "The save read back differently");
    else {
      size_t start = (size_t)(1 - g->slot) * SECTORS * SECTOR, end = start + SECTORS * SECTOR;
      bool raw30 = g->hack && g->hack->raw30;
      ok = true;
      for (size_t i = 0; i < size && ok; i++)
        if ((i < start || i >= end) && !(raw30 && i >= RAW30_OFF && i < RAW30_OFF + RAW30_SIZE) && b[i] != g->raw[i]) {
          ok = false;
          say(err, n, "A byte outside the new save slot changed");
        }
    }
  }
  free(sb2);
  free(sb1);
  free(st);
  hack_drop(g, &w);
  return ok;
}

static void g3_free(struct save_edit *e) {
  struct g3 *g = G(e);
  free(g->raw);
  free(g->sb1);
  free(g->sb2);
  free(g->storage);
  if (g->hack && g->hack->box == HB_ROWE)
    free(g->party);
  free(g->sec);
  free(g->ext);
  free(g->boxes);
  free(g->boxes0);
  free(g->rom);
  free(g);
  free(e);
}

static bool g3_base_stats(struct save_edit *e, int species, int out[6]) {
  uint8_t b[28];
  if (!base_stats(G(e), species, b))
    return false;
  for (int i = 0; i < 6; i++)
    out[i] = b[i]; // gBaseStats keeps HP, Attack, Defense, Speed, Sp. Atk, Sp. Def: se_mon's order
  return true;
}

static int g3_evo_beauty(struct save_edit *e, int species, bool *national);
static const struct se_ops G3_OPS = {
    g3_title,        g3_money,        g3_money_max,   g3_set_money,     g3_coins,     g3_set_coins,
    g3_pockets,      g3_pocket_name,  g3_pocket_slots, g3_pocket_item,  g3_pocket_locked, g3_set_item,
    g3_item_max_count, g3_boxes,      g3_box_slots,   g3_mon,           g3_set_mon,   g3_heal,
    g3_species_name, g3_species_max,  g3_move_name,   g3_move_max,      g3_item_name, g3_item_max,
    g3_abilities,    g3_build,        g3_verify,      g3_free,      g3_item_pocket, mp_learnable,
    g3_base_stats,   g3_balls,        g3_learn_list,  g3_move_info,
    g3_evo_beauty,   true,
};

struct save_edit *se_open_gen3(const uint8_t *save, size_t saveSize, const uint8_t *rom, size_t romSize, char *err,
                               size_t errSize) {
  if (romSize < 0x200 || romSize > 64u * 1024 * 1024) {
    say(err, errSize, "This isn't a GBA game the editor knows");
    return NULL;
  }
  struct g3 *g = calloc(1, sizeof *g);
  struct save_edit *e = calloc(1, sizeof *e);
  if (!g || !e) {
    free(g);
    free(e);
    say(err, errSize, "Out of memory");
    return NULL;
  }
  e->impl = g;
  g->rom = (uint8_t *)rom; /* owned: se_open hands it over */
  g->romSize = romSize;
  pd_game_detect(&g->game, rom, romSize);
  g->game.rom = rom;
  g->game.romSize = romSize;
  pd_game_identify_quiet(&g->game);
  const char *code = g->game.code, *why = NULL;
  for (size_t i = 0; i < sizeof HACKS / sizeof *HACKS; i++)
    if (!strcmp(g->game.sha1, HACKS[i].sha1))
      g->hack = &HACKS[i];
  const struct pd_pc_storage *pc = g->game.cfg ? g->game.cfg->pcStorage : NULL;
  if (g->hack) {
    g->f = g->hack->f;
    int want = g->hack->box == HB_CFRU ? PD_BOX_CFRU : g->hack->box == HB_PLAIN ? PD_BOX_PLAIN : PD_BOX_ENCRYPTED;
    if (g->hack->box == HB_RETAIL) {
      if (!g->game.cfg || g->game.cfg->expansion ||
          (g->game.cfg->partyLayout && g->game.cfg->partyLayout != &pd_party_layout_vanilla))
        why = "This game keeps its Pokemon or bag its own way, so the editor won't change its save";
    } else if (g->hack->box == HB_ROWE) {
      if (!g->game.cfg || g->game.cfg->partyLayout != &pd_party_layout_rowe)
        why = "This game keeps its Pokemon or bag its own way, so the editor won't change its save";
    } else if (!pc || pc->format != want ||
        (g->hack->box == HB_EXPANSION && g->game.cfg->partyLayout && g->game.cfg->partyLayout != &pd_party_layout_vanilla))
      why = "This game keeps its Pokemon or bag its own way, so the editor won't change its save";
    else if (g->hack->raw30 && saveSize < RAW30_OFF + RAW30_SIZE)
      why = "This save is smaller than the game's own saves, so the editor won't change it";
  } else if (code[3] == 'J')
    why = "Japanese saves aren't covered yet";
  else if (!strncmp(code, "AXV", 3) || !strncmp(code, "AXP", 3))
    g->f = &G3_RS;
  else if (!strncmp(code, "BPE", 3))
    g->f = &G3_E;
  else if (!strncmp(code, "BPR", 3) || !strncmp(code, "BPG", 3))
    g->f = &G3_FRLG;
  else
    why = "The save editor covers the GBA Pokemon games (and HeartGold / SoulSilver) so far";
  const struct pd_config *c = g->game.cfg;
  if (!why && (!c || c->gb))
    why = g->game.unsupported ? g->game.unsupported : "This game isn't one the companion reads";
  if (!why && !g->hack && ((c->partyLayout && c->partyLayout != &pd_party_layout_vanilla) ||
               (c->pcStorage && c->pcStorage != &pd_pc_vanilla && c->pcStorage != &pd_pc_static) || c->expansion ||
               (c->moneyOff && (int)c->moneyOff != g->f->moneyOff) || c->encryptionKeyOff != g->f->keyOff))
    why = "This game keeps its Pokemon or bag its own way, so the editor won't change its save";
  if (!why) {
    g->raw = malloc(saveSize);
    g->sb2 = calloc(1, (size_t)g->f->sb2Size);
    g->sb1 = calloc(1, (size_t)g->f->sb1Size);
    g->storage = calloc(1, ST_SIZE(g));
    g->party = g->hack && g->hack->box == HB_ROWE ? calloc(6, PARTY_MON) : g->sb1 ? g->sb1 + g->f->partyOff : NULL;
    if (g->hack) {
      g->sec = calloc(SECTORS, SECTOR);
      g->tailSize = g->f->data - chunk(g->f, SECTORS - 1);
      g->extSize = g->tailSize + (g->hack->raw30 ? RAW30_SIZE : 0);
      g->ext = calloc(1, (size_t)g->extSize);
    }
    if (!g->raw || !g->sb1 || !g->sb2 || !g->storage || !g->party || (g->hack && (!g->sec || !g->ext)))
      why = "Out of memory";
  }
  if (!why) {
    memcpy(g->raw, save, saveSize);
    g->rawSize = saveSize;
    enum slot_status other;
    why = g3_parse(g->f, save, saveSize, g, &g->slot, &g->counter, &other);
  }
  if (!why && rd32(g->sb1 + g->f->partyCountOff) > 6)
    why = "The save's party doesn't read right, so the editor won't change it";
  if (!why && g->hack) {
    memcpy(g->ext, g->sec + (SECTORS - 1) * SECTOR + chunk(g->f, SECTORS - 1), (size_t)g->tailSize);
    if (g->hack->raw30)
      memcpy(g->ext + g->tailSize, save + RAW30_OFF, RAW30_SIZE);
    g->moves = find_moves(g);
    g->baseStats = find_base_stats(g); /* R.O.W.E.'s records need it to load (a personality that keeps the gender) */
    for (int p = 0; p < P_COUNT && !why; p++)
      if (pocket_slots(g, p) && !pocket_at(g, p))
        why = "This game's bag isn't where the editor looks, so it won't change the save";
    if (!why && own_records(g) && !hack_load(g))
      why = "This game's boxes aren't where the editor looks, so it won't change the save";
  }
  if (why) {
    say(err, errSize, why);
    g->rom = NULL; /* the caller still owns it on failure */
    free(g->raw);
    free(g->sb1);
    free(g->sb2);
    free(g->storage);
    if (g->hack && g->hack->box == HB_ROWE)
      free(g->party);
    free(g->sec);
    free(g->ext);
    free(g->boxes);
    free(g->boxes0);
    free(g);
    free(e);
    return NULL;
  }
  g->baseStats = find_base_stats(g);
  snprintf(g->title, sizeof g->title, "%s", g->game.title ? g->game.title : g->f->label);
  e->ops = &G3_OPS;
  g->tables = g->hack ? ST_NONE : retail_tables(g);
  g->eggMoves = mp_egg_table(g->rom, g->romSize, g->tables ? LAST_G3_MOVE : g3_move_max(e), g->tables != ST_NONE);
  return e;
}

/* ---- TRADE SAVES (Gen 3): the Android app's Gen3Trade, with the games' own rules (pret's trade.c
 * CanTradeSelectedMon / GetUnionRoomTradeMessageId, link.c) and what a trade does afterwards
 * (UpdatePokedexForReceivedMon, trade evolutions, Ruby / Sapphire's National Dex). PC box to PC box. ---- */

#define SPECIES_MEW 151
#define SPECIES_DEOXYS 410
#define SPECIES_SPINDA 308
#define ITEM_EVERSTONE 195
#define ITEM_ENIGMA_BERRY 175
#define DEX_OFF 0x18 /* SaveBlock2.pokedex */

/* SaveBlock1's flags / vars, its two copies of the dex's seen bits, IsNationalPokedexEnabled's three parts and
 * FireRed / LeafGreen's FLAG_SYS_CAN_LINK_WITH_RS (the decomps' global.h and constants). */
struct g3_dex {
  int flagsOff, varsOff, seen1Off, seen2Off, magicOff, magic, natVar, natVarValue, natFlag, linkRs;
  bool kanto;
};
static const struct g3_dex DEX_RS = {0x1220, 0x1340, 0x938, 0x3A8C, 0x1A, 0xDA, 0x4046, 0x302, 0x836, -1, false};
static const struct g3_dex DEX_E = {0x1270, 0x139C, 0x988, 0x3B24, 0x1A, 0xDA, 0x4046, 0x302, 0x896, -1, false};
static const struct g3_dex DEX_FRLG = {0xEE0, 0x1000, 0x5F8, 0x3A18, 0x1B, 0xB9, 0x404E, 0x6258, 0x840, 0x844, true};
static const struct g3_dex *dex_of(struct g3 *g) { return g->f == &G3_RS ? &DEX_RS : g->f == &G3_E ? &DEX_E : &DEX_FRLG; }

/* gEvolutionTable's trade evolutions: species, the item it must hold (0 = none; used up), what it becomes. */
static const struct {
  int species, item, into;
} TRADE_EVOS[] = {{61, 187, 186}, {64, 0, 65},     {67, 0, 68},     {75, 0, 76},     {79, 187, 199},  {93, 0, 94},
                  {95, 199, 208}, {117, 201, 230}, {123, 199, 212}, {137, 218, 233}, {373, 192, 374}, {373, 193, 375}};

bool se_trade_ready(struct save_edit *e) { return e && e->ops == &G3_OPS && !G(e)->hack; }
bool se_move_ready(struct save_edit *e) { return e && e->ops == &G3_OPS; }
const struct se_ops *se_gen5_ops, *se_gen6_ops, *se_gen7_ops;
int se_generation(struct save_edit *e) {
  if (!e)
    return 4;
  return e->ops == &G3_OPS                     ? 3
         : se_gen5_ops && e->ops == se_gen5_ops ? 5
         : se_gen6_ops && e->ops == se_gen6_ops ? 6
         : se_gen7_ops && e->ops == se_gen7_ops ? 7
                                                : 4;
}
int se_national(struct save_edit *e, int species) {
  if (!e || species <= 0)
    return 0;
  if (e->ops != &G3_OPS)
    return species; /* Gen 4 numbers its species by the National Dex */
  return species < 412 ? SPECIES_NATIONAL[species] : 0;
}

static bool flag_on(struct g3 *g, int id) { return id >= 0 && (g->sb1[dex_of(g)->flagsOff + id / 8] >> (id % 8) & 1); }
static int var_of(struct g3 *g, int id) { return rd16(g->sb1 + dex_of(g)->varsOff + (id - 0x4000) * 2); }
static bool national_dex(struct g3 *g) {
  const struct g3_dex *d = dex_of(g);
  return g->sb2[d->magicOff] == d->magic && var_of(g, d->natVar) == d->natVarValue && flag_on(g, d->natFlag);
}
/* A level up by beauty: gEvolutionTable's method 15. FireRed and LeafGreen let nothing past Mew evolve before the
 * National Dex; Ruby, Sapphire and Emerald have no such rule. */
#define EVO_BEAUTY 15
static int g3_evo_beauty(struct save_edit *e, int species, bool *national) {
  struct g3 *g = G(e);
  if (!keeps_contest(g) || !g->game.cfg || g->game.cfg->dexEvoScheme == PD_EVO_SCHEME_EXPANSION_PARAMS)
    return 0;
  struct pd_evo evo[PD_EVO_MAX];
  int n = pd_dex_evos_from(&g->game, species, evo, PD_EVO_MAX);
  for (int i = 0; i < n; i++)
    if (evo[i].method == EVO_BEAUTY) {
      *national = g->tables && dex_of(g)->kanto && evo[i].to > SPECIES_MEW && !national_dex(g);
      return evo[i].param;
    }
  return 0;
}
static bool in_regional(int species, bool kanto) {
  if (kanto)
    return species >= 1 && species <= 151;
  return species > 0 && species < 412 && SPECIES_HOENN[species] >= 1 && SPECIES_HOENN[species] <= 202;
}
static bool dex_bit(const uint8_t *base, int off, int n) { return base[off + (n - 1) / 8] >> ((n - 1) % 8) & 1; }
static void set_dex_bit(uint8_t *base, int off, int n) { base[off + (n - 1) / 8] |= (uint8_t)(1 << ((n - 1) % 8)); }
/* UpdatePokedexForReceivedMon: seen in all three copies, then caught, with Unown's / Spinda's personality kept when it's
 * the first one caught. */
static void mark_caught(struct g3 *g, int species, uint32_t pid) {
  int n = species > 0 && species < 412 ? SPECIES_NATIONAL[species] : 0;
  if (n < 1 || n > 386)
    return;
  const struct g3_dex *d = dex_of(g);
  int owned = DEX_OFF + 0x10, seen = DEX_OFF + 0x44;
  bool first = !(dex_bit(g->sb2, owned, n) && dex_bit(g->sb2, seen, n) && dex_bit(g->sb1, d->seen1Off, n) &&
                 dex_bit(g->sb1, d->seen2Off, n));
  set_dex_bit(g->sb2, seen, n);
  set_dex_bit(g->sb1, d->seen1Off, n);
  set_dex_bit(g->sb1, d->seen2Off, n);
  if (first) {
    set_dex_bit(g->sb2, owned, n);
    if (species == SPECIES_UNOWN)
      wr32(g->sb2 + DEX_OFF + 0x04, pid);
    if (species == SPECIES_SPINDA)
      wr32(g->sb2 + DEX_OFF + 0x08, pid);
  }
}
/* Ruby / Sapphire's EnableNationalPokedex: what a trade with FireRed / LeafGreen / Emerald does for them. */
static void enable_national(struct g3 *g) {
  const struct g3_dex *d = dex_of(g);
  g->sb2[d->magicOff] = (uint8_t)d->magic;
  wr16(g->sb1 + d->varsOff + (d->natVar - 0x4000) * 2, (unsigned)d->natVarValue);
  g->sb1[d->flagsOff + d->natFlag / 8] |= (uint8_t)(1 << (d->natFlag % 8));
  g->sb2[DEX_OFF + 1] = 1; /* mode: national */
  g->sb2[DEX_OFF] = 0;     /* order: numerical */
}

int se_trade_slot(struct save_edit *e, int box, int slot) {
  if (!se_trade_ready(e) || box < 0)
    return -1;
  const uint8_t *r = record(G(e), box, slot);
  if (!r)
    return -1;
  struct box_mon m;
  decode_box(r, &m);
  if (!m.ok || (m.head[0x13] & 1))
    return -1;
  return rd16(m.data) ? 1 : 0;
}

const char *se_trade_link_blocker(struct save_edit *a, struct save_edit *b, char *buf, size_t n) {
  struct g3 *ga = G(a), *gb = G(b);
  if ((ga->f == &G3_FRLG) == (gb->f == &G3_FRLG))
    return NULL;
  struct save_edit *side = ga->f == &G3_FRLG ? a : b;
  if (flag_on(G(side), DEX_FRLG.linkRs))
    return NULL;
  snprintf(buf, n, "%s links with Ruby, Sapphire and Emerald only after the Sevii Islands", G(side)->title);
  return buf;
}

static const char *mon_blocker(struct box_mon *m, struct save_edit *from, struct save_edit *to, char *buf, size_t n) {
  int species = rd16(m->data);
  if (!species)
    return NULL;
  const char *link = se_trade_link_blocker(from, to, buf, n);
  if (link)
    return link;
  bool egg = (rd32(m->data + 40) >> 30) & 1;
  struct save_edit *sides[2] = {from, to};
  for (int i = 0; i < 2; i++) {
    struct g3 *g = G(sides[i]);
    if (g->f == &G3_RS || national_dex(g))
      continue;
    if (egg) {
      snprintf(buf, n, "%s has no National Dex yet, so no eggs", g->title);
      return buf;
    }
    if (!in_regional(species, dex_of(g)->kanto)) {
      const char *name = g3_species_name(from, species);
      snprintf(buf, n, "%s has no National Dex yet, so no %s", g->title, name ? name : "Pokemon from outside it");
      return buf;
    }
  }
  if ((species == SPECIES_MEW || species == SPECIES_DEOXYS) && !(m->data[47] & 0x80)) {
    const char *name = g3_species_name(from, species);
    snprintf(buf, n, "This %s isn't from an event, so the games won't trade it", name ? name : "Pokemon");
    return buf;
  }
  int held = rd16(m->data + 2);
  if ((held >= 121 && held <= 132) || held == ITEM_ENIGMA_BERRY) {
    snprintf(buf, n, "Mail and Enigma Berries stay with their save: take it off in the game first");
    return buf;
  }
  return NULL;
}

const char *se_trade_blocker(struct save_edit *from, int box, int slot, struct save_edit *to, char *buf, size_t n) {
  if (!se_trade_ready(from) || !se_trade_ready(to))
    return "Trades are between GBA Pokemon saves";
  int kind = se_trade_slot(from, box, slot);
  if (kind < 0) {
    snprintf(buf, n, "A Bad Egg can't be traded");
    return buf;
  }
  if (!kind)
    return NULL;
  struct box_mon m;
  decode_box(record(G(from), box, slot), &m);
  return mon_blocker(&m, from, to, buf, n);
}

static int evolution_of(struct box_mon *m, struct save_edit *to) {
  int species = rd16(m->data), held = rd16(m->data + 2);
  if (!species || ((rd32(m->data + 40) >> 30) & 1) || held == ITEM_EVERSTONE)
    return -1;
  /* English text: a trade evolution renames by the English species name, so only English games evolve on arrival. */
  if (G(to)->game.code[3] != 'E')
    return -1;
  for (size_t i = 0; i < sizeof TRADE_EVOS / sizeof TRADE_EVOS[0]; i++)
    if (TRADE_EVOS[i].species == species && (!TRADE_EVOS[i].item || TRADE_EVOS[i].item == held))
      return (int)i;
  return -1;
}

int se_trade_evolution(struct save_edit *from, int box, int slot, struct save_edit *to) {
  if (se_trade_slot(from, box, slot) != 1 || !se_trade_ready(to))
    return 0;
  struct box_mon m;
  decode_box(record(G(from), box, slot), &m);
  int i = evolution_of(&m, to);
  return i >= 0 ? TRADE_EVOS[i].into : 0;
}

static bool same_name(const char *a, const char *b) {
  while (*a && *b && toupper((unsigned char)*a) == toupper((unsigned char)*b))
    a++, b++;
  return !*a && !*b;
}

/* M's record as it lands in TO: evolved when it trade-evolves and EVOLVE (the item it needed used up, renamed when its
 * name was the species' own), and TO's Pokedex told. */
static void arrive(struct box_mon *m, struct save_edit *from, struct save_edit *to, bool evolve, uint8_t out[BOX_MON]) {
  struct g3 *g = G(to);
  uint32_t pid = rd32(m->head);
  bool egg = (rd32(m->data + 40) >> 30) & 1;
  int species = rd16(m->data);
  if (!egg)
    mark_caught(g, species, pid);
  int i = evolve ? evolution_of(m, to) : -1;
  if (i >= 0) {
    char nick[32], oldName[64];
    pd_gen3_text(m->head + 8, 10, nick, sizeof nick);
    const char *old = g3_species_name(from, species);
    snprintf(oldName, sizeof oldName, "%s", old ? old : "");
    int into = TRADE_EVOS[i].into;
    wr16(m->data, (unsigned)into);
    if (TRADE_EVOS[i].item)
      wr16(m->data + 2, 0);
    const char *newName = g3_species_name(to, into);
    if (*oldName && same_name(nick, oldName) && newName) {
      char upper[64];
      size_t k = 0;
      for (; newName[k] && k + 1 < sizeof upper; k++)
        upper[k] = (char)toupper((unsigned char)newName[k]);
      upper[k] = 0;
      uint8_t name[10];
      if (encode_name(upper, name, 10)) {
        /* As gSpeciesNames keeps it: the name, its end, then zeros. */
        bool ended = false;
        for (int c = 0; c < 10; c++) {
          if (ended)
            name[c] = 0;
          else if (name[c] == 0xFF)
            ended = true;
        }
        memcpy(m->head + 8, name, 10);
      }
    }
    mark_caught(g, into, pid);
  }
  encode_box(m, out);
}

bool se_trade(struct save_edit *a, int boxA, int slotA, struct save_edit *b, int boxB, int slotB, bool evolve,
              char *err, size_t n) {
  if (!se_trade_ready(a) || !se_trade_ready(b) || a == b) {
    say(err, n, "Trades are between two GBA Pokemon saves");
    return false;
  }
  int ka = se_trade_slot(a, boxA, slotA), kb = se_trade_slot(b, boxB, slotB);
  if (ka < 0 || kb < 0) {
    say(err, n, "A Bad Egg can't be traded");
    return false;
  }
  if (!ka && !kb) {
    say(err, n, "There's no Pokemon there");
    return false;
  }
  uint8_t *ra = record(G(a), boxA, slotA), *rb = record(G(b), boxB, slotB);
  struct box_mon ma, mb;
  decode_box(ra, &ma);
  decode_box(rb, &mb);
  const char *why = ka ? mon_blocker(&ma, a, b, err, n) : NULL;
  if (!why && kb)
    why = mon_blocker(&mb, b, a, err, n);
  if (why) {
    if (why != err)
      say(err, n, why);
    return false;
  }
  /* Every check passed: now both sides change. */
  uint8_t toB[BOX_MON], toA[BOX_MON];
  memset(toB, 0, sizeof toB);
  memset(toA, 0, sizeof toA);
  if (ka)
    arrive(&ma, a, b, evolve, toB);
  if (kb)
    arrive(&mb, b, a, evolve, toA);
  memcpy(rb, toB, BOX_MON);
  memcpy(ra, toA, BOX_MON);
  /* Ruby / Sapphire get their National Dex from any trade with FireRed / LeafGreen / Emerald (pokeruby trade.c). */
  struct save_edit *sides[2] = {a, b};
  for (int i = 0; i < 2; i++) {
    struct g3 *g = G(sides[i]), *other = G(sides[1 - i]);
    if (g->f == &G3_RS && other->f != &G3_RS && !national_dex(g))
      enable_national(g);
  }
  a->dirty = b->dirty = true;
  return true;
}

/* -- MOVE: a Pokemon to another slot of the same save, the way the game's PC moves it -- */

static uint32_t party_count(struct g3 *g) {
  uint32_t c = rd32(g->sb1 + g->f->partyCountOff);
  return c > 6 ? 6 : c;
}

int se_party_count(struct save_edit *e) { return se_move_ready(e) ? (int)party_count(G(e)) : 0; }

int se_slot(struct save_edit *e, int box, int slot) {
  if (!se_move_ready(e))
    return -1;
  struct g3 *g = G(e);
  if (box == SE_PARTY && slot >= 0 && slot < 6 && (uint32_t)slot >= party_count(g))
    return 0;
  const uint8_t *r = record(g, box, slot);
  if (!r)
    return -1;
  struct box_mon m;
  decode_box(r, &m);
  if (!m.ok || (m.head[0x13] & 1))
    return -1;
  return species_in(g, m.data) ? 1 : 0;
}

/* A box record as the party holds it (pokeemerald BoxMonToMon): the level from its EXP, its stats, full HP, no status
 * and no mail. */
static bool to_party(struct g3 *g, const uint8_t *box, uint8_t out[PARTY_MON]) {
  struct box_mon m;
  decode_box(box, &m);
  int species = species_in(g, m.data), rate = growth_rate(g, species);
  if (!m.ok || !species || rate < 0)
    return false;
  int level = level_for(rate, exp_in(g, m.data)), ivs[6], evs[6], stats[6];
  uint32_t iv = rd32(m.data + 40);
  for (int i = 0; i < 6; i++) {
    ivs[i] = (int)(iv >> (i * 5) & 31);
    evs[i] = m.data[24 + i];
  }
  if (!party_stats(g, species, level, (int)(rd32(m.head) % 25), ivs, evs, stats))
    return false;
  memset(out, 0, PARTY_MON);
  memcpy(out, box, BOX_MON);
  out[0x54] = (uint8_t)level;
  out[0x55] = 0xFF;
  wr16(out + 0x56, (unsigned)stats[0]);
  for (int s = 0; s < 6; s++)
    wr16(out + 0x58 + s * 2, (unsigned)stats[s]);
  return true;
}

/* The party still has a Pokemon that can battle (not an egg, HP left): the game never lets the last one go. */
static bool party_can_battle(struct g3 *g) {
  for (uint32_t i = 0; i < party_count(g); i++) {
    const uint8_t *r = g->party + i * PARTY_MON;
    struct box_mon m;
    decode_box(r, &m);
    if (m.ok && species_in(g, m.data) && !((rd32(m.data + 40) >> 30) & 1) && rd16(r + 0x56))
      return true;
  }
  return false;
}

bool se_move(struct save_edit *e, int fromBox, int fromSlot, int toBox, int toSlot, char *err, size_t n) {
  if (!se_move_ready(e)) {
    say(err, n, "Pokemon move between slots in the GBA games' saves only");
    return false;
  }
  struct g3 *g = G(e);
  uint32_t count = party_count(g);
  if (toBox == SE_PARTY && toSlot >= (int)count)
    toSlot = (int)count; /* an empty party slot: it goes last, as in the game */
  if (fromBox == toBox && fromSlot == toSlot) {
    say(err, n, "That's where it is already");
    return false;
  }
  int from = se_slot(e, fromBox, fromSlot);
  int to = toBox == SE_PARTY && toSlot == (int)count ? 0 : se_slot(e, toBox, toSlot);
  if (from <= 0 || to < 0) {
    say(err, n, from == 0 ? "There's no Pokemon there" : "A Bad Egg can't be moved");
    return false;
  }
  if (toBox == SE_PARTY && !to && count >= 6) {
    say(err, n, "The party is full");
    return false;
  }
  uint8_t *party = g->party;
  if (fromBox == SE_PARTY && toBox != SE_PARTY && party[fromSlot * PARTY_MON + 0x55] < 6) {
    say(err, n, "It holds mail: take the mail off in the game first");
    return false;
  }
  /* Changed on copies, kept only if the party can still battle. */
  uint8_t keepParty[6 * PARTY_MON], keepFrom[BOX_MON], keepTo[BOX_MON];
  memcpy(keepParty, party, sizeof keepParty);
  uint8_t *rf = fromBox == SE_PARTY ? NULL : record(g, fromBox, fromSlot);
  uint8_t *rt = toBox == SE_PARTY ? NULL : record(g, toBox, toSlot);
  if (rf)
    memcpy(keepFrom, rf, BOX_MON);
  if (rt)
    memcpy(keepTo, rt, BOX_MON);
  uint8_t tmp[PARTY_MON];
  bool ok = true;
  if (fromBox == SE_PARTY && toBox == SE_PARTY) {
    uint8_t *a = party + fromSlot * PARTY_MON;
    memcpy(tmp, a, PARTY_MON);
    if (to) {
      memcpy(a, party + toSlot * PARTY_MON, PARTY_MON);
      memcpy(party + toSlot * PARTY_MON, tmp, PARTY_MON);
    } else { /* to the end */
      memmove(a, a + PARTY_MON, (count - 1 - (uint32_t)fromSlot) * PARTY_MON);
      memcpy(party + (count - 1) * PARTY_MON, tmp, PARTY_MON);
    }
  } else if (fromBox != SE_PARTY && toBox != SE_PARTY) {
    memcpy(rf, keepTo, BOX_MON);
    memcpy(rt, keepFrom, BOX_MON);
  } else if (fromBox == SE_PARTY) { /* deposit */
    uint8_t *p = party + fromSlot * PARTY_MON;
    if (to) {
      ok = to_party(g, keepTo, tmp);
      memcpy(rt, p, BOX_MON);
      if (ok)
        memcpy(p, tmp, PARTY_MON);
    } else {
      memcpy(rt, p, BOX_MON);
      memmove(p, p + PARTY_MON, (count - 1 - (uint32_t)fromSlot) * PARTY_MON);
      memset(party + (count - 1) * PARTY_MON, 0, PARTY_MON);
      wr32(g->sb1 + g->f->partyCountOff, count - 1);
    }
  } else { /* withdraw */
    ok = to_party(g, keepFrom, tmp);
    if (ok) {
      uint8_t *p = party + toSlot * PARTY_MON;
      if (to)
        memcpy(rf, p, BOX_MON);
      else {
        memset(rf, 0, BOX_MON);
        wr32(g->sb1 + g->f->partyCountOff, count + 1);
      }
      memcpy(p, tmp, PARTY_MON);
    }
  }
  if (!ok || !party_can_battle(g)) {
    memcpy(party, keepParty, sizeof keepParty);
    wr32(g->sb1 + g->f->partyCountOff, count);
    if (rf)
      memcpy(rf, keepFrom, BOX_MON);
    if (rt)
      memcpy(rt, keepTo, BOX_MON);
    say(err, n, !ok ? "This game's stats table isn't known, so a Pokemon can't join the party"
                    : "That's the last Pokemon that can battle: the party keeps one");
    return false;
  }
  e->dirty = true;
  return true;
}

/* -- NEW POKEMON: COPY IT, MAKE AN EGG, MAKE THE OTHER STARTERS (save_edit.h) -- */

/* TOBOX / TOSLOT ready for a new Pokemon: the party's next slot (TOSLOT moved there) or an empty box slot. */
static bool empty_slot(struct save_edit *e, int toBox, int *toSlot, char *err, size_t n) {
  struct g3 *g = G(e);
  if (toBox == SE_PARTY) {
    if (party_count(g) >= 6) {
      say(err, n, "The party is full");
      return false;
    }
    *toSlot = (int)party_count(g);
    return true;
  }
  if (!record(g, toBox, *toSlot) || se_slot(e, toBox, *toSlot) != 0) {
    say(err, n, "That slot isn't empty");
    return false;
  }
  return true;
}
/* REC (a box record) into the slot empty_slot made ready: the party's as the game builds it (stats, full HP). */
static bool put_new(struct g3 *g, int toBox, int toSlot, const uint8_t rec[BOX_MON]) {
  if (toBox != SE_PARTY) {
    memcpy(record(g, toBox, toSlot), rec, BOX_MON);
    return true;
  }
  uint8_t p[PARTY_MON];
  if (!to_party(g, rec, p))
    return false;
  memcpy(g->party + toSlot * PARTY_MON, p, PARTY_MON);
  wr32(g->sb1 + g->f->partyCountOff, party_count(g) + 1);
  return true;
}

bool se_copy(struct save_edit *e, int fromBox, int fromSlot, int toBox, int toSlot, char *err, size_t n) {
  if (!se_move_ready(e)) {
    say(err, n, "Pokemon are copied in the GBA games' saves only");
    return false;
  }
  struct g3 *g = G(e);
  struct se_mon m;
  int what = se_slot(e, fromBox, fromSlot);
  if (what <= 0 || !g3_mon(e, fromBox, fromSlot, &m)) {
    say(err, n, what < 0 ? "A Bad Egg can't be copied" : "There's no Pokemon there to copy");
    return false;
  }
  if (m.egg) {
    say(err, n, "An egg isn't copied: MAKE AN EGG makes a new one");
    return false;
  }
  const uint8_t *src = record(g, fromBox, fromSlot);
  if (fromBox == SE_PARTY && src[0x55] < 6) {
    say(err, n, "It holds mail: take the mail off in the game first");
    return false;
  }
  if (!empty_slot(e, toBox, &toSlot, err, n))
    return false;
  /* A Pokemon of its own: a new personality, with the nature, shininess, gender and Unown letter kept. */
  struct box_mon bm;
  decode_box(src, &bm);
  uint32_t pid = rd32(bm.head), ot = rd32(bm.head + 4), p;
  if (!new_personality(g, m.species, pid, ot, (int)(pid % 25), is_shiny(pid, ot), &p)) {
    say(err, n, "Couldn't find a new personality for it");
    return false;
  }
  wr32(bm.head, p);
  uint8_t rec[BOX_MON];
  encode_box(&bm, rec);
  if (!put_new(g, toBox, toSlot, rec)) {
    say(err, n, "This game's stats table isn't known, so a Pokemon can't join the party");
    return false;
  }
  e->dirty = true;
  return true;
}

bool se_tables_ready(struct save_edit *e) {
  uint8_t b[28];
  return se_trade_ready(e) && G(e)->tables != ST_NONE && base_stats(G(e), 1, b);
}
static int pre_evolution(int s) { return s > 0 && s < 412 ? ST_PRE_EVOLUTION[s] : 0; }
static int line_root(int s) {
  for (int guard = 0; guard < 4 && pre_evolution(s); guard++)
    s = pre_evolution(s);
  return s;
}
/* EGG_GROUP_UNDISCOVERED (15) and EGG_GROUP_DITTO (13) never lay an egg of their own kind. */
static bool lays_eggs(struct g3 *g, int s) {
  uint8_t b[28];
  return base_stats(g, s, b) && b[20] && b[20] != 13 && b[20] != 15 && b[21] != 13 && b[21] != 15;
}
static bool egg_species_ok(struct save_edit *e, int s) {
  struct g3 *g = G(e);
  if (s <= 0 || s >= 412 || pre_evolution(s) || !g3_species_name(e, s) || SPECIES_NATIONAL[s] < 1 ||
      SPECIES_NATIONAL[s] > 386 || !(national_dex(g) || in_regional(s, dex_of(g)->kanto)))
    return false;
  for (int t = 1; t < 412; t++)
    if (line_root(t) == s && lays_eggs(g, t))
      return true;
  return false;
}
int se_egg_species(struct save_edit *e, int *out, int cap) {
  if (!se_tables_ready(e))
    return 0;
  int count = 0;
  for (int dex = 1; dex <= 386 && count < cap; dex++)
    for (int s = 1; s < 412; s++)
      if (SPECIES_NATIONAL[s] == dex && egg_species_ok(e, s) && count < cap)
        out[count++] = s;
  return count;
}
/* Whether the game's evolution table is the retail one (save_tables_gen.h): not a hack's, nor Gen 4 and 5's. */
static bool lines_known(struct save_edit *e) { return se_trade_ready(e) && G(e)->tables != ST_NONE; }
int se_line_finals(int species, int *out, int cap) {
  int count = 0;
  if (species <= 0 || species >= 412 || cap <= 0)
    return 0;
  /* Every form that comes from SPECIES (or is it) and evolves no further, by National Dex number. */
  for (int dex = 1; dex <= 386; dex++)
    for (int t = 1; t < 412; t++) {
      if (SPECIES_NATIONAL[t] != dex)
        continue;
      bool from = false;
      for (int s = t, guard = 0; s && guard < 4 && !from; s = pre_evolution(s), guard++)
        from = s == species;
      bool evolves = false;
      for (int k = 1; k < 412 && !evolves; k++)
        evolves = pre_evolution(k) == t;
      if (from && !evolves && count < cap)
        out[count++] = t;
    }
  if (!count)
    out[count++] = species;
  return count;
}
bool se_line_same(int a, int b) { return a == b || (a > 0 && b > 0 && line_root(a) == line_root(b)); }
int se_final_evolutions(struct save_edit *e, int species, int *out, int cap) {
  if (cap <= 0)
    return 0;
  if (!lines_known(e)) {
    out[0] = species;
    return 1;
  }
  return se_line_finals(species, out, cap);
}
int se_final_evolution(struct save_edit *e, int species) {
  int finals[8];
  return se_final_evolutions(e, species, finals, 8) ? finals[0] : species;
}
bool se_same_line(struct save_edit *e, int a, int b) { return a == b || (lines_known(e) && se_line_same(a, b)); }
bool se_mixed_moves(struct save_edit *e, int species) {
  if (!se_tables_ready(e) || G(e)->hack || !e->ops->learnable)
    return false;
  struct g3 *g = G(e);
  uint16_t moves[400];
  bool complete;
  int count = e->ops->learnable(e, species, 100, moves, 400, &complete), physical = 0, special = 0;
  for (int i = 0; i < count; i++) {
    int type = pd_move_type(&g->game, moves[i]); /* retail's numbering: Normal 0 ... Steel 8, ??? 9, Fire 10 ... */
    if (pd_move_power(&g->game, moves[i]) < 60)
      continue;
    if (type <= 8) /* Normal to Steel: physical in Gen 3 */
      physical++;
    else if (type >= 10 && type <= 17) /* Fire to Dark: special */
      special++;
  }
  return physical >= 2 && special >= 2;
}
/* SPECIES' own egg moves (the game's gEggMoves). */
static int egg_moves(struct g3 *g, int species, uint16_t *out, int count, int cap) {
  int at = -1;
  for (size_t p = g->eggMoves; g->eggMoves && p + 2 <= g->romSize && p < g->eggMoves + 16000; p += 2) {
    unsigned v = rd16(g->rom + p);
    if (v == 0xFFFF)
      break;
    if (v > 20000)
      at = (int)v - 20000;
    else if (at == species)
      count = add_move(out, count, cap, (int)v);
  }
  return count;
}
static int level_moves(struct g3 *g, int species, int level, uint16_t *out, int count, int cap) {
  const uint16_t *lv, *start;
  st_level(g->tables, &lv, &start);
  for (int k = start[species]; k < start[species + 1]; k++)
    if ((lv[k] >> 9) <= level)
      count = add_move(out, count, cap, lv[k] & 0x1FF);
  return count;
}
int se_egg_moves(struct save_edit *e, int species, uint16_t *out, int cap, int *eggCount) {
  *eggCount = 0;
  if (!se_tables_ready(e) || species <= 0 || species >= 412)
    return 0;
  struct g3 *g = G(e);
  int count = egg_moves(g, species, out, 0, cap);
  *eggCount = count;
  return level_moves(g, species, 100, out, count, cap);
}
/* GiveBoxMonInitialMoveset: its level-up moves to LEVEL in order, a fifth pushing the first out. */
static int moves_at(struct g3 *g, int species, int level, int out[4]) {
  const uint16_t *lv, *start;
  st_level(g->tables, &lv, &start);
  int count = 0;
  memset(out, 0, 4 * sizeof *out);
  for (int k = start[species]; k < start[species + 1]; k++) {
    int mv = lv[k] & 0x1FF;
    bool known = false;
    for (int i = 0; i < count; i++)
      known = known || out[i] == mv;
    if ((lv[k] >> 9) > level || known)
      continue;
    if (count < 4)
      out[count++] = mv;
    else {
      memmove(out, out + 1, 3 * sizeof *out);
      out[3] = mv;
    }
  }
  return count;
}
int se_egg_default_moves(struct save_edit *e, int species, int out[4]) {
  memset(out, 0, 4 * sizeof *out);
  return se_tables_ready(e) && species > 0 && species < 412 ? moves_at(G(e), species, 5, out) : 0;
}
/* gGameVersion: the game it came from, by the ROM's code (Sapphire 1, Ruby 2, Emerald 3, FireRed 4, LeafGreen 5). */
static int game_version(struct g3 *g) {
  const char *c = g->game.code;
  if (!strncmp(c, "AXP", 3))
    return 1;
  if (!strncmp(c, "AXV", 3))
    return 2;
  if (!strncmp(c, "BPG", 3))
    return 5;
  if (!strncmp(c, "BPR", 3))
    return 4;
  return g->f == &G3_E ? 3 : g->f == &G3_RS ? 2 : 4;
}
#define EGG_HATCH_LEVEL 5
#define LANGUAGE_JAPANESE 1
#define ITEM_POKE_BALL 4
bool se_make_egg(struct save_edit *e, int toBox, int toSlot, const struct se_egg *want, char *err, size_t n) {
  if (!se_tables_ready(e)) {
    say(err, n, "Eggs are made in the retail GBA games' saves only");
    return false;
  }
  struct g3 *g = G(e);
  int s = want->species;
  if (!egg_species_ok(e, s)) {
    say(err, n, "That Pokemon doesn't come from an egg in this game's Pokedex");
    return false;
  }
  if (want->nature < 0 || want->nature > 24) {
    say(err, n, "That isn't a nature");
    return false;
  }
  for (int i = 0; i < 6; i++)
    if (want->ivs[i] < 0 || want->ivs[i] > 31) {
      say(err, n, "IVs go from 0 to 31");
      return false;
    }
  /* What an egg can know: its egg moves, its level-up moves (a parent passes them on) and its TM / HM moves. */
  uint16_t ok[160];
  int okCount = level_moves(g, s, 100, ok, egg_moves(g, s, ok, 0, 160), 160), moveCount = 0;
  const uint64_t *tm = g->tables == ST_RS ? ST_TMHM_RS : g->tables == ST_E ? ST_TMHM_E : ST_TMHM_FRLG;
  for (int b = 0; b < 58; b++)
    if (tm[s] >> b & 1)
      okCount = add_move(ok, okCount, 160, ST_TMHM_MOVES[b]);
  for (int i = 0; i < 4; i++) {
    int mv = want->moves[i];
    if (!mv)
      continue;
    bool fine = false;
    for (int k = 0; k < okCount && !fine; k++)
      fine = ok[k] == mv;
    for (int k = 0; k < i; k++)
      if (want->moves[k] == mv) {
        say(err, n, "An egg can't know one move twice");
        return false;
      }
    if (!fine || move_pp(g, mv) < 0) {
      const char *what = g3_move_name(e, mv);
      snprintf(err, n, "%s isn't an egg move, level-up move or TM it could have", what ? what : "That move");
      return false;
    }
    moveCount++;
  }
  if (!moveCount) {
    say(err, n, "An egg needs at least one move");
    return false;
  }
  int rate = growth_rate(g, s), abilities[2];
  if (rate < 0 || !species_abilities(g, s, abilities)) {
    say(err, n, "This game's tables aren't known, so an egg can't be made");
    return false;
  }
  if (!empty_slot(e, toBox, &toSlot, err, n))
    return false;
  /* pokeemerald daycare.c CreateEgg: the player's Pokemon at level 5, a Poke Ball, met at level 0, Japanese with
   * the name "タマゴ" (charmap.txt: タ 60, マ 6F, ゴ 8B); the egg-cycle count (friendship) 0, so it hatches at the next
   * cycle, 256 steps at most. Hatching sets its name, language, friendship and where it was met. */
  uint32_t ot = rd32(g->sb2 + 0x0A), pid;
  uint32_t seed = (uint32_t)time(NULL) * 2654435761u ^ (uint32_t)s << 8 ^ (uint32_t)toSlot;
  if (!new_personality(g, s, seed, ot, want->nature, want->shiny, &pid)) {
    say(err, n, "Couldn't find a personality with that nature");
    return false;
  }
  struct box_mon m;
  memset(&m, 0, sizeof m);
  wr32(m.head, pid);
  wr32(m.head + 4, ot);
  memset(m.head + 8, 0xFF, 10);
  m.head[8] = 0x60, m.head[9] = 0x6F, m.head[10] = 0x8B;
  m.head[0x12] = LANGUAGE_JAPANESE;
  m.head[0x13] = 2 | 4; /* hasSpecies, isEgg */
  memcpy(m.head + 0x14, g->sb2, 7); /* the player's name */
  set_species(g, m.data, s);
  set_exp(g, m.data, (uint32_t)pd_exp_at(rate, EGG_HATCH_LEVEL));
  m.data[9] = 0;
  for (int i = 0, k = 0; i < 4; i++)
    if (want->moves[i]) {
      set_move(g, m.data, k, want->moves[i]);
      set_pp(g, m.data, k++, move_pp(g, want->moves[i]));
    }
  wr16(m.data + 38, (unsigned)(game_version(g) << 7 | ITEM_POKE_BALL << 11 | (g->sb2[8] & 1) << 15));
  uint32_t iv = 1u << 30; /* isEgg */
  for (int i = 0; i < 6; i++)
    iv |= (uint32_t)want->ivs[i] << (i * 5);
  if (abilities[1] && abilities[1] != abilities[0])
    iv |= (pid & 1) << 31;
  wr32(m.data + 40, iv);
  uint8_t rec[BOX_MON];
  encode_box(&m, rec);
  if (!put_new(g, toBox, toSlot, rec)) {
    say(err, n, "This game's stats table isn't known, so an egg can't join the party");
    return false;
  }
  e->dirty = true;
  return true;
}

/* The three starter lines of each generation, internal numbering: Bulbasaur 1, Chikorita 152, Treecko 277. */
static int starter_first(int species) {
  static const int first[3] = {1, 152, 277};
  for (int i = 0; i < 3; i++)
    if (species >= first[i] && species < first[i] + 9)
      return first[i];
  return 0;
}
int se_starter_others(struct save_edit *e, int species, int out[2]) {
  int first = starter_first(species);
  if (!se_tables_ready(e) || !first)
    return 0;
  int line = (species - first) / 3, stage = (species - first) % 3, k = 0;
  for (int l = 0; l < 3; l++)
    if (l != line)
      out[k++] = first + l * 3 + stage;
  return 2;
}
bool se_make_starters(struct save_edit *e, int box, int slot, const int natures[2], int toBox[2], int toSlot[2],
                      char *err, size_t n) {
  int others[2];
  struct se_mon m;
  bool there = se_tables_ready(e) && se_slot(e, box, slot) > 0 && g3_mon(e, box, slot, &m) && !m.egg;
  if (!there || !se_starter_others(e, m.species, others)) {
    say(err, n, "That isn't a starter in a retail GBA game's save");
    return false;
  }
  struct g3 *g = G(e);
  if (g->game.language == 'J') {
    say(err, n, "This game's names can't be written here");
    return false;
  }
  /* Two empty slots: the party's first, then the first box with room. */
  int found = 0, count = (int)party_count(g);
  for (; found < 2 && count + found < 6; found++)
    toBox[found] = SE_PARTY, toSlot[found] = count + found;
  for (int b = 0; found < 2 && b < BOXES; b++)
    for (int s = 0; found < 2 && s < BOX_SLOTS; s++)
      if (se_slot(e, b, s) == 0)
        toBox[found] = b, toSlot[found++] = s;
  if (found < 2) {
    say(err, n, "There's no room: they need two empty slots, in the party or a box");
    return false;
  }
  /* Both records built first, so a refusal changes nothing. */
  uint8_t rec[2][BOX_MON];
  struct box_mon src;
  decode_box(record(g, box, slot), &src);
  uint32_t ot = rd32(src.head + 4);
  for (int i = 0; i < 2; i++) {
    int s = others[i], rate = growth_rate(g, s), moves[4];
    const char *name = g3_species_name(e, s);
    uint8_t nick[10];
    uint32_t pid;
    if (!name || rate < 0 || !encode_name(name, nick, 10) || natures[i] < 0 || natures[i] > 24 ||
        !new_personality(g, s, rd32(src.head), ot, natures[i], is_shiny(rd32(src.head), ot), &pid)) {
      say(err, n, "This game's tables aren't known, so the starters can't be made");
      return false;
    }
    struct box_mon m2 = src;
    wr32(m2.head, pid);
    memcpy(m2.head + 8, nick, 10);
    set_species(g, m2.data, s);
    set_held(g, m2.data, 0);
    moves_at(g, s, level_for(rate, exp_in(g, src.data)), moves);
    for (int k = 0; k < 4; k++) {
      set_move(g, m2.data, k, moves[k]);
      set_pp(g, m2.data, k, moves[k] ? move_pp(g, moves[k]) : 0);
    }
    m2.data[8] = 0; /* no PP Ups */
    encode_box(&m2, rec[i]);
  }
  uint8_t keepParty[6 * PARTY_MON];
  memcpy(keepParty, g->party, sizeof keepParty);
  for (int i = 0; i < 2; i++)
    if (!put_new(g, toBox[i], toSlot[i], rec[i])) {
      memcpy(g->party, keepParty, sizeof keepParty);
      wr32(g->sb1 + g->f->partyCountOff, (uint32_t)count);
      if (i && toBox[0] != SE_PARTY)
        memset(record(g, toBox[0], toSlot[0]), 0, BOX_MON);
      say(err, n, "This game's stats table isn't known, so a Pokemon can't join the party");
      return false;
    }
  for (int i = 0; i < 2; i++) {
    struct box_mon made;
    decode_box(rec[i], &made);
    mark_caught(g, others[i], rd32(made.head));
  }
  e->dirty = true;
  return true;
}

/* ---- TRAINER (Gen 3): play time, badges, the Pokedex ---------------------------------------------------------- */

bool se_play_time(struct save_edit *e, int *h, int *m, int *s) {
  if (!se_move_ready(e))
    return false;
  const uint8_t *p = G(e)->sb2 + PLAY_TIME_OFF;
  *h = rd16(p), *m = p[2], *s = p[3];
  return true;
}
bool se_set_play_time(struct save_edit *e, int h, int m, int s) {
  if (!se_move_ready(e) || h < 0 || h > 999 || m < 0 || m > 59 || s < 0 || s > 59)
    return false;
  uint8_t *p = G(e)->sb2 + PLAY_TIME_OFF;
  wr16(p, (unsigned)h);
  p[2] = (uint8_t)m, p[3] = (uint8_t)s, p[4] = 0;
  e->dirty = true;
  return true;
}
/* FLAG_BADGE01_GET: the eight badge flags follow it (pokeruby 0x807, pokeemerald 0x867, pokefirered 0x820). The
 * retail games only: a hack can move its flags. */
static int badge_flag(struct save_edit *e) {
  if (!se_trade_ready(e) || G(e)->tables == ST_NONE)
    return -1;
  return G(e)->f == &G3_RS ? 0x807 : G(e)->f == &G3_E ? 0x867 : 0x820;
}
int se_badges(struct save_edit *e) {
  int first = badge_flag(e), mask = 0;
  if (first < 0)
    return -1;
  for (int i = 0; i < 8; i++)
    mask |= flag_on(G(e), first + i) << i;
  return mask;
}
/* FLAG_SYS_GAME_CLEAR, set as the player enters the Hall of Fame (pokeruby 0x804, pokeemerald 0x864, pokefirered
 * 0x82C); the retail games only, as the badges. */
/* SaveBlock2's playerName (7 letters and an end mark, the first bytes of SaveBlock2 in every Gen 3 layout). */
bool se_trainer_name(struct save_edit *e, char *out, size_t n) {
  if (!se_move_ready(e) || !n)
    return false;
  pd_gen3_text(G(e)->sb2, 7, out, n);
  return out[0] != 0;
}
int se_hall_of_fame(struct save_edit *e) {
  if (badge_flag(e) < 0)
    return -1;
  int id = G(e)->f == &G3_RS ? 0x804 : G(e)->f == &G3_E ? 0x864 : 0x82C;
  return flag_on(G(e), id) ? 1 : 0;
}
bool se_set_badges(struct save_edit *e, int mask) {
  int first = badge_flag(e);
  if (first < 0)
    return false;
  struct g3 *g = G(e);
  for (int i = 0; i < 8; i++) {
    int id = first + i;
    uint8_t *b = g->sb1 + dex_of(g)->flagsOff + id / 8;
    if (mask >> i & 1)
      *b |= (uint8_t)(1 << (id % 8));
    else
      *b &= (uint8_t)~(1 << (id % 8));
  }
  e->dirty = true;
  return true;
}
/* The Pokedex's caught (or seen) count, national numbers 1 to 386; -1 when it isn't known (a hack). */
int se_dex_count(struct save_edit *e, bool caught) {
  if (!se_trade_ready(e) || G(e)->tables == ST_NONE)
    return -1;
  int n = 0;
  for (int i = 1; i <= 386; i++)
    n += dex_bit(G(e)->sb2, DEX_OFF + (caught ? 0x10 : 0x44), i);
  return n;
}
bool se_dex_national(struct save_edit *e) { return se_trade_ready(e) && national_dex(G(e)); }
/* Every species of the regional dex (or all 386 when NATIONAL) marked seen and caught, the way a catch marks it. How
 * many weren't caught before, -1 when the game isn't one the editor knows. */
int se_dex_fill(struct save_edit *e, bool national) {
  if (!se_trade_ready(e) || G(e)->tables == ST_NONE)
    return -1;
  struct g3 *g = G(e);
  bool kanto = dex_of(g)->kanto;
  int before = se_dex_count(e, true);
  for (int species = 1; species < 412; species++)
    if (national || in_regional(species, kanto))
      mark_caught(g, species, 0);
  int added = se_dex_count(e, true) - before;
  if (added)
    e->dirty = true;
  return added;
}

const char *se_game_name(int game) {
  switch (game) {
  case 1: return "SAPPHIRE";
  case 2: return "RUBY";
  case 3: return "EMERALD";
  case 4: return "FIRERED";
  case 5: return "LEAFGREEN";
  case 15: return "COLOSSEUM / XD";
  default: return NULL;
  }
}

/* The file is still the one the editor read (nothing saved it since). */
static bool unchanged(struct save_edit *e) {
  size_t size = 0;
  uint8_t *now = read_file(e->path, &size, 2 * 1024 * 1024);
  bool same = now && size == G(e)->rawSize && !memcmp(now, G(e)->raw, size);
  free(now);
  return same;
}

bool se_save_both(struct save_edit *a, struct save_edit *b, char *err, size_t n) {
  if (!se_trade_ready(a) || !se_trade_ready(b)) {
    say(err, n, "Trades are between two GBA Pokemon saves");
    return false;
  }
  if (!unchanged(a) || !unchanged(b)) {
    say(err, n, "A save changed since it was read (the game saved?); nothing written. Open the trade again.");
    return false;
  }
  /* Both built and checked before either is written. */
  uint8_t *oa = NULL, *ob = NULL;
  size_t sa = 0, sb = 0;
  bool built = a->ops->build(a, &oa, &sa, err, n) && b->ops->build(b, &ob, &sb, err, n);
  free(oa);
  free(ob);
  if (!built)
    return false;
  char backA[1100];
  if (!se_save(a, backA, sizeof backA, err, n))
    return false;
  char backB[1100];
  if (se_save(b, backB, sizeof backB, err, n))
    return true;
  /* The second couldn't be written: the first goes back, so no Pokemon is lost or copied. */
  size_t bs = 0;
  uint8_t *back = read_file(backA, &bs, 2 * 1024 * 1024);
  char tmp[1100];
  snprintf(tmp, sizeof tmp, "%s.tmp", a->path);
  bool restored = back && write_file(tmp, back, bs) && replace_file(tmp, a->path);
  free(back);
  char why[200];
  snprintf(why, sizeof why, "%s", err ? err : "");
  if (err && n)
    snprintf(err, n, restored ? "%s. The first save was put back, so nothing changed."
                              : "%s. The first save was written but couldn't be put back: its backup is beside it.",
             why);
  return false;
}

struct save_edit *(*se_gen4_opener)(const uint8_t *, size_t, const uint8_t *, size_t, char *, size_t);
struct save_edit *(*se_n3ds_opener)(const uint8_t *, size_t, const char *, char *, size_t);
