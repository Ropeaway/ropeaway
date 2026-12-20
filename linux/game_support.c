/* GPL-3.0, see ../NOTICE. The game grid's support tag (game_support.h). */
#include "pc_game.h"
#include "game_support.h"
#include "game_works.h"
#include "product.h"
#include "ds_ports.h"
#include "pd_dex.h"
#include "pd_game.h"
#include "pd_guide.h"
#include "pd_sha1.h"
#include <SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

const char *game_support_word(int level) {
  return level == GAME_SUPPORT_FULL     ? "FULL"
         : level == GAME_SUPPORT_PARTLY ? "PARTLY"
         : level == GAME_SUPPORT_PLAY   ? "PLAY ONLY"
                                        : NULL;
}

static int game_support_of_rom_fp(const char *path, char *detail, size_t size, char *build, size_t buildSize,
                                  unsigned *works);
static SDL_atomic_t stop; // (the background pass's: set to give up)

static bool ends_with(const char *s, const char *tail) {
  size_t n = strlen(s), m = strlen(tail);
  if (n < m)
    return false;
  for (size_t i = 0; i < m; i++)
    if ((s[n - m + i] | 0x20) != (tail[i] | 0x20))
      return false;
  return true;
}

/* 3DS (POCKET_AZAHAR): the carts linux/n3ds/n3ds_cart.cpp knows, decrypted dumps only; no companion yet. */
static int n3ds_support(const char *path, char *detail, size_t size) {
  FILE *f = fopen(path, "rb");
  unsigned char ncsd[0x200] = {0}, ncch[0x200] = {0};
  bool ok = f && fread(ncsd, 1, sizeof ncsd, f) == sizeof ncsd && !memcmp(ncsd + 0x100, "NCSD", 4);
  uint32_t at = ok ? (ncsd[0x120] | ncsd[0x121] << 8 | ncsd[0x122] << 16 | (uint32_t)ncsd[0x123] << 24) : 0;
  ok = ok && at && !fseek(f, (long)at * 0x200, SEEK_SET) && fread(ncch, 1, sizeof ncch, f) == sizeof ncch &&
       !memcmp(ncch + 0x100, "NCCH", 4);
  if (f)
    fclose(f);
  if (!ok) {
    snprintf(detail, size, "Not a 3DS cart image");
    return GAME_SUPPORT_UNKNOWN;
  }
  if (!(ncch[0x18F] & 0x04)) {
    snprintf(detail, size, "Encrypted: only decrypted dumps play");
    return GAME_SUPPORT_UNKNOWN;
  }
  uint32_t low = ncsd[0x108] | ncsd[0x109] << 8 | ncsd[0x10A] << 16 | (uint32_t)ncsd[0x10B] << 24;
  uint32_t high = ncsd[0x10C] | ncsd[0x10D] << 8 | ncsd[0x10E] << 16 | (uint32_t)ncsd[0x10F] << 24;
  // X / Y, Omega Ruby / Alpha Sapphire, X / Y Legacy, Sun / Moon and Ultra Sun / Ultra Moon: the companion's PARTY and BAG (linux/n3ds/gen6.h).
  static const uint32_t GEN6[] = {0x00055D00, 0x00055E00, 0x0011C400, 0x0011C500, 0x0E4C3100, 0x0E4C3200, 0x00164800, 0x00175E00,
                                  0x001B5000, 0x001B5100, 0x0FF5C400, 0x0FF5C500, 0x0FF5B100};
  for (size_t i = 0; high == 0x00040000 && i < sizeof GEN6 / sizeof GEN6[0]; i++)
    if (low == GEN6[i]) {
      snprintf(detail, size, "PARTY and BAG; no DEX, MAP or GUIDE yet");
      return GAME_SUPPORT_PARTLY;
    }
  // The Mystery Dungeon games (Gates to Infinity, Super Mystery Dungeon): they play, and have no companion.
  if (high == 0x00040000 && (low == 0x000BA800 || low == 0x00174600)) {
    snprintf(detail, size, "Plays with both screens (a Mystery Dungeon game: no companion)");
    return GAME_SUPPORT_PLAY;
  }
  snprintf(detail, size, "Not a 3DS game " PRODUCT_NAME " plays yet");
  return GAME_SUPPORT_UNKNOWN;
}

/* DS: the carts the desktop's DS companion reads (linux/dsperate/frontend.cpp): Platinum (USA, CPUE: Renegade
 * Platinum too), HeartGold / SoulSilver (USA rev 0), Black / White / Black 2 / White 2 (USA / Europe rev 0) and their
 * language carts (ds_ports.h). Everything else plays without one. */
static int ds_support(const char *path, char *detail, size_t size) {
  FILE *f = fopen(path, "rb");
  unsigned char head[0x34] = {0}, mark[4] = {0}, originMark[4] = {0};
  size_t n = f ? fread(head, 1, sizeof head, f) : 0;
  // Renegade Platinum's mark (linux/dsperate/companion.cpp's ds_renegade_platinum): overlay 16's pointer to its type
  // chart. Origin HeartGold's (ds_origin_cart): SaveData_Get's pool word in its ARM9.
  bool renegade = f && !fseek(f, 0x221060, SEEK_SET) && fread(mark, 1, 4, f) == 4 &&
                  (mark[0] | mark[1] << 8 | mark[2] << 16 | (uint32_t)mark[3] << 24) == 0x021E9F81u;
  bool origin = f && !fseek(f, 0x4000 + 0x2773C, SEEK_SET) && fread(originMark, 1, 4, f) == 4 &&
                (originMark[0] | originMark[1] << 8 | originMark[2] << 16 | (uint32_t)originMark[3] << 24) == 0x021D11B0u;
  if (f)
    fclose(f);
  if (n < sizeof head) {
    snprintf(detail, size, "Couldn't read the cart");
    return GAME_SUPPORT_UNKNOWN;
  }
  if (!memcmp(head + 12, "CPUE", 4) && head[30] <= 1) {
    // Renegade Platinum reads its own tables (docs/manual/desktop-game-support.md), its GUIDE too.
    if (head[30] == 1 && renegade) {
      snprintf(detail, size, "Every companion tab; GUIDE read from the cart");
      return GAME_SUPPORT_FULL;
    }
    snprintf(detail, size, "Every companion tab");
    return GAME_SUPPORT_FULL;
  }
  // Mystery Dungeon: Explorers of Sky (US) and Time / Darkness (US / Europe), rev 0 (pd_pmd_explorers_cart): TEAM,
  // DUNGEON, ITEMS and JOBS (Sky's three boards; Time / Darkness's jobs aren't read yet); no faces yet.
  if ((!memcmp(head + 12, "C2SE", 4) || !memcmp(head + 12, "YFT", 3) || !memcmp(head + 12, "YFY", 3)) && !head[30] &&
      (head[12] == 'C' || head[15] == 'E' || head[15] == 'P')) {
    snprintf(detail, size, head[12] == 'C' ? "Team, dungeon, items and jobs; no faces yet"
                                            : "Team, dungeon and items; no jobs or faces yet");
    return GAME_SUPPORT_PARTLY;
  }
  if (!memcmp(head + 12, "IPKJ", 4) && !head[30] && origin) {
    snprintf(detail, size, "Every companion tab; GUIDE read from the cart");
    return GAME_SUPPORT_FULL;
  }
  // HeartFelt Gold (ds_heartfelt_cart): HeartGold's header with its ARM9 grown to 0x111EF8 bytes.
  if (!memcmp(head + 12, "IPKE", 4) && !head[30] &&
      (head[0x2C] | head[0x2D] << 8 | head[0x2E] << 16 | (uint32_t)head[0x2F] << 24) == 0x111EF8u) {
    const bool heartfeltOn = true; // Back on (frontend.cpp's heartfeltOn too); #139 had switched it off.
    if (!heartfeltOn) {
      snprintf(detail, size, "No DS companion for this hack yet: the game runs");
      return GAME_SUPPORT_PLAY;
    }
    snprintf(detail, size, "Every companion tab; GUIDE has HERE, NEXT BOSS and EVOLUTIONS");
    return GAME_SUPPORT_PARTLY;
  }
  if ((!memcmp(head + 12, "IPKE", 4) || !memcmp(head + 12, "IPGE", 4)) && !head[30]) {
    // A retail HeartGold / SoulSilver is 128 MB; a bigger one is a hack read as the game its header names.
    struct stat st;
    if (!stat(path, &st) && st.st_size == (128l << 20)) {
      snprintf(detail, size, "Every companion tab");
      return GAME_SUPPORT_FULL;
    }
    // Sacred Gold / Storm Silver (ds_sacred_cart): the ARM9 packed again, the file name table moved.
    const uint32_t arm9 = head[0x2C] | head[0x2D] << 8 | head[0x2E] << 16 | (uint32_t)head[0x2F] << 24;
    if (arm9 == 0xBA148u) {
      snprintf(detail, size, "Every companion tab; names, types, moves and GUIDE from the cart");
      return GAME_SUPPORT_FULL;
    }
    snprintf(detail, size, "Read as %s by its header: a hack's changes aren't followed", head[15] == 'E' && head[14] == 'K' ? "HeartGold" : "SoulSilver");
    return GAME_SUPPORT_PARTLY;
  }
  // Blaze Black 2 / Volt White 2 Redux (companion.cpp's ds_redux_cart): overlay 167's table entry moved to 0x9EE00.
  if ((!memcmp(head + 12, "IREO", 4) || !memcmp(head + 12, "IRDO", 4)) && !head[30]) {
    unsigned char sig[4] = {0};
    FILE *g = fopen(path, "rb");
    const bool read = g && !fseek(g, 0x9EE00 + 167 * 32 + 4, SEEK_SET) && fread(sig, 1, 4, g) == 4;
    if (g)
      fclose(g);
    const uint32_t at = sig[0] | sig[1] << 8 | sig[2] << 16 | (uint32_t)sig[3] << 24;
    // Moon Black 2 (ds_moon_black2_cart): Black 2's header on a repacked file system (ARM9 0x73540 bytes, ARM7 at 0x7A200).
    const uint32_t arm9Size = head[0x2C] | head[0x2D] << 8 | head[0x2E] << 16 | (uint32_t)head[0x2F] << 24;
    const uint32_t arm7At = head[0x30] | head[0x31] << 8 | head[0x32] << 16 | (uint32_t)head[0x33] << 24;
    if (!memcmp(head + 12, "IREO", 4) && arm9Size == 0x73540u && arm7At == 0x7A200u) {
      snprintf(detail, size, "Every companion tab; names, types, moves, evolutions and GUIDE from the cart");
      return GAME_SUPPORT_FULL;
    }
    if (read && (at == 0x02199740u || at == 0x02199780u)) {
      snprintf(detail, size, "Every companion tab; names, types, moves, chart and GUIDE from the cart");
      return GAME_SUPPORT_FULL;
    }
  }
  // Boundless Black 2 (companion.cpp's ds_boundless_build, which also checks its ARM9's CRC32): IMWE rev 0, the ARM9
  // stored again at 0x1D0DA000 (1.0 to 1.0.10) or 0x1D176000 (1.1.0).
  const uint32_t arm9At = head[0x20] | head[0x21] << 8 | head[0x22] << 16 | (uint32_t)head[0x23] << 24;
  if (!memcmp(head, "POKEMON B2", 10) && !memcmp(head + 12, "IMWE", 4) && !head[30] &&
      (arm9At == 0x1D0DA000u || arm9At == 0x1D176000u)) {
    snprintf(detail, size, "Every tab but field reads; names, types, DEX, Town Map and GUIDE from the cart");
    return GAME_SUPPORT_FULL;
  }
  // Blaze Black / Volt White (companion.cpp's ds_unova_hack_cart): Black's or White's header, rev 0, its title padded
  // with spaces. Black's reader with the cart's own types and moves; no GUIDE (its wild creatures and trainers are its own).
  if ((!memcmp(head + 12, "IRBO", 4) || !memcmp(head + 12, "IRAO", 4)) && !head[30] && head[9] == ' ' && head[10] == ' ') {
    snprintf(detail, size, "Every tab but GUIDE; types and moves from the cart");
    return GAME_SUPPORT_PARTLY;
  }
  // Black, White, Black 2 and White 2 (USA / Europe rev 0): the Gen 5 companion (frontend.cpp's unova carts).
  static const char *const UNOVA[] = {"IRBO", "IRAO", "IREO", "IRDO"};
  for (int i = 0; i < 4; i++)
    if (!memcmp(head + 12, UNOVA[i], 4) && !head[30]) {
      snprintf(detail, size, "Every companion tab");
      return GAME_SUPPORT_FULL;
    }
  // Diamond / Pearl (USA rev 5): Platinum's reader on their own save (companion.cpp's ds_set_diamond).
  if ((!memcmp(head + 12, "ADAE", 4) || !memcmp(head + 12, "APAE", 4)) && head[30] == 5) {
    snprintf(detail, size, "PARTY, BAG and trainer facts; no DEX, MAP or GUIDE yet");
    return GAME_SUPPORT_PARTLY;
  }
  // The language carts (ds_ports.h): the US readers on their own pointers. Japanese and Korean names are in a script the
  // companion's font doesn't draw.
  if (ds_language_port((const char *)head + 12, head[30]).game != DS_PORT_NONE) {
    if (head[15] == 'J' || head[15] == 'K') {
      snprintf(detail, size, "Every companion tab; Japanese and Korean names don't show");
      return GAME_SUPPORT_PARTLY;
    }
    snprintf(detail, size, "Every companion tab");
    return GAME_SUPPORT_FULL;
  }
  snprintf(detail, size, "No DS companion for this cart (%.4s) yet: the game runs", (const char *)head + 12);
  return GAME_SUPPORT_PLAY;
}

/* A DS cart's whole-file SHA-1, for which build it is (game_build_find): read in chunks, up to 600 MB. */
static void file_sha1(const char *path, char *out, size_t size) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return;
  struct pd_sha1 s;
  pd_sha1_init(&s);
  static unsigned char chunk[1 << 16];
  size_t n, total = 0;
  while ((n = fread(chunk, 1, sizeof chunk, f)) > 0 && (total += n) <= (600u << 20) && !SDL_AtomicGet(&stop))
    pd_sha1_update(&s, chunk, n);
  bool whole = feof(f) && !ferror(f) && total <= (600u << 20);
  fclose(f);
  char hex[41];
  pd_sha1_hex(&s, hex);
  if (whole && size > 40)
    snprintf(out, size, "%s", hex);
}

/* game_support_of_rom, with the ROM's fingerprint for builds.toml in BUILD (a whole ROM's SHA-1; "" for a PC game,
 * whose fingerprint main.c reads each time, and for a 3DS cart, never hashed). */
static int support_and_build(const char *path, char *detail, size_t size, char *build, size_t buildSize,
                             unsigned *works) {
  if (build && buildSize)
    build[0] = 0;
  int level = game_support_of_rom_fp(path, detail, size, build, buildSize, works);
  if (build && buildSize && !build[0] && ends_with(path, ".nds"))
    file_sha1(path, build, buildSize);
  return level;
}

int game_support_of_rom(const char *path, char *detail, size_t size) {
  return game_support_of_rom_fp(path, detail, size, NULL, 0, NULL);
}

static int game_support_of_rom_fp(const char *path, char *detail, size_t size, char *build, size_t buildSize,
                                  unsigned *works) {
  detail[0] = 0;
  if (works)
    *works = 0;
  struct pc_game_info pc;
  if (pc_game_path(path)) { // PC FAN GAMES: the wings' party, place and battle where the companion runs
    if (!pc_game_info(path, &pc) || pc.player == PC_PLAYER_NONE) {
      snprintf(detail, size, "No player this can start");
      return GAME_SUPPORT_UNKNOWN;
    }
    if (pc.companion) {
      snprintf(detail, size, "Wings: party, place, battle. BAG, DEX, GUIDE in the GAME MENU. No MAP");
      return GAME_SUPPORT_PARTLY;
    }
    snprintf(detail, size, "Its own player, drawn full height with your SHADER; no wings");
    return GAME_SUPPORT_PLAY;
  }
  if (ends_with(path, ".nds"))
    return ds_support(path, detail, size);
  if (ends_with(path, ".3ds") || ends_with(path, ".cci"))
    return n3ds_support(path, detail, size);
  FILE *f = fopen(path, "rb");
  if (!f) {
    snprintf(detail, size, "Couldn't read the game");
    return GAME_SUPPORT_UNKNOWN;
  }
  fseek(f, 0, SEEK_END);
  long len = ftell(f);
  fseek(f, 0, SEEK_SET);
  if (len < 0x150 || len > (64l << 20)) {
    fclose(f);
    snprintf(detail, size, "Not a cart the companion knows");
    return GAME_SUPPORT_PLAY;
  }
  uint8_t *rom = malloc((size_t)len);
  bool ok = rom && fread(rom, 1, (size_t)len, f) == (size_t)len;
  fclose(f);
  if (!ok) {
    free(rom);
    snprintf(detail, size, "Couldn't read the game");
    return GAME_SUPPORT_UNKNOWN;
  }
  struct pd_game g;
  pd_game_detect(&g, rom, (size_t)len);
  g.rom = rom;
  g.romSize = (size_t)len;
  pd_game_identify_quiet(&g); // (a thread: the screen's look isn't this game's business)
  if (build && buildSize) {
    if (!g.sha1[0]) { // (identify hashes the carts it looks at; any other one is hashed here)
      struct pd_sha1 s;
      pd_sha1_init(&s);
      pd_sha1_update(&s, rom, (size_t)len);
      pd_sha1_hex(&s, g.sha1);
    }
    snprintf(build, buildSize, "%s", g.sha1);
  }
  int level;
  if (g.kind == PD_GAME_PMD) {
    // Mystery Dungeon: its own four tabs (pd_ui_pmd.c), no Gen 3 config.
    snprintf(detail, size, "%s", GAME_SUPPORT_PMD_DETAIL);
    level = GAME_SUPPORT_FULL;
  } else if (!g.cfg) {
    // (pd_game.c's reasons were written for the 3DS port; on the desktop a hack it doesn't know just runs.)
    const char *why = g.unsupported && !strstr(g.unsupported, "3DS") ? g.unsupported : NULL;
    snprintf(detail, size, "%s", why ? why : "A version the companion doesn't know yet: the game runs");
    level = GAME_SUPPORT_PLAY;
  } else if (g.autoScan) {
    // AUTO (pd_autoscan.h): a hack nothing knows, its party and bag found in its own code.
    snprintf(detail, size, "%s", g.cfg->bagCount ? GAME_SUPPORT_AUTO_DETAIL : GAME_SUPPORT_AUTO_PARTY_DETAIL);
    level = GAME_SUPPORT_PARTLY;
  } else {
    // The tabs the companion shows for it (pd_ui.c's ui_tab_available) and the battle's foe team.
    const struct pd_config *cfg = g.cfg;
    bool dex = pd_dex_tab(&g);
    const struct pd_guide *gd = pd_guide_for(&g);
    bool guide = gd != NULL;
    // A GUIDE with NEXT BOSS and HERE's people and items (pd_areas_for), not only the wild creatures, counts as whole.
    int areas = 0;
    bool hasAreas = guide && g.kind != PD_GAME_GB && pd_areas_for(&g, &areas) && areas;
    bool thinGuide = guide && g.kind != PD_GAME_GB && (!gd->bossCount || !hasAreas);
    bool foes = cfg->enemyParty != 0;
    char missing[96] = "";
    if (!dex)
      strcat(missing, "DEX");
    if (!guide)
      strcat(strcat(missing, *missing ? ", " : ""), "GUIDE");
    if (!foes)
      strcat(strcat(missing, *missing ? ", " : ""), "FOE TEAM");
    if (thinGuide && !*missing) {
      // HERE and WHERE IS with no boss list (badges not tied to trainer battles) says what it lacks, not "wild only".
      snprintf(detail, size, "%s", gd->bossCount ? "GUIDE has NEXT BOSS and wild creatures only"
                                   : hasAreas   ? "GUIDE has HERE and WHERE IS, no NEXT BOSS"
                                                : "GUIDE has wild creatures only");
      level = GAME_SUPPORT_PARTLY;
    } else if (*missing) {
      snprintf(detail, size, "No %s", missing);
      level = GAME_SUPPORT_PARTLY;
    } else {
      snprintf(detail, size, "Every companion tab");
      level = GAME_SUPPORT_FULL;
    }
  }
  if (works) // WORKS: the game features found in the ROM, PLAY ONLY games too (game_works.h)
    *works = game_works_of(&g, rom, (size_t)len);
  free(rom);
  return level;
}

/* --- the library in the background, cached as DATA/support-cache.tsv: the stamp, then a line a game (size, time,
 * level, WORKS bits in hex, detail, build fingerprint, path) --- */

struct entry {
  int level;
  unsigned works;
  char detail[96], build[48];
};
struct cached {
  long long size, time;
  int level;
  unsigned works;
  char detail[96], build[48], path[1024];
};
static SDL_Thread *thread;
static SDL_atomic_t generation;
static SDL_mutex *lock;
static struct entry *entries;
static char **paths;
static int count;
static char cachePath[1100], stampText[64];

static void file_key(const char *path, long long *size, long long *time) {
  struct stat st;
  *size = *time = -1;
  if (!stat(path, &st)) {
    *size = (long long)st.st_size;
    *time = (long long)st.st_mtime;
  }
}

static struct cached *read_cache(int *n) {
  struct cached *old = NULL;
  int cap = 0;
  *n = 0;
  FILE *f = fopen(cachePath, "r");
  if (!f)
    return NULL;
  char line[1400];
  size_t stampLen = strlen(stampText);
  bool same = fgets(line, sizeof line, f) && !strncmp(line, stampText, stampLen) && line[stampLen] == '\n';
  while (same && fgets(line, sizeof line, f)) {
    if (*n == cap) {
      cap = cap ? cap * 2 : 64;
      void *grown = realloc(old, (size_t)cap * sizeof *old);
      if (!grown)
        break;
      old = grown;
    }
    struct cached *c = &old[*n];
    // (sscanf, not strtok: the grid's thread may be using strtok's state.)
    if (sscanf(line, "%lld\t%lld\t%d\t%x\t%95[^\t]\t%47[^\t]\t%1023[^\n]", &c->size, &c->time, &c->level, &c->works,
               c->detail, c->build, c->path) == 7)
      (*n)++;
  }
  fclose(f);
  return old;
}

static int work(void *unused) {
  (void)unused;
  int oldCount = 0;
  struct cached *old = read_cache(&oldCount);
  bool changed = false;
  for (int i = 0; i < count && !SDL_AtomicGet(&stop); i++) {
    long long size, time;
    file_key(paths[i], &size, &time);
    int level = -1;
    unsigned works = 0;
    char detail[96] = "", build[48] = "";
    for (int j = 0; j < oldCount; j++)
      if (old[j].size == size && old[j].time == time && !strcmp(old[j].path, paths[i])) {
        level = old[j].level;
        works = old[j].works;
        snprintf(detail, sizeof detail, "%s", strcmp(old[j].detail, "-") ? old[j].detail : "");
        snprintf(build, sizeof build, "%s", strcmp(old[j].build, "-") ? old[j].build : "");
        break;
      }
    if (level < 0) {
      level = support_and_build(paths[i], detail, sizeof detail, build, sizeof build, &works);
      changed = true;
    }
    SDL_LockMutex(lock);
    entries[i].level = level;
    entries[i].works = works;
    snprintf(entries[i].detail, sizeof entries[i].detail, "%s", detail);
    snprintf(entries[i].build, sizeof entries[i].build, "%s", build);
    SDL_UnlockMutex(lock);
    SDL_AtomicAdd(&generation, 1);
  }
  free(old);
  FILE *f;
  if (changed && !SDL_AtomicGet(&stop) && (f = fopen(cachePath, "w"))) {
    fprintf(f, "%s\n", stampText);
    for (int i = 0; i < count; i++) {
      long long size, time;
      file_key(paths[i], &size, &time);
      if (entries[i].level != GAME_SUPPORT_UNKNOWN && !strchr(paths[i], '\t') && !strchr(paths[i], '\n'))
        fprintf(f, "%lld\t%lld\t%d\t%x\t%s\t%s\t%s\n", size, time, entries[i].level, entries[i].works,
                entries[i].detail[0] ? entries[i].detail : "-", entries[i].build[0] ? entries[i].build : "-", paths[i]);
    }
    fclose(f);
  }
  return 0;
}

void game_support_stop(void) {
  if (thread) {
    SDL_AtomicSet(&stop, 1);
    SDL_WaitThread(thread, NULL);
    thread = NULL;
  }
  if (lock)
    SDL_LockMutex(lock);
  for (int i = 0; i < count; i++)
    free(paths[i]);
  free(paths);
  free(entries);
  paths = NULL;
  entries = NULL;
  count = 0;
  if (lock)
    SDL_UnlockMutex(lock);
}

void game_support_start(const char *root, const char *const *list, int n, const char *stamp) {
  game_support_stop();
  if (!lock)
    lock = SDL_CreateMutex();
  snprintf(cachePath, sizeof cachePath, "%s/support-cache.tsv", root);
  // The rules' own revision too, so a build that changes them looks again within a version.
  snprintf(stampText, sizeof stampText, "pokedaisy %s rules 61", stamp ? stamp : "?");
  entries = calloc((size_t)n + 1, sizeof *entries);
  paths = calloc((size_t)n + 1, sizeof *paths);
  if (!entries || !paths || !lock)
    return;
  for (int i = 0; i < n; i++)
    paths[i] = strdup(list[i] ? list[i] : "");
  count = n;
  SDL_AtomicSet(&stop, 0);
  thread = SDL_CreateThread(work, "support", NULL);
}

int game_support_get(int i, char *detail, size_t size) {
  int level = GAME_SUPPORT_UNKNOWN;
  if (detail && size)
    detail[0] = 0;
  if (!lock)
    return level;
  SDL_LockMutex(lock);
  if (i >= 0 && i < count && entries) {
    level = entries[i].level;
    if (detail && size)
      snprintf(detail, size, "%s", entries[i].detail);
  }
  SDL_UnlockMutex(lock);
  return level;
}

int game_support_generation(void) { return SDL_AtomicGet(&generation); }

bool game_support_build(int i, char *out, size_t size) {
  if (!out || !size)
    return false;
  out[0] = 0;
  if (!lock)
    return false;
  SDL_LockMutex(lock);
  if (i >= 0 && i < count && entries)
    snprintf(out, size, "%s", entries[i].build);
  SDL_UnlockMutex(lock);
  return out[0] != 0;
}

unsigned game_support_works(int i) {
  unsigned works = 0;
  if (!lock)
    return 0;
  SDL_LockMutex(lock);
  if (i >= 0 && i < count && entries)
    works = entries[i].works;
  SDL_UnlockMutex(lock);
  return works;
}
